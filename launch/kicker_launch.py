import launch
from launch_ros.actions import ComposableNodeContainer, Node
from launch_ros.descriptions import ComposableNode


def generate_launch_description():
    """Generate launch description with multiple components."""
    container = ComposableNodeContainer(
            name='image_container',
            namespace='',
            package='rclcpp_components',
            executable='component_container_mt',
            composable_node_descriptions=[
                ComposableNode(
                    package='vimbax_camera',
                    plugin='vimbax_camera::VimbaXCameraNode',
                    name='vimbax_camera',
                    namespace='vimbax_camera',
                    parameters=[{'camera_id': '192.168.32.51'}],
                    extra_arguments=[{'use_intra_process_comms': True}]),
                ComposableNode(
                    package='ball_detector',
                    plugin='ball_detector::BallDetectorHSVNode',
                    name='ball_detector',
                    remappings=[('/image', '/vimbax_camera/image_raw')],
                    parameters=[{'history': 'keep_last'}],
                    extra_arguments=[{'use_intra_process_comms': True}]),
            ],
            output='both',
    )

    web_video_server_container = Node(
        package='web_video_server',
        executable='web_video_server',
        name='web_video_server'
    )

    return launch.LaunchDescription([container, web_video_server_container])
