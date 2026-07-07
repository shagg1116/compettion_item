import json
import os
import socket
import socketserver
import threading
import time
from copy import deepcopy
from datetime import datetime, timezone
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse


# 监听所有网卡，方便局域网里的其他设备访问这个网页服务。
HOST = "0.0.0.0"
PORT = 8000
# 网页静态文件目录，当前主要放 index.html。
STATIC_DIR = os.path.join(os.path.dirname(__file__), "static")
# 默认参数结构，用在服务刚启动、还没有收到 ROS2 数据时。
DEFAULT_TELEMETRY = {
    "robot_name": "voide-car-test",
    "status": "waiting_m702",
    "updated_at": None,
    "parameters": {
        "battery_percent": 0,
        "eco2_ppm": None,
        "ech2o_ppb": None,
        "tvoc_ppb": None,
        "pm25_ug_m3": None,
        "pm10_ug_m3": None,
        "temperature_c": None,
        "humidity_percent": None,
    },
}
# 限制单帧图像大小，避免误上传超大图片占满内存。
MAX_FRAME_BYTES = 5 * 1024 * 1024


class TelemetryStore:
    def __init__(self):
        # 服务端会同时处理浏览器读取和 ROS2 节点上报，这里用锁保护共享数据。
        self._lock = threading.Lock()
        self._data = deepcopy(DEFAULT_TELEMETRY)

    def get(self):
        with self._lock:
            # 返回副本，避免调用方误改内部状态。
            return deepcopy(self._data)

    def update(self, payload):
        now = datetime.now(timezone.utc).isoformat()
        with self._lock:
            self._data["updated_at"] = now
            if "robot_name" in payload:
                self._data["robot_name"] = payload["robot_name"]
            if "status" in payload:
                self._data["status"] = payload["status"]
            if "parameters" in payload and isinstance(payload["parameters"], dict):
                next_parameters = deepcopy(DEFAULT_TELEMETRY["parameters"])
                next_parameters.update(deepcopy(payload["parameters"]))
                self._data["parameters"] = next_parameters
            for key, value in payload.items():
                if key not in {"robot_name", "status", "parameters"}:
                    # 顶层里额外的字段也自动收进 parameters，方便扩展。
                    self._data["parameters"][key] = value


store = TelemetryStore()


class CameraFrameStore:
    def __init__(self):
        self._condition = threading.Condition()
        self._frame = None
        self._updated_at = None
        self._content_type = "image/jpeg"

    def get(self):
        with self._condition:
            if self._frame is None:
                return None
            return {
                "content": self._frame,
                "content_type": self._content_type,
                "updated_at": self._updated_at,
            }

    def update(self, content, content_type):
        with self._condition:
            self._frame = content
            self._content_type = content_type
            self._updated_at = datetime.now(timezone.utc).isoformat()
            self._condition.notify_all()

    def wait_for_next(self, last_updated_at=None, timeout=1.0):
        with self._condition:
            if self._updated_at == last_updated_at:
                self._condition.wait(timeout)
            if self._frame is None:
                return None
            return {
                "content": self._frame,
                "content_type": self._content_type,
                "updated_at": self._updated_at,
            }

    def clear(self):
        with self._condition:
            self._frame = None
            self._updated_at = None
            self._condition.notify_all()


camera_store = CameraFrameStore()


