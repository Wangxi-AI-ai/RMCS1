#!/bin/bash

# 设置 ROS2 环境
. /opt/ros/humble/setup.bash
. install/setup.bash

# 检查包是否可以找到
echo "检查 armor_detector 包..."
ros2 pkg list | grep armor_detector

echo ""
echo "检查可执行文件..."
ros2 pkg executables armor_detector

echo ""
echo "尝试启动 armor_detector..."
ros2 launch armor_detector armor_detector.launch.py