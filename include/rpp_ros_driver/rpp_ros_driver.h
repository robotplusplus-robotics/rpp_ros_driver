#ifndef __H_RPP_ROS_DRIVER_H__
#define __H_RPP_ROS_DRIVER_H__

#include <string>
#include <ros/ros.h>
#include <tf/transform_broadcaster.h>
#include <geometry_msgs/Twist.h>
#include <nav_msgs/Odometry.h>
#include <rpp_msgs/DeviceState.h>
#include <rpp_msgs/LightState.h>
#include <rpp_msgs/BatteryState.h>
#include <rpp_msgs/ErrorState.h>
#include <rpp_msgs/MotorState.h>
#include <rpp_msgs/SetDevice.h>
#include <rpp_msgs/SetErrorMask.h>
#include <rpp_msgs/SetLight.h>

#include "rpp_driver/rpp_driver.h"

// clang-format off
const double odom_pose_covariance[36] = 
    {1e-3, 0, 0, 0, 0, 0,
    0, 1e-3, 0, 0, 0, 0,
    0, 0, 1e6, 0, 0, 0,
    0, 0, 0, 1e6, 0, 0,
    0, 0, 0, 0, 1e6, 0,
    0, 0, 0, 0, 0, 1e3};

const double odom_pose_covariance2[36] = 
    {1e-9, 0, 0, 0, 0, 0,
    0, 1e-3, 1e-9, 0, 0, 0,
    0, 0, 1e6, 0, 0, 0,
    0, 0, 0, 1e6, 0, 0,
    0, 0, 0, 0, 1e6, 0,
    0, 0, 0, 0, 0, 1e-9};

const double odom_twist_covariance[36] = 
    {1e-3, 0, 0, 0, 0, 0,
    0, 1e-3, 0, 0, 0, 0,
    0, 0, 1e6, 0, 0, 0,
    0, 0, 0, 1e6, 0, 0,
    0, 0, 0, 0, 1e6, 0,
    0, 0, 0, 0, 0, 1e3};

const double odom_twist_covariance2[36] = 
    {1e-9, 0, 0, 0, 0, 0,
    0, 1e-3, 1e-9, 0, 0, 0,
    0, 0, 1e6, 0, 0, 0,
    0, 0, 0, 1e6, 0, 0,
    0, 0, 0, 0, 1e6, 0,
    0, 0, 0, 0, 0, 1e-9};
// clang-format on

namespace rpp
{

class RPPRosDriver
{
  public:
    RPPRosDriver(ros::NodeHandle &nh, ros::NodeHandle &private_nh);
    ~RPPRosDriver();

    void setDeviceCallback(const rpp_msgs::SetDevice::ConstPtr &cmd);

    void setLightCallback(const rpp_msgs::SetLight::ConstPtr &cmd);

    void setErrorMaskCallback(const rpp_msgs::SetErrorMask::ConstPtr &cmd);

    void twistCallback(const geometry_msgs::Twist::ConstPtr &cmd);

    void publishData(const ros::TimerEvent &);

    // driver
    RPPDriver *rpp_driver_;

    // param
    std::string port_name_;
    int baud_rate_;
    int control_rate_;

    std::string motion_model_; // 2wd 4wd ackermann mecanum 4w4s
    double wheel_radius_;
    double wheel_bias_;
    double wheel_base_;
    bool use_diff_twist_;

    std::string odom_frame_;
    std::string base_frame_;
    bool publish_odom_;
    bool publish_odom_tf_;

    ros::NodeHandle nh_;
    ros::NodeHandle private_nh_;

    // data, only in timer, one thread, don't need mutex
    rpp_msgs::DeviceState device_state_;
    rpp_msgs::BatteryState battery_state_;
    rpp_msgs::LightState light_state_;
    rpp_msgs::ErrorState error_state_;
    rpp_msgs::MotorState motor_state_;
    rpp_msgs::MotorState trun_motor_state_;
    geometry_msgs::Twist twist_;
    nav_msgs::Odometry odom_;

    // cmd sub
    ros::Subscriber set_mode_sub_;
    ros::Subscriber set_light_sub_;
    ros::Subscriber set_error_mask_sub_;
    ros::Subscriber twist_sub_;
    ros::Time last_twist_time_;

    // data pub
    ros::Timer publish_data_timer_;
    ros::Time cur_time_;
    ros::Publisher device_pub_;
    ros::Publisher battery_pub_;
    ros::Publisher light_pub_;
    ros::Publisher error_pub_;
    ros::Publisher motor_pub_;
    ros::Publisher trun_motor_pub_;

    // odom pub
    ros::Publisher twist_pub_;
    ros::Publisher odom_pub_;
    tf::TransformBroadcaster odom_broadcaster_;
};

} // namespace rpp

#endif // __H_RPP_ROS_DRIVER_H__