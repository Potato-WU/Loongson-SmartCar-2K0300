#!/usr/bin/env bash
# ====================total====================

echo 85 > centerX
# 巡线目标图像中线X坐标。调大=目标中线向画面右移；调小=向左移。车辆实际偏移方向受舵机安装方向影响。

echo 7.16 > crosswalkAsRedDelaySeconds
# 识别斑马线后，延迟多少秒触发模拟红灯停车。调大=停车更晚；调小=停车更早。

echo 1 > crosswalkAsRedEnable
# 是否启用“斑马线后计时触发红灯停车”。1=启用时间停车；0=恢复摄像头识别红灯停车。

echo 7.0 > crosswalkDisableAfterCrossSeconds
# 识别十字后关闭斑马线识别的时间。调大=更能防止十字后误识别，但可能错过真斑马线；调小=更快恢复识别。

echo 45 > destfps
# 摄像头目标处理帧率。调大=识别刷新更快、计算负载更高；调小=负载降低，但控制响应变慢。

echo 0 > elementDebugMode
# 元素识别调试模式。0=正常比赛；1=斑马线；2=红灯；3=绿灯；4=终点线调试。

echo 0 > elementDebugSnap
# 是否保存元素识别调试截图。1=保存一次截图；0=不保存。


echo 179 > finish_h_max
# 起终点白线HSV色相上限。范围加大=允许更多颜色；白色一般保持179。

echo 0 > finish_h_min
# 起终点白线HSV色相下限。白色通常保持0。

echo 45 > finish_s_max
# 起终点白线最大饱和度。调大=允许偏色、发灰的白线；调小=只接受更纯白区域。

echo 0 > finish_s_min
# 起终点白线最小饱和度。白色通常保持0。

echo 255 > finish_v_max
# 起终点白线最大亮度。通常保持255。

echo 155 > finish_v_min
# 起终点白线最低亮度。调大=识别更严格、误识别少；调小=暗处白线更容易识别，但误识别增加。

echo 7.4 > finishTimedStopDelaySeconds
# 达到完赛十字次数后，延迟多少秒停车。调大=最终停车位置更靠后；调小=更早停车。

echo 1 > finishTimedStopEnable
# 是否启用十字后计时完赛停车。1=使用计时停车；0=改用白色单线停车。


echo 54 > foresee
# 巡线预瞄行。图像0在上方、99在下方。调小=看得更远、提前转弯；调大=看得更近、晚转弯。


echo 80 > green_h_max
# 绿灯HSV色相上限。调大=绿色范围更宽；太大可能识别到其他颜色。

echo 60 > green_h_min
# 绿灯HSV色相下限。调小=允许偏黄绿色；太小可能把黄色区域识别成绿灯。

echo 180 > green_s_max
# 绿灯最大饱和度。调大=允许颜色更浓的绿灯；一般可接近255。

echo 80 > green_s_min
# 绿灯最低饱和度。调小=暗淡绿灯更容易识别；调大=减少浅色背景误识别。

echo 255 > green_v_max
# 绿灯最大亮度。通常保持255。

echo 120 > green_v_min
# 绿灯最低亮度。调小=更暗、更远的绿灯也能识别；调大=减少暗色背景误识别。

echo 0.1 > greenStraightSeconds
# 绿灯放行后舵机保持1500000直行的时间。调大=直行更久；调小=更快恢复巡线；0=关闭。


echo 0 > kd
# 巡线舵机PID微分系数。调大=抑制快速摆动；过大会迟钝或抖动。

echo 0 > ki
# 巡线舵机PID积分系数。调大=消除长期偏差；过大会产生积分累积和持续偏转，一般保持0。

echo 273800 > kp
# 巡线舵机PID比例系数。调大=转向更强、更灵敏；调小=转向更柔，但可能转不过弯。


echo 0 > mortor_kd
# 电机速度环微分系数。调大=抑制速度突变；过大会造成电机抖动。

echo 1 > mortor_ki
# 电机速度环积分系数。调大=更积极补偿长期速度误差；过大会速度过冲或振荡。

echo 0.5 > mortor_kp
# 电机速度环比例系数。调大=电机追踪目标速度更快；过大会抖动；调小=加速和纠偏更慢。


echo 0.05 > obstacleClearRatio
# 旧蓝色挡板消失比例阈值。当前定时避障版本没有使用该参数。

echo 1000 > obstacleCooldownSeconds
# 一轮避障完成后的冷却时间。调大=更久不能再次触发；调小=更快允许下一次避障。1000秒相当于基本禁止重复触发。

echo 0 > obstacleEnable
# 定时避障总开关。0=关闭避障；1=启用。当前为0，所以下面的避障动作参数不会生效。

echo 1270000 > obstacleLeftPwm
# 避障左转舵机PWM。相对1500000偏差越大，转向通常越强；实际方向以车辆舵机安装为准。

echo 0.14 > obstacleLeftSeconds
# 左转动作持续时间。调大=左转偏移更大；调小=左转幅度和距离更小。

