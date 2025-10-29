#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <geometry_msgs/msg/point_stamped.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <hikcamera/image_capturer.hpp>
#include <rmcs_executor/component.hpp>
#include <thread>
#include <mutex>
#include <chrono>

#include "armor_detector/armor_detector.hpp"
#include "armor_detector/kalman_filter.hpp"

namespace armor_detector {

class ArmorDetectorNode 
    : public rmcs_executor::Component
    , public rclcpp::Node {
public:
    ArmorDetectorNode()
        : Node(get_component_name(), 
               rclcpp::NodeOptions().automatically_declare_parameters_from_overrides(true))
        , logger_(get_logger())
        , running_(false) {
        
        RCLCPP_INFO(logger_, "Initializing Armor Detector Node...");
        
        // 获取参数
        loadParameters();
        
        // 初始化相机
        initCamera();
        
        // 初始化检测器
        detector_ = std::make_unique<ArmorDetector>(detection_params_);
        
        // 初始化跟踪器
        tracker_ = std::make_unique<ArmorTracker>();
        
        // 创建发布器
        image_pub_ = this->create_publisher<sensor_msgs::msg::Image>(
            image_topic_, 10);
        
        detection_image_pub_ = this->create_publisher<sensor_msgs::msg::Image>(
            detection_image_topic_, 10);
        
        // 创建持久的二值化图像发布器
        binary_image_pub_ = this->create_publisher<sensor_msgs::msg::Image>(
            "/armor_detector/binary_image", 10);

        // 启动相机线程
        running_ = true;
        camera_thread_ = std::thread(&ArmorDetectorNode::cameraLoop, this);
        
        RCLCPP_INFO(logger_, "Armor Detector Node initialized successfully!");
    }
    
    ~ArmorDetectorNode() {
        running_ = false;
        if (camera_thread_.joinable()) {
            camera_thread_.join();
        }
    }
    
    void update() override {
        // 主更新循环在相机线程中运行
    }

private:
    void loadParameters() {
        // 相机参数
        camera_profile_.invert_image = get_parameter("camera.invert_image").as_bool();
        camera_profile_.exposure_time = std::chrono::microseconds(
            get_parameter("camera.exposure_time").as_int());
        camera_profile_.gain = static_cast<float>(
            get_parameter("camera.gain").as_double());
        
        image_topic_ = get_parameter("topics.image").as_string();
        detection_image_topic_ = get_parameter("topics.detection_image").as_string();
        image_type_ = get_parameter("camera.image_type").as_string();
        
        // 检测参数
        detection_params_.target_color = get_parameter("detection.target_color").as_int();
        detection_params_.red_threshold = get_parameter("detection.red_threshold").as_int();
        detection_params_.blue_threshold = get_parameter("detection.blue_threshold").as_int();
        detection_params_.min_area = get_parameter("detection.min_area").as_double();
        detection_params_.max_area = get_parameter("detection.max_area").as_double();
        detection_params_.min_aspect_ratio = get_parameter("detection.min_aspect_ratio").as_double();
        detection_params_.max_aspect_ratio = get_parameter("detection.max_aspect_ratio").as_double();
        
        // 二值化阈值参数
        binary_threshold_ = get_parameter("detection.binary_threshold").as_int();
        
        // 预测参数
        prediction_time_ = get_parameter("prediction.time").as_double();
        enable_display_ = get_parameter("display.enable").as_bool();
        // 强制开启显示功能，绕过运行环境自动禁用
        enable_display_ = true;
        
        RCLCPP_INFO(logger_, "Parameters loaded:");
        RCLCPP_INFO(logger_, "  - Target color: %s", 
                   detection_params_.target_color == 0 ? "RED" : "BLUE");
        RCLCPP_INFO(logger_, "  - Binary threshold: %d", binary_threshold_);
        RCLCPP_INFO(logger_, "  - Prediction time: %.2f seconds", prediction_time_);
        RCLCPP_INFO(logger_, "  - Display enabled: %s", enable_display_ ? "true" : "false");
    }
    
    void initCamera() {
        try {
            camera_ = std::make_unique<hikcamera::ImageCapturer>(camera_profile_);
            RCLCPP_INFO(logger_, "Camera initialized successfully!");
        } catch (const std::exception& e) {
            RCLCPP_ERROR(logger_, "Failed to initialize camera: %s", e.what());
            throw;
        }
    }
    
    void cameraLoop() {
        RCLCPP_INFO(logger_, "Camera loop started");
        
        cv::Mat display_image;
        auto last_time = std::chrono::steady_clock::now();
        
        while (running_ && rclcpp::ok()) {
            try {
                // 获取相机图像
                cv::Mat frame = camera_->read();
                
                if (frame.empty()) {
                    RCLCPP_WARN(logger_, "Received empty frame from camera");
                    continue;
                }
                
                // 添加测试窗口，确认图像获取正常
                if (enable_display_) {
                    cv::Mat test_frame = frame.clone();
                    cv::rectangle(test_frame, cv::Point(10, 10), cv::Point(100, 60), cv::Scalar(0, 255, 0), 2);
                    cv::putText(test_frame, "CAMERA", cv::Point(15, 40), cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 255, 0), 2);
                    cv::imshow("Camera Test", test_frame);
                    cv::waitKey(1);
                }
                
                // 获取当前时间戳
                auto current_time = std::chrono::steady_clock::now();
                double timestamp = std::chrono::duration<double>(
                    current_time.time_since_epoch()).count();
                
                // 发布原始图像
                publishImage(frame, image_pub_, image_type_);
                
                // 生成高质量的二值化图像
                cv::Mat binary_image = generateBinaryImage(frame);
                
                // 发布二值化图像到专门的话题
                publishImage(binary_image, binary_image_pub_, "mono8");
                
                // 显示二值化图像窗口
                if (enable_display_) {
                    cv::imshow("Binary Armor Detection", binary_image);
                    cv::waitKey(1);
                }

                // 处理图像
                processFrame(frame, timestamp);
                
                // 添加调试信息，确认处理后的图像内容
                std::cout << "准备发布处理后的图像" << std::endl;
                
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
                
                // 显示处理后的图像
                if (enable_display_) {
                    cv::imshow("Detection Result", frame);
                    cv::waitKey(1);
                }
                
                // 发布检测结果图像
                publishImage(frame, detection_image_pub_, image_type_);
                std::cout << "已发布处理后的图像" << std::endl;
                
            } catch (const std::exception& e) {
                RCLCPP_ERROR(logger_, "Error in camera loop: %s", e.what());
            }
        }
        
        if (enable_display_) {
            RCLCPP_INFO(logger_, "Press any key to close windows...");
            cv::waitKey(5000);  // 等待5秒让用户看到窗口
            cv::destroyAllWindows();
        }
        
        RCLCPP_INFO(logger_, "Camera loop stopped");
    }
    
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
    
