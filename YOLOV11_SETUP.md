# YOLOv11 Setup Guide for YOLOBot

This guide explains how to obtain and prepare YOLOv11 models for use with the C++ YOLOBot recognition node.

## Overview

The YOLOBot recognition node uses YOLOv11 models in ONNX format for object detection. YOLOv11 is the latest version from Ultralytics with improved accuracy and performance compared to YOLOv5.

## Prerequisites

- Python 3.8 or higher
- pip package manager
- OpenCV 4.5.4 or higher with DNN module

## Installation Steps

### 1. Install Ultralytics Package

```bash
pip install ultralytics
```

This will install the latest YOLOv11 package along with all necessary dependencies.

### 2. Export YOLOv11 Model to ONNX Format

YOLOv11 comes in several model sizes. Choose based on your performance requirements:

- **yolov11n.onnx** - Nano (fastest, least accurate)
- **yolov11s.onnx** - Small (balanced)
- **yolov11m.onnx** - Medium (good accuracy)
- **yolov11l.onnx** - Large (better accuracy)
- **yolov11x.onnx** - Extra Large (best accuracy, slowest)

#### Export using Python:

```python
from ultralytics import YOLO

# Load a YOLOv11 model (downloads automatically on first use)
model = YOLO('yolov11n.pt')  # or yolov11s.pt, yolov11m.pt, etc.

# Export to ONNX format
model.export(format='onnx', simplify=True, dynamic=False, imgsz=640)
```

#### Export using Command Line:

```bash
# For nano model (recommended for real-time performance)
yolo export model=yolov11n.pt format=onnx simplify=True dynamic=False imgsz=640

# For small model (good balance)
yolo export model=yolov11s.pt format=onnx simplify=True dynamic=False imgsz=640

# For medium model (better accuracy)
yolo export model=yolov11m.pt format=onnx simplify=True dynamic=False imgsz=640
```

The exported ONNX file will be created in the same directory with the `.onnx` extension.

### 3. Prepare Class Names File

Create a `coco.names` file with COCO dataset class names (80 classes):

```bash
cat > coco.names << 'EOF'
person
bicycle
car
motorcycle
airplane
bus
train
truck
boat
traffic light
fire hydrant
stop sign
parking meter
bench
bird
cat
dog
horse
sheep
cow
elephant
bear
zebra
giraffe
backpack
umbrella
handbag
tie
suitcase
frisbee
skis
snowboard
sports ball
kite
baseball bat
baseball glove
skateboard
surfboard
tennis racket
bottle
wine glass
cup
fork
knife
spoon
bowl
banana
apple
sandwich
orange
broccoli
carrot
hot dog
pizza
donut
cake
chair
couch
potted plant
bed
dining table
toilet
tv
laptop
mouse
remote
keyboard
cell phone
microwave
oven
toaster
sink
refrigerator
book
clock
vase
scissors
teddy bear
hair drier
toothbrush
EOF
```

### 4. Place Model Files in Your Workspace

Copy the exported ONNX model and class names file to your ROS2 workspace:

```bash
# Navigate to your workspace
cd ~/yolobot_ws/src/yolobot_recognition/

# Create models directory
mkdir -p models

# Copy model files
cp yolov11n.onnx models/
cp coco.names models/
```

## Running the YOLOv11 Recognition Node

### Method 1: Using Default Parameters

```bash
ros2 run yolobot_recognition yolo_recognition_node
```

### Method 2: With Custom Parameters

```bash
ros2 run yolobot_recognition yolo_recognition_node \
  --ros-args \
  -p model_path:=/path/to/yolov11n.onnx \
  -p class_names_path:=/path/to/coco.names \
  -p conf_threshold:=0.25 \
  -p nms_threshold:=0.45 \
  -p input_width:=640 \
  -p input_height:=640 \
  -p use_cuda:=false
```

### Method 3: Using Launch File with Parameters

Create a launch file `yolov11_recognition.launch.py`:

