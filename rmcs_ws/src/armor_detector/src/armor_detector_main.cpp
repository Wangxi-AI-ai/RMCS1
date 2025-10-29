#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <geometry_msgs/msg/point_stamped.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <hikcamera/image_capturer.hpp>
#include <thread>
#include <mutex>
#include <chrono>

#include "armor_detector/armor_detector.hpp"
#include "armor_detector/kalman_filter.hpp"

class ArmorDetectorNode : public rclcpp::Node {
public:
    ArmorDetectorNode()
        : Node("armor_detector")
        , running_(false) {
        
        RCLCPP_INFO(get_logger(), "Initializing Armor Detector Node...");
        
        // 声明参数
        this->declare_parameter("camera.invert_image", false);
        this->declare_parameter("camera.exposure_time", 5000);
        this->declare_parameter("camera.gain", 10.0);
        this->declare_parameter("camera.image_type", "bgr8");
        this->declare_parameter("topics.image", "/camera/image_raw");
        this->declare_parameter("topics.detection_image", "/armor_detector/detection_image");
        this->declare_parameter("detection.target_color", 0);
        this->declare_parameter("detection.red_threshold", 60);
        this->declare_parameter("detection.blue_threshold", 100);
        this->declare_parameter("detection.min_area", 10000.0);
        this->declare_parameter("detection.max_area", 100000.0);
        this->declare_parameter("detection.min_aspect_ratio", 1.5);
        this->declare_parameter("detection.max_aspect_ratio", 10.0);
        this->declare_parameter("detection.binary_threshold", 128);
        this->declare_parameter("detection.morph_kernel_size", 3);
        this->declare_parameter("prediction.time_ahead", 1.0);
        this->declare_parameter("display.enable", true);
        
        // 获取参数
        loadParameters();
        
        // 初始化相机
        initCamera();
        
        // 初始化检测器
        detector_ = std::make_unique<armor_detector::ArmorDetector>(detection_params_);
        
        // 初始化跟踪器
        tracker_ = std::make_unique<armor_detector::ArmorTracker>();
        
        // 创建发布器
        image_pub_ = this->create_publisher<sensor_msgs::msg::Image>(image_topic_, 10);
        detection_image_pub_ = this->create_publisher<sensor_msgs::msg::Image>(detection_image_topic_, 10);
        
        // 创建二值化图像发布器
        binary_image_pub_ = this->create_publisher<sensor_msgs::msg::Image>("/armor_detector/binary_image", 10);
        
        // 启动相机线程
        running_ = true;
        camera_thread_ = std::thread(&ArmorDetectorNode::cameraLoop, this);
        
        RCLCPP_INFO(get_logger(), "Armor Detector Node initialized successfully!");
    }
    
    ~ArmorDetectorNode() {
        running_ = false;
        if (camera_thread_.joinable()) {
            camera_thread_.join();
        }
    }

private:
    void loadParameters() {
        camera_profile_.invert_image = get_parameter("camera.invert_image").as_bool();
        camera_profile_.exposure_time = std::chrono::microseconds(
            get_parameter("camera.exposure_time").as_int());
        camera_profile_.gain = static_cast<float>(
            get_parameter("camera.gain").as_double());
        
        image_topic_ = get_parameter("topics.image").as_string();
        detection_image_topic_ = get_parameter("topics.detection_image").as_string();
        image_type_ = get_parameter("camera.image_type").as_string();
        
        detection_params_.target_color = get_parameter("detection.target_color").as_int();
        detection_params_.red_threshold = 60;
        detection_params_.blue_threshold = get_parameter("detection.blue_threshold").as_int();
        detection_params_.min_area = 10000.0;
        detection_params_.max_area = 100000.0;
        detection_params_.min_aspect_ratio = 1.0;
        detection_params_.max_aspect_ratio = 5.0;
        
        // 二值化阈值参数
        binary_threshold_ = get_parameter("detection.binary_threshold").as_int();
        morph_kernel_size_ = get_parameter("detection.morph_kernel_size").as_int();
        
        prediction_time_ = 1.0;
        enable_display_ = get_parameter("display.enable").as_bool();
        
        RCLCPP_INFO(get_logger(), "Parameters loaded:");
        RCLCPP_INFO(get_logger(), "  - Target color: %s", 
                   detection_params_.target_color == 0 ? "RED" : "BLUE");
        RCLCPP_INFO(get_logger(), "  - Prediction time: %.2f seconds", prediction_time_);
        RCLCPP_INFO(get_logger(), "  - Display enabled: %s", enable_display_ ? "true" : "false");
    }
    
