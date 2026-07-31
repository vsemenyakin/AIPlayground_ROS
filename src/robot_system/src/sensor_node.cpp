/**
 * sensor_node.cpp
 *
 * ROLE: Data source — simulates a robot with a rising temperature and a
 *       draining battery.
 *
 * PUBLISHES:
 *   /temperature    (std_msgs/Float64)  @ 2 Hz   – °C, starts at 20, +0.5 / tick
 *   /battery_level  (std_msgs/Float64)  @ 1 Hz   – %, starts at 100, −1 / tick
 *
 * SERVICES (server):
 *   /sensor/reset   (robot_system/srv/ResetSystem)
 *       → resets both values back to their initial state
 *
 * The control_node calls /sensor/reset automatically whenever the monitor
 * reports a critical status.
 */

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64.hpp>

#include "robot_system/srv/reset_system.hpp"

class SensorNode : public rclcpp::Node
{
public:
  SensorNode()
  : Node("sensor_node"),
    temperature_(20.0),
    battery_level_(100.0)
  {
    // ── Publishers ──────────────────────────────────────────────────────────
    temp_pub_    = create_publisher<std_msgs::msg::Float64>("/temperature",   10);
    battery_pub_ = create_publisher<std_msgs::msg::Float64>("/battery_level", 10);

    // ── Service server ───────────────────────────────────────────────────────
    reset_srv_ = create_service<robot_system::srv::ResetSystem>(
      "/sensor/reset",
      [this](
        const std::shared_ptr<robot_system::srv::ResetSystem::Request>  req,
        std::shared_ptr<robot_system::srv::ResetSystem::Response>       res)
      {
        handleReset(req, res);
      });

    // ── Timers ───────────────────────────────────────────────────────────────
    temp_timer_ = create_wall_timer(
      std::chrono::milliseconds(500),                 // 2 Hz
      std::bind(&SensorNode::publishTemperature, this));

    battery_timer_ = create_wall_timer(
      std::chrono::seconds(1),                        // 1 Hz
      std::bind(&SensorNode::publishBattery, this));

    RCLCPP_INFO(get_logger(),
      "SensorNode ready. Publishing /temperature @ 2 Hz, /battery_level @ 1 Hz.");
    RCLCPP_INFO(get_logger(),
      "Service /sensor/reset is available.");
  }

private:
  // ── Callbacks ──────────────────────────────────────────────────────────────

  void publishTemperature()
  {
    temperature_ += 0.5;                    // heat up 0.5 °C every 500 ms
    std_msgs::msg::Float64 msg;
    msg.data = temperature_;
    temp_pub_->publish(msg);
    RCLCPP_DEBUG(get_logger(), "Temperature published: %.1f °C", temperature_);
  }

  void publishBattery()
  {
    battery_level_ = std::max(0.0, battery_level_ - 1.0);  // drain 1 % / s
    std_msgs::msg::Float64 msg;
    msg.data = battery_level_;
    battery_pub_->publish(msg);
    RCLCPP_DEBUG(get_logger(), "Battery published: %.1f %%", battery_level_);
  }

  void handleReset(
    const std::shared_ptr<robot_system::srv::ResetSystem::Request>  request,
    std::shared_ptr<robot_system::srv::ResetSystem::Response>       response)
  {
    RCLCPP_WARN(get_logger(), "Reset requested — reason: \"%s\"",
      request->reason.c_str());

    temperature_  = 20.0;
    battery_level_ = 100.0;

    response->success = true;
    response->message = "Sensor values reset to initial state (temp=20°C, battery=100%).";

    RCLCPP_INFO(get_logger(), "Sensors reset successfully.");
  }

  // ── Members ────────────────────────────────────────────────────────────────

  double temperature_;
  double battery_level_;

  rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr temp_pub_;
  rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr battery_pub_;

  rclcpp::Service<robot_system::srv::ResetSystem>::SharedPtr reset_srv_;

  rclcpp::TimerBase::SharedPtr temp_timer_;
  rclcpp::TimerBase::SharedPtr battery_timer_;
};

// ── main ─────────────────────────────────────────────────────────────────────

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SensorNode>());
  rclcpp::shutdown();
  return 0;
}
