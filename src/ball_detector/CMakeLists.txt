cmake_minimum_required(VERSION 3.8)
project(ball_detector)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

################################################################
# Find required dependencies
find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(rclpy REQUIRED)
find_package(image_transport REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(std_srvs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(OpenCV 4.5.4 REQUIRED)
find_package(kicker_interfaces REQUIRED)
find_package(aruco_opencv REQUIRED)
find_package(aruco REQUIRED)
################################################################
# Build target definition
add_library(ball_detector_hsv SHARED src/ball_detector_hsv.cpp src/ball.cpp)
add_library(ads_bridge SHARED src/ads_bridge_node.cpp)

################################################################
# Additional dependencies Ball detector
include_directories(
  ${OpenCV_INCLUDE_DIRS}
)
ament_target_dependencies(
        ball_detector_hsv
        "rclcpp"
        "rclcpp_components"
        "image_transport"
        "cv_bridge"
        "std_srvs"
        "std_msgs"
        "sensor_msgs"
        "geometry_msgs"
        "OpenCV"
        "kicker_interfaces"
        "aruco_opencv"
        "aruco"
)
target_link_libraries(ball_detector_hsv
  box2d
)
target_link_directories(ball_detector_hsv PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/../non_ros_dependencies/box2d/build/src/"
)
target_include_directories(ball_detector_hsv PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/../non_ros_dependencies/box2d/include/"
)

rclcpp_components_register_nodes(ball_detector_hsv
        "ball_detector::BallDetectorHSVNode"
)

################################################################
# Additional dependencies Ads Bridge
target_link_libraries(ads_bridge
  AdsLib
)
target_link_directories(ads_bridge PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/../non_ros_dependencies/ADS/build"
)
target_include_directories(ads_bridge PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/../non_ros_dependencies/ADS/AdsLib"
)
rclcpp_components_register_nodes(ads_bridge
        "ads_bridge::ADSBridgeNode"
)
ament_target_dependencies(ads_bridge
        "rclcpp"
        "rclcpp_components"
        "std_msgs"
)

################################################################
# Testing script, created by colcon. Ignore for now
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

################################################################
# Define install directories
install(TARGETS ball_detector_hsv
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin
)
install(TARGETS ads_bridge
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin
)
install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}/
)

################################################################
# Colcon related export definitions
ament_export_libraries(ball_detector)
ament_export_libraries(ads_bridge)
ament_package()