    void processFrame(cv::Mat& frame, double timestamp) {
        // 检测装甲板
        auto armors = detector_->detect(frame, timestamp);
        
        std::cout << "processFrame: 检测到 " << armors.size() << " 个装甲板" << std::endl;
        
        // 即使没有检测到装甲板，也调用绘制函数以显示调试信息
        std::cout << "processFrame: 调用drawResults函数" << std::endl;
        detector_->drawResults(frame, armors);
        
        if (armors.empty()) {
            std::cout << "processFrame: 没有检测到装甲板，但仍然显示调试信息" << std::endl;
            return;
        }
        
        // 提取中心点用于跟踪
        std::vector<cv::Point2f> centers;
        for (const auto& armor : armors) {
            centers.push_back(armor.center);
        }
        
        // 更新跟踪器
        auto tracked = tracker_->update(centers, timestamp);
        
        // 绘制检测结果
        std::cout << "processFrame: 调用drawResults函数" << std::endl;
        detector_->drawResults(frame, armors);
        
        // 绘制跟踪和预测结果
        drawTrackingResults(frame, tracked);
        
        // 绘制预测位置
        drawPredictions(frame);
    }
    
    void drawTrackingResults(cv::Mat& frame, 
                            const std::vector<ArmorTracker::TrackedArmor>& tracked) {
        for (const auto& armor : tracked) {
            // 绘制跟踪ID
            std::string id_text = "ID:" + std::to_string(armor.id);
            cv::putText(frame, id_text,
                       cv::Point(armor.last_position.x + 20, armor.last_position.y),
                       cv::FONT_HERSHEY_SIMPLEX, 0.5, 
                       cv::Scalar(255, 255, 0), 2);
            
            // 绘制速度向量
            cv::Point2f velocity = armor.filter.getVelocity();
            cv::Point2f end_point = armor.last_position + velocity * 0.1f;
            cv::arrowedLine(frame, armor.last_position, end_point,
                          cv::Scalar(0, 255, 255), 2);
        }
    }
    
