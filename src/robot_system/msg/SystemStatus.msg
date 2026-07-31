# Aggregated snapshot of robot sensor readings.
# Published by monitor_node on /system_status.

builtin_interfaces/Time stamp   # ROS time of this snapshot
float64 temperature              # Celsius
float64 battery_level            # Percent (0–100)
bool    is_critical              # True when any threshold is exceeded
string  status_message           # Human-readable description
