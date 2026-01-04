cmake_minimum_required(VERSION 3.8)
project(urban_perception_ros LANGUAGES CXX CUDA) # CUDA 필수!

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 1. 의존성 찾기 (cuda_runtime 없음! CUDA만 있음)
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(image_transport REQUIRED)
find_package(OpenCV REQUIRED)
find_package(CUDA REQUIRED) # <--- 여기 확인!

# 2. TensorRT 경로 설정
set(TENSORRT_ROOT /usr/src/tensorrt)
find_library(NVINFER NAMES nvinfer PATHS ${TENSORRT_ROOT}/lib /usr/lib/aarch64-linux-gnu)
find_library(NVINFER_PLUGIN NAMES nvinfer_plugin PATHS ${TENSORRT_ROOT}/lib /usr/lib/aarch64-linux-gnu)

# 3. Include 경로
include_directories(
  include
  ${OpenCV_INCLUDE_DIRS}
  ${CUDA_INCLUDE_DIRS}
  /usr/include/aarch64-linux-gnu
)

# 4. 실행 파일 빌드
add_executable(yolo_node
  src/yolo_node.cpp
  src/Yolov5Detector.cpp
  src/preprocess.cu
)

# 5. 라이브러리 링크
target_link_libraries(yolo_node
  ${OpenCV_LIBS}
  ${NVINFER}
  ${NVINFER_PLUGIN}
  cudart
)

ament_target_dependencies(yolo_node
  rclcpp
  sensor_msgs
  std_msgs
  cv_bridge
  image_transport
)

install(TARGETS yolo_node
  DESTINATION lib/${PROJECT_NAME})

install(DIRECTORY include/
  DESTINATION include/)

ament_package()