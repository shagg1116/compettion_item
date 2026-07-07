#include <curl/curl.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <ament_index_cpp/get_package_share_directory.hpp>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>

#include "chaptcar_interfaces/srv/face_detector.hpp"
#include "haobot_m702/msg/m702_air_sensor.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/bool.hpp"
#include "std_msgs/msg/string.hpp"
#include "sensor_msgs/msg/image.hpp"

using namespace std::chrono_literals;
using FaceDetector = chaptcar_interfaces::srv::FaceDetector;
using M702AirSensor = haobot_m702::msg::M702AirSensor;

// 这个节点同时做三件事：
// 1. 周期性发送小车测试参数到网页服务器。
// 2. 周期性读取摄像头画面并上传到网页服务器。
// 3. 周期性调用 /face_detect 服务，非阻塞地进行两张图片的人脸对比。
class CarDataSender : public rclcpp::Node
{
public:
  CarDataSender()
  : Node("car_data_sender")
  {
    // 这些参数可以在 ros2 run 后面用 --ros-args -p xxx:=yyy 覆盖。
    this->declare_parameter<std::string>(
      "server_url",
      "http://192.168.123.238:8000/api/telemetry");
    this->declare_parameter<std::string>(
      "camera_url",
      "http://192.168.123.238:8000/api/camera");
    // 浏览器上传的目标人脸图会保存在 server.py 里，节点按目标 ID 从这个地址拉取。
    this->declare_parameter<std::string>(
      "face_target_url",
      "http://192.168.123.238:8000/api/face/target");
    // 这个接口返回所有还没有比对成功的目标图 ID，每行一个 ID。
    this->declare_parameter<std::string>(
      "face_targets_pending_url",
      "http://192.168.123.238:8000/api/face/targets/pending");
    // 人脸比对成功后，节点把命中的人脸截图 POST 到这个地址，供 index.html 显示。
    this->declare_parameter<std::string>(
      "face_result_url",
      "http://192.168.123.238:8000/api/face/result");
    this->declare_parameter<std::string>(
      "face_extra_url",
      "http://192.168.123.238:8000/api/face/extra");
    this->declare_parameter<std::string>("face_service_name", "face_detect");
    this->declare_parameter<std::string>("face_trigger_topic", "start_face_rescue");
    this->declare_parameter<std::string>("rescue_arm_command_topic", "rescue_arm_command");
    this->declare_parameter<std::string>("rescue_arm_done_topic", "rescue_arm_done");
    this->declare_parameter<std::string>("speak_topic", "speak_now");
    this->declare_parameter<std::string>("rescue_speech_text", "\xE6\x89\xBE\xE5\x88\xB0\xE8\xA2\xAB\xE5\x9B\xB0\xE4\xBA\xBA\xE5\x91\x98\xEF\xBC\x8C\xE5\xBC\x80\xE5\xA7\x8B\xE6\x96\xBD\xE6\x95\x91");
    this->declare_parameter<std::string>("m702_topic", "m702_air_sensor");

    this->declare_parameter<int>("camera_device", 0);
    this->declare_parameter<int>("camera_width", 640);
    this->declare_parameter<int>("camera_height", 480);
    this->declare_parameter<int>("jpeg_quality", 75);
    this->declare_parameter<int>("telemetry_period_ms", 1000);
    this->declare_parameter<int>("camera_period_ms", 250);
    this->declare_parameter<int>("face_compare_period_ms", 1000);
    this->declare_parameter<bool>("show_local_preview", true);

    server_url_ = this->get_parameter("server_url").as_string();
    camera_url_ = this->get_parameter("camera_url").as_string();
    face_target_url_ = this->get_parameter("face_target_url").as_string();
    face_targets_pending_url_ = this->get_parameter("face_targets_pending_url").as_string();
    face_result_url_ = this->get_parameter("face_result_url").as_string();
    face_extra_url_ = this->get_parameter("face_extra_url").as_string();
    face_service_name_ = this->get_parameter("face_service_name").as_string();
    face_trigger_topic_ = this->get_parameter("face_trigger_topic").as_string();
    rescue_arm_command_topic_ = this->get_parameter("rescue_arm_command_topic").as_string();
    rescue_arm_done_topic_ = this->get_parameter("rescue_arm_done_topic").as_string();
    speak_topic_ = this->get_parameter("speak_topic").as_string();
    rescue_speech_text_ = this->get_parameter("rescue_speech_text").as_string();
    m702_topic_ = this->get_parameter("m702_topic").as_string();
    camera_device_ = this->get_parameter("camera_device").as_int();
    camera_width_ = this->get_parameter("camera_width").as_int();
    camera_height_ = this->get_parameter("camera_height").as_int();
    jpeg_quality_ = this->get_parameter("jpeg_quality").as_int();
    telemetry_period_ms_ = this->get_parameter("telemetry_period_ms").as_int();
    camera_period_ms_ = this->get_parameter("camera_period_ms").as_int();
    face_compare_period_ms_ = this->get_parameter("face_compare_period_ms").as_int();
    show_local_preview_ = this->get_parameter("show_local_preview").as_bool();

    // 通过 ament_index 找到安装后的 car_data_send/share 目录。
    // 注意：图片需要放在源码包的 source 目录里，并且 CMake 会安装到 share/car_data_send/source。
    const std::string package_share =
      ament_index_cpp::get_package_share_directory("car_data_send");
    // 没有从真实摄像头取到帧时，用这张安装目录里的图片作为待比对图。
    compare_image_path_ = package_share + "/source/002.jpg";

    curl_global_init(CURL_GLOBAL_DEFAULT);
    openCamera();

    m702_subscription_ = this->create_subscription<M702AirSensor>(
      m702_topic_,
      10,
      std::bind(&CarDataSender::onM702Message, this, std::placeholders::_1));

    face_trigger_subscription_ = this->create_subscription<std_msgs::msg::Bool>(
      face_trigger_topic_,
      10,
      std::bind(&CarDataSender::onFaceTrigger, this, std::placeholders::_1));
    rescue_arm_command_pub_ = this->create_publisher<std_msgs::msg::Bool>(
      rescue_arm_command_topic_,
      10);
    rescue_arm_done_subscription_ = this->create_subscription<std_msgs::msg::Bool>(
      rescue_arm_done_topic_,
      10,
      std::bind(&CarDataSender::onRescueArmDone, this, std::placeholders::_1));
    speak_pub_ = this->create_publisher<std_msgs::msg::String>(speak_topic_, 10);

    // 参数上传定时器：每隔 telemetry_period_ms_ 毫秒发送一次 JSON。
    telemetry_timer_ = this->create_wall_timer(
      std::chrono::milliseconds(telemetry_period_ms_),
      std::bind(&CarDataSender::sendTelemetry, this));

    // 摄像头上传定时器：只有摄像头打开成功时才创建。
    if (camera_available_) {
      camera_timer_ = this->create_wall_timer(
        std::chrono::milliseconds(camera_period_ms_),
        std::bind(&CarDataSender::sendCameraFrame, this));
    }

    // 人脸比对客户端：调用 face_detect_node.py 里创建的 /face_detect 服务。
    face_client_ = this->create_client<FaceDetector>(face_service_name_);
    face_compare_timer_ = this->create_wall_timer(
      std::chrono::milliseconds(face_compare_period_ms_),
      std::bind(&CarDataSender::sendFaceCompareRequest, this));

    RCLCPP_INFO(this->get_logger(), "car_data_sender started");
    RCLCPP_INFO(this->get_logger(), "telemetry url: %s", server_url_.c_str());
    RCLCPP_INFO(this->get_logger(), "camera url: %s", camera_url_.c_str());
    RCLCPP_INFO(this->get_logger(), "face target url: %s", face_target_url_.c_str());
    RCLCPP_INFO(this->get_logger(), "face pending url: %s", face_targets_pending_url_.c_str());
    RCLCPP_INFO(this->get_logger(), "face result url: %s", face_result_url_.c_str());
    RCLCPP_INFO(this->get_logger(), "face extra url: %s", face_extra_url_.c_str());
    RCLCPP_INFO(this->get_logger(), "face service name: %s", face_service_name_.c_str());
    RCLCPP_INFO(this->get_logger(), "m702 topic: %s", m702_topic_.c_str());
    RCLCPP_INFO(this->get_logger(), "face trigger topic: %s", face_trigger_topic_.c_str());
    RCLCPP_INFO(this->get_logger(), "rescue arm command topic: %s", rescue_arm_command_topic_.c_str());
    RCLCPP_INFO(this->get_logger(), "compare image: %s", compare_image_path_.c_str());
  }

