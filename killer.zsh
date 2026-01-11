#!/bin/zsh

# Wir killen alle Terminals

pkill -f auto_kicker
fuser -k 9090/tcp > /dev/null 2>&1 
fuser -k 8080/tcp > /dev/null 2>&1 
fuser -k 8000/tcp > /dev/null 2>&1 

#pkill firefox

# Wir killen dann die ROS Nodes (wenn möglich?)
