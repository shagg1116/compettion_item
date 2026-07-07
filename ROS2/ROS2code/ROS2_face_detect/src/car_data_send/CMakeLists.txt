cmake_minimum_required(VERSION 3.16)
project(car_data_send)

#强制使用C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(chaptcar_interfaces REQUIRED)
# 查找 libcurl，用来在 C++ 中发送 HTTP POST 请求。
find_package(CURL REQUIRED)
find_package(OpenCV REQUIRED COMPONENTS core highgui imgcodecs imgproc videoio)

include_directories(
  include
  ${OpenCV_INCLUDE_DIRS}
  )#包含include头文件目录

# 生成可执行文件 send_node，对应源码 src/send_node.cpp。
add_executable(car_data_send src/car_data_send.cpp)

# 声明这个节点依赖哪些 ROS2 包。
# 这样编译时会自动处理头文件、链接关系等。
ament_target_dependencies(car_data_send
  ament_index_cpp
  rclcpp
  std_msgs
  geometry_msgs
  nav_msgs
  sensor_msgs
  chaptcar_interfaces
)
# 链接 libcurl。
target_link_libraries(car_data_send
  CURL::libcurl
  ${OpenCV_LIBS}
)

install(TARGETS car_data_send DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY source     DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # uncomment the line when a copyright and license is not present in all source files
  #set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # uncomment the line when this package is not in a git repo
  #set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
