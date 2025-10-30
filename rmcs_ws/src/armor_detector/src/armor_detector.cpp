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
                
                // 改进处理：让角点更贴近灯条
                armor.corners.resize(4);
                
                // 获取左右灯条的四个角点
                left.rect.points(left_points);
                right.rect.points(right_points);
                
                // 找到左灯条最左边的点（最小x坐标）
                int left_top_idx = 0, left_bottom_idx = 0;
                for (int i = 1; i < 4; i++) {
                    if (left_points[i].x < left_points[left_top_idx].x) left_top_idx = i;
                    if (left_points[i].x > left_points[left_bottom_idx].x) left_bottom_idx = i;
                }
                
                // 找到右灯条最右边的点（最大x坐标）
                int right_top_idx = 0, right_bottom_idx = 0;
                for (int i = 1; i < 4; i++) {
                    if (right_points[i].x > right_points[right_top_idx].x) right_top_idx = i;
                    if (right_points[i].x < right_points[right_bottom_idx].x) right_bottom_idx = i;
                }
                
                // 按y坐标排序，确保上点在下点之前
                if (left_points[left_top_idx].y > left_points[left_bottom_idx].y) {
                    std::swap(left_top_idx, left_bottom_idx);
                }
                if (right_points[right_top_idx].y > right_points[right_bottom_idx].y) {
                    std::swap(right_top_idx, right_bottom_idx);
                }
                
                // 构造装甲板角点：左上、右上、右下、左下
                armor.corners[0] = left_points[left_top_idx];    // 左上
                armor.corners[1] = right_points[right_top_idx];   // 右上
                armor.corners[2] = right_points[right_bottom_idx];  // 右下
                armor.corners[3] = left_points[left_bottom_idx];   // 左下
                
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
    // 检查图像是否为空
    if (image.empty()) {
        std::cout << "drawResults: 输入图像为空，无法绘制" << std::endl;
        return;
    }
    
    std::cout << "drawResults函数被调用,装甲板数量: " << armors.size() << std::endl;
    
    // 添加测试绘制，确保图像绘制功能正常
    cv::rectangle(image, cv::Point(50, 50), cv::Point(150, 150), cv::Scalar(0, 255, 0), 3);
    cv::putText(image, "TEST DRAW", cv::Point(60, 120), cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(255, 255, 255), 2);
    std::cout << "已添加测试绘制内容" << std::endl;
    
    // 获取图像边界并输出调试信息
    int img_width = image.cols;
    int img_height = image.rows;
    std::cout << "图像尺寸: " << img_width << "x" << img_height << std::endl;
    
    for (const auto& armor : armors) {
        std::cout << "绘制装甲板，中心点: (" << armor.center.x << ", " << armor.center.y << ")" << std::endl;
        std::cout << "装甲板角点数量: " << armor.corners.size() << std::endl;
        
        // 检查角点数量是否足够
        if (armor.corners.size() < 4) {
            std::cout << "警告：装甲板角点数量不足(" << armor.corners.size() << ")，跳过绘制" << std::endl;
            continue;
        }
        
        // 绘制单个装甲板矩形框（左右两边贴近灯条）
        cv::Rect armor_rect = cv::boundingRect(armor.corners);
        
        // 计算灯条的大致位置（从装甲板角点推断）
        float left_light_x = (armor.corners[0].x + armor.corners[3].x) / 2.0f;
        float right_light_x = (armor.corners[1].x + armor.corners[2].x) / 2.0f;
        
        // 调整矩形框的左右边界，使其更贴近灯条
        float margin = 5.0f;  // 留一点边距
        int adjusted_left = static_cast<int>(left_light_x - margin);
        int adjusted_right = static_cast<int>(right_light_x + margin);
        int adjusted_width = adjusted_right - adjusted_left;
        
        // 创建调整后的矩形框
        cv::Rect adjusted_rect(adjusted_left, armor_rect.y, adjusted_width, armor_rect.height);
        
        // 确保矩形框在图像范围内
        adjusted_rect &= cv::Rect(0, 0, image.cols, image.rows);
        
        // 绘制调整后的矩形框
        cv::rectangle(image, adjusted_rect, cv::Scalar(0, 255, 0), 2);
        
        // 绘制中心点（检查边界）
        if (armor.center.x >= 0 && armor.center.x < img_width &&
            armor.center.y >= 0 && armor.center.y < img_height) {
            cv::circle(image, armor.center, 8, cv::Scalar(255, 0, 0), -1);
            std::cout << "成功绘制中心点" << std::endl;
            
            // 添加文本标注（确保文本位置在图像内）
            std::string text = "Armor";
            int text_x = std::max(0, static_cast<int>(armor.center.x - 30));
            int text_y = std::max(20, static_cast<int>(armor.center.y - 20));
            text_y = std::min(img_height - 5, text_y);
            
            cv::putText(image, text,
                       cv::Point(text_x, text_y),
                       cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(255, 255, 255), 2);
            std::cout << "成功绘制文本标注" << std::endl;
        } else {
            std::cout << "警告：中心点(" << armor.center.x << ", " << armor.center.y
                     << ")超出图像边界[0-" << img_width << ", 0-" << img_height << "]，跳过绘制" << std::endl;
        }
    }
    
    std::cout << "drawResults函数完成" << std::endl;
}

} // namespace armor_detector
