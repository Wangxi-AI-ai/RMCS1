#!/bin/bash

# 自动化脚本：在 Linux 上启动 armor_detector 并启动 Foxglove Bridge
# 让 Windows 上的 Foxglove 可以连接查看图像数据
# 使用方法：运行 chmod +x run_with_foxglove.sh && ./run_with_foxglove.sh

set -e

# 配置 ROS 2 环境
source /opt/ros/humble/setup.bash
# 如果有自定义工作空间，加载它
if [ -f "/workspaces/RMCS/rmcs_ws/install/setup.bash" ]; then
    source /workspaces/RMCS/rmcs_ws/install/setup.bash
fi

# 设置网络访问（确保 Windows 可以访问）
# 建议在防火墙中开放 WebSocket 默认端口（例如 8765）
ROS_DOMAIN_ID=0
export ROS_DOMAIN_ID

# 启动 armor_detector 节点
echo "启动 armor_detector..."
ros2 launch armor_detector armor_detector.launch.py &

# 等待节点启动稳定
sleep 3

# 启动 Foxglove Bridge（此处替换为实际的 launch 文件名）
# 假设 launch 文件位于 foxglove_bridge 包中，文件名需要根据实际情况修改
BRIDGE_PKG="foxglove_bridge"
BRIDGE_LAUNCH_FILE="foxglove_bridge_launch.xml"

echo "启动 Foxglove Bridge..."
ros2 launch ${BRIDGE_PKG} ${BRIDGE_LAUNCH_FILE} \
    host:=0.0.0.0 port:=8765 &

echo "系统已启动，请在 Windows 上的 Foxglove 连接 Linux 的 IP:8765 查看图像数据"
echo "按 Ctrl+C 停止所有节点"

# 保持运行直到用户终止
wait