class FaceGalleryStore:
    def __init__(self):
        self._lock = threading.Lock()
        self._next_target_id = 1
        self._next_result_id = 1
        self._next_extra_id = 1
        self._targets = {}
        self._results = {}
        self._extras = {}
        self._updated_at = None

    def add_target(self, content, content_type):
        now = datetime.now(timezone.utc).isoformat()
        with self._lock:
            target_id = self._next_target_id
            self._next_target_id += 1
            self._targets[target_id] = {
                "id": target_id,
                "content": content,
                "content_type": content_type,
                "uploaded_at": now,
                "matched": False,
                "matched_at": None,
            }
            self._updated_at = now
            return self._target_meta(self._targets[target_id])

    def add_result(self, target_id, content, content_type):
        now = datetime.now(timezone.utc).isoformat()
        with self._lock:
            if target_id not in self._targets:
                return None

            result_id = self._next_result_id
            self._next_result_id += 1
            self._targets[target_id]["matched"] = True
            self._targets[target_id]["matched_at"] = now
            self._results[result_id] = {
                "id": result_id,
                "target_id": target_id,
                "content": content,
                "content_type": content_type,
                "created_at": now,
            }
            self._updated_at = now
            return self._result_meta(self._results[result_id])

    def add_extra(self, content, content_type):
        now = datetime.now(timezone.utc).isoformat()
        with self._lock:
            extra_id = self._next_extra_id
            self._next_extra_id += 1
            self._extras[extra_id] = {
                "id": extra_id,
                "content": content,
                "content_type": content_type,
                "created_at": now,
            }
            self._updated_at = now
            return self._extra_meta(self._extras[extra_id])

    def get_target(self, target_id):
        with self._lock:
            target = self._targets.get(target_id)
            if target is None:
                return None
            return {
                "content": target["content"],
                "content_type": target["content_type"],
                "uploaded_at": target["uploaded_at"],
            }

    def get_result(self, result_id):
        with self._lock:
            result = self._results.get(result_id)
            if result is None:
                return None
            return {
                "content": result["content"],
                "content_type": result["content_type"],
                "created_at": result["created_at"],
            }

    def get_extra(self, extra_id):
        with self._lock:
            extra = self._extras.get(extra_id)
            if extra is None:
                return None
            return {
                "content": extra["content"],
                "content_type": extra["content_type"],
                "created_at": extra["created_at"],
            }

    def list_targets(self):
        with self._lock:
            targets = [
                self._target_meta(target)
                for target in sorted(self._targets.values(), key=lambda item: item["id"])
            ]
            return {"updated_at": self._updated_at, "targets": targets}

    def list_results(self):
        with self._lock:
            results = [
                self._result_meta(result)
                for result in sorted(self._results.values(), key=lambda item: item["id"])
            ]
            return {"updated_at": self._updated_at, "results": results}

    def list_extras(self):
        with self._lock:
            extras = [
                self._extra_meta(extra)
                for extra in sorted(self._extras.values(), key=lambda item: item["id"])
            ]
            return {"updated_at": self._updated_at, "extras": extras}

    def list_pending_ids(self):
        with self._lock:
            return [
                target["id"]
                for target in sorted(self._targets.values(), key=lambda item: item["id"])
                if not target["matched"]
            ]

    def _target_meta(self, target):
        return {
            "id": target["id"],
            "uploaded_at": target["uploaded_at"],
            "matched": target["matched"],
            "matched_at": target["matched_at"],
        }

    def _result_meta(self, result):
        return {
            "id": result["id"],
            "target_id": result["target_id"],
            "created_at": result["created_at"],
        }

    def _extra_meta(self, extra):
        return {
            "id": extra["id"],
            "created_at": extra["created_at"],
        }


face_gallery_store = FaceGalleryStore()


class SafeThreadingHTTPServer(ThreadingHTTPServer):
    def server_bind(self):
        socketserver.TCPServer.server_bind(self)
        host, port = self.server_address[:2]
        # 某些 Windows Python 3.8 环境在主机名解码时会出问题，这里手动补上。
        self.server_name = host
        self.server_port = port


