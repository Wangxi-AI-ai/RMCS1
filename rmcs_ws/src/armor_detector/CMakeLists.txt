cmake_minimum_required(VERSION 3.8)
project(armor_detector)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake_auto REQUIRED)
find_package(OpenCV 4 REQUIRED)
find_package(Eigen3 REQUIRED)

ament_auto_find_build_dependencies()

# Include directories
include_directories(
  include
  ${OpenCV_INCLUDE_DIRS}
  ${EIGEN3_INCLUDE_DIRS}
)

# Create library with all source files (except main)
ament_auto_add_library(${PROJECT_NAME} SHARED
  src/armor_detector.cpp
  src/kalman_filter.cpp
)

target_link_libraries(${PROJECT_NAME}
  ${OpenCV_LIBS}
  Eigen3::Eigen
)

# Create executable
add_executable(armor_detector_node
  src/armor_detector_main.cpp
  src/armor_detector.cpp
  src/armor_detector_node.cpp
  src/kalman_filter.cpp
)

ament_target_dependencies(armor_detector_node
  rclcpp
  std_msgs
  sensor_msgs
  geometry_msgs
  visualization_msgs
  cv_bridge
  hikcamera
  rmcs_executor
)

target_link_libraries(armor_detector_node
  ${OpenCV_LIBS}
  Eigen3::Eigen
)

# Install executable
install(TARGETS armor_detector_node
  DESTINATION lib/${PROJECT_NAME}
)

# Install launch and config files
install(DIRECTORY launch config
  DESTINATION share/${PROJECT_NAME}
  OPTIONAL
)

# Export plugin description
pluginlib_export_plugin_description_file(rmcs_executor plugins.xml)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # following line skips linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
