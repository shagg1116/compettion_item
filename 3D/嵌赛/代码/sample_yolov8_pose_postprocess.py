import os

import cv2
import numpy as np
from api_infer import *


BASE_DIR = os.path.dirname(os.path.abspath(__file__))

MODEL_PATH = os.path.join(BASE_DIR, "model001.dlc")
INPUT_PATH = os.path.join(BASE_DIR, "111.jpg")
SAVE_PATH = os.path.join(BASE_DIR, "result_pose.jpg")

INPUT_NAME = "images"
OUTPUT_NAME = "output0"

# YOLOv8n-pose 默认导出的输入尺寸。
MODEL_SIZE = (640, 640)  # (width, height)

# Fibo/SNPE 的 DLC 很多情况下接收 NHWC float32。
# 如果 SDK 提示模型输入是 1x3x640x640，就把这里改成 NCHW，并打开 ADD_BATCH_DIM。
INPUT_LAYOUT = "NHWC"  # "NHWC" or "NCHW"
ADD_BATCH_DIM = False

# 检测框置信度阈值、NMS IOU 阈值、关键点可见性阈值。
CONF_THRES = 0.25
IOU_THRES = 0.45
KPT_CONF_THRES = 0.25#只有关键点置信度大于等于 0.25，才把这个点画出来，也才用它参与骨架连线。它只影响画图，不影响检测框，也不影响实际输出的关键点坐标。

# COCO 17 个人体关键点的骨架连接关系。
SKELETON = [
    (0, 1), (0, 2), (1, 3), (2, 4),
    (5, 6), (5, 7), (7, 9), (6, 8), (8, 10),
    (5, 11), (6, 12), (11, 12),
    (11, 13), (13, 15), (12, 14), (14, 16),
]


def letterbox(im, new_shape=(640, 640), color=(114, 114, 114)):
    """等比例缩放图片到 YOLO 输入尺寸，不足的区域用灰色 padding 补齐。"""
    shape = im.shape[:2]  # current shape: h, w
    new_w, new_h = new_shape

    # gain 是原图到模型输入图的缩放比例，pad 是左右/上下补边。
    gain = min(new_w / shape[1], new_h / shape[0])
    resized_w = int(round(shape[1] * gain))
    resized_h = int(round(shape[0] * gain))

    pad_w = (new_w - resized_w) / 2
    pad_h = (new_h - resized_h) / 2

    if (shape[1], shape[0]) != (resized_w, resized_h):
        im = cv2.resize(im, (resized_w, resized_h), interpolation=cv2.INTER_LINEAR)

    top = int(round(pad_h - 0.1))
    bottom = int(round(pad_h + 0.1))
    left = int(round(pad_w - 0.1))
    right = int(round(pad_w + 0.1))
    im = cv2.copyMakeBorder(im, top, bottom, left, right, cv2.BORDER_CONSTANT, value=color)

    return im, gain, (pad_w, pad_h)


def preprocess(image_path):
    # 读取 BGR 原图，后面画结果也直接画回这张图。
    img0 = cv2.imread(image_path)
    if img0 is None:
        raise FileNotFoundError(f"Cannot read image: {image_path}")

    # YOLOv8 推理前处理：letterbox -> RGB -> float32 -> /255。
    img, gain, pad = letterbox(img0, MODEL_SIZE)
    img = cv2.cvtColor(img, cv2.COLOR_BGR2RGB).astype(np.float32) / 255.0

    # 根据板卡 SDK 需要的输入布局，选择 HWC 或 CHW。
    if INPUT_LAYOUT.upper() == "NCHW":
        img = np.transpose(img, (2, 0, 1))
    elif INPUT_LAYOUT.upper() != "NHWC":
        raise ValueError('INPUT_LAYOUT must be "NHWC" or "NCHW"')

    if ADD_BATCH_DIM:
        img = np.expand_dims(img, axis=0)

    return img.astype(np.float32), img0, gain, pad


def as_numpy_output(outputs, output_name=None):
    # SDK 有的返回 dict，有的直接返回数组；这里统一转成 numpy 数组。
    if isinstance(outputs, dict):
        if output_name and output_name in outputs:
            value = outputs[output_name]
        elif len(outputs) == 1:
            value = next(iter(outputs.values()))
        else:
            shapes = {k: np.asarray(v).shape for k, v in outputs.items()}
            raise ValueError(f"Please set OUTPUT_NAME. Available outputs: {shapes}")
    else:
        value = outputs

    arr = np.asarray(value, dtype=np.float32)
    print(f"Raw output shape: {arr.shape}")
    return arr


