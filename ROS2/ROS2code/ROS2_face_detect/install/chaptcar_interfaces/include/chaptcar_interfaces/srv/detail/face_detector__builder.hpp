// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from chaptcar_interfaces:srv/FaceDetector.idl
// generated code does not contain a copyright notice

#ifndef CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__BUILDER_HPP_
#define CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__BUILDER_HPP_

#include "chaptcar_interfaces/srv/detail/face_detector__struct.hpp"
#include <rosidl_runtime_cpp/message_initialization.hpp>
#include <algorithm>
#include <utility>


namespace chaptcar_interfaces
{

namespace srv
{

namespace builder
{

class Init_FaceDetector_Request_target_images
{
public:
  explicit Init_FaceDetector_Request_target_images(::chaptcar_interfaces::srv::FaceDetector_Request & msg)
  : msg_(msg)
  {}
  ::chaptcar_interfaces::srv::FaceDetector_Request target_images(::chaptcar_interfaces::srv::FaceDetector_Request::_target_images_type arg)
  {
    msg_.target_images = std::move(arg);
    return std::move(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Request msg_;
};

class Init_FaceDetector_Request_target_ids
{
public:
  explicit Init_FaceDetector_Request_target_ids(::chaptcar_interfaces::srv::FaceDetector_Request & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Request_target_images target_ids(::chaptcar_interfaces::srv::FaceDetector_Request::_target_ids_type arg)
  {
    msg_.target_ids = std::move(arg);
    return Init_FaceDetector_Request_target_images(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Request msg_;
};

class Init_FaceDetector_Request_image
{
public:
  Init_FaceDetector_Request_image()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_FaceDetector_Request_target_ids image(::chaptcar_interfaces::srv::FaceDetector_Request::_image_type arg)
  {
    msg_.image = std::move(arg);
    return Init_FaceDetector_Request_target_ids(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Request msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::chaptcar_interfaces::srv::FaceDetector_Request>()
{
  return chaptcar_interfaces::srv::builder::Init_FaceDetector_Request_image();
}

}  // namespace chaptcar_interfaces


namespace chaptcar_interfaces
{

namespace srv
{

namespace builder
{

class Init_FaceDetector_Response_matched_face_distances
{
public:
  explicit Init_FaceDetector_Response_matched_face_distances(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  ::chaptcar_interfaces::srv::FaceDetector_Response matched_face_distances(::chaptcar_interfaces::srv::FaceDetector_Response::_matched_face_distances_type arg)
  {
    msg_.matched_face_distances = std::move(arg);
    return std::move(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_matched_face_indices
{
public:
  explicit Init_FaceDetector_Response_matched_face_indices(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_matched_face_distances matched_face_indices(::chaptcar_interfaces::srv::FaceDetector_Response::_matched_face_indices_type arg)
  {
    msg_.matched_face_indices = std::move(arg);
    return Init_FaceDetector_Response_matched_face_distances(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_matched_target_ids
{
public:
  explicit Init_FaceDetector_Response_matched_target_ids(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_matched_face_indices matched_target_ids(::chaptcar_interfaces::srv::FaceDetector_Response::_matched_target_ids_type arg)
  {
    msg_.matched_target_ids = std::move(arg);
    return Init_FaceDetector_Response_matched_face_indices(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_left
{
public:
  explicit Init_FaceDetector_Response_left(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_matched_target_ids left(::chaptcar_interfaces::srv::FaceDetector_Response::_left_type arg)
  {
    msg_.left = std::move(arg);
    return Init_FaceDetector_Response_matched_target_ids(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_bottom
{
public:
  explicit Init_FaceDetector_Response_bottom(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_left bottom(::chaptcar_interfaces::srv::FaceDetector_Response::_bottom_type arg)
  {
    msg_.bottom = std::move(arg);
    return Init_FaceDetector_Response_left(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_right
{
public:
  explicit Init_FaceDetector_Response_right(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_bottom right(::chaptcar_interfaces::srv::FaceDetector_Response::_right_type arg)
  {
    msg_.right = std::move(arg);
    return Init_FaceDetector_Response_bottom(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_top
{
public:
  explicit Init_FaceDetector_Response_top(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_right top(::chaptcar_interfaces::srv::FaceDetector_Response::_top_type arg)
  {
    msg_.top = std::move(arg);
    return Init_FaceDetector_Response_right(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_message
{
public:
  explicit Init_FaceDetector_Response_message(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_top message(::chaptcar_interfaces::srv::FaceDetector_Response::_message_type arg)
  {
    msg_.message = std::move(arg);
    return Init_FaceDetector_Response_top(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_face_distance
{
public:
  explicit Init_FaceDetector_Response_face_distance(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_message face_distance(::chaptcar_interfaces::srv::FaceDetector_Response::_face_distance_type arg)
  {
    msg_.face_distance = std::move(arg);
    return Init_FaceDetector_Response_message(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_is_same_person
{
public:
  explicit Init_FaceDetector_Response_is_same_person(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_face_distance is_same_person(::chaptcar_interfaces::srv::FaceDetector_Response::_is_same_person_type arg)
  {
    msg_.is_same_person = std::move(arg);
    return Init_FaceDetector_Response_face_distance(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_use_time
{
public:
  explicit Init_FaceDetector_Response_use_time(::chaptcar_interfaces::srv::FaceDetector_Response & msg)
  : msg_(msg)
  {}
  Init_FaceDetector_Response_is_same_person use_time(::chaptcar_interfaces::srv::FaceDetector_Response::_use_time_type arg)
  {
    msg_.use_time = std::move(arg);
    return Init_FaceDetector_Response_is_same_person(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

class Init_FaceDetector_Response_number
{
public:
  Init_FaceDetector_Response_number()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_FaceDetector_Response_use_time number(::chaptcar_interfaces::srv::FaceDetector_Response::_number_type arg)
  {
    msg_.number = std::move(arg);
    return Init_FaceDetector_Response_use_time(msg_);
  }

private:
  ::chaptcar_interfaces::srv::FaceDetector_Response msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::chaptcar_interfaces::srv::FaceDetector_Response>()
{
  return chaptcar_interfaces::srv::builder::Init_FaceDetector_Response_number();
}

}  // namespace chaptcar_interfaces

#endif  // CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__BUILDER_HPP_
