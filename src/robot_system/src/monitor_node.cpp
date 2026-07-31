/**
 * monitor_node.cpp
 *
 * ROLE: Aggregator — collects raw sensor readings and publishes a higher-level
 *       health snapshot that other nodes (e.g. control_node) can react to.
 *
 * SUBSCRIBES:
 *   /temperature    (std_msgs/Float64)
 *   /battery_level  (std_msgs/Float64)
 *
 * PUBLISHES:
 *   /system_status  (robot_system/msg/SystemStatus) @ 1 Hz
 *
 * Thresholds:
 *   temperature  > 60 °C  → critical
 *   battery_level < 20 %  → critical
 */

#include <cstdio>
#include <string>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64.hpp>

#include "robot_system/msg/system_status.hpp"

class MonitorNode : public rclcpp::Node
{
public:
  // Thresholds (could be declared as ROS parameters for easy tuning)
  static constexpr double TEMP_CRITICAL_C    = 60.0;
  static constexpr double BATTERY_CRITICAL_P = 20.0;

  MonitorNode()
  : Node("monitor_node"),
    current_temperature_(0.0),
    current_battery_(100.0)
  {
    // ── Subscriptions ────────────────────────────────────────────────────────
    temp_sub_ = create_subscription<std_msgs::msg::Float64>(
      "/temperature", 10,
      [this](const std_msgs::msg::Float64::SharedPtr msg) {
        current_temperature_ = msg->data;
      });

    battery_sub_ = create_subscription<std_msgs::msg::Float64>(
      "/battery_level", 10,
      [this](const std_msgs::msg::Float64::SharedPtr msg) {
        current_battery_ = msg->data;
      });

    // ── Publisher ────────────────────────────────────────────────────────────
    status_pub_ = create_publisher<robot_system::msg::SystemStatus>("/system_status", 10);

    // ── Status publish timer @ 1 Hz ──────────────────────────────────────────
    status_timer_ = create_wall_timer(
      std::chrono::seconds(1),
      std::bind(&MonitorNode::publishStatus, this));

    RCLCPP_INFO(get_logger(),
      "MonitorNode ready. Subscribing to /temperature and /battery_level, "
      "publishing /system_status @ 1 Hz.");
  }

private:
  // ── Helpers ────────────────────────────────────────────────────────────────

  static std::string fmt(double value, const char * unit)
  {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f %s", value, unit);
    return buf;
  }

  // ── Timer callback ─────────────────────────────────────────────────────────

  void publishStatus()
  {
    const bool temp_critical    = current_temperature_  > TEMP_CRITICAL_C;
    const bool battery_critical = current_battery_      < BATTERY_CRITICAL_P;

    robot_system::msg::SystemStatus status;
    status.stamp         = this->now();
    status.temperature   = current_temperature_;
    status.battery_level = current_battery_;
    status.is_critical   = temp_critical || battery_critical;

    // Build a human-readable message
    if (temp_critical && battery_critical) {
      status.status_message =
        "CRITICAL: High temperature (" + fmt(current_temperature_, "°C") +
        ") AND low battery (" + fmt(current_battery_, "%)");
    } else if (temp_critical) {
      status.status_message =
        "WARNING: Temperature too high — " + fmt(current_temperature_, "°C");
    } else if (battery_critical) {
      status.status_message =
        "WARNING: Battery low — " + fmt(current_battery_, "%");
    } else {
      status.status_message = "OK";
    }

    status_pub_->publish(status);

    // Log with severity matching the criticality level
    if (status.is_critical) {
      RCLCPP_WARN(get_logger(),
        "[CRITICAL] Temp=%.1f°C  Battery=%.1f%%  | %s",
        current_temperature_, current_battery_, status.status_message.c_str());
    } else {
      RCLCPP_INFO(get_logger(),
        "[OK]       Temp=%.1f°C  Battery=%.1f%%",
        current_temperature_, current_battery_);
    }
  }

  // ── Members ────────────────────────────────────────────────────────────────

  double current_temperature_;
  double current_battery_;

  rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr temp_sub_;
  rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr battery_sub_;
  rclcpp::Publisher<robot_system::msg::SystemStatus>::SharedPtr status_pub_;
  rclcpp::TimerBase::SharedPtr status_timer_;
};

// ── main ─────────────────────────────────────────────────────────────────────

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<MonitorNode>());
  rclcpp::shutdown();
  return 0;
}
