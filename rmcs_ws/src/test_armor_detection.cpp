#include <opencv2/opencv.hpp>
#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.h>
#include <chrono>
#include <thread>

int main() {
    // 创建OpenCV窗口
    cv::namedWindow("Armor Detection Test", cv::WINDOW_AUTOSIZE);
    
    // 创建测试图像
    cv::Mat test_image = cv::Mat::zeros(720, 1440, CV_8UC3);
    
    // 添加一些模拟的装甲板灯条
    // 装甲板1
    cv::rectangle(test_image, cv::Point(400, 300), cv::Point(420, 380), cv::Scalar(0, 0, 255), -1);
    cv::rectangle(test_image, cv::Point(500, 300), cv::Point(520, 380), cv::Scalar(0, 0, 255), -1);
    
    // 装甲板2
    cv::rectangle(test_image, cv::Point(800, 400), cv::Point(820, 480), cv::Scalar(0, 0, 255), -1);
    cv::rectangle(test_image, cv::Point(900, 400), cv::Point(920, 480), cv::Scalar(0, 0, 255), -1);
    
    // 装甲板3
    cv::rectangle(test_image, cv::Point(600, 200), cv::Point(620, 280), cv::Scalar(0, 0, 255), -1);
    cv::rectangle(test_image, cv::Point(700, 200), cv::Point(720, 280), cv::Scalar(0, 0, 255), -1);
    
    // 添加一些噪声
    cv::Mat noise = test_image.clone();
    cv::randn(noise, 0, 30);
    test_image += noise;
    
    // 添加标题
    cv::putText(test_image, "Armor Detection Test Image", 
                cv::Point(50, 50), cv::FONT_HERSHEY_SIMPLEX, 1.0, 
                cv::Scalar(255, 255, 255), 2);
    
    // 显示测试图像
    cv::imshow("Armor Detection Test", test_image);
    cv::waitKey(3000); // 显示3秒
    
    // 初始化ROS2
    rclcpp::init(0, nullptr);
    
    // 创建节点和发布器
    auto node = rclcpp::Node::make_shared("test_image_publisher");
    auto image_pub = node->create_publisher<sensor_msgs::msg::Image>("/camera/image_raw", 10);
    
    // 发布测试图像
    sensor_msgs::msg::Image msg;
    std_msgs::msg::Header header;
    header.stamp = node->now();
    header.frame_id = "camera";
    
    cv_bridge::CvImage cv_image(header, "bgr8", test_image);
    msg = *cv_image.toImageMsg();
    
    RCLCPP_INFO(node->get_logger(), "Publishing test image...");
    image_pub->publish(msg);
    
    // 等待一段时间让图像被处理
    std::this_thread::sleep_for(std::chrono::seconds(5));
    
    // 清理
    cv::destroyAllWindows();
    rclcpp::shutdown();
    
    return 0;
}