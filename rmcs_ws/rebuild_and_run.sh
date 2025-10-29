#!/bin/bash
# 一键重新编译和运行脚本

echo "╔══════════════════════════════════════════════════════════════╗"
echo "║    装甲板检测项目 - 自动重新编译和运行                      ║"
echo "╚══════════════════════════════════════════════════════════════╝"
echo ""

# 获取脚本所在目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

echo "📂 工作空间：$SCRIPT_DIR"
echo ""

# 检查源码是否存在
if [ ! -d "src/armor_detector" ]; then
    echo "❌ 错误：找不到 src/armor_detector 目录"
    echo "请确保在正确的工作空间目录下运行此脚本"
    exit 1
fi

echo "✅ 源码目录存在"
echo ""

echo "🧹 清理旧的编译文件..."
rm -rf build/armor_detector install/armor_detector log
echo "✅ 清理完成"
echo ""

echo "📦 开始编译 armor_detector..."
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
colcon build --packages-select armor_detector --cmake-args -DCMAKE_BUILD_TYPE=Release

if [ $? -eq 0 ]; then
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "✅ 编译成功！"
    echo ""
    echo "🚀 现在启动 armor_detector..."
    echo ""
    
    # Source环境并运行
    source /opt/ros/jazzy/setup.bash 2>/dev/null
    source install/setup.bash 2>/dev/null
    
    ros2 launch armor_detector armor_detector.launch.py
else
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "❌ 编译失败，请检查错误信息"
    exit 1
fi
