"""
robot_system.launch.py

Launches all three nodes in a single process group.
Each node's stdout/stderr is printed to the terminal.
"""

from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description() -> LaunchDescription:
    sensor_node = Node(
        package="robot_system",
        executable="sensor_node",
        name="sensor_node",
        output="screen",
        emulate_tty=True,           # preserves coloured log output
    )

    monitor_node = Node(
        package="robot_system",
        executable="monitor_node",
        name="monitor_node",
        output="screen",
        emulate_tty=True,
    )

    control_node = Node(
        package="robot_system",
        executable="control_node",
        name="control_node",
        output="screen",
        emulate_tty=True,
    )

    return LaunchDescription([sensor_node, monitor_node, control_node])
