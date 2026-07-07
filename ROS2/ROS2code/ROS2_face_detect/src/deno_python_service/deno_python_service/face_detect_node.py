import time

import cv2
import face_recognition
import rclpy
from ament_index_python.packages import get_package_share_directory
from chaptcar_interfaces.srv import FaceDetector
from cv_bridge import CvBridge
from rclpy.node import Node


class FaceDetectorNode(Node):
    def __init__(self):
        super().__init__("face_detect_node")
        # 对外提供 /face_detect 服务，C++ 节点会把摄像头帧和目标人脸图发到这里。
        self.service_ = self.create_service(
            FaceDetector,
            "face_detect",
            self.detect_face_callback,
        )
        self.bridge = CvBridge()
        # face_recognition 使用这些参数检测人脸；hog 更轻量，适合树莓派。
        self.number_of_times_to_upsample = 1
        self.model = "hog"#人脸检测的模型
        self.match_tolerance = 0.2
        # 额外发现人员会记录为特征向量，后续再次出现时不重复上报。
        self.extra_face_ignore_tolerance = 0.2
        self.known_extra_face_encodings = []

        # 没收到有效图片时使用包内测试图片，方便离线调试服务。
        package_share = get_package_share_directory("deno_python_service")
        self.default_image_path = package_share + "/resource/001.jpg"
        self.default_target_image_path = package_share + "/resource/002.jpg"

        self.get_logger().info("人脸检测与比对服务已经启动")

    def detect_face_callback(self, request, response):
        start_time = time.time()

        # request.image 是当前待检测帧，target_images 是网页上传的目标人脸列表。
        cv_image = self._get_image_from_request(
            request.image,
            self.default_image_path,
            "待检测图像为空，使用默认图像",
        )
        target_items = self._get_target_images_from_request(request)

        if cv_image is None:
            response.message = "待检测图像读取失败"
            response.use_time = time.time() - start_time
            return response

        # face_recognition 使用 RGB，ROS/OpenCV 常用 BGR，这里统一转换一次。
        rgb_image = cv2.cvtColor(cv_image, cv2.COLOR_BGR2RGB)
        face_locations = face_recognition.face_locations(
            rgb_image,
            number_of_times_to_upsample=self.number_of_times_to_upsample,
            model=self.model,
        )

        response.number = len(face_locations)
        for top, right, bottom, left in face_locations:
            response.top.append(top)
            response.right.append(right)
            response.bottom.append(bottom)
            response.left.append(left)

        # 写入目标匹配结果；额外发现人员也会通过 extra_face_indices 返回。
        self._compare_target_faces(rgb_image, face_locations, target_items, response)

        response.use_time = time.time() - start_time
        self.get_logger().info(
            f"检测到 {response.number} 张人脸，"
            f"是否同一人: {response.is_same_person},"
            f"距离: {response.face_distance:.4f},"
            f"匹配目标数: {len(response.matched_target_ids)},"
            f"耗时: {response.use_time:.4f}s"
        )
        #return 会回传信息给节点
        return response

    def _get_image_from_request(self, image_msg, default_path, empty_log):
        # ROS Image 消息非空时直接转 OpenCV Mat；否则回退到默认图片。
        if image_msg.data:
            return self.bridge.imgmsg_to_cv2(image_msg, desired_encoding="bgr8")

        self.get_logger().info(empty_log)
        return cv2.imread(default_path)

    def _get_target_images_from_request(self, request):
        # target_ids 与 target_images 按下标对应，后续 C++ 会用 id 回传命中结果。
        target_items = []
        target_ids = list(request.target_ids)

        for index, image_msg in enumerate(request.target_images):
            if not image_msg.data:
                continue

            target_id = target_ids[index] if index < len(target_ids) else index
            target_image = self.bridge.imgmsg_to_cv2(
                image_msg,
                desired_encoding="bgr8",
            )
            target_items.append({"id": int(target_id), "image": target_image})

        if target_items:
            return target_items

        # 没有目标图时回退到默认目标图，避免服务调用直接空跑。
        self.get_logger().info("目标人脸图像为空，使用默认目标图像")
        default_target_image = cv2.imread(self.default_target_image_path)
        if default_target_image is None:
            return []
        return [{"id": 0, "image": default_target_image}]

    def _compare_target_faces(self, rgb_image, face_locations, target_items, response):
        # 默认认为没有匹配目标；只有距离满足阈值时才更新为匹配成功。
        response.is_same_person = False
        response.face_distance = -1.0

        if not target_items:
            response.message = "没有可用的目标人脸图像，只完成普通人脸检测"
            return

        if not face_locations:
            response.message = "待检测图像中没有检测到人脸"
            return

        # 待检测图只做人脸编码一次，后续所有目标图都复用这组特征。
        image_encodings = face_recognition.face_encodings(rgb_image, face_locations)
        if not image_encodings:
            response.message = "待检测图像人脸特征提取失败"
            return

        best_overall_distance = None
        skipped_targets = 0

        # 每张目标图取第一张检测到的人脸，与现场图中的所有人脸逐一计算距离。
        for target_item in target_items:
            target_image = target_item["image"]
            target_id = target_item["id"]
            target_rgb_image = cv2.cvtColor(target_image, cv2.COLOR_BGR2RGB)
            target_face_locations = face_recognition.face_locations(
                target_rgb_image,
                number_of_times_to_upsample=self.number_of_times_to_upsample,
                model=self.model,
            )

            if not target_face_locations:
                skipped_targets += 1
                self.get_logger().info(f"目标图 {target_id} 中没有检测到人脸")
                continue

            target_encodings = face_recognition.face_encodings(
                target_rgb_image,
                target_face_locations,
            )
            if not target_encodings:
                skipped_targets += 1
                self.get_logger().info(f"目标图 {target_id} 人脸特征提取失败")
                continue

            # 距离越小越像同一个人；小于 match_tolerance 就视为目标匹配成功。
            distances = face_recognition.face_distance(
                image_encodings,
                target_encodings[0],
            )
            best_face_index = int(distances.argmin())
            best_distance = float(distances[best_face_index])

            if best_overall_distance is None or best_distance < best_overall_distance:
                best_overall_distance = best_distance

            if best_distance <= self.match_tolerance:
                response.is_same_person = True
                response.matched_target_ids.append(target_id)
                response.matched_face_indices.append(best_face_index)
                response.matched_face_distances.append(best_distance)

        if best_overall_distance is not None:
            response.face_distance = best_overall_distance

        if response.matched_target_ids:
            response.message = f"识别到 {len(response.matched_target_ids)} 张目标图匹配成功"
        elif skipped_targets == len(target_items):
            response.message = "所有目标图都没有可用人脸"
        else:
            response.message = "未识别到匹配目标"

        # 已匹配目标之外的人脸，作为“额外发现人员”返回给 C++ 端上传到 server.py。
        self._record_extra_faces(image_encodings, response)

    def _record_extra_faces(self, image_encodings, response):
        # matched_face_indices 是目标人员所在的人脸框，不能再当作额外人员上报。
        #已经匹配成功的人脸索引
        matched_face_indices = set(int(index) for index in response.matched_face_indices)

        for face_index, encoding in enumerate(image_encodings):
            if face_index in matched_face_indices:
                continue
            if self._is_known_extra_face(encoding):
                continue

            response.extra_face_indices.append(face_index)
            self.known_extra_face_encodings.append(encoding)

        if response.extra_face_indices:
            self.get_logger().info(
                f"extra faces discovered: {len(response.extra_face_indices)}, "
                f"known extra faces: {len(self.known_extra_face_encodings)}"
            )

    def _is_known_extra_face(self, encoding):
        # 与已记录额外人员比较，相似度足够高就忽略，避免重复显示同一人。
        if not self.known_extra_face_encodings:
            return False

        #face_recognition.face_distance可以批量比较，有一个小于阈值就是识别过
        distances = face_recognition.face_distance(
            self.known_extra_face_encodings,
            encoding,
        )
        return bool((distances <= self.extra_face_ignore_tolerance).any())


def main():
    rclpy.init()
    node = FaceDetectorNode()
    rclpy.spin(node)
    rclpy.shutdown()
