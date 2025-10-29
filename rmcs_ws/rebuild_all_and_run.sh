#!/bin/bash
# 完整重新编译所有依赖包和运行脚本

echo "╔══════════════════════════════════════════════════════════════╗"
echo "║    装甲板检测项目 - 完整重新编译（包含所有依赖）            ║"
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
    exit 1
fi

echo "✅ 源码目录存在"
echo ""

echo "🧹 清理所有旧的编译文件..."
rm -rf build install log
echo "✅ 清理完成"
echo ""

echo "📦 开始完整编译（包含所有依赖包）..."
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo ""
echo "步骤 1/4: 编译 hikcamera..."
colcon build --packages-select hikcamera

echo ""
echo "步骤 2/4: 编译 rmcs_executor..."
colcon build --packages-select rmcs_executor

echo ""
echo "步骤 3/4: 编译 cv_bridge..."
colcon build --packages-select cv_bridge

echo ""
echo "步骤 4/4: 编译 armor_detector..."
colcon build --packages-select armor_detector --cmake-args -DCMAKE_BUILD_TYPE=Release

if [ $? -eq 0 ]; then
    echo ""
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "✅ 所有包编译成功！"
    echo ""
    echo "🚀 现在启动 armor_detector..."
    echo ""
    
    # Source环境并运行
    source /opt/ros/jazzy/setup.bash 2>/dev/null
    source install/setup.bash 2>/dev/null
    
    echo "✅ Environment loaded successfully!"
    echo "🚀 Launching armor_detector..."
    echo ""
    
    ros2 launch armor_detector armor_detector.launch.py
else
    echo ""
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "❌ 编译失败，请检查错误信息"
    exit 1
fi
