// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from chaptcar_interfaces:srv/FaceDetector.idl
// generated code does not contain a copyright notice
#include "chaptcar_interfaces/srv/detail/face_detector__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// Include directives for member types
// Member `image`
// Member `target_images`
#include "sensor_msgs/msg/detail/image__functions.h"
// Member `target_ids`
#include "rosidl_runtime_c/primitives_sequence_functions.h"

bool
chaptcar_interfaces__srv__FaceDetector_Request__init(chaptcar_interfaces__srv__FaceDetector_Request * msg)
{
  if (!msg) {
    return false;
  }
  // image
  if (!sensor_msgs__msg__Image__init(&msg->image)) {
    chaptcar_interfaces__srv__FaceDetector_Request__fini(msg);
    return false;
  }
  // target_ids
  if (!rosidl_runtime_c__int32__Sequence__init(&msg->target_ids, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Request__fini(msg);
    return false;
  }
  // target_images
  if (!sensor_msgs__msg__Image__Sequence__init(&msg->target_images, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Request__fini(msg);
    return false;
  }
  return true;
}

void
chaptcar_interfaces__srv__FaceDetector_Request__fini(chaptcar_interfaces__srv__FaceDetector_Request * msg)
{
  if (!msg) {
    return;
  }
  // image
  sensor_msgs__msg__Image__fini(&msg->image);
  // target_ids
  rosidl_runtime_c__int32__Sequence__fini(&msg->target_ids);
  // target_images
  sensor_msgs__msg__Image__Sequence__fini(&msg->target_images);
}

bool
chaptcar_interfaces__srv__FaceDetector_Request__are_equal(const chaptcar_interfaces__srv__FaceDetector_Request * lhs, const chaptcar_interfaces__srv__FaceDetector_Request * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // image
  if (!sensor_msgs__msg__Image__are_equal(
      &(lhs->image), &(rhs->image)))
  {
    return false;
  }
  // target_ids
  if (!rosidl_runtime_c__int32__Sequence__are_equal(
      &(lhs->target_ids), &(rhs->target_ids)))
  {
    return false;
  }
  // target_images
  if (!sensor_msgs__msg__Image__Sequence__are_equal(
      &(lhs->target_images), &(rhs->target_images)))
  {
    return false;
  }
  return true;
}

bool
chaptcar_interfaces__srv__FaceDetector_Request__copy(
  const chaptcar_interfaces__srv__FaceDetector_Request * input,
  chaptcar_interfaces__srv__FaceDetector_Request * output)
{
  if (!input || !output) {
    return false;
  }
  // image
  if (!sensor_msgs__msg__Image__copy(
      &(input->image), &(output->image)))
  {
    return false;
  }
  // target_ids
  if (!rosidl_runtime_c__int32__Sequence__copy(
      &(input->target_ids), &(output->target_ids)))
  {
    return false;
  }
  // target_images
  if (!sensor_msgs__msg__Image__Sequence__copy(
      &(input->target_images), &(output->target_images)))
  {
    return false;
  }
  return true;
}

chaptcar_interfaces__srv__FaceDetector_Request *
chaptcar_interfaces__srv__FaceDetector_Request__create()
{
  chaptcar_interfaces__srv__FaceDetector_Request * msg = (chaptcar_interfaces__srv__FaceDetector_Request *)malloc(sizeof(chaptcar_interfaces__srv__FaceDetector_Request));
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(chaptcar_interfaces__srv__FaceDetector_Request));
  bool success = chaptcar_interfaces__srv__FaceDetector_Request__init(msg);
  if (!success) {
    free(msg);
    return NULL;
  }
  return msg;
}

void
chaptcar_interfaces__srv__FaceDetector_Request__destroy(chaptcar_interfaces__srv__FaceDetector_Request * msg)
{
  if (msg) {
    chaptcar_interfaces__srv__FaceDetector_Request__fini(msg);
  }
  free(msg);
}


bool
chaptcar_interfaces__srv__FaceDetector_Request__Sequence__init(chaptcar_interfaces__srv__FaceDetector_Request__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  chaptcar_interfaces__srv__FaceDetector_Request * data = NULL;
  if (size) {
    data = (chaptcar_interfaces__srv__FaceDetector_Request *)calloc(size, sizeof(chaptcar_interfaces__srv__FaceDetector_Request));
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = chaptcar_interfaces__srv__FaceDetector_Request__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        chaptcar_interfaces__srv__FaceDetector_Request__fini(&data[i - 1]);
      }
      free(data);
      return false;
    }
  }
  array->data = data;
  array->size = size;
  array->capacity = size;
  return true;
}

