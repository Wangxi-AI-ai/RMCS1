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
        detection_params_.min_area = 40000.0;
        detection_params_.max_area = 400000.0;
        detection_params_.min_aspect_ratio = get_parameter("detection.min_aspect_ratio").as_double();
        detection_params_.max_aspect_ratio = get_parameter("detection.max_aspect_ratio").as_double();
        
        
        // 预测参数
        prediction_time_ = get_parameter("prediction.time").as_double();
        enable_display_ = get_parameter("display.enable").as_bool();
        // 强制开启显示功能，绕过运行环境自动禁用
        enable_display_ = true;
        
        RCLCPP_INFO(logger_, "Parameters loaded:");
        RCLCPP_INFO(logger_, "  - Target color: %s", 
                   detection_params_.target_color == 0 ? "RED" : "BLUE");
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
                
                // 如果相机读取失败，使用测试图像
                if (frame.empty()) {
                    RCLCPP_WARN(logger_, "Received empty frame from camera, using test image");
                    // 创建测试图像
                    frame = cv::Mat::zeros(720, 1280, CV_8UC3);
                    // 添加一些测试内容
                    cv::rectangle(frame, cv::Point(100, 100), cv::Point(300, 200), cv::Scalar(0, 255, 0), -1);
                    cv::circle(frame, cv::Point(400, 150), 50, cv::Scalar(255, 0, 0), -1);
                    cv::putText(frame, "TEST IMAGE", cv::Point(500, 400), cv::FONT_HERSHEY_SIMPLEX, 2.0, cv::Scalar(255, 255, 255), 3);
                }
                
                // 暂时注释掉Camera Test窗口，专注于Detection Result窗口
                /*
                if (enable_display_) {
                    std::cout << "=== Camera Test 窗口调试信息 ===" << std::endl;
                    std::cout << "frame尺寸: " << frame.cols << "x" << frame.rows << ", 通道数: " << frame.channels() << std::endl;
                    std::cout << "frame是否为空: " << (frame.empty() ? "是" : "否") << std::endl;
                    
                    cv::Mat test_frame = frame.clone();
                    cv::rectangle(test_frame, cv::Point(10, 10), cv::Point(100, 60), cv::Scalar(0, 255, 0), 2);
                    cv::putText(test_frame, "CAMERA", cv::Point(15, 40), cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 255, 0), 2);
                    
                    std::cout << "准备调用imshow显示Camera Test窗口" << std::endl;
                    cv::imshow("Camera Test", test_frame);
                    std::cout << "imshow调用完成，准备调用waitKey" << std::endl;
                    int key = cv::waitKey(30);
                    std::cout << "waitKey调用完成，返回值: " << key << std::endl;
                    
                    // 关闭Camera Test窗口，避免与Detection Result窗口冲突
                    cv::destroyWindow("Camera Test");
                    std::cout << "=== Camera Test 窗口调试结束 ===" << std::endl;
                } else {
                    std::cout << "enable_display_为false，跳过Camera Test窗口显示" << std::endl;
                }
                */
                
                // 获取当前时间戳
                auto current_time = std::chrono::steady_clock::now();
                double timestamp = std::chrono::duration<double>(
                    current_time.time_since_epoch()).count();
                
                // 发布原始图像
                publishImage(frame, image_pub_, image_type_);
                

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
                    std::cout << "=== Detection Result 窗口调试信息 ===" << std::endl;
                    std::cout << "frame尺寸: " << frame.cols << "x" << frame.rows << ", 通道数: " << frame.channels() << std::endl;
                    std::cout << "frame是否为空: " << (frame.empty() ? "是" : "否") << std::endl;
                    std::cout << "frame数据类型: " << frame.type() << std::endl;
                    
                    // 检查frame中是否有数据变化
                    double min_val, max_val;
                    cv::minMaxLoc(frame, &min_val, &max_val);
                    std::cout << "frame像素值范围: [" << min_val << ", " << max_val << "]" << std::endl;
                    
                    // 强制创建窗口
                    std::cout << "创建Detection Result窗口..." << std::endl;
                    cv::namedWindow("Detection Result", cv::WINDOW_AUTOSIZE);
                    
                    std::cout << "准备调用imshow显示Detection Result窗口" << std::endl;
                    cv::imshow("Detection Result", frame);
                    std::cout << "imshow调用完成，准备调用waitKey" << std::endl;
                    
                    // 强制刷新窗口
                    cv::waitKey(1);
                    
                    std::cout << "调用waitKey等待用户输入..." << std::endl;
                    int key = cv::waitKey(100);  // 增加延迟到100ms，让装甲板刷新更慢
                    std::cout << "waitKey调用完成，返回值: " << key << std::endl;
                    std::cout << "=== Detection Result 窗口调试结束 ===" << std::endl;
                } else {
                    std::cout << "enable_display_为false，跳过Detection Result窗口显示" << std::endl;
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
    
    
    void processFrame(cv::Mat& frame, double timestamp) {
        // 检测装甲板
        auto armors = detector_->detect(frame, timestamp);
        
        std::cout << "processFrame: 检测到 " << armors.size() << " 个装甲板" << std::endl;
        
        // 始终绘制检测结果（即使为空），这样可以看到处理后的图像
        std::cout << "processFrame: 调用drawResults函数" << std::endl;
        detector_->drawResults(frame, armors);
        
        if (!armors.empty()) {
            // 提取中心点用于跟踪
            std::vector<cv::Point2f> centers;
            for (const auto& armor : armors) {
                centers.push_back(armor.center);
            }
            
            // 更新跟踪器
            auto tracked = tracker_->update(centers, timestamp);
            
            // 绘制跟踪和预测结果
            drawTrackingResults(frame, tracked);
            
            // 绘制预测位置
            drawPredictions(frame);
        } else {
            std::cout << "processFrame: 没有检测到装甲板，但仍然显示处理后的图像" << std::endl;
        }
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
        
        // 获取当前跟踪的装甲板信息
        const auto& tracked_armors = tracker_->getTrackedArmors();
        
        // 为每个预测位置绘制箭头和圆圈
        for (size_t i = 0; i < predictions.size() && i < tracked_armors.size(); ++i) {
            const auto& pred_pos = predictions[i];
            const auto& tracked_armor = tracked_armors[i];
            
            // 绘制从当前位置到预测位置的箭头
            cv::arrowedLine(frame, tracked_armor.last_position, pred_pos,
                          cv::Scalar(0, 255, 255), 2);
            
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
    

    // 参数
    std::string image_topic_;
    std::string detection_image_topic_;
    std::string image_type_;
    double prediction_time_;
    bool enable_display_;
    
};

} // namespace armor_detector

#include <pluginlib/class_list_macros.hpp>
PLUGINLIB_EXPORT_CLASS(armor_detector::ArmorDetectorNode, rmcs_executor::Component)
