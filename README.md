# 5G Auto Kicker
This repo contains all project files related to the 5G-Auto-Kicker. The project structure is as follows:
- /Dockerfiles -> Contains docker configs for building the dockerfiles that cun run this project. The docker files are split into separate modules that can be included. See [edrevo/dockerfile-plus](https://github.com/edrevo/dockerfile-plus)
- /frontend -> Code related to the webfrontend of the digital twin
- /simulation_scene -> The simulation setup for nvidia Isaac_Sim
- /simulation_scripts -> The ai training scripts for training the reinforcement learning player agent
- /src -> Contains the entire code need to run the project (at an inference scenario)
- / contains a few additional miscellaneous files.

## Getting started
There are 2 different ways to start working with this repository:

---

### 1. Devcontainer
This project contains an entire VSCode devcontainer setup that should get you started without any additional setup from your side. Additional information on working with devcontainers can be found [here](https://code.visualstudio.com/docs/devcontainers/containers). Remember to run the following command in a separate terminal on the host machine ´xhost +' to allow X11 forwarding to the docker container.

### 2. Local install
This project is setup as a ROS2 workspace and therefore requires a minimum of a `ros-dev-tools` and `ros-*-ros-base` installed on the system. Currently systems `> Ubuntu 22.04` with ros versions > `iron` are supported. To set up a local system please perform the following steps:
1. Install Ros2 according to the following instructions: [ROS2 Iron installation instructions](https://docs.ros.org/en/iron/Installation/Ubuntu-Install-Debs.html). If you are running a newer version of Ubuntu, please consult [here](https://docs.ros.org/en/jazzy/Releases.html) for checking the correct ROS2 distribution of your system.
2. Make sure to perform all ROS2 post-installation steps. Including setting up `rosdep` and adding the environment setup script to your shell of choice.
3. Imstall the [VimbaX SDK](https://www.alliedvision.com/en/products/software/vimba-x-sdk/)
4. *ALWAYS clone this repository recurssively or perform a `git submodule update --init` after cloning*
5. Build the ADS_Lib located in `src/non_ros_dependencies/ADS_Lib`. Follow these [instructions](https://github.com/Beckhoff/ADS)
6. Install all ros-dependencies using this command in the repository root: `rosdep install -y --from-path src --ignore-src`
7. Install ONNX (this requirement will be removed in the future for non ai based builds):
    ```
    wget https://github.com/microsoft/onnxruntime/releases/download/v1.18.1/onnxruntime-linux-x64-gpu-cuda12-1.18.1.tgz
    tar -xf onnxruntime-linux-x64-gpu-cuda12-1.18.1.tgz
    sudo mv onnxruntime-linux-x64-gpu-1.18.1 /opt/onnxruntime
    export LD_LIBRARY_PATH="/opt/onnxruntime/lib:$LD_LIBRARY_PATH"
    sudo ldconfig
    ``` 
    Consider adding the LD_LIBRARY_PATH permamently to your config.
---

Building the entire workspace is handled using [colcon](https://docs.ros.org/en/jazzy/Tutorials/Beginner-Client-Libraries/Colcon-Tutorial.html). To build the entire project run `colcon build` in the project root. Remember to always setup the enviroment after installing `source install/setup.bash`. Then you can run the current version of the kicker using: `ros2 launch ball_detector ball_detector_hsv_launch.py`.

## Deploy instructions

### 1. Foreword
These are the deloy instructions used for deploying the Kicker at the SPS. The setup is as follows:
- The PLC, the camera, and the PC running the software are connected to the same switch and are all in the 192.168.32.0/24 subnet. 
- Specifically the camera is IP 192.168.32.51, the PLC is 192.168.32.50. The IP of the PC is not important
- You require at least one additional Linux PC with a static IP in the same network with the [VimbaxX SDK](https://www.alliedvision.com/en/products/software/vimba-x-sdk/) installed.  Unpack the downloaded archive and note down the PATH. Please follow the instructions inside the README.txt of the VimbaX SDK to install the transport layers! 

### How to turn on the Kicker:
#### Turning on the PLC
- Open a browser and navigate to the webinterface of the PLC at 192.168.32.50. Login, the user is: **Administrator**, the password is: **1**
- Select Webconsole. A FreeBSD shell will open. You will be prompted to login again, utilize the same credentials as above. 
- Press the up button twice to find the ```doas TcSysExe.exe --run``` command and run it. The password is again **1**
- At this point you can unlock the emergency stop switch

#### Setting up the camera
- Navigate to the the extracted VimbaX SDK, and open the VimbaXViewer application inside the bin folder.
- Select the Alvium G1 camera.
- Change the image format to *BayerRG8*. Depending on the version of the SDK this will be either under the Image Format section or the ROI section.
- Activate the free run by pressind the Play button
- Under the Color tab, enable White Balance Auto once
- Under the Brightness tab, set up the Exposure. This should be selected as low as possible. This however needs to be balanced with the Gain to get a good image. In the lab and at the SPS, Exposure of 5000 us and a gain of 18 dB were good starting values.
- **IMPORTANT** turn of the VimbaX SDK!

#### Running the Kicker Control Code 
- The Kicker control code is pushed as container to the Fraunhofer gitlab registry. Run the following container ```container-registry.gitlab.cc-asp.fraunhofer.de/ipt_300/azubi/5g_kicker/5g-auto-kicker:sps ``` preferably with ```--network=host``` option.
- You need to home the axis first and foremost. For this measure the distance of the Keeper and the closests defense player from the wall, as seen in the image. You can utilize the small hole at the back of the figures as a guide of the midpoint for the players. Note down the distance of the keeper in mm, and the distance of the closer defense player in mm + 125mm to get the midpoint of the defense axis. 
![altt text](readme_images/measure_axis.jpg)
- You need to to do two  ```ros2 service call```. If you are running the container, it is easiest to open a new terminal and run ```docker exec -it <container name> /bin/bash ```
- Run the following command: ```ros2 service call /home_axis kicker_interfaces/srv/HomeAxis "{current_keeper_pos: XXXXX, current_defense_pos: XXXXX}"``` with the just measured values.
- To actually enable the axis run ```ros2 service call /enable_axis std_srvs/srv/Trigger {}```

The Kicker should now be operational


### Trobuleshooting
- If the axis do not seem to move at all, you may need to reset them. For this follow the above instruction to do a ```ros service call``` for the follow service: ```ros service call /reset_axis std_srvs/srv/Trigger {}```
- Ocassionally check the camera image using a browser to open the IP of the host running the container at port 8080. There check the ball_detection_img stream to see whether the lens of the camera needs to be readjusted.
- A second way to improve the ball detection is to change the parameters of the HSV filter. for this open a she'll that can send Ros calls and use the following command to get the current value: ```ros2 param get ball_detector ball_h_min``` or set a ne value ```ros2 param set ball_detector ball_h_min VALUE ```. The relevant parameters are: ```ball_h_min, ball_h_max, ball_s_min, ball_s_max, ball_v_min, ball_v_max```

