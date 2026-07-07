// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from chaptcar_interfaces:srv/FaceDetector.idl
// generated code does not contain a copyright notice

#ifndef CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__STRUCT_HPP_
#define CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__STRUCT_HPP_

#include <rosidl_runtime_cpp/bounded_vector.hpp>
#include <rosidl_runtime_cpp/message_initialization.hpp>
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>


// Include directives for member types
// Member 'image'
// Member 'target_images'
#include "sensor_msgs/msg/detail/image__struct.hpp"

#ifndef _WIN32
# define DEPRECATED__chaptcar_interfaces__srv__FaceDetector_Request __attribute__((deprecated))
#else
# define DEPRECATED__chaptcar_interfaces__srv__FaceDetector_Request __declspec(deprecated)
#endif

namespace chaptcar_interfaces
{

namespace srv
{

// message struct
template<class ContainerAllocator>
struct FaceDetector_Request_
{
  using Type = FaceDetector_Request_<ContainerAllocator>;

  explicit FaceDetector_Request_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : image(_init)
  {
    (void)_init;
  }

  explicit FaceDetector_Request_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : image(_alloc, _init)
  {
    (void)_init;
  }

  // field types and members
  using _image_type =
    sensor_msgs::msg::Image_<ContainerAllocator>;
  _image_type image;
  using _target_ids_type =
    std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>>;
  _target_ids_type target_ids;
  using _target_images_type =
    std::vector<sensor_msgs::msg::Image_<ContainerAllocator>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<sensor_msgs::msg::Image_<ContainerAllocator>>>;
  _target_images_type target_images;

  // setters for named parameter idiom
  Type & set__image(
    const sensor_msgs::msg::Image_<ContainerAllocator> & _arg)
  {
    this->image = _arg;
    return *this;
  }
  Type & set__target_ids(
    const std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>> & _arg)
  {
    this->target_ids = _arg;
    return *this;
  }
  Type & set__target_images(
    const std::vector<sensor_msgs::msg::Image_<ContainerAllocator>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<sensor_msgs::msg::Image_<ContainerAllocator>>> & _arg)
  {
    this->target_images = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator> *;
  using ConstRawPtr =
    const chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__chaptcar_interfaces__srv__FaceDetector_Request
    std::shared_ptr<chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__chaptcar_interfaces__srv__FaceDetector_Request
    std::shared_ptr<chaptcar_interfaces::srv::FaceDetector_Request_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const FaceDetector_Request_ & other) const
  {
    if (this->image != other.image) {
      return false;
    }
    if (this->target_ids != other.target_ids) {
      return false;
    }
    if (this->target_images != other.target_images) {
      return false;
    }
    return true;
  }
  bool operator!=(const FaceDetector_Request_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct FaceDetector_Request_

// alias to use template instance with default allocator
using FaceDetector_Request =
  chaptcar_interfaces::srv::FaceDetector_Request_<std::allocator<void>>;

// constant definitions

}  // namespace srv

}  // namespace chaptcar_interfaces


#ifndef _WIN32
# define DEPRECATED__chaptcar_interfaces__srv__FaceDetector_Response __attribute__((deprecated))
#else
# define DEPRECATED__chaptcar_interfaces__srv__FaceDetector_Response __declspec(deprecated)
#endif

namespace chaptcar_interfaces
{

namespace srv
{

// message struct
template<class ContainerAllocator>
struct FaceDetector_Response_
{
  using Type = FaceDetector_Response_<ContainerAllocator>;

  explicit FaceDetector_Response_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->number = 0;
      this->use_time = 0.0f;
      this->is_same_person = false;
      this->face_distance = 0.0f;
      this->message = "";
    }
  }

  explicit FaceDetector_Response_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : message(_alloc)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->number = 0;
      this->use_time = 0.0f;
      this->is_same_person = false;
      this->face_distance = 0.0f;
      this->message = "";
    }
  }

