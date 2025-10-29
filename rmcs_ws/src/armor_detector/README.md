# Armor Detector

ROS2包，用于装甲板检测和卡尔曼滤波预测。

## 功能特性

- ✅ 使用海康工业相机采集图像
- ✅ 识别装甲板并提取角点
- ✅ 使用卡尔曼滤波器跟踪装甲板运动
- ✅ 预测装甲板在指定时间后的位置（默认0.5秒）
- ✅ 实时可视化检测和预测结果
- ✅ 支持多目标跟踪

## 系统要求

- ROS2 (Humble或更高版本)
- OpenCV 4.x
- Eigen3
- 海康相机SDK (已包含在ros2-hikcamera中)

## 安装

### 1. 克隆仓库（如果尚未完成）

```bash
cd ~/rmcs_ws/src
```

### 2. 安装依赖

```bash
cd ~/rmcs_ws
rosdep install --from-paths src --ignore-src -r -y
```

### 3. 编译

```bash
cd ~/rmcs_ws
colcon build --packages-select armor_detector
source install/setup.bash
```

## 配置

### 相机参数调试

在 `config/armor_detector_params.yaml` 中调整相机参数：

```yaml
camera:
  exposure_time: 5000  # 曝光时间（微秒）
  gain: 10.0           # 增益
  invert_image: false  # 是否反转图像
```

**参数调试建议：**

1. **曝光时间 (exposure_time)**
   - 环境光线较暗：增大曝光时间 (7000-10000)
   - 环境光线较亮：减小曝光时间 (2000-5000)
   - 目标移动快速：使用较短曝光时间避免模糊

2. **增益 (gain)**
   - 图像太暗：增大增益 (15-20)
   - 图像噪点多：减小增益 (5-10)
   - 平衡亮度和噪点：保持在10左右

3. **光圈**
   - 通常在相机硬件上调整
   - 光圈越大，进光量越多，但景深越小

### 检测参数

```yaml
detection:
  target_color: 0           # 0-红色, 1-蓝色
  red_threshold: 60        # 颜色阈值
  min_area: 500.0            # 最小面积
  max_area: 1000.0         # 最大面积
```

### 预测参数

```yaml
prediction:
  time_ahead: 1.0  # 预测时间（秒），可根据需要调整
```

## 使用方法

### 方法1: 使用launch文件（推荐）

```bash
ros2 launch armor_detector armor_detector.launch.py
```

### 方法2: 直接运行节点

```bash
ros2 run armor_detector armor_detector_node --ros-args --params-file src/armor_detector/config/armor_detector_params.yaml
```

### 方法3: 使用RMCS执行器

如果你的项目使用rmcs_executor，请参考rmcs_examples中的配置方法。

## 可视化

### OpenCV窗口

节点运行时会显示一个OpenCV窗口，展示：
- 🟢 绿色圆点：装甲板角点
- 🟡 黄色线条：装甲板边界
- 🔵 蓝色圆点：装甲板中心
- 🟡 黄色箭头：速度方向
- 🟣 紫色圆圈：预测位置
- 📊 FPS和预测时间信息

### ROS2话题

订阅以下话题查看图像：

```bash
# 原始图像
ros2 topic echo /camera/image_raw

# 检测结果图像
ros2 topic echo /armor_detector/detection_image
```

使用rviz2或foxglove可视化：

```bash
rviz2
```

## 硬件连接

### 海康相机连接步骤

1. **连接相机**
   - 使用USB 3.0或网线连接相机到电脑
   - 确保相机供电正常（LED指示灯亮）

2. **检查设备**
   ```bash
   # USB相机
   lsusb | grep -i hikrobot
   
   # 网络相机
   ip addr show
   ```

3. **配置网络相机（如果使用千兆网相机）**
   - 设置电脑IP为相机同一网段
   - 例如：相机IP为192.168.1.64，电脑IP设为192.168.1.100

4. **测试相机**
   ```bash
   # 运行rmcs_examples中的测试程序
   ros2 run rmcs_examples get_hikcamera_frame
   ```

## 调试技巧

### 1. 图像太暗

- 增大曝光时间：`exposure_time: 8000`
- 增大增益：`gain: 15.0`
- 调整光圈（硬件）

### 2. 检测不到装甲板

- 调整颜色阈值：`red_threshold` 或 `blue_threshold`
- 调整面积范围：`min_area` 和 `max_area`
- 检查目标颜色设置：`target_color`

### 3. 误检测过多

- 提高颜色阈值
- 缩小面积范围
- 调整宽高比范围

### 4. 跟踪不稳定

- 降低预测时间：`time_ahead: 0.3`
- 检查相机帧率是否稳定

## 代码结构

```
armor_detector/
├── include/armor_detector/
│   ├── armor_detector.hpp      # 装甲板检测器
│   └── kalman_filter.hpp       # 卡尔曼滤波器
├── src/
│   ├── armor_detector.cpp      # 检测器实现
│   ├── kalman_filter.cpp       # 滤波器实现
│   └── armor_detector_node.cpp # ROS2节点
├── config/
│   └── armor_detector_params.yaml
├── launch/
│   └── armor_detector.launch.py
├── CMakeLists.txt
├── package.xml
└── README.md
```

## 算法说明

### 装甲板检测流程

1. **图像预处理**
   - 颜色通道分离
   - 颜色差分（红色通道-蓝色通道）
   - 二值化
   - 形态学操作去噪

2. **灯条检测**
   - 轮廓检测
   - 最小外接矩形
   - 面积和宽高比筛选

3. **灯条配对**
   - 计算两灯条距离
   - 检查角度一致性
   - 检查高度一致性
   - 构造装甲板角点

### 卡尔曼滤波预测

**状态向量：** `[x, y, vx, vy]`
- `x, y`: 位置
- `vx, vy`: 速度

**运动模型：** 匀速直线运动

**预测步骤：**
1. 预测状态：根据运动模型预测下一时刻状态
2. 更新状态：使用测量值（检测到的位置）更新状态
3. 未来预测：使用当前状态和速度预测未来位置

## 性能优化

- 使用多线程分离图像采集和处理
- 优化检测参数减少计算量
- 使用合适的相机分辨率和帧率

## 常见问题

**Q: 相机连接失败？**
A: 检查USB连接或网络配置，确保相机驱动正常。

**Q: 检测不到装甲板？**
A: 调整光照条件和相机参数，确保装甲板清晰可见。

**Q: 预测位置不准确？**
A: 卡尔曼滤波需要一定时间收敛，多运行几帧后会更准确。

## 许可证

MIT License

## 作者

RMCS Team

## 参考

- [OpenCV Documentation](https://docs.opencv.org/)
- [Kalman Filter Tutorial](https://www.kalmanfilter.net/)
- [RoboMaster视觉教程](https://github.com/RoboMaster)
