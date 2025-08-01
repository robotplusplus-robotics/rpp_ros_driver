#include <ros/ros.h>
#include "rpp_ros_driver/rpp_ros_driver.h"

std::shared_ptr<rpp::RPPRosDriver> driver = nullptr;

int main(int argc, char **argv)
{
    ros::init(argc, argv, "rpp_ros_driver");
    ros::NodeHandle nh;
    ros::NodeHandle private_nh("~");

    try
    {
        driver = std::make_shared<rpp::RPPRosDriver>(nh, private_nh);
    }
    catch (const std::exception &e)
    {
        ROS_ERROR("Failed to construct RobusterDriver object: %s", e.what());
    }

    ros::spin();
    return 0;
}