#!/bin/zsh
#echo "Setup Helper Skript startet!"

source /home/nvidia/5G-Auto-Kicker/install/setup.zsh
#sleep 1
#read "dummy?Bitte Stangen normen (Torwart und Verteidiger ganz Richtung Motoren schieben) und dann Enter drücken!"
ros2 service call /home_axis kicker_interfaces/srv/HomeAxis "{current_keeper_pos: 213, current_defense_pos: 187}"
ros2 service call /enable_axis std_srvs/srv/Trigger {}
ros2 service call /vimbax_camera/settings/load vimbax_camera_msgs/srv/SettingsLoadSave "{filename: /home/nvidia/5G-Auto-Kicker/camera_config.xml}"
#echo "Kicker ist bereit!"
