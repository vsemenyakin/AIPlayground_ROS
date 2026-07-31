# Robot System — AI Agent Instructions

ROS2 C++ example workspace demonstrating topics, custom messages, services, and multi-node communication. Single package: `robot_system`.

## Build & Run

All commands run from the workspace root (`~/ros2_example_ws`) inside WSL.

```bash
# Build
colcon build --packages-select robot_system

# Source (required before ros2 commands)
source install/setup.bash

# Launch all three nodes
ros2 launch robot_system robot_system.launch.py

# Run nodes individually
ros2 run robot_system sensor_node
ros2 run robot_system monitor_node
ros2 run robot_system control_node

# Lint tests (ament_lint_auto)
colcon test --packages-select robot_system
colcon test-result --verbose
```

After editing `.msg` or `.srv` files, always rebuild — generated headers live in `build/` and `install/`.

## Architecture

Three nodes, one package:

| Node | Role | Publishes | Subscribes | Service |
|------|------|-----------|------------|---------|
| `sensor_node` | Data source (simulated) | `/temperature` (Float64, 2 Hz), `/battery_level` (Float64, 1 Hz) | — | `/sensor/reset` (server) |
| `monitor_node` | Aggregator | `/system_status` (SystemStatus, 1 Hz) | `/temperature`, `/battery_level` | — |
| `control_node` | Supervisor | — | `/system_status` | `/sensor/reset` (client) |

**Data flow:** `sensor_node` → raw values → `monitor_node` → aggregated status → `control_node` → async reset call → `sensor_node`.

**Critical thresholds (in `monitor_node`):** temperature > 60 °C or battery < 20 % sets `is_critical = true`.

## Custom Interfaces

Defined in `src/robot_system/msg/` and `src/robot_system/srv/`. Include them as:

```cpp
#include "robot_system/msg/system_status.hpp"   // SystemStatus.msg
#include "robot_system/srv/reset_system.hpp"    // ResetSystem.srv
```

Link via `rosidl_get_typesupport_target()` in CMakeLists.txt (already wired for all three executables). Every new executable that uses these interfaces needs the same `target_link_libraries` call.

## Code Conventions

- **One `.cpp` file per node** — no separate headers; all logic in one file.
- **Class inherits `rclcpp::Node`** — constructor wires publishers, subscribers, services, and timers; no `init()` method pattern.
- **Member variables**: `snake_case_` with trailing underscore.
- **Methods**: `camelCase` (e.g., `publishTemperature`, `onSystemStatus`).
- **Callbacks**: lambdas for simple subscriptions, `std::bind` for timer callbacks.
- **Async service calls** (`async_send_request`) — do not block spin thread. Use `reset_in_progress_` style guard to prevent duplicate calls.
- **Logging levels**: `DEBUG` for per-tick data, `INFO` for state transitions, `WARN` for recoverable issues, `ERROR` for failures.
- **Thresholds**: declared as `static constexpr` class members (not magic numbers).
- **C++ standard**: C++17 (`set(CMAKE_CXX_STANDARD 17)`).

## CMakeLists.txt Pattern

When adding a new node:
1. `add_executable(new_node src/new_node.cpp)`
2. `ament_target_dependencies(new_node rclcpp std_msgs)` (add other deps as needed)
3. `target_link_libraries(new_node "${cpp_typesupport_target}")` if it uses custom msg/srv
4. Add to `install(TARGETS …)`

When adding a new message or service:
1. Create the file in `msg/` or `srv/`
2. Add it to `rosidl_generate_interfaces(…)` in CMakeLists.txt
3. Rebuild — generated headers appear under `install/robot_system/include/`

## Common Pitfalls

- **`wait_for_service()` inside a subscriber callback** is acceptable for single-threaded examples but blocks other callbacks. For production code, use `MultiThreadedExecutor` or check availability at startup.
- **Do not call `spin()` inside a callback** — this causes deadlock with the default single-threaded executor.
- **Custom interface headers use snake_case filenames** regardless of the `.msg`/`.srv` CamelCase name (e.g., `SystemStatus.msg` → `system_status.hpp`).
- **Always `source install/setup.bash`** after every build, especially when interface definitions change.
- **WSL path**: the workspace lives at `/home/semen/ros2_example_ws` inside WSL. Use the `wsl` terminal, not PowerShell, for all ROS2 commands.
