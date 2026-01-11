#!/bin/zsh

source /home/nvidia/5G-Auto-Kicker/install/setup.zsh
gnome-terminal -- zsh -c "sleep 2; source /home/nvidia/5G-Auto-Kicker/install/setup.zsh; ros2 run main_interface web_node; exec zsh"
gnome-terminal -- zsh -c "sleep 4; firefox http://localhost:8000/"
ros2 launch rosbridge_server rosbridge_websocket_launch.xml