    void initCamera() {
        try {
            camera_ = std::make_unique<hikcamera::ImageCapturer>(camera_profile_);
            RCLCPP_INFO(get_logger(), "Camera initialized successfully!");
        } catch (const std::exception& e) {
            RCLCPP_ERROR(get_logger(), "Failed to initialize camera: %s", e.what());
            throw;
        }
    }
    
    void cameraLoop() {
        RCLCPP_INFO(get_logger(), "Camera loop started");
        
        auto last_time = std::chrono::steady_clock::now();
        
        while (running_ && rclcpp::ok()) {
            try {
                cv::Mat frame = camera_->read();
                
                if (frame.empty()) {
                    RCLCPP_WARN(get_logger(), "Received empty frame from camera");
                    continue;
                }
                
                auto current_time = std::chrono::steady_clock::now();
                double timestamp = std::chrono::duration<double>(
                    current_time.time_since_epoch()).count();
                
                // 发布原始图像
                publishImage(frame, image_pub_);
                
                // 生成高质量的二值化图像
                cv::Mat binary = generateBinaryImage(frame);
                
                // 发布二值化图像
                publishImage(binary, binary_image_pub_);
                
                // 显示原始和二值化图像窗口
                if (enable_display_) {
                    cv::imshow("Armor Detection", frame);
                    cv::imshow("Binary Armor Detection", binary);
                    cv::waitKey(1);
                }
                
                // 处理原始图像（用于检测和跟踪）
                processFrame(frame, timestamp);
                
                // 计算FPS
                auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                    current_time - last_time);
                
                if (duration.count() > 0) {
                    double fps = 1000.0 / duration.count();
                    
                    if (enable_display_) {
                        cv::putText(frame,
                                   "FPS: " + std::to_string(static_cast<int>(fps)),
                                   cv::Point(10, 30),
                                   cv::FONT_HERSHEY_SIMPLEX,
                                   1.0,
                                   cv::Scalar(0, 255, 0),
                                   2);
                    }
                }
                
                last_time = current_time;
                
                // 发布检测结果图像
                publishImage(frame, detection_image_pub_);
                
            } catch (const std::exception& e) {
                RCLCPP_ERROR(get_logger(), "Error in camera loop: %s", e.what());
            }
        }
        
        if (enable_display_) {
            cv::destroyAllWindows();
        }
        
