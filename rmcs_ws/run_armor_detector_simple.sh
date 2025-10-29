#!/bin/bash
# 简单的运行脚本 - 在新的干净shell中运行

bash -c "
cd /workspaces/RMCS/rmcs_ws
source /opt/ros/jazzy/setup.bash
source install/setup.bash
echo '✅ Environment loaded successfully!'
echo '🚀 Launching armor_detector...'
echo ''
ros2 launch armor_detector armor_detector.launch.py
"

