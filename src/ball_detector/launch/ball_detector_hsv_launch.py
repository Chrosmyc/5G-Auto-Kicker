import launch
from launch_ros.actions import ComposableNodeContainer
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
                    extra_arguments=[{'use_intra_process_comms': True}]),
                ComposableNode(
                    package='ball_detector',
                    plugin='ball_detector::BallDetectorHSVNode',
                    name='ball_detector',
                    remappings=[('/image', '/vimbax_camera/image_raw')],
                    parameters=[{'history': 'keep_last'}],
                    extra_arguments=[{'use_intra_process_comms': True}]),
                ComposableNode(
                    package='ads_bridge',
                    plugin='ads_bridge::ADSBridgeNode',
                    name='ads_bridge',
                    parameters=[{'history': 'keep_last'}],
                    extra_arguments=[{'use_intra_process_comms': True}]),
            ],
            output='both',
    )

    return launch.LaunchDescription([container])
