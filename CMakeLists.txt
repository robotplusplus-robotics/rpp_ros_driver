cmake_minimum_required(VERSION 3.0.2)
project(rpp_ros_driver)


# find dependencies
find_package(Boost REQUIRED COMPONENTS system)
find_package(rpp_driver REQUIRED)

# find dependencies
find_package(catkin REQUIRED COMPONENTS
  roscpp
  tf
  nav_msgs
  geometry_msgs
  std_msgs
  rpp_msgs
)

catkin_package(
  INCLUDE_DIRS include
  LIBRARIES ${PROJECT_NAME}
  CATKIN_DEPENDS roscpp tf nav_msgs geometry_msgs std_msgs rpp_msgs
)

include_directories(
  include
  ${catkin_INCLUDE_DIRS}
)


add_executable(rpp_ros_driver_node 
  src/rpp_ros_driver.cpp
  src/main.cpp
)

target_link_libraries(rpp_ros_driver_node
  ${catkin_LIBRARIES}
  rpp_driver 
)


install(TARGETS rpp_ros_driver_node
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

install(DIRECTORY
  launch
  config
  DESTINATION share/${PROJECT_NAME}
)


install(DIRECTORY launch config
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}
)