def candidates_from_output(output):
    """把 YOLOv8-pose 输出整理成 [候选框数量, 56]。"""
    pred = np.squeeze(output)

    if pred.ndim == 1:
        if pred.size % 56 != 0:
            raise ValueError(f"Flat output size {pred.size} is not divisible by 56")
        # 标准 YOLOv8-pose ONNX 输出是 [1, 56, 8400]。
        # 有些 SDK 会把输出拉平成一维，所以这里同时尝试两种恢复方式。
        layout_a = pred.reshape(56, -1).T
        layout_b = pred.reshape(-1, 56)
        pred = choose_better_layout(layout_a, layout_b)

    if pred.ndim != 2:
        raise ValueError(f"Unsupported output shape after squeeze: {pred.shape}")

    if pred.shape[0] == 56:
        pred = pred.T
    elif pred.shape[1] == 56:
        pass
    else:
        raise ValueError(f"Expected 56 pose channels, got output shape: {pred.shape}")

    # 部分转换链会输出 0~1 归一化坐标。
    # 如果检测到坐标最大值很小，就先乘回 640x640 的模型输入坐标系。
    coord_cols = [0, 1, 2, 3] + list(range(5, 56, 3)) + list(range(6, 56, 3))
    coord_max = float(np.nanmax(pred[:, coord_cols])) if pred.size else 0.0
    if coord_max <= 2.0:
        pred[:, [0, 2] + list(range(5, 56, 3))] *= MODEL_SIZE[0]
        pred[:, [1, 3] + list(range(6, 56, 3))] *= MODEL_SIZE[1]

    return pred


def choose_better_layout(layout_a, layout_b):
    # 判断哪种 reshape 更像 YOLO 输出：第 4 列应该是 0~1 的 person 置信度。
    def layout_score(layout):
        scores = layout[:, 4]
        finite = np.isfinite(scores)
        if not finite.any():
            return -1.0

        scores = scores[finite]
        in_prob_range = np.mean((scores >= 0.0) & (scores <= 1.0))
        confident = np.count_nonzero(scores >= CONF_THRES)
        return float(in_prob_range * 100000.0 + min(confident, 10000) + scores.max())

    return layout_a if layout_score(layout_a) >= layout_score(layout_b) else layout_b


def xywh_to_xyxy(x):
    # YOLO 输出的框是中心点 x,y + 宽高 w,h，NMS/画图更适合用左上右下 xyxy。
    y = np.empty_like(x)
    y[:, 0] = x[:, 0] - x[:, 2] / 2
    y[:, 1] = x[:, 1] - x[:, 3] / 2
    y[:, 2] = x[:, 0] + x[:, 2] / 2
    y[:, 3] = x[:, 1] + x[:, 3] / 2
    return y


def box_iou(box, boxes):
    # 计算一个框和一组框的 IoU，供 NMS 使用。
    x1 = np.maximum(box[0], boxes[:, 0])
    y1 = np.maximum(box[1], boxes[:, 1])
    x2 = np.minimum(box[2], boxes[:, 2])
    y2 = np.minimum(box[3], boxes[:, 3])

    inter = np.maximum(0, x2 - x1) * np.maximum(0, y2 - y1)
    area1 = max(0, box[2] - box[0]) * max(0, box[3] - box[1])
    area2 = np.maximum(0, boxes[:, 2] - boxes[:, 0]) * np.maximum(0, boxes[:, 3] - boxes[:, 1])
    return inter / (area1 + area2 - inter + 1e-7)


def nms(boxes, scores, iou_thres):
    # 按置信度从高到低保留框，去掉和已保留框重叠太大的候选。
    order = scores.argsort()[::-1]
    keep = []

    while order.size > 0:
        i = order[0]
        keep.append(i)

        if order.size == 1:
            break

        ious = box_iou(boxes[i], boxes[order[1:]])
        order = order[1:][ious <= iou_thres]

    return np.asarray(keep, dtype=np.int64)


