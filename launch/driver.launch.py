from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution, PythonExpression
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    robot = LaunchConfiguration("robot")
    config = PathJoinSubstitution(
        [
            FindPackageShare("rpp_ros_driver"),
            "config",
            PythonExpression(["'", robot, ".yaml'"]),
        ]
    )
    rpp_ros_driver_node = Node(
        package="rpp_ros_driver",
        executable="rpp_ros_driver_node",
        name="rpp_ros_driver",
        output="screen",
        parameters=[config],
    )
    return LaunchDescription(
        [
            DeclareLaunchArgument("robot", default_value="cr100", description="robot chassis type"),  # 默认机器人型号
            rpp_ros_driver_node,
        ]
    )
