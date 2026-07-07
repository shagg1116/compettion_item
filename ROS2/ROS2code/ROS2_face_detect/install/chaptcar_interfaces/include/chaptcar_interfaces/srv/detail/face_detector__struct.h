// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from chaptcar_interfaces:srv/FaceDetector.idl
// generated code does not contain a copyright notice

#ifndef CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__STRUCT_H_
#define CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

// Include directives for member types
// Member 'image'
// Member 'target_images'
#include "sensor_msgs/msg/detail/image__struct.h"
// Member 'target_ids'
#include "rosidl_runtime_c/primitives_sequence.h"

// Struct defined in srv/FaceDetector in the package chaptcar_interfaces.
typedef struct chaptcar_interfaces__srv__FaceDetector_Request
{
  sensor_msgs__msg__Image image;
  rosidl_runtime_c__int32__Sequence target_ids;
  sensor_msgs__msg__Image__Sequence target_images;
} chaptcar_interfaces__srv__FaceDetector_Request;

// Struct for a sequence of chaptcar_interfaces__srv__FaceDetector_Request.
typedef struct chaptcar_interfaces__srv__FaceDetector_Request__Sequence
{
  chaptcar_interfaces__srv__FaceDetector_Request * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} chaptcar_interfaces__srv__FaceDetector_Request__Sequence;


// Constants defined in the message

// Include directives for member types
// Member 'message'
#include "rosidl_runtime_c/string.h"
// Member 'top'
// Member 'right'
// Member 'bottom'
// Member 'left'
// Member 'matched_target_ids'
// Member 'matched_face_indices'
// Member 'matched_face_distances'
// already included above
// #include "rosidl_runtime_c/primitives_sequence.h"

// Struct defined in srv/FaceDetector in the package chaptcar_interfaces.
typedef struct chaptcar_interfaces__srv__FaceDetector_Response
{
  int16_t number;
  float use_time;
  bool is_same_person;
  float face_distance;
  rosidl_runtime_c__String message;
  rosidl_runtime_c__int32__Sequence top;
  rosidl_runtime_c__int32__Sequence right;
  rosidl_runtime_c__int32__Sequence bottom;
  rosidl_runtime_c__int32__Sequence left;
  rosidl_runtime_c__int32__Sequence matched_target_ids;
  rosidl_runtime_c__int32__Sequence matched_face_indices;
  rosidl_runtime_c__float__Sequence matched_face_distances;
} chaptcar_interfaces__srv__FaceDetector_Response;

// Struct for a sequence of chaptcar_interfaces__srv__FaceDetector_Response.
typedef struct chaptcar_interfaces__srv__FaceDetector_Response__Sequence
{
  chaptcar_interfaces__srv__FaceDetector_Response * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} chaptcar_interfaces__srv__FaceDetector_Response__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // CHAPTCAR_INTERFACES__SRV__DETAIL__FACE_DETECTOR__STRUCT_H_
