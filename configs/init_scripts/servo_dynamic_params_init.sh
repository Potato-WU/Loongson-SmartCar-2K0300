#!/bin/bash

# ========== 双线循迹：舵机实时转向灵敏度参数 ==========
# 使用位置：放在小车运行目录，例如 /home/robot/smartcar_gpt/main_erjinzhi
# 使用方法：
# chmod +x servo_dynamic_params_init.sh
# ./servo_dynamic_params_init.sh

echo "正在生成舵机灵敏度参数文件..."

# 整体放大舵机计算输出。总限幅不变，只让实际计算出来的转向量更明显。
echo 1.30 > servoGain

# 大弯额外增强。只在 error 超过 curveStartError 后生效，避免直道抖动。
echo 1.20 > curveGain

# 多大图像误差开始认为是弯道，单位：像素。
echo 8 > curveStartError

# 预瞄点附近取多少行做平均。0 表示只看一行；建议 2~5。
echo 3 > servoErrorAvgRadius

# 预瞄提前行数。越大越早看弯道，越早转。
echo 10 > servoForeseeAdvance

# 调试打印开关。1 打印 error/duty/pwm，0 关闭。
echo 0 > servoDebugPrint

# 调试打印间隔，单位秒。
echo 0.5 > servoDebugInterval

echo "参数文件生成完成："
echo "servoGain=$(cat servoGain)"
echo "curveGain=$(cat curveGain)"
echo "curveStartError=$(cat curveStartError)"
echo "servoErrorAvgRadius=$(cat servoErrorAvgRadius)"
echo "servoForeseeAdvance=$(cat servoForeseeAdvance)"
echo "servoDebugPrint=$(cat servoDebugPrint)"
echo "servoDebugInterval=$(cat servoDebugInterval)"
