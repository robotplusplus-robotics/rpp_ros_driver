#include "rpp_ros_driver/rpp_ros_driver.h"
#include <tf/tf.h>

namespace rpp
{

RPPRosDriver::RPPRosDriver(ros::NodeHandle &nh, ros::NodeHandle &private_nh)
    : nh_(nh), private_nh_(private_nh), odom_broadcaster_(), rpp_driver_(nullptr)
{
    private_nh.param<std::string>("port", port_, "/dev/ttyS0");
    private_nh.param<int>("baud_rate", baud_rate_, 115200);
    private_nh.param<int>("control_rate", control_rate_, 20);
    private_nh.param<std::string>("odom_frame", odom_frame_, "odom");
    private_nh.param<std::string>("base_frame", base_frame_, "base_link");
    private_nh.param<double>("wheel_radius", wheel_radius_, 0.08);
    private_nh.param<double>("wheel_bias", wheel_bias_, 0.355);
    private_nh.param<double>("wheel_base", wheel_base_, 0.80);
    private_nh.param<bool>("publish_odom", publish_odom_, true);
    private_nh.param<bool>("publish_odom_tf", publish_odom_tf_, true);
    private_nh.param<bool>("use_diff_twist", use_diff_twist_, true);
    private_nh.param<std::string>("motion_model", motion_model_, "2wd");

    odom_.header.frame_id = odom_frame_;
    odom_.child_frame_id = base_frame_;

    ROS_INFO("motion model: %s", motion_model_.c_str());
    ROS_INFO("port %s baudrate: %d", port_.c_str(),baud_rate_);
    rpp_driver_ = new RPPDriver(port_, baud_rate_, control_rate_, motion_model_, wheel_radius_, wheel_bias_,
                                wheel_base_, use_diff_twist_);
    rpp_driver_->start();
    rpp_driver_->sendControlCommand(0x01, 0x0f, 0x0f);
    ROS_INFO("waiting device control mode change to serial control");
    ros::Duration(0.1).sleep();
    while (ros::ok() && (rpp_driver_->getDeviceState().control_mode & 0x01) != 0x01)
    {
        rpp_driver_->sendControlCommand(0x01, 0x0f, 0x0f);
        ROS_INFO("waiting device control mode change to serial control");
        ros::Duration(0.1).sleep();
    }
    ROS_INFO("device control mode change to serial control");

    set_mode_sub_ = nh_.subscribe("set_device", 5, &RPPRosDriver::setDeviceCallback, this);
    set_light_sub_ = nh_.subscribe("set_light", 5, &RPPRosDriver::setLightCallback, this);
    set_error_mask_sub_ = nh_.subscribe("set_error_mask", 5, &RPPRosDriver::setErrorMaskCallback, this);
    twist_sub_ = nh_.subscribe("/cmd_vel", 5, &RPPRosDriver::twistCallback, this);

    device_pub_ = nh_.advertise<rpp_msgs::DeviceState>("device_state", 10);
    battery_pub_ = nh_.advertise<rpp_msgs::BatteryState>("battery_state", 10);
    light_pub_ = nh_.advertise<rpp_msgs::LightState>("light_state", 10);
    error_pub_ = nh_.advertise<rpp_msgs::ErrorState>("error_state", 10);
    motor_pub_ = nh_.advertise<rpp_msgs::MotorState>("motor_state", 10);
    trun_motor_pub_ = nh_.advertise<rpp_msgs::MotorState>("turn_motor_state", 10);
    twist_pub_ = nh_.advertise<geometry_msgs::Twist>("/twist", 10);
    odom_pub_ = nh_.advertise<nav_msgs::Odometry>("/odom", 10);

    last_twist_time_ = ros::Time::now();
    publish_data_timer_ = nh_.createTimer(ros::Duration(0.01), &RPPRosDriver::publishData, this); // 100hz
}

RPPRosDriver::~RPPRosDriver()
{
    if (rpp_driver_ != nullptr)
    {
        rpp_driver_->sendControlCommand(0x00, 0x0f, 0x0f);
        ROS_INFO("waiting device control mode change to remote control");
        ros::Duration(0.1).sleep();
        while ((rpp_driver_->getDeviceState().control_mode & 0x01) != 0x00)
        {
            rpp_driver_->sendControlCommand(0x00, 0x0f, 0x0f);
            ROS_INFO("waiting device control mode change to remote control");
            ros::Duration(0.1).sleep();
        }
        ROS_INFO("device control mode change to remote control");
        rpp_driver_->stop();
        ROS_INFO("wait device stop");
        while (!rpp_driver_->stoped())
        {
            ros::Duration(0.1).sleep();
        }
        ROS_INFO("device stop");
        delete rpp_driver_;
    }
}

void RPPRosDriver::setDeviceCallback(const rpp_msgs::SetDevice::ConstPtr &cmd)
{
    if (rpp_driver_ == nullptr)
        return;
    rpp_driver_->sendControlCommand(cmd->control_mode, 0x0f, 0x0f);
}

void RPPRosDriver::setLightCallback(const rpp_msgs::SetLight::ConstPtr &cmd)
{
    if (rpp_driver_ == nullptr)
        return;
    rpp_driver_->sendLightCommand(cmd->front_light, cmd->rear_light);
}

void RPPRosDriver::setErrorMaskCallback(const rpp_msgs::SetErrorMask::ConstPtr &cmd)
{
    if (rpp_driver_ == nullptr)
        return;
    rpp_driver_->sendErrorMaskCommand(cmd->motor_mask, cmd->bump_mask);
}

void RPPRosDriver::twistCallback(const geometry_msgs::Twist::ConstPtr &cmd)
{
    if (rpp_driver_ == nullptr)
        return;
    rpp_driver_->sendOmniVelocityCommand(cmd->linear.x, cmd->linear.y, cmd->angular.z);
    last_twist_time_ = ros::Time::now();
}

void RPPRosDriver::publishData(const ros::TimerEvent &)
{
    if (rpp_driver_ == nullptr)
        return;
    if ((ros::Time::now() - last_twist_time_).toSec() >= 0.5)
    {
        rpp_driver_->sendOmniVelocityCommand(0, 0, 0);
    }
    // 100hz
    static int tick_count = 0;
    if (tick_count++ % 10 == 0)
    {
        if (tick_count >= 100)
            tick_count = 0;
        if (device_pub_.getNumSubscribers() > 0)
        {
            auto device_state = rpp_driver_->getDeviceState();
            device_state_.control_mode = device_state.control_mode;
            device_state_.power_mode = device_state.power_mode;
            device_state_.motor_mode = device_state.motor_mode;
            device_state_.e_stop = device_state.e_stop;
            device_state_.ts = device_state.ts;
            device_pub_.publish(device_state_);
        }

        if (battery_pub_.getNumSubscribers() > 0)
        {
            auto battery_state = rpp_driver_->getBatteryState();
            battery_state_.percentage = battery_state.percentage;
            battery_state_.temperature = battery_state.temperature;
            battery_state_.voltage = battery_state.voltage;
            battery_state_.current = battery_state.current;
            battery_state_.ts = battery_state.ts;
            battery_pub_.publish(battery_state_);
        }

        if (light_pub_.getNumSubscribers() > 0)
        {
            auto light_state = rpp_driver_->getLightState();
            light_state_.front_light = light_state.front_light;
            light_state_.rear_light = light_state.rear_light;
            light_state_.ts = light_state.ts;
            light_pub_.publish(light_state_);
        }

        if (error_pub_.getNumSubscribers() > 0)
        {
            auto error_state = rpp_driver_->getErrorState();
            error_state_.motor_error = error_state.motor_error;
            error_state_.turn_motor_error = error_state.turn_motor_error;
            error_state_.bump_error = error_state.bump_error;
            error_state_.communication_error = error_state.communication_error;
            error_state_.ts = error_state.ts;
            error_pub_.publish(error_state_);
        }

        if (motor_pub_.getNumSubscribers() > 0)
        {
            auto motor_state = rpp_driver_->getMotorState();
            for (size_t i = 0; i < 4; i++)
            {
                motor_state_.motor_states[i].theta = motor_state.motor_states[i].theta;
                motor_state_.motor_states[i].omega = motor_state.motor_states[i].omega;
                motor_state_.motor_states[i].voltage = motor_state.motor_states[i].voltage;
                motor_state_.motor_states[i].current = motor_state.motor_states[i].current;
                motor_state_.motor_states[i].temperature = motor_state.motor_states[i].temperature;
                motor_state_.motor_states[i].rpm = motor_state.motor_states[i].rpm;
                motor_state_.motor_states[i].tick = motor_state.motor_states[i].tick;
                motor_state_.motor_states[i].fault = motor_state.motor_states[i].fault;
            }
            motor_state_.ts = motor_state.ts;
            motor_pub_.publish(motor_state_);
        }

        if (trun_motor_pub_.getNumSubscribers() > 0)
        {
            auto trun_motor_state = rpp_driver_->getTurnMotorState();
            for (size_t i = 0; i < 4; i++)
            {
                trun_motor_state_.motor_states[i].theta = trun_motor_state.motor_states[i].theta;
                trun_motor_state_.motor_states[i].omega = trun_motor_state.motor_states[i].omega;
                trun_motor_state_.motor_states[i].voltage = trun_motor_state.motor_states[i].voltage;
                trun_motor_state_.motor_states[i].current = trun_motor_state.motor_states[i].current;
                trun_motor_state_.motor_states[i].temperature = trun_motor_state.motor_states[i].temperature;
                trun_motor_state_.motor_states[i].rpm = trun_motor_state.motor_states[i].rpm;
                trun_motor_state_.motor_states[i].tick = trun_motor_state.motor_states[i].tick;
                trun_motor_state_.motor_states[i].fault = trun_motor_state.motor_states[i].fault;
            }
            trun_motor_state_.ts = trun_motor_state.ts;
            trun_motor_pub_.publish(trun_motor_state_);
        }
    }

    if (publish_odom_)
    {
        static rpp::Odometry last_odom_;
        auto twist = rpp_driver_->getTwist();
        auto odom = rpp_driver_->getOdometry();
        if (odom.ts <= last_odom_.ts)
            return;
        odom_.header.stamp = ros::Time().fromNSec(static_cast<uint64_t>(odom.ts));
        odom_.pose.pose.position.x = odom.x;
        odom_.pose.pose.position.y = odom.y;
        odom_.pose.pose.position.z = 0;
        tf::Quaternion q;
        q.setRPY(0, 0, odom.theta);
        geometry_msgs::Quaternion orientation;
        tf::quaternionTFToMsg(q, orientation);
        odom_.pose.pose.orientation = orientation;
        odom_.twist.twist.linear.x = twist.x;
        odom_.twist.twist.linear.y = twist.y;
        odom_.twist.twist.angular.z = twist.theta;

        if (odom.x == 0 && odom.y == 0 && odom.theta == 0)
        {
            // 如果velocity是零，说明编码器的误差会比较小，认为编码器数据更可靠
            memcpy(&odom_.pose.covariance, odom_pose_covariance2, sizeof(odom_pose_covariance2));
            memcpy(&odom_.twist.covariance, odom_twist_covariance2, sizeof(odom_twist_covariance2));
        }
        else
        {
            // 如果小车velocity非零，考虑到运动中编码器可能带来的滑动误差，认为imu的数据更可靠
            memcpy(&odom_.pose.covariance, odom_pose_covariance, sizeof(odom_pose_covariance));
            memcpy(&odom_.twist.covariance, odom_twist_covariance, sizeof(odom_twist_covariance));
        }
        odom_pub_.publish(odom_);

        if (publish_odom_tf_)
        {
            tf::Transform transform;
            transform.setOrigin(tf::Vector3(odom.x, odom.y, 0.0));
            transform.setRotation(q);
            odom_broadcaster_.sendTransform(
                tf::StampedTransform(transform, odom_.header.stamp, odom_frame_, base_frame_));
        }
        last_odom_ = odom;
    }

    if (twist_pub_.getNumSubscribers() > 0)
    {
        twist_.linear.x = odom_.twist.twist.linear.x;
        twist_.linear.y = odom_.twist.twist.linear.y;
        twist_.angular.z = odom_.twist.twist.angular.z;
        twist_pub_.publish(twist_);
    }
}

} // namespace rpp