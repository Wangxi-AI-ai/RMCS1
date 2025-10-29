#pragma once

#include <Eigen/Dense>
#include <opencv2/opencv.hpp>

namespace armor_detector {

/**
 * @brief 卡尔曼滤波器类，用于跟踪和预测装甲板位置
 * 
 * 状态向量 [x, y, vx, vy]
 * x, y: 位置
 * vx, vy: 速度
 */
class KalmanFilter {
public:
    /**
     * @brief 构造函数
     * @param dt 时间步长
     * @param process_noise 过程噪声协方差
     * @param measurement_noise 测量噪声协方差
     */
    KalmanFilter(double dt = 0.033, double process_noise = 1.0, double measurement_noise = 10.0);
    
    /**
     * @brief 初始化滤波器
     * @param initial_position 初始位置 [x, y]
     */
    void init(const cv::Point2f& initial_position);
    
    /**
     * @brief 预测下一状态
     * @param dt 时间步长（如果与默认不同）
     * @return 预测的位置
     */
    cv::Point2f predict(double dt = -1);
    
    /**
     * @brief 更新滤波器
     * @param measurement 测量值 [x, y]
     * @return 更新后的位置
     */
    cv::Point2f update(const cv::Point2f& measurement);
    
    /**
     * @brief 预测未来时刻的位置
     * @param time_ahead 预测的时间（秒）
     * @return 预测的位置
     */
    cv::Point2f predictFuture(double time_ahead) const;
    
    /**
     * @brief 获取当前状态
     */
    cv::Point2f getPosition() const;
    cv::Point2f getVelocity() const;
    
    /**
     * @brief 检查滤波器是否已初始化
     */
    bool isInitialized() const { return initialized_; }
    
    /**
     * @brief 重置滤波器
     */
    void reset();
    
    /**
     * @brief 设置时间步长
     */
    void setDt(double dt);

private:
    // 状态向量: [x, y, vx, vy]
    Eigen::Vector4d state_;
    
    // 状态转移矩阵 F
    Eigen::Matrix4d F_;
    
    // 观测矩阵 H: 只观测位置
    Eigen::Matrix<double, 2, 4> H_;
    
    // 过程噪声协方差矩阵 Q
    Eigen::Matrix4d Q_;
    
    // 测量噪声协方差矩阵 R
    Eigen::Matrix2d R_;
    
    // 误差协方差矩阵 P
    Eigen::Matrix4d P_;
    
    double dt_;                // 时间步长
    bool initialized_;         // 是否已初始化
    
    /**
     * @brief 更新状态转移矩阵
     */
    void updateTransitionMatrix();
};

/**
 * @brief 装甲板跟踪器，管理多个目标的卡尔曼滤波器
 */
class ArmorTracker {
public:
    struct TrackedArmor {
        int id;
        KalmanFilter filter;
        cv::Point2f last_position;
        cv::Point2f predicted_position;
        double last_update_time;
        int missed_frames;
        
        TrackedArmor(int id_, const cv::Point2f& pos, double time)
            : id(id_), last_position(pos), predicted_position(pos),
              last_update_time(time), missed_frames(0) {
            filter.init(pos);
        }
    };
    
    ArmorTracker();
    
    /**
     * @brief 更新跟踪器
     * @param measurements 当前帧检测到的装甲板位置
     * @param timestamp 当前时间戳
     * @return 跟踪的装甲板列表
     */
    std::vector<TrackedArmor> update(
        const std::vector<cv::Point2f>& measurements,
        double timestamp);
    
    /**
     * @brief 预测指定时间后的位置
     * @param time_ahead 预测的时间（秒）
     * @return 预测的位置列表
     */
    std::vector<cv::Point2f> predictFuture(double time_ahead);
    
    /**
     * @brief 获取所有跟踪中的目标
     */
    const std::vector<TrackedArmor>& getTrackedArmors() const { 
        return tracked_armors_; 
    }
    
    /**
     * @brief 重置跟踪器
     */
    void reset();

private:
    std::vector<TrackedArmor> tracked_armors_;
    int next_id_;
    double max_association_distance_;  // 最大关联距离
    int max_missed_frames_;            // 最大丢失帧数
    
    /**
     * @brief 数据关联：将测量值与跟踪目标关联
     */
    std::vector<std::pair<int, int>> associateMeasurements(
        const std::vector<cv::Point2f>& measurements);
    
    /**
     * @brief 移除长时间未更新的目标
     */
    void removeStaleTrackers();
};

} // namespace armor_detector

