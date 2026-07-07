// generated from rosidl_typesupport_introspection_cpp/resource/idl__type_support.cpp.em
// with input from chaptcar_interfaces:srv/FaceDetector.idl
// generated code does not contain a copyright notice

#include "array"
#include "cstddef"
#include "string"
#include "vector"
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_interface/macros.h"
#include "chaptcar_interfaces/srv/detail/face_detector__struct.hpp"
#include "rosidl_typesupport_introspection_cpp/field_types.hpp"
#include "rosidl_typesupport_introspection_cpp/identifier.hpp"
#include "rosidl_typesupport_introspection_cpp/message_introspection.hpp"
#include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_introspection_cpp/visibility_control.h"

namespace chaptcar_interfaces
{

namespace srv
{

namespace rosidl_typesupport_introspection_cpp
{

void FaceDetector_Request_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) chaptcar_interfaces::srv::FaceDetector_Request(_init);
}

void FaceDetector_Request_fini_function(void * message_memory)
{
  auto typed_message = static_cast<chaptcar_interfaces::srv::FaceDetector_Request *>(message_memory);
  typed_message->~FaceDetector_Request();
}

size_t size_function__FaceDetector_Request__target_ids(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Request__target_ids(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Request__target_ids(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Request__target_ids(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  member->resize(size);
}

size_t size_function__FaceDetector_Request__target_images(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<sensor_msgs::msg::Image> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Request__target_images(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<sensor_msgs::msg::Image> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Request__target_images(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<sensor_msgs::msg::Image> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Request__target_images(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<sensor_msgs::msg::Image> *>(untyped_member);
  member->resize(size);
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember FaceDetector_Request_message_member_array[3] = {
  {
    "image",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<sensor_msgs::msg::Image>(),  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Request, image),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "target_ids",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_INT32,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Request, target_ids),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Request__target_ids,  // size() function pointer
    get_const_function__FaceDetector_Request__target_ids,  // get_const(index) function pointer
    get_function__FaceDetector_Request__target_ids,  // get(index) function pointer
    resize_function__FaceDetector_Request__target_ids  // resize(index) function pointer
  },
  {
    "target_images",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<sensor_msgs::msg::Image>(),  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Request, target_images),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Request__target_images,  // size() function pointer
    get_const_function__FaceDetector_Request__target_images,  // get_const(index) function pointer
    get_function__FaceDetector_Request__target_images,  // get(index) function pointer
    resize_function__FaceDetector_Request__target_images  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers FaceDetector_Request_message_members = {
  "chaptcar_interfaces::srv",  // message namespace
  "FaceDetector_Request",  // message name
  3,  // number of fields
  sizeof(chaptcar_interfaces::srv::FaceDetector_Request),
  FaceDetector_Request_message_member_array,  // message members
  FaceDetector_Request_init_function,  // function to initialize message memory (memory has to be allocated)
  FaceDetector_Request_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t FaceDetector_Request_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &FaceDetector_Request_message_members,
  get_message_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace srv

}  // namespace chaptcar_interfaces


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<chaptcar_interfaces::srv::FaceDetector_Request>()
{
  return &::chaptcar_interfaces::srv::rosidl_typesupport_introspection_cpp::FaceDetector_Request_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, chaptcar_interfaces, srv, FaceDetector_Request)() {
  return &::chaptcar_interfaces::srv::rosidl_typesupport_introspection_cpp::FaceDetector_Request_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif

// already included above
// #include "array"
// already included above
// #include "cstddef"
// already included above
// #include "string"
// already included above
// #include "vector"
// already included above
// #include "rosidl_runtime_c/message_type_support_struct.h"
// already included above
// #include "rosidl_typesupport_cpp/message_type_support.hpp"
// already included above
// #include "rosidl_typesupport_interface/macros.h"
// already included above
// #include "chaptcar_interfaces/srv/detail/face_detector__struct.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/field_types.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/identifier.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/message_introspection.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/visibility_control.h"

namespace chaptcar_interfaces
{

namespace srv
{

namespace rosidl_typesupport_introspection_cpp
{

void FaceDetector_Response_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) chaptcar_interfaces::srv::FaceDetector_Response(_init);
}

void FaceDetector_Response_fini_function(void * message_memory)
{
  auto typed_message = static_cast<chaptcar_interfaces::srv::FaceDetector_Response *>(message_memory);
  typed_message->~FaceDetector_Response();
}

size_t size_function__FaceDetector_Response__top(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Response__top(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Response__top(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Response__top(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  member->resize(size);
}

size_t size_function__FaceDetector_Response__right(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Response__right(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Response__right(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Response__right(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  member->resize(size);
}

size_t size_function__FaceDetector_Response__bottom(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Response__bottom(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Response__bottom(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Response__bottom(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  member->resize(size);
}

size_t size_function__FaceDetector_Response__left(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Response__left(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Response__left(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Response__left(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  member->resize(size);
}

size_t size_function__FaceDetector_Response__matched_target_ids(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Response__matched_target_ids(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Response__matched_target_ids(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Response__matched_target_ids(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  member->resize(size);
}

size_t size_function__FaceDetector_Response__matched_face_indices(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Response__matched_face_indices(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Response__matched_face_indices(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Response__matched_face_indices(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<int32_t> *>(untyped_member);
  member->resize(size);
}

size_t size_function__FaceDetector_Response__matched_face_distances(const void * untyped_member)
{
  const auto * member = reinterpret_cast<const std::vector<float> *>(untyped_member);
  return member->size();
}

const void * get_const_function__FaceDetector_Response__matched_face_distances(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::vector<float> *>(untyped_member);
  return &member[index];
}

void * get_function__FaceDetector_Response__matched_face_distances(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::vector<float> *>(untyped_member);
  return &member[index];
}

void resize_function__FaceDetector_Response__matched_face_distances(void * untyped_member, size_t size)
{
  auto * member =
    reinterpret_cast<std::vector<float> *>(untyped_member);
  member->resize(size);
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember FaceDetector_Response_message_member_array[12] = {
  {
    "number",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_INT16,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, number),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "use_time",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_FLOAT,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, use_time),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "is_same_person",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_BOOLEAN,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, is_same_person),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "face_distance",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_FLOAT,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, face_distance),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "message",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_STRING,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, message),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "top",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_INT32,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, top),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Response__top,  // size() function pointer
    get_const_function__FaceDetector_Response__top,  // get_const(index) function pointer
    get_function__FaceDetector_Response__top,  // get(index) function pointer
    resize_function__FaceDetector_Response__top  // resize(index) function pointer
  },
  {
    "right",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_INT32,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, right),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Response__right,  // size() function pointer
    get_const_function__FaceDetector_Response__right,  // get_const(index) function pointer
    get_function__FaceDetector_Response__right,  // get(index) function pointer
    resize_function__FaceDetector_Response__right  // resize(index) function pointer
  },
  {
    "bottom",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_INT32,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, bottom),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Response__bottom,  // size() function pointer
    get_const_function__FaceDetector_Response__bottom,  // get_const(index) function pointer
    get_function__FaceDetector_Response__bottom,  // get(index) function pointer
    resize_function__FaceDetector_Response__bottom  // resize(index) function pointer
  },
  {
    "left",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_INT32,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, left),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Response__left,  // size() function pointer
    get_const_function__FaceDetector_Response__left,  // get_const(index) function pointer
    get_function__FaceDetector_Response__left,  // get(index) function pointer
    resize_function__FaceDetector_Response__left  // resize(index) function pointer
  },
  {
    "matched_target_ids",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_INT32,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, matched_target_ids),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Response__matched_target_ids,  // size() function pointer
    get_const_function__FaceDetector_Response__matched_target_ids,  // get_const(index) function pointer
    get_function__FaceDetector_Response__matched_target_ids,  // get(index) function pointer
    resize_function__FaceDetector_Response__matched_target_ids  // resize(index) function pointer
  },
  {
    "matched_face_indices",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_INT32,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, matched_face_indices),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Response__matched_face_indices,  // size() function pointer
    get_const_function__FaceDetector_Response__matched_face_indices,  // get_const(index) function pointer
    get_function__FaceDetector_Response__matched_face_indices,  // get(index) function pointer
    resize_function__FaceDetector_Response__matched_face_indices  // resize(index) function pointer
  },
  {
    "matched_face_distances",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_FLOAT,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    true,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(chaptcar_interfaces::srv::FaceDetector_Response, matched_face_distances),  // bytes offset in struct
    nullptr,  // default value
    size_function__FaceDetector_Response__matched_face_distances,  // size() function pointer
    get_const_function__FaceDetector_Response__matched_face_distances,  // get_const(index) function pointer
    get_function__FaceDetector_Response__matched_face_distances,  // get(index) function pointer
    resize_function__FaceDetector_Response__matched_face_distances  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers FaceDetector_Response_message_members = {
  "chaptcar_interfaces::srv",  // message namespace
  "FaceDetector_Response",  // message name
  12,  // number of fields
  sizeof(chaptcar_interfaces::srv::FaceDetector_Response),
  FaceDetector_Response_message_member_array,  // message members
  FaceDetector_Response_init_function,  // function to initialize message memory (memory has to be allocated)
  FaceDetector_Response_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t FaceDetector_Response_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &FaceDetector_Response_message_members,
  get_message_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace srv

}  // namespace chaptcar_interfaces


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<chaptcar_interfaces::srv::FaceDetector_Response>()
{
  return &::chaptcar_interfaces::srv::rosidl_typesupport_introspection_cpp::FaceDetector_Response_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, chaptcar_interfaces, srv, FaceDetector_Response)() {
  return &::chaptcar_interfaces::srv::rosidl_typesupport_introspection_cpp::FaceDetector_Response_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif

#include "rosidl_runtime_c/service_type_support_struct.h"
// already included above
// #include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_cpp/service_type_support.hpp"
// already included above
// #include "rosidl_typesupport_interface/macros.h"
// already included above
// #include "rosidl_typesupport_introspection_cpp/visibility_control.h"
// already included above
// #include "chaptcar_interfaces/srv/detail/face_detector__struct.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/identifier.hpp"
// already included above
// #include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_introspection_cpp/service_introspection.hpp"
#include "rosidl_typesupport_introspection_cpp/service_type_support_decl.hpp"

namespace chaptcar_interfaces
{

namespace srv
{

namespace rosidl_typesupport_introspection_cpp
{

// this is intentionally not const to allow initialization later to prevent an initialization race
static ::rosidl_typesupport_introspection_cpp::ServiceMembers FaceDetector_service_members = {
  "chaptcar_interfaces::srv",  // service namespace
  "FaceDetector",  // service name
  // these two fields are initialized below on the first access
  // see get_service_type_support_handle<chaptcar_interfaces::srv::FaceDetector>()
  nullptr,  // request message
  nullptr  // response message
};

static const rosidl_service_type_support_t FaceDetector_service_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &FaceDetector_service_members,
  get_service_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace srv

}  // namespace chaptcar_interfaces


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_service_type_support_t *
get_service_type_support_handle<chaptcar_interfaces::srv::FaceDetector>()
{
  // get a handle to the value to be returned
  auto service_type_support =
    &::chaptcar_interfaces::srv::rosidl_typesupport_introspection_cpp::FaceDetector_service_type_support_handle;
  // get a non-const and properly typed version of the data void *
  auto service_members = const_cast<::rosidl_typesupport_introspection_cpp::ServiceMembers *>(
    static_cast<const ::rosidl_typesupport_introspection_cpp::ServiceMembers *>(
      service_type_support->data));
  // make sure that both the request_members_ and the response_members_ are initialized
  // if they are not, initialize them
  if (
    service_members->request_members_ == nullptr ||
    service_members->response_members_ == nullptr)
  {
    // initialize the request_members_ with the static function from the external library
    service_members->request_members_ = static_cast<
      const ::rosidl_typesupport_introspection_cpp::MessageMembers *
      >(
      ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<
        ::chaptcar_interfaces::srv::FaceDetector_Request
      >()->data
      );
    // initialize the response_members_ with the static function from the external library
    service_members->response_members_ = static_cast<
      const ::rosidl_typesupport_introspection_cpp::MessageMembers *
      >(
      ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<
        ::chaptcar_interfaces::srv::FaceDetector_Response
      >()->data
      );
  }
  // finally return the properly initialized service_type_support handle
  return service_type_support;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_service_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__SERVICE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, chaptcar_interfaces, srv, FaceDetector)() {
  return ::rosidl_typesupport_introspection_cpp::get_service_type_support_handle<chaptcar_interfaces::srv::FaceDetector>();
}

#ifdef __cplusplus
}
#endif
