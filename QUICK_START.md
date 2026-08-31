# Quick Start Guide - YOLOBot C++/YOLOv11

Get up and running with the C++ YOLOBot in 5 minutes!

## Prerequisites Check

```bash
# Check ROS2 installation
ros2 --version
# Should show: ros2 cli version: humble

# Check OpenCV installation
pkg-config --modversion opencv4
# Should show: 4.5.x or higher

# Check Python for model export
python3 --version
# Should show: Python 3.8 or higher
```

## Quick Setup (5 Steps)

### 1️⃣ Install Dependencies (2 minutes)
```bash
# Install system dependencies
sudo apt-get update
sudo apt-get install -y build-essential cmake libopencv-dev \
  ros-humble-rclcpp ros-humble-cv-bridge

# Install Python package for model export
pip install ultralytics
```

### 2️⃣ Build Workspace (1 minute)
```bash
# Navigate to workspace
cd ~/yolobot_ws  # or wherever you cloned yolobot

# Install ROS dependencies
rosdep install --from-paths src --ignore-src --rosdistro humble -y

# Build
colcon build --symlink-install

# Source
source install/setup.bash
```

### 3️⃣ Get YOLOv11 Model (1 minute)
```bash
# Export YOLOv11 nano model (fastest)
python3 << EOF
from ultralytics import YOLO
model = YOLO('yolov11n.pt')
model.export(format='onnx', simplify=True, dynamic=False, imgsz=640)
EOF

# Create models directory and move model
mkdir -p src/yolobot_recognition/models
mv yolov11n.onnx src/yolobot_recognition/models/
```

### 4️⃣ Launch Simulation (30 seconds)
```bash
# Terminal 1: Start Gazebo
source install/setup.bash
ros2 launch yolobot_gazebo yolobot_launch.py
```

### 5️⃣ Start Robot & Detection (30 seconds)
```bash
# Terminal 2: Robot control
source install/setup.bash
ros2 run yolobot_control robot_control_node

# Terminal 3: Keyboard control
source install/setup.bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args --remap __ns:=/yolobot

# Terminal 4: YOLOv11 detection
source install/setup.bash
ros2 run yolobot_recognition yolo_recognition_node \
  --ros-args -p model_path:=$(pwd)/src/yolobot_recognition/models/yolov11n.onnx
```

## 🎮 Usage

**Keyboard Controls (in Terminal 3):**
- `i` - Move forward
- `k` - Stop
- `,` - Move backward
- `j` - Turn left
- `l` - Turn right

**Detection Window:**
- Green boxes: Detected objects
- Labels show: class name + confidence score
- Top-left: Detection count
- Top-right: FPS

## 🚀 Quick Commands Reference

### Build & Run
```bash
# Rebuild single package
colcon build --packages-select yolobot_recognition

# Run with parameters
ros2 run yolobot_recognition yolo_recognition_node \
  --ros-args \
  -p model_path:=/path/to/yolov11n.onnx \
  -p conf_threshold:=0.3 \
  -p use_cuda:=false

# Run with launch file
ros2 launch yolobot_recognition yolov11_recognition.launch.py \
  conf_threshold:=0.3
```

### Model Selection
```bash
# Nano (fastest - recommended for CPU)
-p model_path:=models/yolov11n.onnx

# Small (balanced)
-p model_path:=models/yolov11s.onnx

# Medium (better accuracy)
-p model_path:=models/yolov11m.onnx
```

### Common Parameters
```bash
# Confidence threshold (higher = fewer detections)
-p conf_threshold:=0.25    # Default
-p conf_threshold:=0.5     # More strict

# Enable CUDA (requires CUDA-enabled OpenCV)
-p use_cuda:=true

# Change input resolution
-p input_width:=416 -p input_height:=416    # Faster
-p input_width:=640 -p input_height:=640    # Default
-p input_width:=1280 -p input_height:=1280  # More accurate
```

## 🔧 Troubleshooting Quick Fixes

### "Model not found"
```bash
# Check model exists
ls src/yolobot_recognition/models/yolov11n.onnx

# Use absolute path
ros2 run yolobot_recognition yolo_recognition_node \
  --ros-args -p model_path:=$HOME/yolobot_ws/src/yolobot_recognition/models/yolov11n.onnx
```

### "No image received"
```bash
# Check if camera topic is publishing
ros2 topic echo /rgb_cam/image_raw --once

# Check if Gazebo is running
ros2 node list | grep gazebo
```

### Low FPS
```bash
# Use smaller model
# yolov11x → yolov11m → yolov11s → yolov11n

# Reduce resolution
-p input_width:=416 -p input_height:=416

# Enable CUDA (if available)
-p use_cuda:=true
```

### Build errors
```bash
# Clean and rebuild
rm -rf build/ install/ log/
colcon build --symlink-install

# Install missing dependencies
rosdep install --from-paths src --ignore-src -y
```

## 📊 Expected Performance

| Model | CPU FPS | GPU FPS | Accuracy |
|-------|---------|---------|----------|
| yolov11n | 15-25 | 80-120 | Good |
| yolov11s | 10-18 | 60-90 | Better |
| yolov11m | 6-12 | 40-60 | Best |

*CPU: Intel i7-10th Gen, GPU: RTX 3060*

## 🎯 Next Steps

1. **Better accuracy?** → Try yolov11s or yolov11m model
2. **Faster inference?** → Enable CUDA or reduce resolution
3. **Custom objects?** → Train custom YOLOv11 (see YOLOV11_SETUP.md)
4. **More details?** → Read full README.md and MIGRATION_GUIDE.md

## 📚 Documentation

- **Full Setup:** [README.md](README.md)
- **Model Guide:** [YOLOV11_SETUP.md](YOLOV11_SETUP.md)

## ❓ Still Stuck?

1. Check logs: `ros2 run yolobot_recognition yolo_recognition_node --ros-args --log-level debug`
2. Verify dependencies: All commands in step 1 should work
3. Use GitHub issues for help

---

**🎉 That's it! You should now see object detection working in the window.**

Press `Ctrl+C` in each terminal to stop the nodes when done.