  ~CarDataSender() override
  {
    // 节点退出时释放摄像头和 OpenCV 预览窗口，避免设备句柄被占用。
    if (camera_.isOpened()) {
      camera_.release();
    }
    if (show_local_preview_) {
      cv::destroyWindow("Result");
    }
    curl_global_cleanup();
  }

private:
  // libcurl 收到 POST 响应内容时会调用这个函数。
  // POST 只关心 HTTP 状态码，不需要保存响应体，所以这里直接丢弃。
  static std::size_t discardHttpResponse(
    void * contents,
    std::size_t size,
    std::size_t nmemb,
    void * user_data)
  {
    (void)contents;
    (void)user_data;
    return size * nmemb;
  }

  // libcurl 收到 GET 响应内容时会分块调用这个函数。
  // 目标人脸图是二进制 JPEG，需要把每个响应块追加到同一个 buffer 中。
  static std::size_t appendHttpResponse(
    void * contents,
    std::size_t size,
    std::size_t nmemb,
    void * user_data)
  {
    const std::size_t total_size = size * nmemb;
    auto * buffer = static_cast<std::vector<unsigned char> *>(user_data);
    const auto * bytes = static_cast<unsigned char *>(contents);
    buffer->insert(buffer->end(), bytes, bytes + total_size);
    return total_size;
  }

