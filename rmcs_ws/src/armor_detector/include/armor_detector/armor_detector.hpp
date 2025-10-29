#pragma once

#include <opencv2/opencv.hpp>
#include <vector>
#include <algorithm>

namespace armor_detector {

/**
 * @brief 检测参数结构体
 */
struct DetectionParams {
    int target_color = 0;           // 目标颜色: 0-红色, 1-蓝色
    int red_threshold = 60;         // 红色通道阈值
    int blue_threshold = 100;       // 蓝色通道阈值
    float min_area = 10000.0;        // 最小轮廓面积
    float max_area = 100000.0;        // 最大轮廓面积
    float min_aspect_ratio = 1.0;   // 最小长宽比（长边/短边）
    float max_aspect_ratio = 5.0;    // 最大长宽比（长边/短边）
    float max_light_distance = 10000.0; // 两个灯条最大距离
    float max_angle_diff = 60.0;     // 两个灯条角度差最大值
    float max_height_ratio_diff = 10.0; // 两个灯条高度比差最大值
    int morph_kernel_size = 3;      // 形态学操作核大小
};

/**
 * @brief 装甲板结构体，包含角点信息
 */
struct ArmorPlate {
    std::vector<cv::Point2f> corners;  // 四个角点
    cv::Point2f center;                 // 中心点
    float width;                         // 宽度
    float height;                        // 高度
    double timestamp;                    // 时间戳
};

/**
 * @brief 装甲板检测器类
 */
class ArmorDetector {
public:
    /**
     * @brief 构造函数
     */
    ArmorDetector();
    
    /**
     * @brief 带参数的构造函数
     * @param params 检测参数
     */
    ArmorDetector(const DetectionParams& params);
    
    /**
     * @brief 检测装甲板
     * @param image 输入图像
     * @param timestamp 时间戳
     * @return 检测到的装甲板列表
     */
    std::vector<ArmorPlate> detect(const cv::Mat& image, double timestamp);
    
    /**
     * @brief 绘制识别结果
     * @param image 输入输出图像
     * @param armors 装甲板列表
     */
    void drawResults(cv::Mat& image, const std::vector<ArmorPlate>& armors);
    
    /**
     * @brief 设置检测参数
     */
    void setParams(const DetectionParams& params) { params_ = params; }
    
    /**
     * @brief 获取检测参数
     */
    const DetectionParams& getParams() const { return params_; }

private:
    /**
     * @brief 灯条结构体
     */
    struct LightBar {
        cv::RotatedRect rect;
        cv::Point2f center;
        float length;
        float angle;
        
        LightBar(const cv::RotatedRect& r) 
            : rect(r), center(r.center), length(std::max(r.size.width, r.size.height)),
              angle(r.angle) {}
    };
    
    /**
     * @brief 预处理图像，提取目标颜色
     */
    cv::Mat preprocessImage(const cv::Mat& image);
    
    /**
     * @brief 查找灯条
     */
    std::vector<LightBar> findLightBars(const cv::Mat& binary);
    
    /**
     * @brief 配对灯条形成装甲板
     */
    std::vector<ArmorPlate> matchLightBars(const std::vector<LightBar>& light_bars, double timestamp);
    
    /**
     * @brief 检查灯条是否有效
     */
    bool isValidLightBar(const cv::RotatedRect& rect);
    
    /**
     * @brief 检查两个灯条是否可以配对
     */
    bool canMatchLightBars(const LightBar& left, const LightBar& right);
    
    DetectionParams params_;
};

} // namespace armor_detector