  // field types and members
  using _number_type =
    int16_t;
  _number_type number;
  using _use_time_type =
    float;
  _use_time_type use_time;
  using _is_same_person_type =
    bool;
  _is_same_person_type is_same_person;
  using _face_distance_type =
    float;
  _face_distance_type face_distance;
  using _message_type =
    std::basic_string<char, std::char_traits<char>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<char>>;
  _message_type message;
  using _top_type =
    std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>>;
  _top_type top;
  using _right_type =
    std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>>;
  _right_type right;
  using _bottom_type =
    std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>>;
  _bottom_type bottom;
  using _left_type =
    std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>>;
  _left_type left;
  using _matched_target_ids_type =
    std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>>;
  _matched_target_ids_type matched_target_ids;
  using _matched_face_indices_type =
    std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>>;
  _matched_face_indices_type matched_face_indices;
  using _matched_face_distances_type =
    std::vector<float, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<float>>;
  _matched_face_distances_type matched_face_distances;

  // setters for named parameter idiom
  Type & set__number(
    const int16_t & _arg)
  {
    this->number = _arg;
    return *this;
  }
  Type & set__use_time(
    const float & _arg)
  {
    this->use_time = _arg;
    return *this;
  }
  Type & set__is_same_person(
    const bool & _arg)
  {
    this->is_same_person = _arg;
    return *this;
  }
  Type & set__face_distance(
    const float & _arg)
  {
    this->face_distance = _arg;
    return *this;
  }
  Type & set__message(
    const std::basic_string<char, std::char_traits<char>, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<char>> & _arg)
  {
    this->message = _arg;
    return *this;
  }
  Type & set__top(
    const std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>> & _arg)
  {
    this->top = _arg;
    return *this;
  }
  Type & set__right(
    const std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>> & _arg)
  {
    this->right = _arg;
    return *this;
  }
  Type & set__bottom(
    const std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>> & _arg)
  {
    this->bottom = _arg;
    return *this;
  }
  Type & set__left(
    const std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>> & _arg)
  {
    this->left = _arg;
    return *this;
  }
  Type & set__matched_target_ids(
    const std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>> & _arg)
  {
    this->matched_target_ids = _arg;
    return *this;
  }
  Type & set__matched_face_indices(
    const std::vector<int32_t, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<int32_t>> & _arg)
  {
    this->matched_face_indices = _arg;
    return *this;
  }
  Type & set__matched_face_distances(
    const std::vector<float, typename std::allocator_traits<ContainerAllocator>::template rebind_alloc<float>> & _arg)
  {
    this->matched_face_distances = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator> *;
  using ConstRawPtr =
    const chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__chaptcar_interfaces__srv__FaceDetector_Response
    std::shared_ptr<chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__chaptcar_interfaces__srv__FaceDetector_Response
    std::shared_ptr<chaptcar_interfaces::srv::FaceDetector_Response_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const FaceDetector_Response_ & other) const
  {
    if (this->number != other.number) {
      return false;
    }
    if (this->use_time != other.use_time) {
      return false;
    }
    if (this->is_same_person != other.is_same_person) {
      return false;
    }
    if (this->face_distance != other.face_distance) {
      return false;
    }
    if (this->message != other.message) {
      return false;
    }
    if (this->top != other.top) {
      return false;
    }
    if (this->right != other.right) {
      return false;
    }
    if (this->bottom != other.bottom) {
      return false;
    }
    if (this->left != other.left) {
      return false;
    }
    if (this->matched_target_ids != other.matched_target_ids) {
      return false;
    }
    if (this->matched_face_indices != other.matched_face_indices) {
      return false;
    }
    if (this->matched_face_distances != other.matched_face_distances) {
      return false;
    }
    return true;
  }
  bool operator!=(const FaceDetector_Response_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct FaceDetector_Response_

// alias to use template instance with default allocator
using FaceDetector_Response =
  chaptcar_interfaces::srv::FaceDetector_Response_<std::allocator<void>>;

// constant definitions

}  // namespace srv

}  // namespace chaptcar_interfaces

namespace chaptcar_interfaces
{

namespace srv
{

struct FaceDetector
{
  using Request = chaptcar_interfaces::srv::FaceDetector_Request;
  using Response = chaptcar_interfaces::srv::FaceDetector_Response;
};

}  // namespace srv

}  // namespace chaptcar_interfaces

#endif  // CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__STRUCT_HPP_
