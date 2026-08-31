#include <memory>
#include <vector>
#include <string>
#include <fstream>
#include <chrono>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "cv_bridge/cv_bridge.h"
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>

class YOLOv11Detector : public rclcpp::Node
{
public:
    YOLOv11Detector() : Node("yolov11_detector")
    {
        // Declare parameters
        this->declare_parameter<std::string>("model_path", "yolov11n.onnx");
        this->declare_parameter<std::string>("class_names_path", "coco.names");
        this->declare_parameter<float>("conf_threshold", 0.25);
        this->declare_parameter<float>("nms_threshold", 0.45);
        this->declare_parameter<int>("input_width", 640);
        this->declare_parameter<int>("input_height", 640);
        this->declare_parameter<bool>("use_cuda", false);
        
        // Get parameters
        this->get_parameter("model_path", model_path_);
        this->get_parameter("class_names_path", class_names_path_);
        this->get_parameter("conf_threshold", conf_threshold_);
        this->get_parameter("nms_threshold", nms_threshold_);
        this->get_parameter("input_width", input_width_);
        this->get_parameter("input_height", input_height_);
        this->get_parameter("use_cuda", use_cuda_);

        // Load class names
        load_class_names();

        // Load YOLO model
        try {
            net_ = cv::dnn::readNetFromONNX(model_path_);
            
            if (use_cuda_) {
                RCLCPP_INFO(this->get_logger(), "Attempting to use CUDA backend");
                net_.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
                net_.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);
            } else {
                RCLCPP_INFO(this->get_logger(), "Using CPU backend");
                net_.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
                net_.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
            }
            
            RCLCPP_INFO(this->get_logger(), "YOLOv11 model loaded successfully: %s", model_path_.c_str());
        } catch (const cv::Exception& e) {
            RCLCPP_ERROR(this->get_logger(), "Failed to load model: %s", e.what());
            throw;
        }

        // Create subscription
        subscription_ = this->create_subscription<sensor_msgs::msg::Image>(
            "rgb_cam/image_raw", 10,
            std::bind(&YOLOv11Detector::image_callback, this, std::placeholders::_1));

        RCLCPP_INFO(this->get_logger(), "YOLOv11 Detector node initialized");
        RCLCPP_INFO(this->get_logger(), "Confidence threshold: %.2f", conf_threshold_);
        RCLCPP_INFO(this->get_logger(), "NMS threshold: %.2f", nms_threshold_);
    }

