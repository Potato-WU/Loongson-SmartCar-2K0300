#ifndef GLOBAL_H
#define GLOBAL_H

#include <atomic>
#include <string>

const std::string kp_file = "./kp";
const std::string ki_file = "./ki";
const std::string kd_file = "./kd";

const std::string mortor_kp_file = "./mortor_kp";
const std::string mortor_ki_file = "./mortor_ki";
const std::string mortor_kd_file = "./mortor_kd";

const std::string start_file = "./start";
const std::string showImg_file = "./showImg";
const std::string destfps_file = "./destfps";
const std::string foresee_file = "./foresee";
const std::string saveImg_file = "./saveImg";
const std::string speed_file = "./speed";
const std::string servo_mid_file = "./servoMid";
const std::string center_x_file = "./centerX"; // 巡线目标图像中心X，终端实时可调
const std::string speed_loop_debug_file = "./speedLoopDebug";
const std::string element_debug_mode_file = "./elementDebugMode";
const std::string element_debug_snap_file = "./elementDebugSnap";
const std::string sidewalk_h_min_file = "./sidewalk_h_min";
const std::string sidewalk_s_min_file = "./sidewalk_s_min";
const std::string sidewalk_v_min_file = "./sidewalk_v_min";
const std::string sidewalk_h_max_file = "./sidewalk_h_max";
const std::string sidewalk_s_max_file = "./sidewalk_s_max";
const std::string sidewalk_v_max_file = "./sidewalk_v_max";
const std::string red_h_min_file = "./red_h_min";
const std::string red_s_min_file = "./red_s_min";
const std::string red_v_min_file = "./red_v_min";
const std::string red_h_max_file = "./red_h_max";
const std::string red_s_max_file = "./red_s_max";
const std::string red_v_max_file = "./red_v_max";
const std::string green_h_min_file = "./green_h_min";
const std::string green_s_min_file = "./green_s_min";
const std::string green_v_min_file = "./green_v_min";
const std::string green_h_max_file = "./green_h_max";
const std::string green_s_max_file = "./green_s_max";
const std::string green_v_max_file = "./green_v_max";
const std::string finish_h_min_file = "./finish_h_min";
const std::string finish_s_min_file = "./finish_s_min";
const std::string finish_v_min_file = "./finish_v_min";
const std::string finish_h_max_file = "./finish_h_max";
const std::string finish_s_max_file = "./finish_s_max";
const std::string finish_v_max_file = "./finish_v_max";

// 白色起终点单线停车参数，全部可在小车终端实时调整。
// finishStartCrossCount：识别到第几次十字后，才把白色单线作为“停车候选线”，默认 2。
// finishStopLineCount：从停车候选开启后，识别到第几条白色单线停车，默认 1。
// finishStableFrames：连续识别多少帧白色单线才算一次有效，默认 3。
const std::string finish_start_cross_count_file = "./finishStartCrossCount";
const std::string finish_stop_line_count_file = "./finishStopLineCount";
const std::string finish_stable_frames_file = "./finishStableFrames";
const std::string finish_timed_stop_enable_file = "./finishTimedStopEnable";
const std::string finish_timed_stop_delay_seconds_file = "./finishTimedStopDelaySeconds";

// 斑马线停车稳定帧参数，可在小车终端实时调整。
// crosswalkStableFrames：连续多少帧识别到斑马线才触发停车，默认 3。
const std::string crosswalk_stable_frames_file = "./crosswalkStableFrames";

// 斑马线死计时停车参数，可在终端实时调整。
// 第一圈从第一圈真正起步时计时，默认 2 秒。
// 第二圈计时起点可切换：crosswalkTimedStopLap2StartMode=1 从第一次十字开始，
// =2 从第一次绿灯稳定放行开始；默认 1。
const std::string crosswalk_timed_stop_lap1_seconds_file = "./crosswalkTimedStopLap1Seconds";
const std::string crosswalk_timed_stop_lap2_after_cross_seconds_file = "./crosswalkTimedStopLap2AfterCrossSeconds";
const std::string crosswalk_timed_stop_lap2_start_mode_file = "./crosswalkTimedStopLap2StartMode";
const std::string crosswalk_stop_duration_seconds_file = "./crosswalkStopDurationSeconds";