echo 1700000 > obstacleRightPwm
# 避障右转舵机PWM。相对1500000偏差越大，转向通常越强；实际方向以车辆为准。

echo 0.25 > obstacleRightSeconds
# 右转动作持续时间。调大=右转修正更多；调小=修正更少。

echo 5.9 > obstacleRightStartDelaySeconds
# 从识别斑马线开始，多久后执行右转。调大=右转更晚；调小=右转更早。

echo 5.4 > obstacleStartDelaySeconds
# 从识别斑马线开始，多久后执行左转。调大=左转更晚；调小=左转更早。

echo 0.10 > obstacleStartRatio
# 旧蓝色挡板触发占比阈值。当前定时避障版本没有使用该参数。


echo 20 > red_h_max
# 红灯HSV色相上限。调大=允许偏橙红色；过大可能把黄色/橙色识别成红灯。

echo 0 > red_h_min
# 红灯HSV色相下限。低HSV红色通常保持0。

echo 255 > red_s_max
# 红灯最大饱和度。通常保持255。

echo 104 > red_s_min
# 红灯最低饱和度。调小=颜色较淡的红灯也能识别；调大=减少浅红背景误识别。

echo 255 > red_v_max
# 红灯最大亮度。通常保持255。

echo 155 > red_v_min
# 红灯最低亮度。调小=更暗、更远的红灯容易识别；调大=误识别减少，但识别距离变近。
# 当前crosswalkAsRedEnable=1时，红灯识别不负责触发停车，停车由时间控制。


echo 0 > saveImg
# 图像保存开关。0=不保存；1=保存图像。正常比赛建议关闭，避免影响帧率。

echo 1500000 > servoMid
# 舵机机械中位PWM。前轮物理不正时调整；数值增减分别使舵机向两个不同方向偏转。

echo 0 > showImg
# 是否显示实时调试画面。0=关闭、运行负载较低；1=显示，方便调试但可能降低帧率。


echo 179 > sidewalk_h_max
# 斑马线白色HSV色相上限。白色一般保持179。

echo 0 > sidewalk_h_min
# 斑马线白色HSV色相下限。白色一般保持0。

echo 45 > sidewalk_s_max
# 斑马线白色最大饱和度。调大=允许偏色、发灰的白线；调小=只接受更纯白区域，误识别更少。

echo 0 > sidewalk_s_min
# 斑马线白色最低饱和度。通常保持0。

echo 255 > sidewalk_v_max
# 斑马线白色最大亮度。通常保持255。

echo 160 > sidewalk_v_min
# 斑马线最低亮度。调小=更早、更容易识别暗斑马线；调大=误识别减少，但可能识别更晚。


echo 12 > speed
# 小车基础目标速度。调大=车速更快、停车距离更长、识别有效帧减少；调小=更稳定、更容易完赛。

echo 1 > start
# 旧CameraHandler启动开关。1=允许运行；0=停止。当前新版main主循环可能不读取这个文件。



echo 85 > centerX
echo 7.16 > crosswalkAsRedDelaySeconds
echo 1 > crosswalkAsRedEnable
echo 7.0 > crosswalkDisableAfterCrossSeconds
echo 45 > destfps
echo 0 > elementDebugMode
echo 0 > elementDebugSnap
echo 179 > finish_h_max
echo 0 > finish_h_min
echo 45 > finish_s_max
echo 0 > finish_s_min
echo 255 > finish_v_max
echo 155 > finish_v_min
echo 7.4 > finishTimedStopDelaySeconds
echo 1 > finishTimedStopEnable
echo 54 > foresee
echo 80 > green_h_max
echo 60 > green_h_min
echo 180 > green_s_max
echo 80 > green_s_min
echo 255 > green_v_max
echo 120 > green_v_min
echo 0.1 > greenStraightSeconds
echo 0 > kd
echo 0 > ki
echo 273800 > kp
echo 0 > mortor_kd
echo 1 > mortor_ki
echo 0.5 > mortor_kp
echo 0.05 > obstacleClearRatio
echo 1000 > obstacleCooldownSeconds
echo 0 > obstacleEnable
echo 1270000 > obstacleLeftPwm
echo 0.14 > obstacleLeftSeconds
echo 1700000 > obstacleRightPwm
echo 0.25 > obstacleRightSeconds
echo 5.9 > obstacleRightStartDelaySeconds
echo 5.4 > obstacleStartDelaySeconds
echo 0.10 > obstacleStartRatio
echo 20 > red_h_max
echo 0 > red_h_min
echo 255 > red_s_max
echo 104 > red_s_min
echo 255 > red_v_max
echo 155 > red_v_min
echo 0 > saveImg
echo 1500000 > servoMid
echo 0 > showImg
echo 179 > sidewalk_h_max
echo 0 > sidewalk_h_min
echo 45 > sidewalk_s_max
echo 0 > sidewalk_s_min
echo 255 > sidewalk_v_max
echo 160 > sidewalk_v_min
echo 12 > speed
echo 1 > start