  void openCamera()
  {
    // Linux 下强制使用 V4L2，避免 OpenCV 默认走 GStreamer 时出现兼容性问题。
    if (!camera_.open(camera_device_, cv::CAP_V4L2)) {
      RCLCPP_WARN(
        this->get_logger(),
        "failed to open camera device %d with V4L2 backend",
        camera_device_);
      camera_available_ = false;
      return;
    }

    camera_.set(
      cv::CAP_PROP_FOURCC,
      cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));
    camera_.set(cv::CAP_PROP_BUFFERSIZE, 1);
    camera_.set(cv::CAP_PROP_FPS, 15);
    camera_.set(cv::CAP_PROP_FRAME_WIDTH, camera_width_);
    camera_.set(cv::CAP_PROP_FRAME_HEIGHT, camera_height_);

    camera_available_ = true;

    RCLCPP_INFO(
      this->get_logger(),
      "camera opened: device=%d requested=%dx%d actual=%.0fx%.0f",
      camera_device_,
      camera_width_,
      camera_height_,
      camera_.get(cv::CAP_PROP_FRAME_WIDTH),
      camera_.get(cv::CAP_PROP_FRAME_HEIGHT));
  }

  sensor_msgs::msg::Image matToImageMsg(
    const cv::Mat & image,
    const std::string & frame_id) const
  {
    // FaceDetector.srv 使用 sensor_msgs/Image，OpenCV 的 Mat 需要先转换成 ROS 图片消息。
    // 服务端 Python 代码按 bgr8 解码，所以这里统一输出 bgr8。
    cv::Mat bgr_image;
    if (image.channels() == 1) {
      cv::cvtColor(image, bgr_image, cv::COLOR_GRAY2BGR);
    } else if (image.channels() == 4) {
      cv::cvtColor(image, bgr_image, cv::COLOR_BGRA2BGR);
    } else {
      bgr_image = image;
    }

    if (!bgr_image.isContinuous()) {
      // ROS 消息需要一段连续内存；如果 Mat 不连续，就 clone 出连续副本。
      bgr_image = bgr_image.clone();
    }

    sensor_msgs::msg::Image message;
    message.header.stamp = this->now();
    message.header.frame_id = frame_id;
    message.height = static_cast<std::uint32_t>(bgr_image.rows);
    message.width = static_cast<std::uint32_t>(bgr_image.cols);
    message.encoding = "bgr8";
    message.is_bigendian = false;
    message.step = static_cast<std::uint32_t>(bgr_image.cols * bgr_image.elemSize());

    const std::size_t data_size =
      static_cast<std::size_t>(message.step) * message.height;
    message.data.assign(bgr_image.data, bgr_image.data + data_size);
    return message;
  }

  void onM702Message(const M702AirSensor::SharedPtr msg)
  {
    latest_m702_msg_ = *msg;
    has_m702_data_ = true;
  }

  void onFaceTrigger(const std_msgs::msg::Bool::SharedPtr msg)
  {
    if (!msg->data || rescue_sequence_started_) {
      return;
    }

    face_rescue_enabled_ = true;
    RCLCPP_INFO(this->get_logger(), "arrived at target, face rescue recognition enabled");
  }

  void onRescueArmDone(const std_msgs::msg::Bool::SharedPtr msg)
  {
    if (!msg->data) {
      return;
    }

    rescue_arm_done_ = true;
    RCLCPP_INFO(this->get_logger(), "rescue arm done notification received");
  }

  void speakText(const std::string & text)
  {
    std_msgs::msg::String msg;
    msg.data = text;
    speak_pub_->publish(msg);
    RCLCPP_INFO(this->get_logger(), "speech requested: %s", text.c_str());
  }

  void startRescueOnce()
  {
    if (rescue_sequence_started_) {
      return;
    }

    rescue_sequence_started_ = true;
    face_rescue_enabled_ = false;
    if (face_compare_timer_) {
      face_compare_timer_->cancel();
    }

    speakText(rescue_speech_text_);

    std_msgs::msg::Bool msg;
    msg.data = true;
    rescue_arm_command_pub_->publish(msg);
    RCLCPP_INFO(this->get_logger(), "rescue arm command published once");
  }

  std::string buildJson() const
  {
    std::ostringstream oss;
    oss << "{"
        << "\"robot_name\":\"voide-car-test\","
        << "\"status\":\"" << (has_m702_data_ ? "m702_live" : "waiting_m702") << "\","
        << "\"parameters\":{"
        << "\"battery_percent\":83";//电池电量

    if (has_m702_data_) {
      oss << ","
          << "\"eco2_ppm\":" << latest_m702_msg_.eco2_ppm << ","//二氧化碳
          << "\"ech2o_ppb\":" << latest_m702_msg_.ech2o_ppb << ","//甲醛
          << "\"tvoc_ppb\":" << latest_m702_msg_.tvoc_ppb << ","//TVOC
          << "\"pm25_ug_m3\":" << latest_m702_msg_.pm25_ug_m3 << ","//PM2.5
          << "\"pm10_ug_m3\":" << latest_m702_msg_.pm10_ug_m3 << ","//PM10
          << "\"temperature_c\":" << latest_m702_msg_.temperature_c << ","//温度
          << "\"humidity_percent\":" << latest_m702_msg_.humidity_percent;//湿度
    }

    oss << "}"
        << "}";
    return oss.str();
  }

  void sendTelemetry()
  {
    const std::string payload = buildJson();

    // 把小车参数以 JSON 格式 POST 到网页服务器的 /api/telemetry。
    if (postBytes(server_url_, payload.data(), payload.size(), "application/json")) {
      RCLCPP_INFO(this->get_logger(), "telemetry sent");
    }
  }

  void sendFaceCompareRequest()
  {
    if (!face_rescue_enabled_ || rescue_sequence_started_) {
      RCLCPP_INFO_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "face rescue recognition is not enabled yet");
      return;
    }
    // 上一次服务请求还没有返回时，不继续发送新请求，避免队列越堆越多。
    if (face_request_in_flight_) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "previous face compare request is still running, skip this round");
      return;
    }

    // 0ms 表示只检查服务当前是否在线，不在这里阻塞等待。
    if (!face_client_->wait_for_service(0ms)) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "face_detect service is not ready");
      return;
    }

    // 先拿到所有还没有比对成功的目标图 ID；空列表表示暂时没有需要处理的目标。
    const std::vector<int> pending_target_ids = downloadPendingTargetIds();
    if (pending_target_ids.empty()) {
      RCLCPP_INFO_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "waiting for pending target face images from dashboard");
      return;
    }

    // 待比对图优先来自摄像头；摄像头不可用时回退到 source/002.jpg 测试图。
    const cv::Mat compare_image = readCompareImage();
    if (compare_image.empty()) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "failed to read face compare image");
      return;
    }

    std::vector<int> target_ids;
    std::vector<cv::Mat> target_images;
    for (const int target_id : pending_target_ids) {
      cv::Mat target_image;
      if (!downloadTargetImage(target_id, target_image)) {
        continue;
      }

      target_ids.push_back(target_id);
      target_images.push_back(target_image);
    }

    if (target_images.empty()) {
      return;
    }

    auto request = std::make_shared<FaceDetector::Request>();
    // 只发送一次待检测图和一批目标图，face_detect_node.py 会复用待检测图的人脸特征。
    request->image = matToImageMsg(compare_image, "compare_image");
    request->target_ids.assign(target_ids.begin(), target_ids.end());
    for (std::size_t index = 0; index < target_images.size(); ++index) {
      request->target_images.push_back(
        matToImageMsg(target_images[index], "target_image_" + std::to_string(target_ids[index])));
    }

    face_request_in_flight_ = true;
    face_client_->async_send_request(
      request,
      [this, compare_image](rclcpp::Client<FaceDetector>::SharedFuture future) {
        try {
          const auto response = future.get();
          RCLCPP_INFO(
            this->get_logger(),
            "face compare batch result: same=%s distance=%.4f faces=%d matched_targets=%zu message=%s",
            response->is_same_person ? "true" : "false",
            response->face_distance,
            response->number,
            response->matched_target_ids.size(),
            response->message.c_str());

          for (std::size_t index = 0; index < response->matched_target_ids.size(); ++index) {
            const int target_id = response->matched_target_ids[index];
            const int face_index =
              index < response->matched_face_indices.size() ?
              response->matched_face_indices[index] : 0;
            sendMatchedFaceImage(target_id, face_index, compare_image, *response);
          }

          for (const int face_index : response->extra_face_indices) {
            sendExtraFaceImage(face_index, compare_image, *response);
          }

          const bool face_match_success =
            response->is_same_person || !response->matched_target_ids.empty();
          if (face_match_success) {
            startRescueOnce();
          }
        } catch (const std::exception & error) {
          RCLCPP_WARN(
            this->get_logger(),
            "face compare request failed: %s",
            error.what());
        }
        face_request_in_flight_ = false;
      });
  }

  std::vector<int> downloadPendingTargetIds()
  {
    // server.py 用纯文本返回未成功目标图 ID，每行一个，避免 C++ 端额外引入 JSON 库。
    std::vector<unsigned char> response_bytes;
    long http_code = 0;
    if (!getBytes(face_targets_pending_url_, response_bytes, &http_code)) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "failed to download pending target ids, http code: %ld",
        http_code);
      return {};
    }

    std::string response_text(response_bytes.begin(), response_bytes.end());
    std::istringstream iss(response_text);
    std::vector<int> target_ids;
    int target_id = 0;
    while (iss >> target_id) {
      target_ids.push_back(target_id);
    }
    return target_ids;
  }

  bool downloadTargetImage(const int target_id, cv::Mat & target_image)
  {
    // 从网页服务获取指定 ID 的目标 JPG，并用 OpenCV 解码成 Mat。
    std::vector<unsigned char> target_bytes;
    long http_code = 0;
    const std::string target_url =
      face_target_url_ + "?id=" + std::to_string(target_id);
    if (!getBytes(target_url, target_bytes, &http_code)) {
      // 404 通常表示这张目标图已经被删除或 ID 不存在，不需要让终端刷屏。
      if (http_code != 404) {
        RCLCPP_WARN_THROTTLE(
          this->get_logger(),
          *this->get_clock(),
          5000,
          "failed to download target face image, target_id=%d http code: %ld",
          target_id,
          http_code);
      }
      return false;
    }

    target_image = cv::imdecode(target_bytes, cv::IMREAD_COLOR);
    if (target_image.empty()) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "downloaded target face image cannot be decoded");
      return false;
    }

    return true;
  }

  cv::Mat readCompareImage()
  {
    cv::Mat frame;
    if (camera_available_ && camera_.isOpened()) {
      // 正常运行时使用摄像头当前帧作为待比对图。
      camera_ >> frame;
      if (!frame.empty()) {
        return frame;
      }
    }

    // 摄像头没有打开或读帧失败时，使用包内测试图片，方便无摄像头环境调试。
    return cv::imread(compare_image_path_, cv::IMREAD_COLOR);
  }

  cv::Mat cropMatchedFace(
    const cv::Mat & image,
    const int face_index,
    const FaceDetector::Response & response)
  {
    // face_detect 服务会返回检测到的人脸框，以及每个成功目标对应的人脸框索引。
    // 如果索引不可用，就退回整张图，保证前端有图可显示。
    if (
      response.top.empty() ||
      response.right.empty() ||
      response.bottom.empty() ||
      response.left.empty())
    {
      return image;
    }

    if (face_index < 0 || static_cast<std::size_t>(face_index) >= response.top.size()) {
      return image;
    }

    int top = std::max(0, std::min(static_cast<int>(response.top[face_index]), image.rows - 1));
    int right = std::max(1, std::min(static_cast<int>(response.right[face_index]), image.cols));
    int bottom = std::max(1, std::min(static_cast<int>(response.bottom[face_index]), image.rows));
    int left = std::max(0, std::min(static_cast<int>(response.left[face_index]), image.cols - 1));

    if (right <= left || bottom <= top) {
      return image;
    }

    const int face_width = right - left;
    const int face_height = bottom - top;
    // 给人脸框加一点边距，让网页上显示的人脸不至于贴边。
    const int margin = std::max(8, std::min(face_width, face_height) / 5);
    left = std::max(0, left - margin);
    top = std::max(0, top - margin);
    right = std::min(image.cols, right + margin);
    bottom = std::min(image.rows, bottom + margin);

    return image(cv::Rect(left, top, right - left, bottom - top)).clone();
  }

  void sendMatchedFaceImage(
    const int target_id,
    const int face_index,
    const cv::Mat & compare_image,
    const FaceDetector::Response & response)
  {
    // 裁剪命中的人脸，并编码为 JPEG 后上传到 server.py 的 /api/face/result。
    const cv::Mat matched_face = cropMatchedFace(compare_image, face_index, response);
    std::vector<unsigned char> jpeg_buffer;
    std::vector<int> encode_params = {
      cv::IMWRITE_JPEG_QUALITY,
      jpeg_quality_
    };

    //使用 OpenCV 将 matched_face 图像压缩编码为 JPG 二进制数据，存入 jpeg_buffer
    if (!cv::imencode(".jpg", matched_face, jpeg_buffer, encode_params)) {
      RCLCPP_WARN(this->get_logger(), "failed to encode matched face image");
      return;
    }

    const std::string result_url =
      face_result_url_ + "?target_id=" + std::to_string(target_id);
    if (postBytes(
        result_url,
        reinterpret_cast<const char *>(jpeg_buffer.data()),
        jpeg_buffer.size(),
        "image/jpeg"))
    {
      RCLCPP_INFO(this->get_logger(), "matched face image sent, target_id=%d", target_id);
    }
  }

  void sendExtraFaceImage(
    const int face_index,
    const cv::Mat & compare_image,
    const FaceDetector::Response & response)
  {
    const cv::Mat extra_face = cropMatchedFace(compare_image, face_index, response);
    std::vector<unsigned char> jpeg_buffer;
    std::vector<int> encode_params = {
      cv::IMWRITE_JPEG_QUALITY,
      jpeg_quality_
    };

    if (!cv::imencode(".jpg", extra_face, jpeg_buffer, encode_params)) {
      RCLCPP_WARN(this->get_logger(), "failed to encode extra face image");
      return;
    }

    if (postBytes(
        face_extra_url_,
        reinterpret_cast<const char *>(jpeg_buffer.data()),
        jpeg_buffer.size(),
        "image/jpeg"))
    {
      RCLCPP_INFO(this->get_logger(), "extra face image sent, face_index=%d", face_index);
    }
  }

  void sendCameraFrame()
  {
    if (!camera_available_ || !camera_.isOpened()) {
      return;
    }

    cv::Mat frame = readCompareImage();
    if (frame.empty()) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "camera frame is empty");
      return;
    }

    cv::putText(
      frame,
      "ROS2 camera test stream",
      cv::Point(18, 32),
      cv::FONT_HERSHEY_SIMPLEX,
      0.9,
      cv::Scalar(50, 220, 120),
      2);

    if (show_local_preview_) {
      // 本地预览只用于调试；部署到无桌面环境时可把 show_local_preview 参数设为 false。
      cv::imshow("Result", frame);
      cv::waitKey(1);
    }

    std::vector<unsigned char> jpeg_buffer;
    std::vector<int> encode_params = {
      cv::IMWRITE_JPEG_QUALITY,
      jpeg_quality_
    };

    // 网页端接收 JPEG 二进制数据，所以这里先把 Mat 压缩成 jpg。
    if (!cv::imencode(".jpg", frame, jpeg_buffer, encode_params)) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "failed to encode camera frame");
      return;
    }

    postBytes(
      camera_url_,
      reinterpret_cast<const char *>(jpeg_buffer.data()),
      jpeg_buffer.size(),
      "image/jpeg");
  }

  bool postBytes(
    const std::string & url,
    const char * data,
    const std::size_t size,
    const std::string & content_type)
  {
    // 每次 POST 创建一个 curl handle，发送完成后立即释放。
    CURL * curl = curl_easy_init();
    if (!curl) {
      RCLCPP_WARN(this->get_logger(), "curl init failed");
      return false;
    }

    struct curl_slist * headers = nullptr;
    const std::string header_line = "Content-Type: " + content_type;
    headers = curl_slist_append(headers, header_line.c_str());

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(size));
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 2L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &CarDataSender::discardHttpResponse);

    const CURLcode result = curl_easy_perform(curl);
    if (result != CURLE_OK) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "post failed: %s",
        curl_easy_strerror(result));
      curl_slist_free_all(headers);
      curl_easy_cleanup(curl);
      return false;
    }

    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    if (http_code < 200 || http_code >= 300) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "server returned http code: %ld",
        http_code);
      curl_slist_free_all(headers);
      curl_easy_cleanup(curl);
      return false;
    }

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    return true;
  }

  bool getBytes(
    const std::string & url,
    std::vector<unsigned char> & response_body,
    long * http_code)
  {
    // GET 请求用于下载目标人脸图。响应体会通过 appendHttpResponse 保存到 response_body。
    response_body.clear();

    CURL * curl = curl_easy_init();
    if (!curl) {
      RCLCPP_WARN(this->get_logger(), "curl init failed");
      return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
    // 给网络请求设置短超时，避免服务器不可达时卡住 ROS2 定时器太久。
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 2L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &CarDataSender::appendHttpResponse);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);

    const CURLcode result = curl_easy_perform(curl);
    long status_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status_code);
    if (http_code) {
      *http_code = status_code;
    }

    if (result != CURLE_OK) {
      RCLCPP_WARN_THROTTLE(
        this->get_logger(),
        *this->get_clock(),
        5000,
        "get failed: %s",
        curl_easy_strerror(result));
      curl_easy_cleanup(curl);
      return false;
    }

    curl_easy_cleanup(curl);
    return status_code >= 200 && status_code < 300;
  }

  std::string server_url_;
  std::string camera_url_;
  std::string face_target_url_;
  std::string face_targets_pending_url_;
  std::string face_result_url_;
  std::string face_extra_url_;
  std::string face_service_name_;
  std::string face_trigger_topic_;
  std::string rescue_arm_command_topic_;
  std::string rescue_arm_done_topic_;
  std::string speak_topic_;
  std::string rescue_speech_text_;
  std::string m702_topic_;
  std::string compare_image_path_;

  // 摄像头和网页上传配置。
  int camera_device_;
  int camera_width_;
  int camera_height_;
  int jpeg_quality_;
  int telemetry_period_ms_;
  int camera_period_ms_;
  int face_compare_period_ms_;
  bool show_local_preview_;

  // face_request_in_flight_ ???????????
  bool camera_available_ = false;
  bool face_request_in_flight_ = false;
  bool has_m702_data_ = false;
  bool face_rescue_enabled_ = false;
  bool rescue_sequence_started_ = false;
  bool rescue_arm_done_ = false;

  M702AirSensor latest_m702_msg_;
  cv::VideoCapture camera_;
  rclcpp::Client<FaceDetector>::SharedPtr face_client_;
  rclcpp::Subscription<M702AirSensor>::SharedPtr m702_subscription_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr face_trigger_subscription_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr rescue_arm_done_subscription_;
  rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr rescue_arm_command_pub_;
  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr speak_pub_;
  rclcpp::TimerBase::SharedPtr telemetry_timer_;
  rclcpp::TimerBase::SharedPtr camera_timer_;
  rclcpp::TimerBase::SharedPtr face_compare_timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<CarDataSender>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