private:
    void load_class_names()
    {
        std::ifstream ifs(class_names_path_);
        if (!ifs.is_open()) {
            RCLCPP_WARN(this->get_logger(), "Could not open class names file: %s", class_names_path_.c_str());
            RCLCPP_INFO(this->get_logger(), "Using default COCO class names");
            // Default COCO classes
            class_names_ = {
                "person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck", "boat",
                "traffic light", "fire hydrant", "stop sign", "parking meter", "bench", "bird", "cat",
                "dog", "horse", "sheep", "cow", "elephant", "bear", "zebra", "giraffe", "backpack",
                "umbrella", "handbag", "tie", "suitcase", "frisbee", "skis", "snowboard", "sports ball",
                "kite", "baseball bat", "baseball glove", "skateboard", "surfboard", "tennis racket",
                "bottle", "wine glass", "cup", "fork", "knife", "spoon", "bowl", "banana", "apple",
                "sandwich", "orange", "broccoli", "carrot", "hot dog", "pizza", "donut", "cake", "chair",
                "couch", "potted plant", "bed", "dining table", "toilet", "tv", "laptop", "mouse", "remote",
                "keyboard", "cell phone", "microwave", "oven", "toaster", "sink", "refrigerator", "book",
                "clock", "vase", "scissors", "teddy bear", "hair drier", "toothbrush"
            };
        } else {
            std::string line;
            while (std::getline(ifs, line)) {
                class_names_.push_back(line);
            }
            RCLCPP_INFO(this->get_logger(), "Loaded %zu class names", class_names_.size());
        }
    }

    cv::Mat preprocess(const cv::Mat& img)
    {
        cv::Mat blob;
        // YOLOv11 expects RGB input with values scaled to [0, 1]
        cv::dnn::blobFromImage(img, blob, 1.0/255.0, 
                              cv::Size(input_width_, input_height_), 
                              cv::Scalar(0, 0, 0), 
                              true, false);
        return blob;
    }

    void postprocess(cv::Mat& frame, const std::vector<cv::Mat>& outs)
    {
        std::vector<int> class_ids;
        std::vector<float> confidences;
        std::vector<cv::Rect> boxes;

        // YOLOv11 output format: [batch, 84, num_detections] for COCO (80 classes)
        // First 4 values are [x_center, y_center, width, height]
        // Remaining values are class scores
        
        for (size_t i = 0; i < outs.size(); ++i) {
            auto output = outs[i];
            
            // Transpose if needed: from [1, num_classes+4, num_detections] to [num_detections, num_classes+4]
            if (output.dims == 3) {
                output = output.reshape(1, output.size[1]); // Flatten to 2D
            }
            
            // Get number of detections and features per detection
            int num_detections = output.rows;
            int num_features = output.cols;
            
            if (num_features < 5) continue; // Need at least x, y, w, h, and one class score

            for (int j = 0; j < num_detections; ++j) {
                const float* data = output.ptr<float>(j);
                
                // Extract box coordinates (center format)
                float center_x = data[0];
                float center_y = data[1];
                float width = data[2];
                float height = data[3];
                
                // Find class with highest score
                cv::Mat scores = output.row(j).colRange(4, num_features);
                cv::Point class_id_point;
                double confidence;
                cv::minMaxLoc(scores, nullptr, &confidence, nullptr, &class_id_point);
                
                if (confidence > conf_threshold_) {
                    // Scale coordinates to original image size
                    int left = static_cast<int>((center_x - width / 2) * frame.cols / input_width_);
                    int top = static_cast<int>((center_y - height / 2) * frame.rows / input_height_);
                    int box_width = static_cast<int>(width * frame.cols / input_width_);
                    int box_height = static_cast<int>(height * frame.rows / input_height_);
                    
                    boxes.push_back(cv::Rect(left, top, box_width, box_height));
                    confidences.push_back(static_cast<float>(confidence));
                    class_ids.push_back(class_id_point.x);
                }
            }
        }

        // Apply Non-Maximum Suppression
        std::vector<int> indices;
        cv::dnn::NMSBoxes(boxes, confidences, conf_threshold_, nms_threshold_, indices);

        // Draw bounding boxes
        for (size_t i = 0; i < indices.size(); ++i) {
            int idx = indices[i];
            cv::Rect box = boxes[idx];
            
            // Draw rectangle
            int class_id = class_ids[idx];
            cv::Scalar color = get_color(class_id);
            cv::rectangle(frame, box, color, 2);
            
            // Draw label
            std::string label = class_names_[class_id] + ": " + 
                              cv::format("%.2f", confidences[idx]);
            
            int baseline;
            cv::Size label_size = cv::getTextSize(label, cv::FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseline);
            
            int top = std::max(box.y, label_size.height);
            cv::rectangle(frame, cv::Point(box.x, top - label_size.height),
                         cv::Point(box.x + label_size.width, top + baseline),
                         color, cv::FILLED);
            cv::putText(frame, label, cv::Point(box.x, top),
                       cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 0), 1);
        }

        // Display detection count
        std::string info = "Detections: " + std::to_string(indices.size());
        cv::putText(frame, info, cv::Point(10, 30),
                   cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(0, 255, 0), 2);
    }

    cv::Scalar get_color(int class_id)
    {
        // Generate consistent colors for each class
        int offset = class_id * 123457 % 255;
        return cv::Scalar((offset) % 255, (offset + 85) % 255, (offset + 170) % 255);
    }

    void image_callback(const sensor_msgs::msg::Image::SharedPtr msg)
    {
        auto start_time = std::chrono::high_resolution_clock::now();
        
        // Convert ROS image to OpenCV image
        cv_bridge::CvImagePtr cv_ptr;
        try {
            cv_ptr = cv_bridge::toCvCopy(msg, sensor_msgs::image_encodings::BGR8);
        } catch (cv_bridge::Exception& e) {
            RCLCPP_ERROR(this->get_logger(), "cv_bridge exception: %s", e.what());
            return;
        }

        cv::Mat frame = cv_ptr->image;
        
        // Preprocess
        cv::Mat blob = preprocess(frame);
        
        // Set input
        net_.setInput(blob);
        
        // Forward pass
        std::vector<cv::Mat> outs;
        net_.forward(outs, net_.getUnconnectedOutLayersNames());
        
        // Postprocess
        postprocess(frame, outs);
        
        // Calculate inference time
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        
        // Display FPS
        float fps = 1000.0f / duration.count();
        std::string fps_text = "FPS: " + cv::format("%.1f", fps);
        cv::putText(frame, fps_text, cv::Point(10, 60),
                   cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 255, 0), 2);
        
        // Show image
        cv::imshow("YOLOv11 Detection", frame);
        cv::waitKey(1);
    }

    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr subscription_;
    cv::dnn::Net net_;
    std::vector<std::string> class_names_;
    
    std::string model_path_;
    std::string class_names_path_;
    float conf_threshold_;
    float nms_threshold_;
    int input_width_;
    int input_height_;
    bool use_cuda_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    
    try {
        auto node = std::make_shared<YOLOv11Detector>();
        rclcpp::spin(node);
    } catch (const std::exception& e) {
        RCLCPP_ERROR(rclcpp::get_logger("rclcpp"), "Exception: %s", e.what());
        return 1;
    }
    
    rclcpp::shutdown();
    cv::destroyAllWindows();
    return 0;
}