```python
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.substitutions import LaunchConfiguration
from launch.actions import DeclareLaunchArgument
import os
from ament_index_python.packages import get_package_share_directory

def generate_launch_description():
    # Get package directory
    pkg_dir = get_package_share_directory('yolobot_recognition')
    
    # Declare launch arguments
    model_path_arg = DeclareLaunchArgument(
        'model_path',
        default_value=os.path.join(pkg_dir, 'models', 'yolov11n.onnx'),
        description='Path to YOLOv11 ONNX model'
    )
    
    class_names_arg = DeclareLaunchArgument(
        'class_names_path',
        default_value=os.path.join(pkg_dir, 'models', 'coco.names'),
        description='Path to class names file'
    )
    
    conf_threshold_arg = DeclareLaunchArgument(
        'conf_threshold',
        default_value='0.25',
        description='Confidence threshold for detections'
    )
    
    use_cuda_arg = DeclareLaunchArgument(
        'use_cuda',
        default_value='false',
        description='Use CUDA acceleration if available'
    )
    
    # Create node
    yolo_node = Node(
        package='yolobot_recognition',
        executable='yolo_recognition_node',
        name='yolov11_detector',
        output='screen',
        parameters=[{
            'model_path': LaunchConfiguration('model_path'),
            'class_names_path': LaunchConfiguration('class_names_path'),
            'conf_threshold': LaunchConfiguration('conf_threshold'),
            'nms_threshold': 0.45,
            'input_width': 640,
            'input_height': 640,
            'use_cuda': LaunchConfiguration('use_cuda')
        }]
    )
    
    return LaunchDescription([
        model_path_arg,
        class_names_arg,
        conf_threshold_arg,
        use_cuda_arg,
        yolo_node
    ])
```

Launch with:
```bash
ros2 launch yolobot_recognition yolov11_recognition.launch.py
```

## CUDA Acceleration (Optional)

For NVIDIA GPU acceleration:

1. Install CUDA Toolkit (11.x or 12.x)
2. Build OpenCV with CUDA support:

```bash
# Install dependencies
sudo apt-get install build-essential cmake git pkg-config

# Clone OpenCV
git clone https://github.com/opencv/opencv.git
git clone https://github.com/opencv/opencv_contrib.git

# Build with CUDA
cd opencv
mkdir build && cd build
cmake -D CMAKE_BUILD_TYPE=RELEASE \
      -D CMAKE_INSTALL_PREFIX=/usr/local \
      -D WITH_CUDA=ON \
      -D ENABLE_FAST_MATH=1 \
      -D CUDA_FAST_MATH=1 \
      -D WITH_CUBLAS=1 \
      -D OPENCV_EXTRA_MODULES_PATH=../../opencv_contrib/modules \
      -D BUILD_EXAMPLES=OFF ..

make -j$(nproc)
sudo make install
```

3. Set `use_cuda:=true` when launching the node

## Performance Tips

1. **Model Selection:**
   - Use `yolov11n` for real-time applications (>30 FPS)
   - Use `yolov11s` or `yolov11m` for better accuracy with acceptable speed
   - Use `yolov11l` or `yolov11x` only if you have powerful GPU

2. **Input Size:**
   - Default 640x640 is recommended
   - Lower resolution (e.g., 416x416) increases speed but reduces accuracy
   - Higher resolution (e.g., 1280x1280) improves accuracy but reduces speed

3. **Thresholds:**
   - `conf_threshold`: 0.25 is default, increase to reduce false positives
   - `nms_threshold`: 0.45 is default, controls overlap tolerance

4. **CUDA Acceleration:**
   - Provides 3-10x speedup on compatible NVIDIA GPUs
   - Requires OpenCV built with CUDA support

## Troubleshooting

### Model Not Found Error
```
Failed to load model: Can't open "yolov11n.onnx"
```
**Solution:** Check that the model path is correct and the file exists.

### OpenCV DNN Module Not Available
```
OpenCV has no DNN module
```
**Solution:** Install OpenCV with DNN support:
```bash
pip install opencv-contrib-python
```

### Low FPS Performance
**Solutions:**
- Use a smaller model (e.g., yolov11n instead of yolov11m)
- Reduce input resolution
- Enable CUDA acceleration
- Increase confidence threshold to reduce processing time

### CUDA Not Available
```
CUDA backend not available
```
**Solution:** Either:
- Set `use_cuda:=false` to use CPU
- Rebuild OpenCV with CUDA support (see CUDA Acceleration section)

## Additional Resources

- [Ultralytics YOLOv11 Documentation](https://docs.ultralytics.com/)
- [OpenCV DNN Module Documentation](https://docs.opencv.org/4.x/d2/d58/tutorial_table_of_content_dnn.html)
- [YOLOv11 GitHub Repository](https://github.com/ultralytics/ultralytics)

## Custom Training

To train YOLOv11 on your own dataset:

```python
from ultralytics import YOLO

# Load a pretrained model
model = YOLO('yolov11n.pt')

# Train on custom dataset
results = model.train(
    data='path/to/dataset.yaml',
    epochs=100,
    imgsz=640,
    batch=16
)

# Export trained model
model.export(format='onnx', simplify=True, dynamic=False)
```

Then use the exported custom model with the recognition node.