    void drawPredictions(cv::Mat& frame) {
        // 预测未来位置
        auto predictions = tracker_->predictFuture(prediction_time_);
        
        for (const auto& pred_pos : predictions) {
            // 绘制预测位置
            cv::circle(frame, pred_pos, 10, cv::Scalar(255, 0, 255), 2);
            cv::circle(frame, pred_pos, 3, cv::Scalar(255, 0, 255), -1);
            
            // 添加文本说明
            std::string pred_text = "Pred(" + 
                std::to_string(static_cast<int>(prediction_time_ * 1000)) + "ms)";
            cv::putText(frame, pred_text,
                       cv::Point(pred_pos.x - 40, pred_pos.y - 20),
                       cv::FONT_HERSHEY_SIMPLEX, 0.5,
                       cv::Scalar(255, 0, 255), 2);
        }
        
        // 绘制预测时间信息
        std::string time_text = "Prediction: " + 
            std::to_string(static_cast<int>(prediction_time_ * 1000)) + " ms";
        cv::putText(frame, time_text,
                   cv::Point(10, frame.rows - 20),
                   cv::FONT_HERSHEY_SIMPLEX, 0.7,
                   cv::Scalar(255, 0, 255), 2);
    }
    
    void publishImage(const cv::Mat& image, 
                     rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr pub,
                     const std::string& encoding) {
        if (pub->get_subscription_count() == 0) {
            return;
        }
        
        sensor_msgs::msg::Image msg;
        std_msgs::msg::Header header;
        header.stamp = this->now();
        header.frame_id = "camera";
        
        // 使用指定的编码格式发布图像
        cv_bridge::CvImage cv_image(header, encoding, image);
        msg = *cv_image.toImageMsg();
        pub->publish(msg);
    }
    
    // 成员变量
    rclcpp::Logger logger_;
    
    // 相机
    hikcamera::ImageCapturer::CameraProfile camera_profile_;
    std::unique_ptr<hikcamera::ImageCapturer> camera_;
    std::thread camera_thread_;
    std::atomic<bool> running_;
    
    // 检测和跟踪
    std::unique_ptr<ArmorDetector> detector_;
    std::unique_ptr<ArmorTracker> tracker_;
    DetectionParams detection_params_;
    
    // ROS2发布器
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_pub_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr detection_image_pub_;
    
    // 专门的二值化图像发布器
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr binary_image_pub_;

    // 参数
    std::string image_topic_;
    std::string detection_image_topic_;
    std::string image_type_;
    double prediction_time_;
    bool enable_display_;
    
    // 二值化参数
    int binary_threshold_ = 128;
    int morph_kernel_size_ = 3;
};

} // namespace armor_detector

#include <pluginlib/class_list_macros.hpp>
PLUGINLIB_EXPORT_CLASS(armor_detector::ArmorDetectorNode, rmcs_executor::Component)
