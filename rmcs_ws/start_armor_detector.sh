#!/bin/bash

# 正确设置 ROS2 环境并启动 armor_detector
echo "Setting up ROS2 environment..."

# 使用点号而不是 source 命令
. /opt/ros/humble/setup.bash
. install/setup.bash

echo "Starting armor_detector..."
ros2 launch armor_detector armor_detector.launch.py