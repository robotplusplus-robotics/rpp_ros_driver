
#include <rclcpp/rclcpp.hpp>
#include "rpp_ros_driver/rpp_ros_driver.h"

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto driver = std::make_shared<rpp::RPPRosDriver>();
    rclcpp::spin(driver);
    rclcpp::shutdown();
    return 0;
}