// 斑马线后红灯死逻辑计时参数，全部可在小车终端实时调整。
// crosswalkAsRedEnable：1=从斑马线识别时开始计时，到点触发红灯停车；0=使用摄像头识别红灯。
// crosswalkAsRedDelaySeconds：从稳定识别到斑马线开始计时，多久后进入红灯停车，默认 5 秒。
const std::string crosswalk_as_red_enable_file = "./crosswalkAsRedEnable";
const std::string crosswalk_as_red_delay_seconds_file = "./crosswalkAsRedDelaySeconds";

// greenStraightSeconds：绿灯放行后舵机回正并保持直行的时间，默认 0 秒（关闭）。
const std::string green_straight_seconds_file = "./greenStraightSeconds";

// 死逻辑避障参数，全部可在小车终端实时调整。
// 当前版本不再识别蓝色挡板，避免把蓝色地板/赛道背景误识别成挡板。
// obstacleStartDelaySeconds：从识别到斑马线开始计时，多久后执行左转避障。
// obstacleRightStartDelaySeconds：从识别到斑马线开始计时，多久后执行右转修正。
// obstacleLeftPwm / obstacleRightPwm：定时左转/右转时写入的舵机 PWM。
// obstacleLeftSeconds / obstacleRightSeconds：左转/右转持续时间；这段时间内关闭巡线舵机控制。
// obstacleCooldownSeconds：一轮定时避障结束后，多久内不允许新的斑马线避障任务覆盖。
const std::string obstacle_enable_file = "./obstacleEnable";
const std::string obstacle_h_min_file = "./obstacle_h_min";
const std::string obstacle_s_min_file = "./obstacle_s_min";
const std::string obstacle_v_min_file = "./obstacle_v_min";
const std::string obstacle_h_max_file = "./obstacle_h_max";
const std::string obstacle_s_max_file = "./obstacle_s_max";
const std::string obstacle_v_max_file = "./obstacle_v_max";
const std::string obstacle_start_ratio_file = "./obstacleStartRatio"; // 死逻辑避障已不再使用，保留兼容
const std::string obstacle_start_delay_seconds_file = "./obstacleStartDelaySeconds"; // 从识别到斑马线开始计时，多久后执行左转避障
const std::string obstacle_right_start_delay_seconds_file = "./obstacleRightStartDelaySeconds"; // 从识别到斑马线开始计时，多久后执行右转
const std::string obstacle_clear_ratio_file = "./obstacleClearRatio";
const std::string obstacle_left_pwm_file = "./obstacleLeftPwm";
const std::string obstacle_right_pwm_file = "./obstacleRightPwm";      // 定时右转 PWM
const std::string obstacle_left_seconds_file = "./obstacleLeftSeconds";
const std::string obstacle_right_seconds_file = "./obstacleRightSeconds"; // 定时右转持续时间
const std::string obstacle_cooldown_seconds_file = "./obstacleCooldownSeconds";
const std::string obstacle_roi_x_file = "./obstacleRoiX";
const std::string obstacle_roi_y_file = "./obstacleRoiY";
const std::string obstacle_roi_w_file = "./obstacleRoiW";
const std::string obstacle_roi_h_file = "./obstacleRoiH";


// 十字路口稳定优化参数，全部可在小车终端实时调整。
// crossStableFrames：连续多少帧识别到十字才进入十字处理，默认 2。
// crossLeaveFrames：连续多少帧没有识别到十字才退出十字处理，默认 18。
// crossMinHandleSeconds：进入十字处理后至少保持多久，默认 0.8s。
// crossSmoothRadius：十字处理时平滑 foresee 附近多少行中线，默认 12。
// crossCenterBlend：十字中心对中线的融合比例，默认 0.25。
const std::string cross_stable_frames_file = "./crossStableFrames";
const std::string cross_leave_frames_file = "./crossLeaveFrames";
const std::string cross_min_handle_seconds_file = "./crossMinHandleSeconds";
const std::string cross_smooth_radius_file = "./crossSmoothRadius";
const std::string cross_center_blend_file = "./crossCenterBlend";

// 十字后临时关闭斑马线识别，防止十字、黄块或白色干扰被误判为斑马线。
// crosswalkDisableAfterCrossSeconds：每次稳定识别到十字后关闭斑马线识别的时长；设为 0 可关闭保护。
const std::string crosswalk_disable_after_cross_seconds_file = "./crosswalkDisableAfterCrossSeconds";

// 从文件读取双精度值
double readDoubleFromFile(const std::string& filename);

// 从文件中读取标志
bool readFlag(const std::string& filename);

extern std::atomic<double> PID_rotate;

extern double target_speed;
extern int servo_mid;

#endif
