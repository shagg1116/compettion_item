// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from chaptcar_interfaces:srv/FaceDetector.idl
// generated code does not contain a copyright notice

#ifndef CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__TRAITS_HPP_
#define CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__TRAITS_HPP_

#include "chaptcar_interfaces/srv/detail/face_detector__struct.hpp"
#include <stdint.h>
#include <rosidl_runtime_cpp/traits.hpp>
#include <sstream>
#include <string>
#include <type_traits>

// Include directives for member types
// Member 'image'
// Member 'target_images'
#include "sensor_msgs/msg/detail/image__traits.hpp"

namespace rosidl_generator_traits
{

inline void to_yaml(
  const chaptcar_interfaces::srv::FaceDetector_Request & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: image
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "image:\n";
    to_yaml(msg.image, out, indentation + 2);
  }

  // member: target_ids
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.target_ids.size() == 0) {
      out << "target_ids: []\n";
    } else {
      out << "target_ids:\n";
      for (auto item : msg.target_ids) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "- ";
        value_to_yaml(item, out);
        out << "\n";
      }
    }
  }

  // member: target_images
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.target_images.size() == 0) {
      out << "target_images: []\n";
    } else {
      out << "target_images:\n";
      for (auto item : msg.target_images) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "-\n";
        to_yaml(item, out, indentation + 2);
      }
    }
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const chaptcar_interfaces::srv::FaceDetector_Request & msg)
{
  std::ostringstream out;
  to_yaml(msg, out);
  return out.str();
}

template<>
inline const char * data_type<chaptcar_interfaces::srv::FaceDetector_Request>()
{
  return "chaptcar_interfaces::srv::FaceDetector_Request";
}

template<>
inline const char * name<chaptcar_interfaces::srv::FaceDetector_Request>()
{
  return "chaptcar_interfaces/srv/FaceDetector_Request";
}

template<>
struct has_fixed_size<chaptcar_interfaces::srv::FaceDetector_Request>
  : std::integral_constant<bool, false> {};

template<>
struct has_bounded_size<chaptcar_interfaces::srv::FaceDetector_Request>
  : std::integral_constant<bool, false> {};

template<>
struct is_message<chaptcar_interfaces::srv::FaceDetector_Request>
  : std::true_type {};

}  // namespace rosidl_generator_traits

namespace rosidl_generator_traits
{

inline void to_yaml(
  const chaptcar_interfaces::srv::FaceDetector_Response & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: number
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "number: ";
    value_to_yaml(msg.number, out);
    out << "\n";
  }

  // member: use_time
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "use_time: ";
    value_to_yaml(msg.use_time, out);
    out << "\n";
  }

  // member: is_same_person
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "is_same_person: ";
    value_to_yaml(msg.is_same_person, out);
    out << "\n";
  }

  // member: face_distance
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "face_distance: ";
    value_to_yaml(msg.face_distance, out);
    out << "\n";
  }

  // member: message
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "message: ";
    value_to_yaml(msg.message, out);
    out << "\n";
  }

  // member: top
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.top.size() == 0) {
      out << "top: []\n";
    } else {
      out << "top:\n";
      for (auto item : msg.top) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "- ";
        value_to_yaml(item, out);
        out << "\n";
      }
    }
  }

  // member: right
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.right.size() == 0) {
      out << "right: []\n";
    } else {
      out << "right:\n";
      for (auto item : msg.right) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "- ";
        value_to_yaml(item, out);
        out << "\n";
      }
    }
  }

  // member: bottom
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.bottom.size() == 0) {
      out << "bottom: []\n";
    } else {
      out << "bottom:\n";
      for (auto item : msg.bottom) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "- ";
        value_to_yaml(item, out);
        out << "\n";
      }
    }
  }

  // member: left
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.left.size() == 0) {
      out << "left: []\n";
    } else {
      out << "left:\n";
      for (auto item : msg.left) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "- ";
        value_to_yaml(item, out);
        out << "\n";
      }
    }
  }

  // member: matched_target_ids
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.matched_target_ids.size() == 0) {
      out << "matched_target_ids: []\n";
    } else {
      out << "matched_target_ids:\n";
      for (auto item : msg.matched_target_ids) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "- ";
        value_to_yaml(item, out);
        out << "\n";
      }
    }
  }

  // member: matched_face_indices
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.matched_face_indices.size() == 0) {
      out << "matched_face_indices: []\n";
    } else {
      out << "matched_face_indices:\n";
      for (auto item : msg.matched_face_indices) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "- ";
        value_to_yaml(item, out);
        out << "\n";
      }
    }
  }

  // member: matched_face_distances
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.matched_face_distances.size() == 0) {
      out << "matched_face_distances: []\n";
    } else {
      out << "matched_face_distances:\n";
      for (auto item : msg.matched_face_distances) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "- ";
        value_to_yaml(item, out);
        out << "\n";
      }
    }
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const chaptcar_interfaces::srv::FaceDetector_Response & msg)
{
  std::ostringstream out;
  to_yaml(msg, out);
  return out.str();
}

template<>
inline const char * data_type<chaptcar_interfaces::srv::FaceDetector_Response>()
{
  return "chaptcar_interfaces::srv::FaceDetector_Response";
}

template<>
inline const char * name<chaptcar_interfaces::srv::FaceDetector_Response>()
{
  return "chaptcar_interfaces/srv/FaceDetector_Response";
}

template<>
struct has_fixed_size<chaptcar_interfaces::srv::FaceDetector_Response>
  : std::integral_constant<bool, false> {};

template<>
struct has_bounded_size<chaptcar_interfaces::srv::FaceDetector_Response>
  : std::integral_constant<bool, false> {};

template<>
struct is_message<chaptcar_interfaces::srv::FaceDetector_Response>
  : std::true_type {};

}  // namespace rosidl_generator_traits

namespace rosidl_generator_traits
{

template<>
inline const char * data_type<chaptcar_interfaces::srv::FaceDetector>()
{
  return "chaptcar_interfaces::srv::FaceDetector";
}

template<>
inline const char * name<chaptcar_interfaces::srv::FaceDetector>()
{
  return "chaptcar_interfaces/srv/FaceDetector";
}

template<>
struct has_fixed_size<chaptcar_interfaces::srv::FaceDetector>
  : std::integral_constant<
    bool,
    has_fixed_size<chaptcar_interfaces::srv::FaceDetector_Request>::value &&
    has_fixed_size<chaptcar_interfaces::srv::FaceDetector_Response>::value
  >
{
};

template<>
struct has_bounded_size<chaptcar_interfaces::srv::FaceDetector>
  : std::integral_constant<
    bool,
    has_bounded_size<chaptcar_interfaces::srv::FaceDetector_Request>::value &&
    has_bounded_size<chaptcar_interfaces::srv::FaceDetector_Response>::value
  >
{
};

template<>
struct is_service<chaptcar_interfaces::srv::FaceDetector>
  : std::true_type
{
};

template<>
struct is_service_request<chaptcar_interfaces::srv::FaceDetector_Request>
  : std::true_type
{
};

template<>
struct is_service_response<chaptcar_interfaces::srv::FaceDetector_Response>
  : std::true_type
{
};

}  // namespace rosidl_generator_traits

#endif  // CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__TRAITS_HPP_
