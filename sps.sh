#!/bin/bash

# setup ros2 environment
source "/opt/ros/$ROS_DISTRO/setup.bash"
source "/ros_ws/install/setup.bash"
source "/etc/profile.d/AVTGigETL_64bit.sh"
cd /ros_ws
ros2 launch launch/kicker_launch.py
