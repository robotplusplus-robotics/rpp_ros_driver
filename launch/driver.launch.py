from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution, PythonExpression
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    robot = LaunchConfiguration("robot")
    port = LaunchConfiguration("port")
    baud_rate = LaunchConfiguration("baud_rate")
    publish_odom = LaunchConfiguration("publish_odom")
    publish_odom_tf = LaunchConfiguration("publish_odom_tf")
    config = PathJoinSubstitution(
        [
            FindPackageShare("rpp_ros_driver"),
            "config",
            PythonExpression(["'", robot, ".yaml'"])
        ]
    )
    rpp_ros_driver_node = Node(
        package="rpp_ros_driver",
        executable="rpp_ros_driver_node",
        name="rpp_ros_driver",
        output="screen",
        parameters=[
            config,
            {
                "port": port,
                "baud_rate": baud_rate,
                "publish_odom": publish_odom,
                "publish_odom_tf": publish_odom_tf,
            },
        ],
    )
    return LaunchDescription(
        [
            DeclareLaunchArgument("robot", default_value="cr100", description="robot chassis type"),
            DeclareLaunchArgument("port", default_value="/dev/ttyS0"),
            DeclareLaunchArgument("baud_rate", default_value="230400"),
            DeclareLaunchArgument("publish_odom", default_value="true", description=""),
            DeclareLaunchArgument("publish_odom_tf", default_value="true", description=""),
            rpp_ros_driver_node,
        ]
    )
