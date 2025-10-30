#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    // 创建测试图像
    cv::Mat test_image = cv::Mat::zeros(720, 1440, CV_8UC3);
    
    // 添加一些模拟的装甲板灯条（红色）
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
    cv::Mat noise = cv::Mat::zeros(test_image.size(), test_image.type());
    cv::randn(noise, 0, 30);
    test_image += noise;
    
    // 添加标题
    cv::putText(test_image, "Armor Detection Test Image", 
                cv::Point(50, 50), cv::FONT_HERSHEY_SIMPLEX, 1.0, 
                cv::Scalar(255, 255, 255), 2);
    
    // 保存测试图像
    cv::imwrite("/tmp/test_armor_image.jpg", test_image);
    std::cout << "Test image saved to /tmp/test_armor_image.jpg" << std::endl;
    
    // 显示测试图像
    cv::namedWindow("Test Image", cv::WINDOW_AUTOSIZE);
    cv::imshow("Test Image", test_image);
    std::cout << "Displaying test image. Press any key to continue..." << std::endl;
    cv::waitKey(0);
    
    // 现在模拟装甲板检测和框选
    cv::Mat result_image = test_image.clone();
    
    // 模拟检测到的装甲板并绘制框选
    // 装甲板1的框选
    cv::Point2f armor1_center(460, 340);
    cv::Size2f armor1_size(120, 80);
    cv::RotatedRect armor1_rect(armor1_center, armor1_size, 0);
    cv::Point2f vertices1[4];
    armor1_rect.points(vertices1);
    for (int j = 0; j < 4; j++) {
        cv::line(result_image, vertices1[j], vertices1[(j+1)%4], cv::Scalar(0, 255, 0), 3);
    }
    cv::circle(result_image, armor1_center, 5, cv::Scalar(0, 255, 0), -1);
    cv::putText(result_image, "Armor 1", cv::Point(armor1_center.x - 30, armor1_center.y - 50), 
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 0), 2);
    
    // 装甲板2的框选
    cv::Point2f armor2_center(860, 440);
    cv::Size2f armor2_size(120, 80);
    cv::RotatedRect armor2_rect(armor2_center, armor2_size, 0);
    cv::Point2f vertices2[4];
    armor2_rect.points(vertices2);
    for (int j = 0; j < 4; j++) {
        cv::line(result_image, vertices2[j], vertices2[(j+1)%4], cv::Scalar(0, 255, 0), 3);
    }
    cv::circle(result_image, armor2_center, 5, cv::Scalar(0, 255, 0), -1);
    cv::putText(result_image, "Armor 2", cv::Point(armor2_center.x - 30, armor2_center.y - 50), 
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 0), 2);
    
    // 装甲板3的框选
    cv::Point2f armor3_center(660, 240);
    cv::Size2f armor3_size(120, 80);
    cv::RotatedRect armor3_rect(armor3_center, armor3_size, 0);
    cv::Point2f vertices3[4];
    armor3_rect.points(vertices3);
    for (int j = 0; j < 4; j++) {
        cv::line(result_image, vertices3[j], vertices3[(j+1)%4], cv::Scalar(0, 255, 0), 3);
    }
    cv::circle(result_image, armor3_center, 5, cv::Scalar(0, 255, 0), -1);
    cv::putText(result_image, "Armor 3", cv::Point(armor3_center.x - 30, armor3_center.y - 50), 
                cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 0), 2);
    
    // 添加检测信息
    cv::putText(result_image, "Detected Armors: 3", cv::Point(50, 100), 
                cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(0, 255, 0), 2);
    
    // 保存结果图像
    cv::imwrite("/tmp/test_armor_result.jpg", result_image);
    std::cout << "Result image saved to /tmp/test_armor_result.jpg" << std::endl;
    
    // 显示结果图像
    cv::namedWindow("Detection Result", cv::WINDOW_AUTOSIZE);
    cv::imshow("Detection Result", result_image);
    std::cout << "Displaying detection result with bounding boxes. Press any key to exit..." << std::endl;
    cv::waitKey(0);
    
    cv::destroyAllWindows();
    std::cout << "Test completed successfully!" << std::endl;
    
    return 0;
}