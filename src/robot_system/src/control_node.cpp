/**
 * control_node.cpp
 *
 * ROLE: Supervisor — reacts to the high-level health status and takes
 *       corrective action by calling the /sensor/reset service.
 *
 * SUBSCRIBES:
 *   /system_status  (robot_system/msg/SystemStatus)
 *
 * SERVICES (client):
 *   /sensor/reset   (robot_system/srv/ResetSystem)
 *
 * Behaviour:
 *   • When is_critical == true  → calls /sensor/reset (once; ignores further
 *     critical messages until the current reset completes).
 *   • When is_critical == false → logs the healthy status.
 *
 * NOTE: wait_for_service() is called inside a subscriber callback here, which
 * is acceptable for a simple single-threaded example.  In production code you
 * would check service availability at startup (or use a MultiThreadedExecutor
 * so the service response does not block other callbacks).
 */

#include <string>

#include <rclcpp/rclcpp.hpp>

#include "robot_system/msg/system_status.hpp"
#include "robot_system/srv/reset_system.hpp"

class ControlNode : public rclcpp::Node
{
public:
  ControlNode()
  : Node("control_node"),
    reset_in_progress_(false)
  {
    // ── Subscription ─────────────────────────────────────────────────────────
    status_sub_ = create_subscription<robot_system::msg::SystemStatus>(
      "/system_status", 10,
      std::bind(&ControlNode::onSystemStatus, this, std::placeholders::_1));

    // ── Service client ────────────────────────────────────────────────────────
    reset_client_ = create_client<robot_system::srv::ResetSystem>("/sensor/reset");

    RCLCPP_INFO(get_logger(),
      "ControlNode ready. Watching /system_status and will call /sensor/reset "
      "when critical conditions are detected.");
  }

private:
  // ── Subscriber callback ────────────────────────────────────────────────────

  void onSystemStatus(const robot_system::msg::SystemStatus::SharedPtr msg)
  {
    if (!msg->is_critical) {
      RCLCPP_INFO(get_logger(),
        "System healthy — Temp=%.1f°C  Battery=%.1f%%",
        msg->temperature, msg->battery_level);
      return;
    }

    // ── Critical path ─────────────────────────────────────────────────────────
    RCLCPP_ERROR(get_logger(),
      "CRITICAL STATUS: %s", msg->status_message.c_str());

    if (reset_in_progress_) {
      RCLCPP_DEBUG(get_logger(), "Reset already in progress — skipping duplicate.");
      return;
    }

    callResetService("Auto-reset triggered by ControlNode: " + msg->status_message);
  }

  // ── Service call helper ───────────────────────────────────────────────────

  void callResetService(const std::string & reason)
  {
    // Guard: service not yet available (e.g. sensor_node still starting up)
    if (!reset_client_->wait_for_service(std::chrono::seconds(2))) {
      RCLCPP_ERROR(get_logger(),
        "Service /sensor/reset not available after 2 s — skipping reset.");
      return;
    }

    reset_in_progress_ = true;

    auto request    = std::make_shared<robot_system::srv::ResetSystem::Request>();
    request->reason = reason;

    RCLCPP_WARN(get_logger(), "Calling /sensor/reset …");

    // Async call with a result callback — does not block the spin thread.
    // In Jazzy the client tracks the request internally; we don't need to store
    // the returned SharedFutureAndRequestId (it has no default constructor).
    (void)reset_client_->async_send_request(
      request,
      [this](rclcpp::Client<robot_system::srv::ResetSystem>::SharedFuture future)
      {
        const auto response = future.get();
        if (response->success) {
          RCLCPP_INFO(get_logger(), "Reset successful: %s", response->message.c_str());
        } else {
          RCLCPP_ERROR(get_logger(), "Reset failed: %s",    response->message.c_str());
        }
        reset_in_progress_ = false;
      });
  }

  // ── Members ────────────────────────────────────────────────────────────────

  bool reset_in_progress_;

  rclcpp::Subscription<robot_system::msg::SystemStatus>::SharedPtr status_sub_;
  rclcpp::Client<robot_system::srv::ResetSystem>::SharedPtr reset_client_;
};

// ── main ─────────────────────────────────────────────────────────────────────

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ControlNode>());
  rclcpp::shutdown();
  return 0;
}
