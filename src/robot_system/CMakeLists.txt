cmake_minimum_required(VERSION 3.8)
project(robot_system)

# Require C++17
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ─── Dependencies ────────────────────────────────────────────────────────────

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(builtin_interfaces REQUIRED)
find_package(rosidl_default_generators REQUIRED)

# ─── Generate custom message and service types ───────────────────────────────

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/SystemStatus.msg"
  "srv/ResetSystem.srv"
  DEPENDENCIES builtin_interfaces std_msgs
)

ament_export_dependencies(rosidl_default_runtime)

# ─── Executables ─────────────────────────────────────────────────────────────

add_executable(sensor_node  src/sensor_node.cpp)
add_executable(monitor_node src/monitor_node.cpp)
add_executable(control_node src/control_node.cpp)

ament_target_dependencies(sensor_node  rclcpp std_msgs)
ament_target_dependencies(monitor_node rclcpp std_msgs)
ament_target_dependencies(control_node rclcpp std_msgs)

# Link the generated interface types (msg + srv) to every executable
rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")
target_link_libraries(sensor_node  "${cpp_typesupport_target}")
target_link_libraries(monitor_node "${cpp_typesupport_target}")
target_link_libraries(control_node "${cpp_typesupport_target}")

# ─── Install ─────────────────────────────────────────────────────────────────

install(TARGETS sensor_node monitor_node control_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

# ─── Tests ───────────────────────────────────────────────────────────────────

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
