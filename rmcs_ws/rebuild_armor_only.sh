#!/bin/bash
# 只重新编译 armor_detector

echo "📦 重新编译 armor_detector..."

# 获取脚本所在目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# 清理 armor_detector 的编译文件
rm -rf build/armor_detector

# 重新编译
colcon build --packages-select armor_detector --cmake-args -DCMAKE_BUILD_TYPE=Release

if [ $? -eq 0 ]; then
    echo ""
    echo "✅ 编译成功！"
    echo ""
    echo "🚀 现在启动..."
    
    source /opt/ros/jazzy/setup.bash 2>/dev/null
    source install/setup.bash 2>/dev/null
    
    ros2 launch armor_detector armor_detector.launch.py
else
    echo "❌ 编译失败"
    exit 1
fi
