import subprocess
from fastapi import FastAPI, Request
from fastapi.staticfiles import StaticFiles
from fastapi.templating import Jinja2Templates
import uvicorn
import rclpy
from rclpy.node import Node
import threading
import os
import signal
from ament_index_python.packages import get_package_share_directory
from kicker_interfaces.action import LaunchKicker
from rclpy.action import ActionServer

from example_interfaces.srv import AddTwoInts
import time

from kicker_interfaces.srv import SetCameraParameter, CallWithoutParameters, HomeAxis
from std_srvs.srv import Trigger

from vimbax_camera_msgs.srv import FeatureFloatSet, SettingsLoadSave
from vimbax_camera_msgs.msg import Error

app = FastAPI()

camera_config_path = "/home/nvidia/5G-Auto-Kicker/camera_config.xml"

# Loading templates
template_dir = os.path.join(
    get_package_share_directory("main_interface"), "templates"
)
templates = Jinja2Templates(directory=template_dir)

# Loading static files
static_dir = os.path.join(
    get_package_share_directory("main_interface"), "static"
)

app.mount("/static", StaticFiles(directory=static_dir))


# templates = Jinja2Templates(directory=os.path.join(os.path.dirname(__file__), "templates"))
# print(os.path.join(os.path.dirname(__file__), "templates"))
# templates = Jinja2Templates(directory=os.path.join(os.path.dirname(__file__), "templates"))

@app.get("/")
def homepage(request: Request):
    """Serves the main HTML interface for the web app.

    Args:
        request (Request): FastAPI request object.

    Returns:
        TemplateResponse: Rendered HTML template for the homepage.
    """
    return templates.TemplateResponse("web_interface.html", {"request": request, "message": "ROS2 is running!"})



