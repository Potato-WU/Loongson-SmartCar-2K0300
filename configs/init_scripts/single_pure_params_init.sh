#!/bin/bash
# 纯单线循迹参数初始化脚本
# 放到 smartcar_main 所在运行目录执行：chmod +x single_pure_params_init.sh && ./single_pure_params_init.sh

# 1=左单线，2=右单线。建议先从右单线开始调。
echo 2 > single_side

echo 0.18 > single_left_target
echo 0.82 > single_right_target

echo 10 > single_foresee_advance
echo 8 > single_search_radius

echo 0.35 > single_error_alpha
echo 1 > single_error_dir

echo 12 > single_lost_hold_frames
echo 0 > single_lost_duty

echo 5.0 > single_servo_base_percent
echo 2700 > single_servo_left_extra_ns
echo 1200 > single_servo_right_extra_ns

# 默认不打印单线实时信息；需要调试时改成 1。
echo 0 > single_debug_print
echo 0.5 > single_print_interval

echo "纯单线循迹参数已初始化完成。"
echo "当前默认：右单线 single_side=2，调试打印关闭 single_debug_print=0。"