def scale_boxes_and_keypoints(boxes, keypoints, img0_shape, gain, pad):
    # 模型输出坐标位于 letterbox 后的 640x640 图上。
    # 还原到原图时，先减 padding，再除以缩放比例 gain。
    pad_w, pad_h = pad
    h0, w0 = img0_shape[:2]

    boxes[:, [0, 2]] = (boxes[:, [0, 2]] - pad_w) / gain
    boxes[:, [1, 3]] = (boxes[:, [1, 3]] - pad_h) / gain
    boxes[:, [0, 2]] = boxes[:, [0, 2]].clip(0, w0)
    boxes[:, [1, 3]] = boxes[:, [1, 3]].clip(0, h0)

    keypoints[:, :, 0] = (keypoints[:, :, 0] - pad_w) / gain
    keypoints[:, :, 1] = (keypoints[:, :, 1] - pad_h) / gain
    keypoints[:, :, 0] = keypoints[:, :, 0].clip(0, w0)
    keypoints[:, :, 1] = keypoints[:, :, 1].clip(0, h0)

    return boxes, keypoints


def postprocess(outputs, img0, gain, pad):
    # 1. 取出模型输出，并整理成 [8400, 56] 或类似形状。
    output = as_numpy_output(outputs, OUTPUT_NAME)
    pred = candidates_from_output(output)

    # 2. YOLOv8n-pose 只有 person 一个类别，第 4 列就是 person 置信度。
    scores = pred[:, 4]
    mask = scores >= CONF_THRES
    pred = pred[mask]
    scores = scores[mask]

    if pred.shape[0] == 0:
        return np.zeros((0, 4), dtype=np.float32), np.zeros((0, 17, 3), dtype=np.float32), scores

    # 3. 前 4 个数是 xywh，后面 51 个数是 17 个关键点的 x,y,conf。
    boxes = xywh_to_xyxy(pred[:, :4])
    keypoints = pred[:, 5:56].reshape(-1, 17, 3)

    # 4. 对人体框做 NMS，再把框和关键点一起映射回原图坐标。
    keep = nms(boxes, scores, IOU_THRES)
    boxes = boxes[keep]
    keypoints = keypoints[keep]
    scores = scores[keep]

    boxes, keypoints = scale_boxes_and_keypoints(boxes, keypoints, img0.shape, gain, pad)
    return boxes, keypoints, scores


def draw_results(img0, boxes, keypoints, scores):
    # 在原图上画人体框、关键点和骨架线，便于和 Ultralytics 的 show() 对比。
    out = img0.copy()

    for person_idx, (box, kpts, score) in enumerate(zip(boxes, keypoints, scores)):
        x1, y1, x2, y2 = box.astype(int)
        cv2.rectangle(out, (x1, y1), (x2, y2), (0, 255, 0), 2)
        cv2.putText(
            out,
            f"person {person_idx + 1} {score:.2f}",
            (x1, max(20, y1 - 8)),
            cv2.FONT_HERSHEY_SIMPLEX,
            0.6,
            (0, 255, 0),
            2,
        )

        visible = kpts[:, 2] >= KPT_CONF_THRES
        for x, y, conf in kpts:
            if conf >= KPT_CONF_THRES:
                cv2.circle(out, (int(x), int(y)), 4, (0, 0, 255), -1)

        for start, end in SKELETON:
            if visible[start] and visible[end]:
                x1p, y1p = kpts[start, :2].astype(int)
                x2p, y2p = kpts[end, :2].astype(int)
                cv2.line(out, (x1p, y1p), (x2p, y2p), (255, 128, 0), 2)

    return out


def main():
    # Fibo AI SDK 推理配置，模型来自 yolov8n-pose.onnx 转换后的 DLC。
    inference_config = {
        "model": MODEL_PATH,
        "platform": "qualcomm",
        "framework": "snpe",
        "runtime": "CPU",
        "log_level": "INFO",
        "profile_level": 0,
    }

    input_data, img0, gain, pad = preprocess(INPUT_PATH)
    print(f"Input tensor shape: {input_data.shape}, dtype={input_data.dtype}")
    print(f"Original image shape: {img0.shape}, gain={gain:.6f}, pad={pad}")

    inference_session = InferenceSession(**inference_config)
    assert inference_session.Initialize() == 0, "Failed to initialize inference engine"

    try:
        outputs = inference_session.Execute([OUTPUT_NAME] if OUTPUT_NAME else [], {INPUT_NAME: input_data})
        boxes, keypoints, scores = postprocess(outputs, img0, gain, pad)

        print("boxes xyxy:")
        print(boxes)
        print("keypoints xy:")
        print(keypoints[:, :, :2])
        print("scores:")
        print(scores)

        result_img = draw_results(img0, boxes, keypoints, scores)
        cv2.imwrite(SAVE_PATH, result_img)
        print(f"Saved result image: {os.path.abspath(SAVE_PATH)}")
    finally:
        assert inference_session.Release() == 0, "Failed to release inference engine"


if __name__ == "__main__":
    main()
