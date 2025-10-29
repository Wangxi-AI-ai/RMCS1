#!/bin/zsh
cd /workspaces/RMCS/rmcs_ws
source /opt/ros/jazzy/setup.zsh
source install/setup.zsh
echo "✅ Environment loaded successfully!"
echo "🚀 Launching armor_detector..."
ros2 launch armor_detector armor_detector.launch.py
