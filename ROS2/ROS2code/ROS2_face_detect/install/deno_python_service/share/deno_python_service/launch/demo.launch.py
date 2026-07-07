import launch
import launch_ros

def generate_launch_description():
    #
    action_cardata_node = launch_ros.actions.Node(
        package = 'car_data_send',
        executable = 'car_data_send',
        output = 'screen'
    )
    action_node_fu = launch_ros.actions.Node(
        package = 'deno_python_service',
        executable = 'face_detect_node',
        output = 'screen'
    )
    return launch.LaunchDescription([
        action_node_fu,
        action_cardata_node,
    ])
