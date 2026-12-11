#!/bin/sh
# 在 smartcar_main 的运行目录执行本脚本，用来创建单线循迹可调参数文件。
# 后续改参数直接 echo 新值 > 文件名，不需要重新 cmake / make。
cat > single_servo_base_percent <<EOF
5.0
EOF
cat > single_servo_right_extra_ns <<EOF
1200
EOF
cat > single_servo_left_extra_ns <<EOF
2700
EOF
cat > single_foresee_advance <<EOF
10
EOF
cat > single_left_target <<EOF
0.18
EOF
cat > single_right_target <<EOF
0.82
EOF
cat > single_r2l_time1 <<EOF
14.2
EOF
cat > single_l2r_time1 <<EOF
25.5
EOF
cat > single_r2l_time2 <<EOF
41.1
EOF
cat > single_l2r_time2 <<EOF
52.3
EOF
cat > single_r2l_force_sec <<EOF
0.35
EOF
cat > single_l2r_force_sec <<EOF
0.15
EOF
cat > single_search_radius <<EOF
8
EOF
cat > single_debug_print <<EOF
1
EOF
cat > single_print_interval <<EOF
0.5
EOF

echo "单线循迹参数文件已创建。"
echo "例：echo 13.8 > single_r2l_time1"
echo "例：echo 0.16 > single_left_target"
