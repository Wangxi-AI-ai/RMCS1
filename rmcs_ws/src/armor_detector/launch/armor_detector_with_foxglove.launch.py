#!/usr/bin/env python3
"""
装甲板检测 + Foxglove Bridge 联合启动文件
同时启动装甲板检测节点和Foxglove Bridge，方便在Windows上使用Foxglove Studio可视化
"""

import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, LogInfo
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    # 获取配置文件路径
    armor_detector_dir = get_package_share_directory('armor_detector')
    config_file = os.path.join(armor_detector_dir, 'config', 'armor_detector_params.yaml')

    # Launch 参数
    port_arg = DeclareLaunchArgument(
        'port',
        default_value='8765',
        description='Foxglove Bridge WebSocket port'
    )

    address_arg = DeclareLaunchArgument(
        'address',
        default_value='0.0.0.0',
        description='Foxglove Bridge bind address (0.0.0.0 allows Windows to connect)'
    )

    # 装甲板检测节点
    armor_detector_node = Node(
        package='armor_detector',
        executable='armor_detector_node',
        name='armor_detector',
        output='screen',
        parameters=[config_file],
        emulate_tty=True,
    )

    # Foxglove Bridge 节点
    foxglove_bridge_node = Node(
        package='foxglove_bridge',
        executable='foxglove_bridge',
        name='foxglove_bridge',
        output='screen',
        parameters=[
            {
                'port': LaunchConfiguration('port'),
                'address': LaunchConfiguration('address'),
                'tls': False,
                'certfile': '',
                'keyfile': '',
                'topic_whitelist': ['.*'],  # 发布所有话题
                'service_whitelist': ['.*'],
                'param_whitelist': ['.*'],
                'send_buffer_limit': 10000000,
                'use_compression': False,
                'capabilities': ['clientPublish', 'parameters', 'parametersSubscribe', 'services', 'connectionGraph'],
            }
        ],
        emulate_tty=True,
    )

    # 启动信息
    log_info = LogInfo(
        msg=[
            '\n',
            '╔══════════════════════════════════════════════════════════════════════╗\n',
            '║        🦊 Armor Detector with Foxglove Visualization           ║\n',
            '╚══════════════════════════════════════════════════════════════════════╝\n',
            '\n',
            '✅ 装甲板检测节点已启动\n',
            '✅ Foxglove Bridge 已启动\n',
            '\n',
            '📡 WebSocket URL: ws://localhost:', LaunchConfiguration('port'), '\n',
            '   或使用 WSL2 IP: ws://<WSL2_IP>:', LaunchConfiguration('port'), '\n',
            '\n',
            '🔍 获取 WSL2 IP:\n',
            '   hostname -I | awk \'{print $1}\'\n',
            '\n',
            '📺 在 Windows Foxglove Studio 中:\n',
            '   1. Open connection → Rosbridge\n',
            '   2. 输入 WebSocket URL\n',
            '   3. 添加 Image 面板查看话题:\n',
            '      - /camera/image_raw (原始图像)\n',
            '      - /armor_detector/detection_image (检测结果)\n',
            '\n',
            '━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n'
        ]
    )

    return LaunchDescription([
        port_arg,
        address_arg,
        log_info,
        armor_detector_node,
        foxglove_bridge_node,
    ])

