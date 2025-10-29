#!/bin/bash
# 自动检测路径的运行脚本

# 获取脚本所在目录（工作空间路径）
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "📂 工作空间路径: $SCRIPT_DIR"
echo ""

# 在新的shell中运行
bash -c "
cd '$SCRIPT_DIR'
source /opt/ros/jazzy/setup.bash 2>/dev/null
source install/setup.bash 2>/dev/null
echo '✅ Environment loaded successfully!'
echo '🚀 Launching armor_detector...'
echo ''
ros2 launch armor_detector armor_detector.launch.py
"