# ROS2-Node with webserver
class WebNode(Node):
    def __init__(self):
        """Initializes the WebNode with ROS2 services, clients, and web server.

        Creates service servers for controlling the kicker, camera settings, and status checks.
        Also launches a FastAPI web server in a background thread.
        """
        super().__init__('web_node')
        # For testing purpose only
        self.add_ints_srv = self.create_service(AddTwoInts, 'add_two_ints', self.add_ints_callback)
        self.declare_parameter('debug_mode', False)

        # Camera control services
        self.set_gain_srv = self.create_service(SetCameraParameter, 'setCameraGain', self.set_gain_callback)
        self.set_exposure_srv = self.create_service(SetCameraParameter, 'setCameraExposureTime', self.set_exposure_callback)
        
        # Kicker control services
        self.launch_kicker_srv = self.create_service(CallWithoutParameters, 'launch_kicker', self.launch_kicker_callback)
        self.stop_kicker = self.create_service(CallWithoutParameters, 'stop_kicker', self.stop_kicker_callback)
        '''
        self.launch_kicker_server = ActionServer(
            self,
            LaunchKicker,
            'launch_kicker_action',
            self.launch_kicker_callback
        )
        '''
        # Used to check if the node is currently active:
        self.get_status_srv = self.create_service(CallWithoutParameters, 'get_system_status', self.get_system_status_callback)

        # ROS2 service clients for controlling camera and axis
        self.set_float_client = self.create_client(FeatureFloatSet, '/vimbax_camera/features/float_set')
        self.home_axis_client = self.create_client(HomeAxis, '/home_axis')
        self.enable_axis_client = self.create_client(Trigger, '/enable_axis')
        self.load_camera_settings_client = self.create_client(SettingsLoadSave, '/vimbax_camera/settings/load')
        self.get_logger().info('Started WebNode with HTML-Frontend')

        # Start FastAPI server in a separate thread
        self.server_thread = threading.Thread(target=self.start_webserver)
        self.server_thread.daemon = True
        self.server_thread.start()

    def add_ints_callback(self, request, response):
        """Callback that adds two integers and returns the result.
        For testing purpose only!

        Args:
            request (AddTwoInts.Request): Contains integers 'a' and 'b'.
            response (AddTwoInts.Response): Contains the sum of a and b.

        Returns:
            AddTwoInts.Response: Response with the computed sum.
        """      
        print(f"adding {request.a} and {request.b}") 
        response.sum = request.a + request.b
        time.sleep(5)
        return response


    def set_camera_float(self,request, response, type):
        """Sets a float camera parameter (e.g. Gain or ExposureTime).

        Args:
            request (SetCameraParameter.Request): Contains the camera parameter value to set.
            response (SetCameraParameter.Response): The response to populate with result status.
            type (str): The name of the camera parameter to set.

        Returns:
            SetCameraParameter.Response: Response indicating success or failure.
        """
        while not self.set_float_client.wait_for_service(timeout_sec=1.0):
            self.get_logger().info('Waiting for service...')

        # Create request message for the feature float set service    
        req = FeatureFloatSet.Request()
        req.feature_name = type
        req.value = request.camera_parameter

        future = self.set_float_client.call_async(req)

        # Handle service response
        if future.result() is not None:
            result = future.result()     
            if (result.error.code == 0):
                response.success = True
                response.message = f"{type} was set succesfully to {request.camera_parameter}!"
            else: 
                response.success = False
                response.message = f"Error while setting {type} to {request.camera_parameter}: {result.error.text}."
        else:
            # Service call failed entirely
            response.success = False
            response.message = "Camera service call failed."
        return response


    def set_gain_callback(self, request, response):
        """Callback for setting camera gain.

        Args:
            request (SetCameraParameter.Request): Contains the gain value to set.
            response (SetCameraParameter.Response): Response object to return status.

        Returns:
            SetCameraParameter.Response: The modified response.
        """
        return self.set_camera_float(request, response, 'Gain')
        
    
    def set_exposure_callback(self, request, response):
        """Callback for setting camera exposure time.

        Args:
            request (SetCameraParameter.Request): Contains the exposure time value.
            response (SetCameraParameter.Response): Response object to return status.

        Returns:
            SetCameraParameter.Response: The modified response.
        """
        return self.set_camera_float(request, response, 'ExposureTime')
    

    def stop_kicker_callback(self, request, response):
        """Callback to stop the running kicker process.

        Args:
            request (CallWithoutParameters.Request): Empty request.
            response (CallWithoutParameters.Response): Response with result status.

        Returns:
            CallWithoutParameters.Response: Response indicating success.
        """
        subprocess.run(["zsh", "-c", "pkill -f running_kicker"])
        response.message = "Stopped Kicker process"
        response.success = True
        return response
    

    def launch_kicker_callback(self, request, response):
        """Callback to launch the kicker via SSH and optionally a local ROS2 launch.

        Args:
            request (CallWithoutParameters.Request): Empty request.
            response (CallWithoutParameters.Response): Response to be filled with success state.

        Returns:
            CallWithoutParameters.Response: Result of the launch attempt.
        """
        # Start kicker process on remote PLC via SSH
        subprocess.run(["zsh", "-c", 'ssh Administrator@192.168.32.50 "doas TcSysExe.exe --run"'])
        if (self.get_parameter('debug_mode').get_parameter_value().bool_value):
            # Launch ROS2 kicker node in a visible terminal if debug mode is enabled
            subprocess.Popen(["gnome-terminal", "--", "zsh", "-c", "export TERMINAL_TAG=auto_kicker; export RUNNING_TERMINAL_TAG=running_kicker; ros2 launch /home/nvidia/5G-Auto-Kicker/launch/kicker_launch.py; exec zsh"])
        else:
            # Launch ROS2 kicker node in background using nohup (no visible terminal)
            # subprocess.Popen(["zsh", "-c", "export TERMINAL_TAG=auto_kicker; export RUNNING_TERMINAL_TAG=running_kicker; ros2 launch /home/nvidia/5G-Auto-Kicker/launch/kicker_launch.py"])
            launchEnvironment = os.environ.copy()
            launchEnvironment["TERMINAL_TAG"] = "auto_kicker"
            launchEnvironment["RUNNING_TERMINAL_TAG"] = "running_kicker"
            subprocess.Popen('nohup zsh -c "ros2 launch /home/nvidia/5G-Auto-Kicker/launch/kicker_launch.py"', shell=True, env=launchEnvironment)

        # Wait and check if system becomes active within 10 seconds
        for i in range(10):
            time.sleep(1)
            if (self.check_status()):
                # Setup environment after successful launch
                subprocess.run(["zsh", "-c", "source /home/nvidia/5G-Auto-Kicker/setup_helper.zsh"])
                response.success = True
                response.message = "Launched succesfully"
                return response

        # Launch failed
        response.success = False
        response.message = "Error while launching: 'ros2 launch /home/nvidia/5G-Auto-Kicker/launch/kicker_launch.py' didn't work properly!"
        return response

    
    # If runnable based on actions instead of services (appliable on next few callback functions)
    def launch_kicker_action_callback(self, goal_handle):
        """Action server callback to asynchronously launch the kicker process.
        Not currently in use! Useful for a possible redesigne.

        Args:
            goal_handle (LaunchKicker.Goal): Handle for managing feedback and result.

        Returns:
            None
        """
        self.get_logger().info('LaunchKicker Action started')
        self.launch_kicker_goal_handle = goal_handle  #Saving

        # Feedback 1: Starting external process
        feedback = LaunchKicker.Feedback()
        feedback.feedback = 'Starting kicker launch...'
        goal_handle.publish_feedback(feedback)

        subprocess.Popen([
            "gnome-terminal", "--", "zsh", "-c",
            "ros2 launch /home/nvidia/5G-Auto-Kicker/launch/kicker_launch.py; exec zsh"
        ])
        
        # Short break before starting "HomeAxis"
        time.sleep(3)
        
        if not self.home_axis_client.wait_for_service(timeout_sec=1.0):
            self.get_logger().warn('home_axis service not available')
            self._finish_kicker_action(False, 'home_axis service not available')
        req = HomeAxis.Request()
        req.current_keeper_pos = 213.0
        req.current_defense_pos = 187.0
        future = self.home_axis_client.call_async(req)
        future.add_done_callback(self._launch_kicker_enable_axis)

        return None  # Asyncronous handling via callbacks


    def _launch_kicker_action_load_camera(self, future):
        """Callback after enabling axis to load camera configuration.
        Not currently in use! Useful for a possible redesigne.

        Args:
            future (rclpy.task.Future): Result of axis enabling.

        Returns:
            None
        """
        self.get_logger().info('Axis activated, loading camera configuration...')

        feedback = LaunchKicker.Feedback()
        feedback.feedback = 'Loading camera configuration...'
        self.launch_kicker_goal_handle.publish_feedback(feedback)

        if not self.load_camera_settings_client.wait_for_service(timeout_sec=1.0):
            self._finish_kicker_action(False, 'Camera service not availabe')
            return

        camera_req = SettingsLoadSave.Request()
        camera_req.filename = "/home/nvidia/5G-Auto-Kicker/camera_config.xml"
        future = self.load_camera_settings_client.call_async(camera_req)
        future.add_done_callback(self._launch_kicker_step_finish)


    def _launch_kicker_action_finish(self, future):
        """Finalizes the kicker launch action after loading camera settings.
        Not currently in use! Useful for a possible redesigne.

        Args:
            future (rclpy.task.Future): Result of camera configuration loading.

        Returns:
            None
        """
        result = future.result()

        if hasattr(result, 'error') and result.error.code != 0:
            msg = f"Camera configuration failed: {result.error.text}"
            self.get_logger().warn(msg)
            self._finish_kicker_action(False, msg)
            return

        self._finish_kicker_action(True, 'Kicker launched succesfully.')


    def _finish_kicker_action(self, success: bool, message: str):
        """Publishes final result to the kicker launch action client.
        Not currently in use! Useful for a possible redesigne.

        Args:
            success (bool): Whether the launch succeeded.
            message (str): Detailed result message.

        Returns:
            None
        """
        goal_handle = self.launch_kicker_goal_handle
        result = LaunchKicker.Result()
        result.success = success
        result.message = message

        goal_handle.publish_feedback(LaunchKicker.Feedback(feedback='Finished.'))

        if success:
            self.get_logger().info(message)
            goal_handle.succeed()
        else:
            self.get_logger().error(message)
            goal_handle.abort()

        
    def get_system_status_callback(self, request, response):
        """Callback to get the system status by checking running services.

        Args:
            request (CallWithoutParameters.Request): Empty request.
            response (CallWithoutParameters.Response): Response to fill with system status.

        Returns:
            CallWithoutParameters.Response: Indicates whether system is active.
        """
        self.get_logger().info("Querying system status...")

        if self.check_status():
            self.get_logger().info("System active.")
            response.success = True
            response.message = "System already active."
        else:
            self.get_logger().info("System not active.")
            response.success = False
            response.message = "System not started."
            
        return response
    

    def check_status(self):
        """Checks if the system is currently running by looking for a specific service.

        Returns:
            bool: True if system is active, False otherwise.
        """
        # Calling all critical services
        service_names_and_types = self.get_service_names_and_types()
        
        # Our chosen indicator:
        critical_service_name = '/ball_detector/list_parameters'
        
        return (any(s[0] == critical_service_name for s in service_names_and_types))


    def start_webserver(self):
        """Starts the FastAPI web server on localhost:8000.

        Returns:
            None
        """
        uvicorn.run(app, host="127.0.0.1", port=8000)


def main(args=None):
    """Main function to initialize and run the WebNode.

    Args:
        args (list[str] | None): Optional ROS2 launch arguments.

    Returns:
        None
    """
    rclpy.init(args=args)
    node = WebNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    rclpy.shutdown()
    os.kill(os.getpid(), signal.SIGTERM)