        RCLCPP_INFO(get_logger(), "Camera loop stopped");
    }
    
    void processFrame(cv::Mat& frame, double timestamp) {
        auto armors = detector_->detect(frame, timestamp);
        
        if (armors.empty()) {
            return;
        }
        
        std::vector<cv::Point2f> centers;
        for (const auto& armor : armors) {
            centers.push_back(armor.center);
        }
        
        auto tracked = tracker_->update(centers, timestamp);
        
        detector_->drawResults(frame, armors);
        
        drawTrackingResults(frame, tracked);
        
        drawPredictions(frame);
    }
    
    void drawTrackingResults(cv::Mat& frame, 
                            const std::vector<armor_detector::ArmorTracker::TrackedArmor>& tracked) {
        for (const auto& armor : tracked) {
            std::string id_text = "ID:" + std::to_string(armor.id);
            cv::putText(frame, id_text,
                       cv::Point(armor.last_position.x + 20, armor.last_position.y),
                       cv::FONT_HERSHEY_SIMPLEX, 0.5, 
                       cv::Scalar(255, 255, 0), 2);
            
            cv::Point2f velocity = armor.filter.getVelocity();
            cv::Point2f end_point = armor.last_position + velocity * 0.1f;
            cv::arrowedLine(frame, armor.last_position, end_point,
                          cv::Scalar(0, 255, 255), 2);
        }
    }
    
    void drawPredictions(cv::Mat& frame) {
        auto predictions = tracker_->predictFuture(prediction_time_);
        
        for (const auto& pred_pos : predictions) {
            cv::circle(frame, pred_pos, 10, cv::Scalar(255, 0, 255), 2);
            cv::circle(frame, pred_pos, 3, cv::Scalar(255, 0, 255), -1);
            
            std::string pred_text = "Pred(" + 
                std::to_string(static_cast<int>(prediction_time_ * 1000)) + "ms)";
            cv::putText(frame, pred_text,
                       cv::Point(pred_pos.x - 40, pred_pos.y - 20),
                       cv::FONT_HERSHEY_SIMPLEX, 0.5,
                       cv::Scalar(255, 0, 255), 2);
        }
        
        std::string time_text = "Prediction: " + 
            std::to_string(static_cast<int>(prediction_time_ * 1000)) + " ms";
        cv::putText(frame, time_text,
                   cv::Point(10, frame.rows - 20),
                   cv::FONT_HERSHEY_SIMPLEX, 0.7,
                   cv::Scalar(255, 0, 255), 2);
    }
    
    void publishImage(const cv::Mat& image,
                     rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr pub) {
        if (pub->get_subscription_count() == 0) {
            return;
        }
        
        sensor_msgs::msg::Image msg;
        std_msgs::msg::Header header;
        header.stamp = this->now();
        header.frame_id = "camera";
        
        // 根据图像通道数确定编码类型
        std::string encoding = (image.channels() == 1) ? "mono8" : image_type_;
        cv_bridge::CvImage cv_image(header, encoding, image);
        msg = *cv_image.toImageMsg();
        pub->publish(msg);
    }
    
    hikcamera::ImageCapturer::CameraProfile camera_profile_;
    std::unique_ptr<hikcamera::ImageCapturer> camera_;
    std::thread camera_thread_;
    std::atomic<bool> running_;
    
    std::unique_ptr<armor_detector::ArmorDetector> detector_;
    std::unique_ptr<armor_detector::ArmorTracker> tracker_;
    armor_detector::DetectionParams detection_params_;
    
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_pub_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr detection_image_pub_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr binary_image_pub_;
    
    std::string image_topic_;
    std::string detection_image_topic_;
    std::string image_type_;
    double prediction_time_;
    bool enable_display_;
    
    // 二值化参数
    int binary_threshold_ = 128;
    int morph_kernel_size_ = 3;
    
    cv::Mat generateBinaryImage(const cv::Mat& frame) {
        cv::Mat gray, binary;
        
        // 转换为灰度图
        if (frame.channels() == 3) {
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
        } else {
            gray = frame.clone();
        }
        
        // 使用固定阈值进行二值化
        cv::threshold(gray, binary, binary_threshold_, 255, cv::THRESH_BINARY);
        
        // 可选：形态学操作去除噪声
        if (morph_kernel_size_ > 0) {
            cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT,
                cv::Size(morph_kernel_size_, morph_kernel_size_));
            cv::morphologyEx(binary, binary, cv::MORPH_CLOSE, kernel);
            cv::morphologyEx(binary, binary, cv::MORPH_OPEN, kernel);
        }
        
        return binary;
    }
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    
    try {
        auto node = std::make_shared<ArmorDetectorNode>();
        rclcpp::spin(node);
    } catch (const std::exception& e) {
        RCLCPP_ERROR(rclcpp::get_logger("armor_detector"), "Exception: %s", e.what());
        return 1;
    }
    
    rclcpp::shutdown();
    return 0;
}