void
chaptcar_interfaces__srv__FaceDetector_Request__Sequence__fini(chaptcar_interfaces__srv__FaceDetector_Request__Sequence * array)
{
  if (!array) {
    return;
  }
  if (array->data) {
    // ensure that data and capacity values are consistent
    assert(array->capacity > 0);
    // finalize all array elements
    for (size_t i = 0; i < array->capacity; ++i) {
      chaptcar_interfaces__srv__FaceDetector_Request__fini(&array->data[i]);
    }
    free(array->data);
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;
  } else {
    // ensure that data, size, and capacity values are consistent
    assert(0 == array->size);
    assert(0 == array->capacity);
  }
}

chaptcar_interfaces__srv__FaceDetector_Request__Sequence *
chaptcar_interfaces__srv__FaceDetector_Request__Sequence__create(size_t size)
{
  chaptcar_interfaces__srv__FaceDetector_Request__Sequence * array = (chaptcar_interfaces__srv__FaceDetector_Request__Sequence *)malloc(sizeof(chaptcar_interfaces__srv__FaceDetector_Request__Sequence));
  if (!array) {
    return NULL;
  }
  bool success = chaptcar_interfaces__srv__FaceDetector_Request__Sequence__init(array, size);
  if (!success) {
    free(array);
    return NULL;
  }
  return array;
}

void
chaptcar_interfaces__srv__FaceDetector_Request__Sequence__destroy(chaptcar_interfaces__srv__FaceDetector_Request__Sequence * array)
{
  if (array) {
    chaptcar_interfaces__srv__FaceDetector_Request__Sequence__fini(array);
  }
  free(array);
}

bool
chaptcar_interfaces__srv__FaceDetector_Request__Sequence__are_equal(const chaptcar_interfaces__srv__FaceDetector_Request__Sequence * lhs, const chaptcar_interfaces__srv__FaceDetector_Request__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!chaptcar_interfaces__srv__FaceDetector_Request__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
chaptcar_interfaces__srv__FaceDetector_Request__Sequence__copy(
  const chaptcar_interfaces__srv__FaceDetector_Request__Sequence * input,
  chaptcar_interfaces__srv__FaceDetector_Request__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(chaptcar_interfaces__srv__FaceDetector_Request);
    chaptcar_interfaces__srv__FaceDetector_Request * data =
      (chaptcar_interfaces__srv__FaceDetector_Request *)realloc(output->data, allocation_size);
    if (!data) {
      return false;
    }
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!chaptcar_interfaces__srv__FaceDetector_Request__init(&data[i])) {
        /* free currently allocated and return false */
        for (; i-- > output->capacity; ) {
          chaptcar_interfaces__srv__FaceDetector_Request__fini(&data[i]);
        }
        free(data);
        return false;
      }
    }
    output->data = data;
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!chaptcar_interfaces__srv__FaceDetector_Request__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}


// Include directives for member types
// Member `message`
#include "rosidl_runtime_c/string_functions.h"
// Member `top`
// Member `right`
// Member `bottom`
// Member `left`
// Member `matched_target_ids`
// Member `matched_face_indices`
// Member `matched_face_distances`
// already included above
// #include "rosidl_runtime_c/primitives_sequence_functions.h"

