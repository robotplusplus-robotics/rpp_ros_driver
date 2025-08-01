rpp_ros_driver
=======================

## 简介

rpp_ros_driver是史河机器人公司通用底盘的新版协议C++驱动库rpp_driver的ros层封装，支持ROS1和ROS2，请根据情况切换分支使用。

## 协议

协议文档请参考[语雀文档](https://robotplusplus.yuque.com/rb25dr/comm/protocol-rs232-v2)

## 依赖

rpp_ros_driver依赖于以下库：

- rpp_driver

- Boost System

```
sudo apt-get install libboost-system-dev
```

## 编译

可以将rpp_driver、rpp_msgs、rpp_ros_driver三个包放在同一个工作空间下，然后使用catkin build(ROS1)或者colcon build(ROS2)编译。


## 使用

1. ``RPPRosDriver``对rpp_driver进行了ROS1/ROS2的封装，可以直接使用该类进行底盘的通信和控制。这里不做特别说明，请参考协议文档。

2. 参数说明：
    - port: 串口设备名，例如：/dev/ttyUSB0
    - baud_rate: 波特率，本公司底盘默认出场波特率为230400
    - control_rate: 默认通信控制频率，单位：Hz
    - motion_model: 底盘类型，"2wd"：两轮差速；"4wd"：四轮差速；"4w4s"：四轮四转；"mecanum"：麦克纳姆轮；"ackermann"：阿克曼转向
    - wheel_radius: 车轮半径，单位：米
    - wheel_base: 车轮前后轴距，单位：米
    - wheel_bias: 车轮左右轮间距，单位：米
    - use_diff_twist: 车体运动速度估计使用车轮转速计算或者里程计微分计算。true：使用里程计微分计算;false：使用车轮转速计算。用户可以根据实际需求测试选择。
    - odom_frame：里程计坐标系名称
    - base_frame：车体坐标系名称
    - publish_odom：是否发布里程计信息
    - publish_odom_tf：是否发布里程计坐标系变换