class DashboardHandler(BaseHTTPRequestHandler):
    server_version = "ROS2Dashboard/1.0"

    def do_OPTIONS(self):
        # 处理浏览器跨域预检请求。
        self.send_response(HTTPStatus.NO_CONTENT)
        self._send_cors_headers()
        self.end_headers()

    def do_GET(self):
        parsed = urlparse(self.path)
        if parsed.path == "/api/telemetry":
            # 返回当前最新的一份小车参数。
            self._send_json(store.get())
            return

        if parsed.path == "/api/camera/stream":
            self._send_camera_stream()
            return

        if parsed.path == "/api/camera":
            # 返回当前最新的一帧 JPEG 图像。
            self._send_image_response(camera_store, "no camera frame yet")
            return

        if parsed.path == "/api/camera/meta":
            # 前端只关心“有没有新图”和“最新时间”时走这个轻量接口。
            self._send_image_meta(camera_store)
            return

        if parsed.path == "/api/face/targets/meta":
            self._send_json(face_gallery_store.list_targets())
            return

        if parsed.path == "/api/face/results/meta":
            self._send_json(face_gallery_store.list_results())
            return

        if parsed.path == "/api/face/extras/meta":
            self._send_json(face_gallery_store.list_extras())
            return

        if parsed.path == "/api/face/targets/pending":
            pending_ids = face_gallery_store.list_pending_ids()
            self._send_text("\n".join(str(item) for item in pending_ids))
            return

        if parsed.path == "/api/face/target":
            target_id = self._get_query_int(parsed, "id")
            if target_id is None:
                self._send_json({"error": "missing target id"}, status=HTTPStatus.BAD_REQUEST)
                return
            self._send_face_target_response(target_id)
            return

        if parsed.path == "/api/face/result":
            result_id = self._get_query_int(parsed, "id")
            if result_id is None:
                self._send_json({"error": "missing result id"}, status=HTTPStatus.BAD_REQUEST)
                return
            self._send_face_result_response(result_id)
            return

        if parsed.path == "/api/face/extra":
            extra_id = self._get_query_int(parsed, "id")
            if extra_id is None:
                self._send_json({"error": "missing extra id"}, status=HTTPStatus.BAD_REQUEST)
                return
            self._send_face_extra_response(extra_id)
            return

        if parsed.path in {"/", ""}:
            # 访问根路径时返回首页。
            self._serve_static("index.html")
            return

        if parsed.path == "/pi":
            self._serve_static("pi.html")
            return

        # 其他路径按静态资源处理，比如 js、css、图片等。
        self._serve_static(parsed.path.lstrip("/"))

    def do_POST(self):
        parsed = urlparse(self.path)
        if parsed.path == "/api/telemetry":
            self._handle_telemetry_post()
            return

        if parsed.path == "/api/camera":
            self._handle_camera_post()
            return

        if parsed.path in {"/api/face/target", "/api/face/targets"}:
            self._handle_face_target_post()
            return

        if parsed.path == "/api/face/result":
            self._handle_face_result_post()
            return

        if parsed.path == "/api/face/extra":
            self._handle_face_extra_post()
            return

        self._send_json({"error": "not found"}, status=HTTPStatus.NOT_FOUND)

    def _handle_telemetry_post(self):
        # ROS2 节点通过这个接口上传 JSON 参数。
        content_length = int(self.headers.get("Content-Length", "0"))
        body = self.rfile.read(content_length)

        try:
            payload = json.loads(body.decode("utf-8"))
        except json.JSONDecodeError:
            self._send_json({"error": "invalid json"}, status=HTTPStatus.BAD_REQUEST)
            return

        if not isinstance(payload, dict):
            self._send_json(
                {"error": "json body must be an object"},
                status=HTTPStatus.BAD_REQUEST,
            )
            return

        store.update(payload)
        self._send_json({"ok": True, "received_at": store.get()["updated_at"]})

    def _handle_camera_post(self):
        # ROS2 节点通过这个接口上传最新一帧 JPEG 图像。
        self._handle_image_post(camera_store, "camera")

    def _handle_face_target_post(self):
        # 浏览器每上传一张目标人脸图，就追加到目标图队列中，不覆盖之前的目标图。
        image = self._read_image_post_body("face target")
        if image is None:
            return

        target = face_gallery_store.add_target(image["body"], "image/jpeg")
        self._send_json({"ok": True, "target": target})

    def _handle_face_result_post(self):
        # C++ 节点比对成功后，带 target_id 回传命中的人脸图。
        parsed = urlparse(self.path)
        target_id = self._get_query_int(parsed, "target_id")
        if target_id is None:
            self._send_json({"error": "missing target_id"}, status=HTTPStatus.BAD_REQUEST)
            return

        image = self._read_image_post_body("matched face")
        if image is None:
            return

        result = face_gallery_store.add_result(target_id, image["body"], "image/jpeg")
        if result is None:
            self._send_json({"error": "target not found"}, status=HTTPStatus.NOT_FOUND)
            return
        self._send_json({"ok": True, "result": result})

    def _handle_face_extra_post(self):
        image = self._read_image_post_body("extra face")
        if image is None:
            return

        extra = face_gallery_store.add_extra(image["body"], "image/jpeg")
        self._send_json({"ok": True, "extra": extra})

    def _handle_image_post(self, image_store, label):
        image = self._read_image_post_body(label)
        if image is None:
            return False

        image_store.update(image["body"], "image/jpeg")
        frame = image_store.get()
        self._send_json({"ok": True, "received_at": frame["updated_at"]})
        return True

    def _read_image_post_body(self, label):
        content_length = int(self.headers.get("Content-Length", "0"))
        if content_length <= 0:
            self._send_json({"error": "empty body"}, status=HTTPStatus.BAD_REQUEST)
            return None
        if content_length > MAX_FRAME_BYTES:
            self._send_json({"error": "frame too large"}, status=HTTPStatus.REQUEST_ENTITY_TOO_LARGE)
            return None

        content_type = self.headers.get("Content-Type", "image/jpeg")
        if content_type not in {"image/jpeg", "image/jpg"}:
            self._send_json(
                {"error": f"{label} endpoint expects image/jpeg"},
                status=HTTPStatus.BAD_REQUEST,
            )
            return None

        body = self.rfile.read(content_length)
        return {"body": body, "content_type": "image/jpeg"}

    def log_message(self, format, *args):
        # 关闭 BaseHTTPRequestHandler 默认的访问日志，保持终端简洁。
        return

    def _send_image_response(self, image_store, empty_message):
        frame = image_store.get()
        if frame is None:
            self._send_json({"error": empty_message}, status=HTTPStatus.NOT_FOUND)
            return
        self._send_binary(frame["content"], frame["content_type"])

    def _send_image_meta(self, image_store):
        frame = image_store.get()
        self._send_json({"updated_at": None if frame is None else frame["updated_at"]})

    def _send_camera_stream(self):
        self.send_response(HTTPStatus.OK)
        self._send_cors_headers()
        self.send_header("Content-Type", "multipart/x-mixed-replace; boundary=frame")
        self.send_header("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0")
        self.send_header("Pragma", "no-cache")
        self.send_header("X-Accel-Buffering", "no")
        self.send_header("Connection", "close")
        self.end_headers()

        last_updated_at = None
        last_sent_at = 0.0
        try:
            while True:
                frame = camera_store.get()
                if frame is None:
                    frame = camera_store.wait_for_next(last_updated_at, timeout=0.2)
                    if frame is None:
                        continue

                now = time.monotonic()
                if frame["updated_at"] == last_updated_at and now - last_sent_at < 0.2:
                    time.sleep(0.02)
                    continue

                content = frame["content"]
                if not content:
                    time.sleep(0.02)
                    continue

                last_updated_at = frame["updated_at"]
                last_sent_at = now
                self.wfile.write(b"--frame\r\n")
                self.wfile.write(f"Content-Type: {frame['content_type']}\r\n".encode("ascii"))
                self.wfile.write(f"Content-Length: {len(content)}\r\n".encode("ascii"))
                self.wfile.write(b"Cache-Control: no-store\r\n\r\n")
                self.wfile.write(content)
                self.wfile.write(b"\r\n")
                self.wfile.flush()
                time.sleep(0.02)
        except (BrokenPipeError, ConnectionResetError, OSError):
            return

    def _send_face_target_response(self, target_id):
        target = face_gallery_store.get_target(target_id)
        if target is None:
            self._send_json({"error": "target not found"}, status=HTTPStatus.NOT_FOUND)
            return
        self._send_binary(target["content"], target["content_type"])

    def _send_face_result_response(self, result_id):
        result = face_gallery_store.get_result(result_id)
        if result is None:
            self._send_json({"error": "result not found"}, status=HTTPStatus.NOT_FOUND)
            return
        self._send_binary(result["content"], result["content_type"])

    def _send_face_extra_response(self, extra_id):
        extra = face_gallery_store.get_extra(extra_id)
        if extra is None:
            self._send_json({"error": "extra face not found"}, status=HTTPStatus.NOT_FOUND)
            return
        self._send_binary(extra["content"], extra["content_type"])

    def _get_query_int(self, parsed, key):
        values = parse_qs(parsed.query).get(key)
        if not values:
            return None
        try:
            return int(values[0])
        except ValueError:
            return None

    def _serve_static(self, relative_path):
        safe_path = os.path.normpath(relative_path).replace("\\", "/")
        if safe_path.startswith("../"):
            # 阻止通过 ../ 访问 static 目录之外的文件。
            self._send_json({"error": "forbidden"}, status=HTTPStatus.FORBIDDEN)
            return

        file_path = os.path.join(STATIC_DIR, safe_path)
        if not os.path.isfile(file_path):
            self._send_json({"error": "not found"}, status=HTTPStatus.NOT_FOUND)
            return

        content_type = "text/plain; charset=utf-8"
        if file_path.endswith(".html"):
            content_type = "text/html; charset=utf-8"
        elif file_path.endswith(".css"):
            content_type = "text/css; charset=utf-8"
        elif file_path.endswith(".js"):
            content_type = "application/javascript; charset=utf-8"
        elif file_path.endswith(".json"):
            content_type = "application/json; charset=utf-8"

        with open(file_path, "rb") as file_obj:
            content = file_obj.read()

        self.send_response(HTTPStatus.OK)
        self._send_cors_headers()
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(content)))
        self.end_headers()
        self.wfile.write(content)

    def _send_json(self, payload, status=HTTPStatus.OK):
        # 统一的 JSON 响应函数，避免每个接口重复写响应头。
        content = json.dumps(payload, ensure_ascii=False, indent=2).encode("utf-8")
        self.send_response(status)
        self._send_cors_headers()
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(content)))
        self.end_headers()
        self.wfile.write(content)

    def _send_text(self, payload, status=HTTPStatus.OK):
        content = payload.encode("utf-8")
        self.send_response(status)
        self._send_cors_headers()
        self.send_header("Content-Type", "text/plain; charset=utf-8")
        self.send_header("Content-Length", str(len(content)))
        self.send_header("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0")
        self.end_headers()
        self.wfile.write(content)

    def _send_binary(self, payload, content_type, status=HTTPStatus.OK):
        # 统一的二进制响应函数，这里主要给摄像头 JPEG 图像使用。
        self.send_response(status)
        self._send_cors_headers()
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(payload)))
        # 禁止浏览器缓存旧图，保证页面总是拿到最新一帧。
        self.send_header("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0")
        self.end_headers()
        self.wfile.write(payload)

    def _send_cors_headers(self):
        # 当前服务允许局域网里任意页面或设备跨域访问这几个接口。
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")


