#!/bin/bash
cd /workspaces/RMCS/rmcs_ws
source /opt/ros/jazzy/setup.bash
source install/setup.bash
echo "✅ Environment loaded successfully!"
echo "🚀 Launching armor_detector..."
ros2 launch armor_detector armor_detector.launch.py

