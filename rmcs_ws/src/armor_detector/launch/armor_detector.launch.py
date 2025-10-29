import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    # 获取包的路径
    pkg_armor_detector = get_package_share_directory('armor_detector')
    
    # 配置文件路径
    config_file = os.path.join(
        pkg_armor_detector,
        'config',
        'armor_detector_params.yaml'
    )
    
    # 声明启动参数
    use_sim_time_arg = DeclareLaunchArgument(
        'use_sim_time',
        default_value='false',
        description='Use simulation (Gazebo) clock if true'
    )
    
    # Armor Detector节点
    armor_detector_node = Node(
        package='armor_detector',
        executable='armor_detector_node',
        name='armor_detector',
        output='screen',
        parameters=[config_file],
        emulate_tty=True,
    )
    
    return LaunchDescription([
        use_sim_time_arg,
        armor_detector_node,
    ])

