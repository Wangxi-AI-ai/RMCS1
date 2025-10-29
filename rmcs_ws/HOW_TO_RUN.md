# 如何运行 armor_detector

## 问题解决：source setup 文件

如果你遇到 "not found: /opt/ros/jazzy/local_setup.zsh" 错误，这是最佳解决方案：

### 方法1：使用简化版运行脚本（最推荐）✨

这些脚本在新的干净shell中运行，避免当前环境干扰：

```bash
# Zsh用户（推荐）
/workspaces/RMCS/rmcs_ws/run_armor_detector_simple.zsh

# Bash用户
/workspaces/RMCS/rmcs_ws/run_armor_detector_simple.sh
```

### 方法2：使用绝对路径

```bash
# 进入工作空间
cd /workspaces/RMCS/rmcs_ws

# Source ROS2环境
source /opt/ros/jazzy/setup.bash

# Source工作空间（如果已编译）
source install/setup.bash

# 或者使用zsh
source /opt/ros/jazzy/setup.zsh
source install/setup.zsh
```

### 方法3：一行命令运行

```bash
# Zsh
zsh -c "cd /workspaces/RMCS/rmcs_ws && source /opt/ros/jazzy/setup.zsh && source install/setup.zsh && ros2 launch armor_detector armor_detector.launch.py"

# Bash
bash -c "cd /workspaces/RMCS/rmcs_ws && source /opt/ros/jazzy/setup.bash && source install/setup.bash && ros2 launch armor_detector armor_detector.launch.py"
```

### 方法4：添加到 ~/.zshrc（永久配置）

```bash
# 编辑 zsh 配置文件
nano ~/.zshrc

# 添加以下内容到文件末尾：
source /opt/ros/jazzy/setup.zsh

# 如果经常使用该工作空间，也可以添加：
alias rmcs_ws='cd /workspaces/RMCS/rmcs_ws && source install/setup.zsh'

# 保存后重新加载配置
source ~/.zshrc
```

## 运行 armor_detector

### 完整命令流程

```bash
# 1. 进入工作空间
cd /workspaces/RMCS/rmcs_ws

# 2. Source环境
source /opt/ros/jazzy/setup.bash  # 或 setup.zsh
source install/setup.bash          # 或 setup.zsh

# 3. 运行节点
ros2 launch armor_detector armor_detector.launch.py
```

### 一键运行脚本

你也可以创建一个快捷脚本：

```bash
# 创建脚本
cat > /workspaces/RMCS/rmcs_ws/run_armor_detector.sh << 'EOF'
#!/bin/bash
cd /workspaces/RMCS/rmcs_ws
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 launch armor_detector armor_detector.launch.py
EOF

# 添加执行权限
chmod +x /workspaces/RMCS/rmcs_ws/run_armor_detector.sh

# 运行
/workspaces/RMCS/rmcs_ws/run_armor_detector.sh
```

### Zsh版本脚本

```bash
# 创建zsh脚本
cat > /workspaces/RMCS/rmcs_ws/run_armor_detector.zsh << 'EOF'
#!/bin/zsh
cd /workspaces/RMCS/rmcs_ws
source /opt/ros/jazzy/setup.zsh
source install/setup.zsh
ros2 launch armor_detector armor_detector.launch.py
EOF

# 添加执行权限
chmod +x /workspaces/RMCS/rmcs_ws/run_armor_detector.zsh

# 运行
/workspaces/RMCS/rmcs_ws/run_armor_detector.zsh
```

## 验证环境

运行前可以验证环境是否正确：

```bash
# 检查ROS2环境变量
echo $ROS_DISTRO  # 应该显示 jazzy

# 检查是否能找到包
ros2 pkg list | grep armor_detector

# 检查launch文件
ros2 launch armor_detector armor_detector.launch.py --show-args
```

## 常见问题

### Q: 为什么找不到 local_setup.bash？

A: 可能的原因：
1. 路径不正确（使用了 `~` 而不是绝对路径）
2. 工作空间还没有编译
3. 在错误的目录下运行

**解决方案**：
```bash
# 使用绝对路径
cd /workspaces/RMCS/rmcs_ws
source /opt/ros/jazzy/setup.bash
source install/setup.bash
```

### Q: 显示 "package not found"

A: 需要重新编译或source环境：
```bash
cd /workspaces/RMCS/rmcs_ws
colcon build --packages-select armor_detector
source install/setup.bash
```

### Q: 如何确认包已正确安装？

A: 运行以下命令：
```bash
ros2 pkg list | grep armor_detector
# 应该显示: armor_detector

ros2 pkg prefix armor_detector
# 应该显示包的安装路径
```

## 调试模式运行

如果需要更详细的输出信息：

```bash
ros2 launch armor_detector armor_detector.launch.py --ros-args --log-level debug
```

## 参数修改

运行前修改参数：

```bash
# 编辑配置文件
nano /workspaces/RMCS/rmcs_ws/src/armor_detector/config/armor_detector_params.yaml

# 重新编译不需要，直接运行即可
ros2 launch armor_detector armor_detector.launch.py
```

---

如有其他问题，请查看：
- README.md - 完整文档
- QUICK_START.md - 快速开始指南
- PROJECT_SUMMARY.md - 项目总结