def get_lan_ip():
    # 通过一个 UDP socket 推断当前活跃网卡的 IPv4 地址。
    probe = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        probe.connect(("8.8.8.8", 80))
        return probe.getsockname()[0]
    except OSError:
        # 退回本地地址，至少本机浏览器还能访问。
        return "127.0.0.1"
    finally:
        probe.close()
#server = SafeThreadingHTTPServer((HOST, PORT), DashboardHandler)
# 启动 HTTP 服务器，监听指定端口。传入的参数会被內部的封装函数接收
#当接受到 HTTP 请求时，会调用 DashboardHandler 类的 handle 方法处理请求
#识别是OPTIONS请求,GET请求,POST请求,PUT请求,DELETE请求,HEAD请求,然后多线程式的执行对应的处理函数

def main():
    lan_ip = get_lan_ip()
    server = SafeThreadingHTTPServer((HOST, PORT), DashboardHandler)
    # 启动时把常用访问地址直接打印出来，方便复制到浏览器或 ROS2 节点里。
    print(f"Dashboard running on http://127.0.0.1:{PORT}")
    print(f"LAN access address: http://{lan_ip}:{PORT}")
    print(f"Raspberry Pi dashboard: http://{lan_ip}:{PORT}/pi")
    print(f"Telemetry POST endpoint: http://{lan_ip}:{PORT}/api/telemetry")
    print(f"Camera POST endpoint: http://{lan_ip}:{PORT}/api/camera")
    print(f"Camera stream endpoint: http://{lan_ip}:{PORT}/api/camera/stream")
    print(f"Face targets POST endpoint: http://{lan_ip}:{PORT}/api/face/targets")
    print(f"Face pending list endpoint: http://{lan_ip}:{PORT}/api/face/targets/pending")
    print(f"Face result POST endpoint: http://{lan_ip}:{PORT}/api/face/result?target_id=<id>")
    print(f"Extra face POST endpoint: http://{lan_ip}:{PORT}/api/face/extra")
    server.serve_forever()


if __name__ == "__main__":
    main()
