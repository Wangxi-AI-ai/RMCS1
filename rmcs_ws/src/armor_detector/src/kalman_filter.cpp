#include "armor_detector/kalman_filter.hpp"
#include <limits>
#include <cmath>

namespace armor_detector {

KalmanFilter::KalmanFilter(double dt, double process_noise, double measurement_noise)
    : dt_(dt), initialized_(false) {
    
    // 初始化状态向量
    state_.setZero();
    
    // 初始化观测矩阵 H: 只观测位置
    H_.setZero();
    H_(0, 0) = 1.0;
    H_(1, 1) = 1.0;
    
    // 初始化过程噪声协方差矩阵 Q
    Q_.setIdentity();
    Q_ *= process_noise;
    
    // 初始化测量噪声协方差矩阵 R
    R_.setIdentity();
    R_ *= measurement_noise;
    
    // 初始化误差协方差矩阵 P
    P_.setIdentity();
    P_ *= 1000.0;  // 初始不确定性较大
    
    // 初始化状态转移矩阵 F
    updateTransitionMatrix();
}

void KalmanFilter::init(const cv::Point2f& initial_position) {
    state_[0] = initial_position.x;
    state_[1] = initial_position.y;
    state_[2] = 0.0;  // 初始速度为0
    state_[3] = 0.0;
    
    P_.setIdentity();
    P_ *= 1000.0;
    
    initialized_ = true;
}

void KalmanFilter::updateTransitionMatrix() {
    // 状态转移矩阵 F (匀速运动模型)
    // x_{k+1} = x_k + vx_k * dt
    // y_{k+1} = y_k + vy_k * dt
    // vx_{k+1} = vx_k
    // vy_{k+1} = vy_k
    
    F_.setIdentity();
    F_(0, 2) = dt_;
    F_(1, 3) = dt_;
}

void KalmanFilter::setDt(double dt) {
    dt_ = dt;
    updateTransitionMatrix();
}

cv::Point2f KalmanFilter::predict(double dt) {
    if (!initialized_) {
        return cv::Point2f(0, 0);
    }
    
    // 如果指定了dt，临时更新转移矩阵
    if (dt > 0) {
        double old_dt = dt_;
        setDt(dt);
        
        // 预测状态
        state_ = F_ * state_;
        
        // 预测误差协方差
        P_ = F_ * P_ * F_.transpose() + Q_;
        
        // 恢复dt
        setDt(old_dt);
    } else {
        // 预测状态
        state_ = F_ * state_;
        
        // 预测误差协方差
        P_ = F_ * P_ * F_.transpose() + Q_;
    }
    
    return cv::Point2f(state_[0], state_[1]);
}

cv::Point2f KalmanFilter::update(const cv::Point2f& measurement) {
    if (!initialized_) {
        init(measurement);
        return measurement;
    }
    
    // 测量向量
    Eigen::Vector2d z;
    z[0] = measurement.x;
    z[1] = measurement.y;
    
    // 计算测量残差
    Eigen::Vector2d y = z - H_ * state_;
    
    // 计算残差协方差
    Eigen::Matrix2d S = H_ * P_ * H_.transpose() + R_;
    
    // 计算卡尔曼增益
    Eigen::Matrix<double, 4, 2> K = P_ * H_.transpose() * S.inverse();
    
    // 更新状态
    state_ = state_ + K * y;
    
    // 更新误差协方差
    Eigen::Matrix4d I = Eigen::Matrix4d::Identity();
    P_ = (I - K * H_) * P_;
    
    return cv::Point2f(state_[0], state_[1]);
}

cv::Point2f KalmanFilter::predictFuture(double time_ahead) const {
    if (!initialized_) {
        return cv::Point2f(0, 0);
    }
    
    // 使用当前状态和速度预测未来位置
    double future_x = state_[0] + state_[2] * time_ahead;
    double future_y = state_[1] + state_[3] * time_ahead;
    
    return cv::Point2f(future_x, future_y);
}

cv::Point2f KalmanFilter::getPosition() const {
    return cv::Point2f(state_[0], state_[1]);
}

cv::Point2f KalmanFilter::getVelocity() const {
    return cv::Point2f(state_[2], state_[3]);
}

void KalmanFilter::reset() {
    state_.setZero();
    P_.setIdentity();
    P_ *= 1000.0;
    initialized_ = false;
}

// ArmorTracker implementation

ArmorTracker::ArmorTracker()
    : next_id_(0), max_association_distance_(50.0), max_missed_frames_(10) {}

std::vector<std::pair<int, int>> ArmorTracker::associateMeasurements(
    const std::vector<cv::Point2f>& measurements) {
    
    std::vector<std::pair<int, int>> associations;
    
    if (tracked_armors_.empty() || measurements.empty()) {
        return associations;
    }
    
    // 构建代价矩阵
    std::vector<std::vector<double>> cost_matrix(
        tracked_armors_.size(), 
        std::vector<double>(measurements.size())
    );
    
    for (size_t i = 0; i < tracked_armors_.size(); ++i) {
        cv::Point2f predicted = tracked_armors_[i].filter.getPosition();
        
        for (size_t j = 0; j < measurements.size(); ++j) {
            double distance = cv::norm(predicted - measurements[j]);
            cost_matrix[i][j] = distance;
        }
    }
    
    // 简单的贪婪匹配
    std::vector<bool> tracker_matched(tracked_armors_.size(), false);
    std::vector<bool> measurement_matched(measurements.size(), false);
    
    for (size_t iter = 0; iter < std::min(tracked_armors_.size(), measurements.size()); ++iter) {
        double min_cost = std::numeric_limits<double>::max();
        int best_tracker = -1;
        int best_measurement = -1;
        
        for (size_t i = 0; i < tracked_armors_.size(); ++i) {
            if (tracker_matched[i]) continue;
            
            for (size_t j = 0; j < measurements.size(); ++j) {
                if (measurement_matched[j]) continue;
                
                if (cost_matrix[i][j] < min_cost) {
                    min_cost = cost_matrix[i][j];
                    best_tracker = i;
                    best_measurement = j;
                }
            }
        }
        
        if (best_tracker >= 0 && min_cost < max_association_distance_) {
            associations.emplace_back(best_tracker, best_measurement);
            tracker_matched[best_tracker] = true;
            measurement_matched[best_measurement] = true;
        } else {
            break;
        }
    }
    
    return associations;
}

void ArmorTracker::removeStaleTrackers() {
    tracked_armors_.erase(
        std::remove_if(
            tracked_armors_.begin(),
            tracked_armors_.end(),
            [this](const TrackedArmor& armor) {
                return armor.missed_frames > max_missed_frames_;
            }
        ),
        tracked_armors_.end()
    );
}

std::vector<ArmorTracker::TrackedArmor> ArmorTracker::update(
    const std::vector<cv::Point2f>& measurements,
    double timestamp) {
    
    // 预测所有跟踪器
    for (auto& armor : tracked_armors_) {
        double dt = timestamp - armor.last_update_time;
        if (dt > 0) {
            armor.filter.setDt(dt);
        }
        armor.predicted_position = armor.filter.predict();
        armor.missed_frames++;
    }
    
    // 数据关联
    auto associations = associateMeasurements(measurements);
    
    // 更新已匹配的跟踪器
    std::vector<bool> measurement_used(measurements.size(), false);
    
    for (const auto& [tracker_idx, measurement_idx] : associations) {
        tracked_armors_[tracker_idx].filter.update(measurements[measurement_idx]);
        tracked_armors_[tracker_idx].last_position = measurements[measurement_idx];
        tracked_armors_[tracker_idx].last_update_time = timestamp;
        tracked_armors_[tracker_idx].missed_frames = 0;
        measurement_used[measurement_idx] = true;
    }
    
    // 为未匹配的测量创建新跟踪器
    for (size_t i = 0; i < measurements.size(); ++i) {
        if (!measurement_used[i]) {
            tracked_armors_.emplace_back(next_id_++, measurements[i], timestamp);
        }
    }
    
    // 移除长时间未更新的跟踪器
    removeStaleTrackers();
    
    return tracked_armors_;
}

std::vector<cv::Point2f> ArmorTracker::predictFuture(double time_ahead) {
    std::vector<cv::Point2f> predictions;
    
    for (const auto& armor : tracked_armors_) {
        if (armor.missed_frames < 3) {  // 只预测最近更新的目标
            predictions.push_back(armor.filter.predictFuture(time_ahead));
        }
    }
    
    return predictions;
}

void ArmorTracker::reset() {
    tracked_armors_.clear();
    next_id_ = 0;
}

} // namespace armor_detector

