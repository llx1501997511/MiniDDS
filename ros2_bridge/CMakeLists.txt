cmake_minimum_required(VERSION 3.16)
project(minidds_ros2_bridge LANGUAGES CXX)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rcl_interfaces REQUIRED)
find_package(Protobuf REQUIRED)

get_filename_component(MINIDDS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
protobuf_generate_cpp(WIRE_SRCS WIRE_HDRS "${MINIDDS_ROOT}/proto/message.proto")

add_executable(bridge_node src/bridge_node.cpp)
target_compile_features(bridge_node PRIVATE cxx_std_17)
target_link_libraries(bridge_node minidds_input)


ament_target_dependencies(bridge_node rclcpp std_msgs rcl_interfaces)
install(TARGETS bridge_node DESTINATION lib/${PROJECT_NAME})

add_library(minidds_input STATIC
    src/minidds_receiver.cpp "${MINIDDS_ROOT}/src/Codec.cc"
    ${WIRE_SRCS} ${WIRE_HDRS})
target_compile_features(minidds_input PUBLIC cxx_std_17)
target_include_directories(minidds_input PUBLIC src "${CMAKE_CURRENT_BINARY_DIR}"
    "${MINIDDS_ROOT}/include")
target_link_libraries(minidds_input PUBLIC protobuf::libprotobuf)


install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})
ament_package()
