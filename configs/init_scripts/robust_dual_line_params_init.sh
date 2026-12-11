#!/bin/bash
# 双线循迹容错参数初始化脚本
# 放到小车运行目录执行：/home/robot/smartcar_gpt/main_erjinzhi

# ---------- 中线偏移 ----------
echo 0     > midOffset

# ---------- 单边补线 / 赛道宽度 ----------
echo 1     > enableSingleSideRepair
echo 45    > laneWidth
echo 20    > minLaneWidth
echo 75    > maxLaneWidth
echo 20    > maxMidJump
echo 2     > edgeTouchMargin
echo 2     > minBlockWidth
echo 8     > minValidRows

# ---------- 图像扫描范围 ----------
echo 0.02  > scanLeftRatio
echo 0.98  > scanRightRatio
echo 0.00  > scanTopRatio
echo 1.00  > scanBottomRatio

# ---------- 丢线保护 ----------
echo 8     > lostHoldFrames
echo 0.0   > lostServoBias

# ---------- 识别不稳自动降速 ----------
echo 15    > repairSpeed
echo 10    > lostSpeed

# ---------- 原有舵机动态增强参数 ----------
echo 1.30  > servoGain
echo 1.20  > curveGain
echo 8     > curveStartError
echo 3     > servoErrorAvgRadius
echo 10    > servoForeseeAdvance
echo 0     > servoDebugPrint
echo 0.5   > servoDebugInterval

echo "双线容错参数已生成。"
echo "常用：中线偏右用 echo -2 > midOffset；偏左用 echo 2 > midOffset。"
echo "偏移后看不到一边线时，优先调 laneWidth / repairSpeed / lostHoldFrames。"