bool
chaptcar_interfaces__srv__FaceDetector_Response__init(chaptcar_interfaces__srv__FaceDetector_Response * msg)
{
  if (!msg) {
    return false;
  }
  // number
  // use_time
  // is_same_person
  // face_distance
  // message
  if (!rosidl_runtime_c__String__init(&msg->message)) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
    return false;
  }
  // top
  if (!rosidl_runtime_c__int32__Sequence__init(&msg->top, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
    return false;
  }
  // right
  if (!rosidl_runtime_c__int32__Sequence__init(&msg->right, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
    return false;
  }
  // bottom
  if (!rosidl_runtime_c__int32__Sequence__init(&msg->bottom, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
    return false;
  }
  // left
  if (!rosidl_runtime_c__int32__Sequence__init(&msg->left, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
    return false;
  }
  // matched_target_ids
  if (!rosidl_runtime_c__int32__Sequence__init(&msg->matched_target_ids, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
    return false;
  }
  // matched_face_indices
  if (!rosidl_runtime_c__int32__Sequence__init(&msg->matched_face_indices, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
    return false;
  }
  // matched_face_distances
  if (!rosidl_runtime_c__float__Sequence__init(&msg->matched_face_distances, 0)) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
    return false;
  }
  return true;
}

void
chaptcar_interfaces__srv__FaceDetector_Response__fini(chaptcar_interfaces__srv__FaceDetector_Response * msg)
{
  if (!msg) {
    return;
  }
  // number
  // use_time
  // is_same_person
  // face_distance
  // message
  rosidl_runtime_c__String__fini(&msg->message);
  // top
  rosidl_runtime_c__int32__Sequence__fini(&msg->top);
  // right
  rosidl_runtime_c__int32__Sequence__fini(&msg->right);
  // bottom
  rosidl_runtime_c__int32__Sequence__fini(&msg->bottom);
  // left
  rosidl_runtime_c__int32__Sequence__fini(&msg->left);
  // matched_target_ids
  rosidl_runtime_c__int32__Sequence__fini(&msg->matched_target_ids);
  // matched_face_indices
  rosidl_runtime_c__int32__Sequence__fini(&msg->matched_face_indices);
  // matched_face_distances
  rosidl_runtime_c__float__Sequence__fini(&msg->matched_face_distances);
}

bool
chaptcar_interfaces__srv__FaceDetector_Response__are_equal(const chaptcar_interfaces__srv__FaceDetector_Response * lhs, const chaptcar_interfaces__srv__FaceDetector_Response * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // number
  if (lhs->number != rhs->number) {
    return false;
  }
  // use_time
  if (lhs->use_time != rhs->use_time) {
    return false;
  }
  // is_same_person
  if (lhs->is_same_person != rhs->is_same_person) {
    return false;
  }
  // face_distance
  if (lhs->face_distance != rhs->face_distance) {
    return false;
  }
  // message
  if (!rosidl_runtime_c__String__are_equal(
      &(lhs->message), &(rhs->message)))
  {
    return false;
  }
  // top
  if (!rosidl_runtime_c__int32__Sequence__are_equal(
      &(lhs->top), &(rhs->top)))
  {
    return false;
  }
  // right
  if (!rosidl_runtime_c__int32__Sequence__are_equal(
      &(lhs->right), &(rhs->right)))
  {
    return false;
  }
  // bottom
  if (!rosidl_runtime_c__int32__Sequence__are_equal(
      &(lhs->bottom), &(rhs->bottom)))
  {
    return false;
  }
  // left
  if (!rosidl_runtime_c__int32__Sequence__are_equal(
      &(lhs->left), &(rhs->left)))
  {
    return false;
  }
  // matched_target_ids
  if (!rosidl_runtime_c__int32__Sequence__are_equal(
      &(lhs->matched_target_ids), &(rhs->matched_target_ids)))
  {
    return false;
  }
  // matched_face_indices
  if (!rosidl_runtime_c__int32__Sequence__are_equal(
      &(lhs->matched_face_indices), &(rhs->matched_face_indices)))
  {
    return false;
  }
  // matched_face_distances
  if (!rosidl_runtime_c__float__Sequence__are_equal(
      &(lhs->matched_face_distances), &(rhs->matched_face_distances)))
  {
    return false;
  }
  return true;
}

bool
chaptcar_interfaces__srv__FaceDetector_Response__copy(
  const chaptcar_interfaces__srv__FaceDetector_Response * input,
  chaptcar_interfaces__srv__FaceDetector_Response * output)
{
  if (!input || !output) {
    return false;
  }
  // number
  output->number = input->number;
  // use_time
  output->use_time = input->use_time;
  // is_same_person
  output->is_same_person = input->is_same_person;
  // face_distance
  output->face_distance = input->face_distance;
  // message
  if (!rosidl_runtime_c__String__copy(
      &(input->message), &(output->message)))
  {
    return false;
  }
  // top
  if (!rosidl_runtime_c__int32__Sequence__copy(
      &(input->top), &(output->top)))
  {
    return false;
  }
  // right
  if (!rosidl_runtime_c__int32__Sequence__copy(
      &(input->right), &(output->right)))
  {
    return false;
  }
  // bottom
  if (!rosidl_runtime_c__int32__Sequence__copy(
      &(input->bottom), &(output->bottom)))
  {
    return false;
  }
  // left
  if (!rosidl_runtime_c__int32__Sequence__copy(
      &(input->left), &(output->left)))
  {
    return false;
  }
  // matched_target_ids
  if (!rosidl_runtime_c__int32__Sequence__copy(
      &(input->matched_target_ids), &(output->matched_target_ids)))
  {
    return false;
  }
  // matched_face_indices
  if (!rosidl_runtime_c__int32__Sequence__copy(
      &(input->matched_face_indices), &(output->matched_face_indices)))
  {
    return false;
  }
  // matched_face_distances
  if (!rosidl_runtime_c__float__Sequence__copy(
      &(input->matched_face_distances), &(output->matched_face_distances)))
  {
    return false;
  }
  return true;
}

chaptcar_interfaces__srv__FaceDetector_Response *
chaptcar_interfaces__srv__FaceDetector_Response__create()
{
  chaptcar_interfaces__srv__FaceDetector_Response * msg = (chaptcar_interfaces__srv__FaceDetector_Response *)malloc(sizeof(chaptcar_interfaces__srv__FaceDetector_Response));
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(chaptcar_interfaces__srv__FaceDetector_Response));
  bool success = chaptcar_interfaces__srv__FaceDetector_Response__init(msg);
  if (!success) {
    free(msg);
    return NULL;
  }
  return msg;
}

void
chaptcar_interfaces__srv__FaceDetector_Response__destroy(chaptcar_interfaces__srv__FaceDetector_Response * msg)
{
  if (msg) {
    chaptcar_interfaces__srv__FaceDetector_Response__fini(msg);
  }
  free(msg);
}


bool
chaptcar_interfaces__srv__FaceDetector_Response__Sequence__init(chaptcar_interfaces__srv__FaceDetector_Response__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  chaptcar_interfaces__srv__FaceDetector_Response * data = NULL;
  if (size) {
    data = (chaptcar_interfaces__srv__FaceDetector_Response *)calloc(size, sizeof(chaptcar_interfaces__srv__FaceDetector_Response));
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = chaptcar_interfaces__srv__FaceDetector_Response__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        chaptcar_interfaces__srv__FaceDetector_Response__fini(&data[i - 1]);
      }
      free(data);
      return false;
    }
  }
  array->data = data;
  array->size = size;
  array->capacity = size;
  return true;
}

void
chaptcar_interfaces__srv__FaceDetector_Response__Sequence__fini(chaptcar_interfaces__srv__FaceDetector_Response__Sequence * array)
{
  if (!array) {
    return;
  }
  if (array->data) {
    // ensure that data and capacity values are consistent
    assert(array->capacity > 0);
    // finalize all array elements
    for (size_t i = 0; i < array->capacity; ++i) {
      chaptcar_interfaces__srv__FaceDetector_Response__fini(&array->data[i]);
    }
    free(array->data);
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;
  } else {
    // ensure that data, size, and capacity values are consistent
    assert(0 == array->size);
    assert(0 == array->capacity);
  }
}

chaptcar_interfaces__srv__FaceDetector_Response__Sequence *
chaptcar_interfaces__srv__FaceDetector_Response__Sequence__create(size_t size)
{
  chaptcar_interfaces__srv__FaceDetector_Response__Sequence * array = (chaptcar_interfaces__srv__FaceDetector_Response__Sequence *)malloc(sizeof(chaptcar_interfaces__srv__FaceDetector_Response__Sequence));
  if (!array) {
    return NULL;
  }
  bool success = chaptcar_interfaces__srv__FaceDetector_Response__Sequence__init(array, size);
  if (!success) {
    free(array);
    return NULL;
  }
  return array;
}

void
chaptcar_interfaces__srv__FaceDetector_Response__Sequence__destroy(chaptcar_interfaces__srv__FaceDetector_Response__Sequence * array)
{
  if (array) {
    chaptcar_interfaces__srv__FaceDetector_Response__Sequence__fini(array);
  }
  free(array);
}

bool
chaptcar_interfaces__srv__FaceDetector_Response__Sequence__are_equal(const chaptcar_interfaces__srv__FaceDetector_Response__Sequence * lhs, const chaptcar_interfaces__srv__FaceDetector_Response__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!chaptcar_interfaces__srv__FaceDetector_Response__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
chaptcar_interfaces__srv__FaceDetector_Response__Sequence__copy(
  const chaptcar_interfaces__srv__FaceDetector_Response__Sequence * input,
  chaptcar_interfaces__srv__FaceDetector_Response__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(chaptcar_interfaces__srv__FaceDetector_Response);
    chaptcar_interfaces__srv__FaceDetector_Response * data =
      (chaptcar_interfaces__srv__FaceDetector_Response *)realloc(output->data, allocation_size);
    if (!data) {
      return false;
    }
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!chaptcar_interfaces__srv__FaceDetector_Response__init(&data[i])) {
        /* free currently allocated and return false */
        for (; i-- > output->capacity; ) {
          chaptcar_interfaces__srv__FaceDetector_Response__fini(&data[i]);
        }
        free(data);
        return false;
      }
    }
    output->data = data;
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!chaptcar_interfaces__srv__FaceDetector_Response__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
