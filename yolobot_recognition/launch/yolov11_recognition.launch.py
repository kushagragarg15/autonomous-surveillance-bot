#!/usr/bin/env python3

from launch import LaunchDescription
from launch_ros.actions import Node
from launch.substitutions import LaunchConfiguration
from launch.actions import DeclareLaunchArgument
import os
from ament_index_python.packages import get_package_share_directory

def generate_launch_description():
    """
    Launch file for YOLOv11 object detection node.
    
    This launch file starts the C++ YOLOv11 recognition node with configurable parameters.
    """
    
    # Get package directory
    try:
        pkg_dir = get_package_share_directory('yolobot_recognition')
        default_model_path = os.path.join(pkg_dir, 'models', 'yolov11n.onnx')
        default_class_names_path = os.path.join(pkg_dir, 'models', 'coco.names')
    except:
        # Fallback if package not installed yet
        default_model_path = 'yolov11n.onnx'
        default_class_names_path = 'coco.names'
    
    # Declare launch arguments
    model_path_arg = DeclareLaunchArgument(
        'model_path',
        default_value=default_model_path,
        description='Path to YOLOv11 ONNX model file (e.g., yolov11n.onnx, yolov11s.onnx)'
    )
    
    class_names_arg = DeclareLaunchArgument(
        'class_names_path',
        default_value=default_class_names_path,
        description='Path to class names file (one class per line)'
    )
    
    conf_threshold_arg = DeclareLaunchArgument(
        'conf_threshold',
        default_value='0.25',
        description='Confidence threshold for object detections (0.0-1.0)'
    )
    
    nms_threshold_arg = DeclareLaunchArgument(
        'nms_threshold',
        default_value='0.45',
        description='Non-maximum suppression threshold (0.0-1.0)'
    )
    
    input_width_arg = DeclareLaunchArgument(
        'input_width',
        default_value='640',
        description='Model input width in pixels'
    )
    
    input_height_arg = DeclareLaunchArgument(
        'input_height',
        default_value='640',
        description='Model input height in pixels'
    )
    
    use_cuda_arg = DeclareLaunchArgument(
        'use_cuda',
        default_value='false',
        description='Use CUDA acceleration if available (requires OpenCV with CUDA)'
    )
    
    camera_topic_arg = DeclareLaunchArgument(
        'camera_topic',
        default_value='rgb_cam/image_raw',
        description='Input camera topic name'
    )
    
    # Create YOLOv11 recognition node
    yolo_node = Node(
        package='yolobot_recognition',
        executable='yolo_recognition_node',
        name='yolov11_detector',
        output='screen',
        parameters=[{
            'model_path': LaunchConfiguration('model_path'),
            'class_names_path': LaunchConfiguration('class_names_path'),
            'conf_threshold': LaunchConfiguration('conf_threshold'),
            'nms_threshold': LaunchConfiguration('nms_threshold'),
            'input_width': LaunchConfiguration('input_width'),
            'input_height': LaunchConfiguration('input_height'),
            'use_cuda': LaunchConfiguration('use_cuda')
        }],
        remappings=[
            ('rgb_cam/image_raw', LaunchConfiguration('camera_topic'))
        ]
    )
    
    return LaunchDescription([
        model_path_arg,
        class_names_arg,
        conf_threshold_arg,
        nms_threshold_arg,
        input_width_arg,
        input_height_arg,
        use_cuda_arg,
        camera_topic_arg,
        yolo_node
    ])
