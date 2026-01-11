#!/bin/zsh
echo "Kicker startet, bitte warten!"
ssh Administrator@192.168.32.50 "doas TcSysExe.exe --run"

source /home/nvidia/5G-Auto-Kicker/install/setup.zsh
gnome-terminal -- zsh -c "/home/nvidia/5G-Auto-Kicker/setup_helper.zsh;exec zsh" # we need a second window

ros2 launch /home/nvidia/5G-Auto-Kicker/launch/kicker_launch.py
