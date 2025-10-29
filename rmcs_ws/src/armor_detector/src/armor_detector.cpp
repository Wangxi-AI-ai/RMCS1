#include "armor_detector/armor_detector.hpp"
#include <cmath>

namespace armor_detector {

ArmorDetector::ArmorDetector() : params_() {}

ArmorDetector::ArmorDetector(const DetectionParams& params) : params_(params) {}

std::vector<ArmorPlate> ArmorDetector::detect(const cv::Mat& image, double timestamp) {
    if (image.empty()) {
        std::cout << "输入图像为空" << std::endl;
        return {};
    }
    
    std::cout << "=== 开始装甲板检测 ===" << std::endl;
    std::cout << "图像尺寸: " << image.cols << "x" << image.rows << std::endl;
    
    // 1. 预处理图像
    cv::Mat binary = preprocessImage(image);
    
    // 2. 查找灯条
    std::vector<LightBar> light_bars = findLightBars(binary);
    
    // 3. 配对灯条形成装甲板
    std::vector<ArmorPlate> armors = matchLightBars(light_bars, timestamp);
    
    std::cout << "=== 装甲板检测完成 ===" << std::endl;
    std::cout << "最终检测到的装甲板数量: " << armors.size() << std::endl;
    
    return armors;
}

cv::Mat ArmorDetector::preprocessImage(const cv::Mat& image) {
    if (image.channels() == 1) {
        // 灰度圖使用固定阈值
        cv::Mat binary;
        cv::threshold(image, binary, params_.red_threshold, 255, cv::THRESH_BINARY);
        return binary;
    }
    
    // 分離顏色通道並加強對比度
    std::vector<cv::Mat> channels;
    cv::split(image, channels);
    for (auto &ch : channels) {
        cv::equalizeHist(ch, ch);
    }
    
    cv::Mat binary;
    // 統一檢測紅色差分並用固定閾值 + 顏色加權
    cv::Mat diff;
    cv::subtract(channels[2], channels[0], diff);
    
    // 根据目标颜色选择阈值
    int threshold = (params_.target_color == 0) ? params_.red_threshold : params_.blue_threshold;
    cv::threshold(diff, binary, threshold, 255, cv::THRESH_BINARY);
    
    // 形态学操作去噪
    cv::Mat kernel = cv::getStructuringElement(
        cv::MORPH_RECT,
        cv::Size(params_.morph_kernel_size, params_.morph_kernel_size)
    );
    cv::morphologyEx(binary, binary, cv::MORPH_CLOSE, kernel);
    cv::morphologyEx(binary, binary, cv::MORPH_OPEN, kernel);
    
    return binary;
}

std::vector<ArmorDetector::LightBar> ArmorDetector::findLightBars(const cv::Mat& binary) {
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binary, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    
    std::vector<LightBar> light_bars;
    
    // 输出调试信息：检测到的轮廓总数
    std::cout << "检测到的轮廓总数: " << contours.size() << std::endl;
    
    for (const auto& contour : contours) {
        // 计算最小外接矩形
        if (contour.size() < 5) continue;
        
        cv::RotatedRect rect = cv::minAreaRect(contour);
        
        // 检查是否为有效灯条
        if (isValidLightBar(rect)) {
            light_bars.emplace_back(rect);
        }
    }
    
    // 输出调试信息：有效灯条数量
    std::cout << "检测到的有效灯条数量: " << light_bars.size() << std::endl;
    
    return light_bars;
}

bool ArmorDetector::isValidLightBar(const cv::RotatedRect& rect) {
    float area = rect.size.width * rect.size.height;
    
    // 检查面积
    if (area < params_.min_area || area > params_.max_area) {
        std::cout << "灯条面积不通过: " << area << " (范围: " << params_.min_area
                  << " - " << params_.max_area << ")" << std::endl;
        return false;
    }
    
    // 检查宽高比
    float aspect_ratio = std::max(rect.size.width, rect.size.height) /
                        std::min(rect.size.width, rect.size.height);
    
    if (aspect_ratio < params_.min_aspect_ratio || aspect_ratio > params_.max_aspect_ratio) {
        std::cout << "灯条长宽比不通过: " << aspect_ratio << " (范围: " << params_.min_aspect_ratio
                  << " - " << params_.max_aspect_ratio << ")" << std::endl;
        return false;
    }
    
    std::cout << "灯条验证通过: 面积=" << area << ", 长宽比=" << aspect_ratio << std::endl;
    return true;
}

bool ArmorDetector::canMatchLightBars(const LightBar& left, const LightBar& right) {
    // 计算两灯条距离
    float distance = cv::norm(left.center - right.center);
    if (distance > params_.max_light_distance) {
        std::cout << "灯条距离不通过: " << distance << " (最大: " << params_.max_light_distance << ")" << std::endl;
        return false;
    }
    
    // 计算角度差
    float angle_diff = std::abs(left.angle - right.angle);
    if (angle_diff > params_.max_angle_diff) {
        std::cout << "灯条角度差不通过: " << angle_diff << " (最大: " << params_.max_angle_diff << ")" << std::endl;
        return false;
    }
    
    // 计算高度比差
    float height_ratio = left.length / right.length;
    if (height_ratio > 1) height_ratio = 1 / height_ratio;
    
    if ((1.0 - height_ratio) > params_.max_height_ratio_diff) {
        std::cout << "灯条高度比差不通过: " << (1.0 - height_ratio) << " (最大: " << params_.max_height_ratio_diff << ")" << std::endl;
        return false;
    }
    
    std::cout << "灯条配对通过: 距离=" << distance << ", 角度差=" << angle_diff << ", 高度比差=" << (1.0 - height_ratio) << std::endl;
    return true;
}

std::vector<ArmorPlate> ArmorDetector::matchLightBars(
    const std::vector<LightBar>& light_bars,
    double timestamp) {
    
    std::vector<ArmorPlate> armors;
    
    std::cout << "开始匹配灯条，灯条数量: " << light_bars.size() << std::endl;
    
    // 遍历所有灯条配对
    for (size_t i = 0; i < light_bars.size(); ++i) {
        for (size_t j = i + 1; j < light_bars.size(); ++j) {
            const auto& left = light_bars[i].center.x < light_bars[j].center.x ?
                              light_bars[i] : light_bars[j];
            const auto& right = light_bars[i].center.x < light_bars[j].center.x ?
                               light_bars[j] : light_bars[i];
            
            std::cout << "尝试配对灯条 " << i << " 和 " << j << std::endl;
            
            if (canMatchLightBars(left, right)) {
                ArmorPlate armor;
                
                // 获取两个灯条的角点
                cv::Point2f left_points[4], right_points[4];
                left.rect.points(left_points);
                right.rect.points(right_points);
                
                // 排序角点，确保顺序一致
                std::vector<cv::Point2f> left_pts(left_points, left_points + 4);
                std::vector<cv::Point2f> right_pts(right_points, right_points + 4);
                
                // 简单处理：使用左右灯条的中心点和尺寸构造装甲板
                // 装甲板的四个角点
                armor.corners.resize(4);
                
                // 找到左灯条最左边的两个点
                std::sort(left_pts.begin(), left_pts.end(),
                    [](const cv::Point2f& a, const cv::Point2f& b) { return a.x < b.x; });
                
                // 找到右灯条最右边的两个点
                std::sort(right_pts.begin(), right_pts.end(),
                    [](const cv::Point2f& a, const cv::Point2f& b) { return a.x > b.x; });
                
                // 按y坐标排序得到上下点
                std::sort(left_pts.begin(), left_pts.begin() + 2,
                    [](const cv::Point2f& a, const cv::Point2f& b) { return a.y < b.y; });
                std::sort(right_pts.begin(), right_pts.begin() + 2,
                    [](const cv::Point2f& a, const cv::Point2f& b) { return a.y < b.y; });
                
                // 构造装甲板角点：左上、右上、右下、左下
                armor.corners[0] = left_pts[0];   // 左上
                armor.corners[1] = right_pts[0];  // 右上
                armor.corners[2] = right_pts[1];  // 右下
                armor.corners[3] = left_pts[1];   // 左下
                
                // 计算中心点
                armor.center = (left.center + right.center) / 2.0f;
                
                // 计算宽度和高度
                armor.width = cv::norm(left.center - right.center);
                armor.height = (left.length + right.length) / 2.0f;
                
                armor.timestamp = timestamp;
                
                armors.push_back(armor);
                std::cout << "成功匹配装甲板，中心点: (" << armor.center.x << ", " << armor.center.y << ")" << std::endl;
            }
        }
    }
    
    std::cout << "匹配完成，检测到的装甲板数量: " << armors.size() << std::endl;
    return armors;
}

void ArmorDetector::drawResults(cv::Mat& image, const std::vector<ArmorPlate>& armors) {
    std::cout << "drawResults函数被调用，装甲板数量: " << armors.size() << std::endl;
    
    // 添加一个测试标记，确认绘制功能正常工作
    cv::rectangle(image, cv::Point(50, 50), cv::Point(150, 100), cv::Scalar(0, 0, 255), 3);
    cv::putText(image, "TEST", cv::Point(60, 80), cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(0, 0, 255), 2);
    
    for (const auto& armor : armors) {
        std::cout << "绘制装甲板，中心点: (" << armor.center.x << ", " << armor.center.y << ")" << std::endl;
        std::cout << "装甲板角点数量: " << armor.corners.size() << std::endl;
        
        // 绘制装甲板角点和连线
        for (size_t i = 0; i < armor.corners.size(); ++i) {
            // 绘制角点
            cv::circle(image, armor.corners[i], 5, cv::Scalar(0, 255, 0), -1);
            
            // 绘制连线
            size_t next = (i + 1) % armor.corners.size();
            cv::line(image, armor.corners[i], armor.corners[next],
                    cv::Scalar(0, 255, 255), 2);
        }
        
        // 绘制中心点
        cv::circle(image, armor.center, 8, cv::Scalar(255, 0, 0), -1);
        
        // 添加文本标注
        std::string text = "Armor";
        cv::putText(image, text,
                   cv::Point(armor.center.x - 30, armor.center.y - 20),
                   cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(255, 255, 255), 2);
    }
    
    std::cout << "drawResults函数完成" << std::endl;
}

} // namespace armor_detector
