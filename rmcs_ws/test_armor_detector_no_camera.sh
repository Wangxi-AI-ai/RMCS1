#!/bin/bash

echo "=== 测试 armor_detector 包的基本功能 ==="

# 设置 ROS2 环境
. /opt/ros/humble/setup.bash
. install/setup.bash

echo ""
echo "1. 检查包是否可以找到..."
ros2 pkg list | grep armor_detector

echo ""
echo "2. 检查可执行文件..."
ros2 pkg executables armor_detector

echo ""
echo "3. 检查节点信息..."
ros2 node info armor_detector 2>/dev/null || echo "节点未运行（正常，因为我们还没有启动它）"

echo ""
echo "4. 检查话题..."
ros2 topic list 2>/dev/null || echo "没有活动的话题（正常，因为没有运行的节点）"

echo ""
echo "5. 尝试启动节点（预期会因相机初始化失败而退出，但这证明构建和启动文件是正确的）..."
echo "   如果看到相机初始化失败的错误，这是正常的，因为没有连接实际相机设备"
echo ""

# 启动节点并捕获输出
timeout 5s ros2 launch armor_detector armor_detector.launch.py 2>&1 | head -20

echo ""
echo "=== 测试完成 ==="
echo "如果看到 'Initializing Armor Detector Node...' 和相机初始化失败的错误，说明构建和启动文件工作正常"