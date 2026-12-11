#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <opencv2/opencv.hpp>

#include "Timer.h"
#include "camera.h"
#include "control.h"
#include "global.h"
#include "vl53l0x.h"
#include "wonderEcho.h"
#include "imgProcess.hpp"
#include "element.hpp"
#include "race_logic.hpp"
#include "servoControl.hpp"
#include "PIDController.h"
#include "PwmController.h"

std::atomic<bool> running(true);
void signalHandler(int signal)
{
    running.store(false);
}

namespace {

std::chrono::steady_clock::time_point gRunStart = std::chrono::steady_clock::now();

std::string runtimePrefix()
{
    const auto now = std::chrono::steady_clock::now();
    const auto elapsedMs =
        std::chrono::duration_cast<std::chrono::milliseconds>(now - gRunStart).count();

    std::ostringstream oss;
    oss << "[运行 "
        << std::fixed << std::setprecision(1)
        << (elapsedMs / 1000.0)
        << "s] ";
    return oss.str();
}

const char *elementDebugModeName(int mode)
{
    switch (mode) {
    case 1:
        return "sidewalk";
    case 2:
        return "red";
    case 3:
        return "green";
    case 4:
        return "finish";
    default:
        return "unknown";
    }
}

void saveElementDebugSnapshot(const cv::Mat &rawImg,
                              const cv::Mat &roiImg,
                              const cv::Mat &debugView,
                              int mode)
{
    const std::string prefix = std::string("./element_") + elementDebugModeName(mode);
    const std::string rawPath = prefix + "_raw.jpg";
    const std::string roiPath = prefix + "_roi.jpg";
    const std::string maskPath = prefix + "_mask.jpg";

    // 调元素时通常只关心“当前这一帧”。这里直接覆盖同名文件，
    // 这样现场反复 echo 抓图时不需要再清理旧文件。
    const bool rawOk = cv::imwrite(rawPath, rawImg);
    const bool roiOk = cv::imwrite(roiPath, roiImg);
    const bool maskOk = cv::imwrite(maskPath, debugView);

    std::ofstream snapFile(element_debug_snap_file, std::ios::trunc);
    snapFile << 0 << std::endl;
}


double readDoubleQuiet(const std::string &filename, double defaultValue)
{
    std::ifstream file(filename);
    if (!file.is_open()) {
        return defaultValue;
    }

    double value = defaultValue;
    file >> value;
    if (!file.good() && file.fail()) {
        return defaultValue;
    }
    return value;
}

int readIntQuiet(const std::string &filename, int defaultValue)
{
    return static_cast<int>(readDoubleQuiet(filename, defaultValue));
}

double normalizeRatio(double value, double defaultValue)
{
    if (value <= 0.0) {
        return defaultValue;
    }
    // 允许终端写 0.30，也允许写 30 表示 30%。
    if (value > 1.0) {
        value /= 100.0;
    }
    return std::clamp(value, 0.0, 1.0);
}

struct TimedObstacleParams {
    bool enabled = true;
    double leftStartDelaySeconds = 1.0;   // 从识别到斑马线开始计时，多久后执行左转避障
    int leftPwm = 1350000;                // 左转舵机 PWM
    double leftSeconds = 0.45;            // 左转持续时间：这段时间内关闭巡线，强制左转
    double rightStartDelaySeconds = 1.6;  // 从识别到斑马线开始计时，多久后执行右转修正
    int rightPwm = 1650000;               // 右转舵机 PWM
    double rightSeconds = 0.45;           // 右转持续时间：这段时间内关闭巡线，强制右转
    double cooldownSeconds = 2.0;         // 一轮左/右避障结束后，多久内不允许下一轮覆盖
};

TimedObstacleParams readTimedObstacleParams()
{
    TimedObstacleParams params;
    params.enabled = readIntQuiet(obstacle_enable_file, 1) != 0;
    params.leftStartDelaySeconds = std::max(0.0, readDoubleQuiet(obstacle_start_delay_seconds_file, 1.0));
    params.leftPwm = std::clamp(readIntQuiet(obstacle_left_pwm_file, 1350000), 1000000, 2000000);
    params.leftSeconds = std::max(0.0, readDoubleQuiet(obstacle_left_seconds_file, 0.45));
    params.rightStartDelaySeconds = std::max(0.0, readDoubleQuiet(obstacle_right_start_delay_seconds_file, 1.6));
    params.rightPwm = std::clamp(readIntQuiet(obstacle_right_pwm_file, 1650000), 1000000, 2000000);
    params.rightSeconds = std::max(0.0, readDoubleQuiet(obstacle_right_seconds_file, 0.45));
    params.cooldownSeconds = std::max(0.2, readDoubleQuiet(obstacle_cooldown_seconds_file, 2.0));
    return params;
}

bool finishTimedStopEnabled()
{
    return readIntQuiet(finish_timed_stop_enable_file, 1) != 0;
}

double finishTimedStopDelaySeconds()
{
    return std::max(0.0, readDoubleQuiet(finish_timed_stop_delay_seconds_file, 2.0));
}

double greenStraightSecondsConfig()
{
    return std::clamp(readDoubleQuiet(green_straight_seconds_file, 0.0), 0.0, 5.0);
}

class TimedObstacleAvoider {
public:
    enum class State {
        Idle,
        WaitingPlan,
        TurnLeft,
        TurnRight,
        Cooldown,
    };

    struct Decision {
        bool overrideServo = false;
        int pwm = 1500000;
        State state = State::Idle;
        double elapsed = 0.0;
    };

    void onCrosswalkDetected(int crosswalkIndex)
    {
        const TimedObstacleParams params = readTimedObstacleParams();
        if (!params.enabled) {
            return;
        }

        // 一轮斑马线定时避障正在执行时，不允许新的斑马线覆盖计划，避免状态混乱。
        if (state_ == State::WaitingPlan || state_ == State::TurnLeft || state_ == State::TurnRight) {
            std::cout << runtimePrefix()
                      << "斑马线已识别，但已有定时避障任务在执行，忽略重复触发"
                      << " crosswalkIdx=" << crosswalkIndex
                      << std::endl;
            return;
        }

        state_ = State::WaitingPlan;
        planStart_ = std::chrono::steady_clock::now();
        stateStart_ = planStart_;
        crosswalkIndex_ = crosswalkIndex;
        leftDone_ = (params.leftSeconds <= 0.0);
        rightDone_ = (params.rightSeconds <= 0.0);
        waitStopPrinted_ = false;

        std::cout << runtimePrefix()
                  << "识别到斑马线，开始定时避障计划"
                  << " crosswalkIdx=" << crosswalkIndex_
                  << " leftDelay=" << std::fixed << std::setprecision(2) << params.leftStartDelaySeconds << "s"
                  << " leftPwm=" << params.leftPwm
                  << " leftTime=" << params.leftSeconds << "s"
                  << " rightDelay=" << params.rightStartDelaySeconds << "s"
                  << " rightPwm=" << params.rightPwm
                  << " rightTime=" << params.rightSeconds << "s"
                  << std::endl;
    }

    Decision update(bool forceStop)
    {
        const auto now = std::chrono::steady_clock::now();
        const TimedObstacleParams params = readTimedObstacleParams();

        Decision decision;
        decision.pwm = servo_mid;
        decision.state = state_;

        if (!params.enabled) {
            state_ = State::Idle;
            leftDone_ = true;
            rightDone_ = true;
            decision.state = state_;
            return decision;
        }

        switch (state_) {
        case State::Idle:
            break;

        case State::WaitingPlan: {
            const double elapsedFromCrosswalk = std::chrono::duration<double>(now - planStart_).count();
            decision.elapsed = elapsedFromCrosswalk;

            if (forceStop) {
                // 斑马线/红灯/终点正在停车时，不抢舵机；计时继续，起步后如果已经到点就立即执行。
                if (!waitStopPrinted_) {
                    std::cout << runtimePrefix()
                              << "定时避障计划等待中：当前处于停车状态，暂不接管舵机"
                              << " elapsed=" << std::fixed << std::setprecision(2) << elapsedFromCrosswalk << "s"
                              << std::endl;
                    waitStopPrinted_ = true;
                }
                break;
            }

            // 到点后按时间顺序执行：谁先到先执行；如果两个都已到点，优先左转，再右转。
            const bool leftDue = !leftDone_ && elapsedFromCrosswalk >= params.leftStartDelaySeconds;
            const bool rightDue = !rightDone_ && elapsedFromCrosswalk >= params.rightStartDelaySeconds;

            if (leftDue) {
                state_ = State::TurnLeft;
                stateStart_ = now;
                decision.overrideServo = true;
                decision.pwm = params.leftPwm;
                decision.state = state_;
                decision.elapsed = 0.0;
                std::cout << runtimePrefix()
                          << "定时避障开始左转，关闭巡线接管舵机"
                          << " pwm=" << params.leftPwm
                          << " duration=" << std::fixed << std::setprecision(2) << params.leftSeconds << "s"
                          << " crosswalkIdx=" << crosswalkIndex_
                          << std::endl;
            } else if (rightDue) {
                state_ = State::TurnRight;
                stateStart_ = now;
                decision.overrideServo = true;
                decision.pwm = params.rightPwm;
                decision.state = state_;
                decision.elapsed = 0.0;
                std::cout << runtimePrefix()
                          << "定时避障开始右转，关闭巡线接管舵机"
                          << " pwm=" << params.rightPwm
                          << " duration=" << std::fixed << std::setprecision(2) << params.rightSeconds << "s"
                          << " crosswalkIdx=" << crosswalkIndex_
                          << std::endl;
            } else if (leftDone_ && rightDone_) {
                state_ = State::Cooldown;
                stateStart_ = now;
                decision.state = state_;
            }
            break;
        }

        case State::TurnLeft: {
            const double elapsed = std::chrono::duration<double>(now - stateStart_).count();
            decision.overrideServo = true;
            decision.pwm = params.leftPwm;
            decision.state = state_;
            decision.elapsed = elapsed;

            if (elapsed >= params.leftSeconds) {
                leftDone_ = true;
                state_ = State::WaitingPlan;
                stateStart_ = now;
                decision.overrideServo = false;
                decision.pwm = servo_mid;
                decision.state = state_;
                std::cout << runtimePrefix()
                          << "定时避障左转结束，恢复巡线并继续等待后续避障动作"
                          << " used=" << std::fixed << std::setprecision(2) << elapsed << "s"
                          << std::endl;
            }
            break;
        }

        case State::TurnRight: {
            const double elapsed = std::chrono::duration<double>(now - stateStart_).count();
            decision.overrideServo = true;
            decision.pwm = params.rightPwm;
            decision.state = state_;
            decision.elapsed = elapsed;

            if (elapsed >= params.rightSeconds) {
                rightDone_ = true;
                state_ = State::WaitingPlan;
                stateStart_ = now;
                decision.overrideServo = false;
                decision.pwm = servo_mid;
                decision.state = state_;
                std::cout << runtimePrefix()
                          << "定时避障右转结束，立刻恢复巡线"
                          << " used=" << std::fixed << std::setprecision(2) << elapsed << "s"
                          << std::endl;
            }
            break;
        }

        case State::Cooldown: {
            const double elapsed = std::chrono::duration<double>(now - stateStart_).count();
            decision.elapsed = elapsed;
            if (elapsed >= params.cooldownSeconds) {
                state_ = State::Idle;
                decision.state = state_;
                std::cout << runtimePrefix()
                          << "定时避障冷却结束，允许下一次斑马线定时触发"
                          << std::endl;
            }
            break;
        }
        }

        return decision;
    }

private:
    State state_ = State::Idle;
    std::chrono::steady_clock::time_point planStart_ = std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point stateStart_ = std::chrono::steady_clock::now();
    int crosswalkIndex_ = 0;
    bool leftDone_ = true;
    bool rightDone_ = true;
    bool waitStopPrinted_ = false;
};

const char *obstacleStateName(TimedObstacleAvoider::State state)
{
    switch (state) {
    case TimedObstacleAvoider::State::Idle:
        return "Idle";
    case TimedObstacleAvoider::State::WaitingPlan:
        return "WaitingPlan";
    case TimedObstacleAvoider::State::TurnLeft:
        return "TurnLeft";
    case TimedObstacleAvoider::State::TurnRight:
        return "TurnRight";
    case TimedObstacleAvoider::State::Cooldown:
        return "Cooldown";
    }
    return "Unknown";
}

}

int main(void)
{
    gRunStart = std::chrono::steady_clock::now();
    std::cout << "[斑马线计时][第一圈] 执行程序，计时基准已记录" << std::endl;

    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    servo_mid = readDoubleFromFile(servo_mid_file);
    if (servo_mid < 1000000 || servo_mid > 2000000) {
        servo_mid = 1500000;
    }
    double dest_fps = readDoubleFromFile(destfps_file);
    int dest_frame_duration = CameraInit(0, dest_fps, 320, 240);
    cv::VideoCapture cap = getCameraCapture();
    
    if (dest_frame_duration != -1) {
        wonderEchoInit();
        // vl53l0xInit();
        // std::cout << "Vl53l0x Service started!\n";

        ControlInit();

        target_speed = readDoubleFromFile(speed_file);
        servo_mid = readDoubleFromFile(servo_mid_file);
        if (servo_mid < 1000000 || servo_mid > 2000000) {
            servo_mid = 1500000;
        }

        mortor_kp = readDoubleFromFile(mortor_kp_file);
        mortor_ki = readDoubleFromFile(mortor_ki_file);
        mortor_kd = readDoubleFromFile(mortor_kd_file);

        kp = readDoubleFromFile(kp_file);
        ki = readDoubleFromFile(ki_file);
        kd = readDoubleFromFile(kd_file);

        int foresee = readDoubleFromFile(foresee_file);

        RaceLogic raceLogic;
        raceLogic.beginRace(gRunStart);
        Timer MortorTimer(5, std::bind(controlMain));
        MortorTimer.start();

        //如果需要图像校正，实例化ImgProcess的时候需要传入内参在久久派的路径以及原始图像尺寸，如下
        //ImgProcess imgProcess("/home/root/config/calibration.yaml", cv::Size(cap.get(cv::CAP_PROP_FRAME_WIDTH), cap.get(cv::CAP_PROP_FRAME_HEIGHT)));
        //默认不启用畸变校正
        ImgProcess imgProcess;
        Element element;
        TimedObstacleAvoider obstacleAvoider;
        PIDController& servoPID = getServoPID();
        PwmController& servo = getServo();
        cv::Size resizeSize = cv::Size(150, 100);
        int centerX = static_cast<int>(readDoubleFromFile(center_x_file));
        if (centerX <= 0) {
            centerX = resizeSize.width / 2;
        }
        ServoControl servoControl(servo, servoPID, resizeSize, foresee, 1000000, 2000000);
        servoControl.centerX = std::clamp(centerX, 0, resizeSize.width - 1);
        cv::Mat img, rawImg, binarizeImg;
        std::vector<int> lLine, rLine, mLine;
        RaceLogic::Action lastAction = RaceLogic::Action::FollowLine;
        std::chrono::steady_clock::time_point redWaitStart {};
        bool redWaitActive = false;
        bool greenStraightActive = false;
        std::chrono::steady_clock::time_point greenStraightStart {};
        bool finishLogged = false;
        bool timedFinishArmed = false;
        bool timedFinishDone = false;
        std::chrono::steady_clock::time_point timedFinishStart {};

        // 调试顺序建议：
        // 1. 先只开 showImg，观察巡线是否稳定。
        // 2. 再看下面打印的 debugText，确认 segment/action 切换是否符合赛道位置。
        // 3. 确认状态机正常后，再开始调识别阈值（人行道 -> 红绿灯 -> 终点）。
        // 4. 最后再决定十字处理是否需要继续加强。

        // 主循环，直到用户输入 Ctrl+C
        while (running.load()) {
            // std::this_thread::sleep_for(std::chrono::milliseconds(500));
            cap >> rawImg;
            if (rawImg.empty()) {
                continue;
            }

            imgProcess.imgGetRoiAndResize(rawImg, img, resizeSize);
            imgProcess.imgBinarize(img, binarizeImg);
            imgProcess.getBorder(binarizeImg, lLine, rLine, mLine);

            const int elementDebugMode = static_cast<int>(readDoubleFromFile(element_debug_mode_file));
            if (elementDebugMode > 0) {
                cv::Mat elementDebugView = element.makeDebugView(img, elementDebugMode, &lLine, &rLine);

                if (readFlag(element_debug_snap_file)) {
                    saveElementDebugSnapshot(rawImg, img, elementDebugView, elementDebugMode);
                }

                if (readFlag(showImg_file)) {
                    imgProcess.showImg(elementDebugView, lLine, rLine, mLine);
                }

                stopFlag = true;
                hardStopFlag = true;
                imgProcess.fpsUpdate();
                continue;
            }

            // 两种不同的边界检测算法，比赛时先固定一种，不要边跑边来回切。
            // 建议先用 getBorder，只有在某些弯道明显更差时再切到 getBorder1 重测。
            // imgProcess.getBorder1(binarizeImg, lLine, rLine, mLine);

            // 舵机方向环参数改成运行时实时读取：
            // 1. kp / ki / kd 改文件后，下一帧就会生效
            // 2. servoMid 也同样实时生效，方便你现场调中值
            kp = readDoubleFromFile(kp_file);
            ki = readDoubleFromFile(ki_file);
            kd = readDoubleFromFile(kd_file);
            servo_mid = readDoubleFromFile(servo_mid_file);
            if (servo_mid < 1000000 || servo_mid > 2000000) {
                servo_mid = 1500000;
            }

            foresee = readDoubleFromFile(foresee_file);
            servoControl.foresee = std::clamp(foresee, 0, resizeSize.height - 1);

            centerX = static_cast<int>(readDoubleFromFile(center_x_file));
            if (centerX <= 0) {
                centerX = resizeSize.width / 2;
            }
            servoControl.centerX = std::clamp(centerX, 0, resizeSize.width - 1);

            RaceLogic::Result raceResult = raceLogic.step(img, binarizeImg, lLine, rLine, mLine, element, servoControl.foresee);
            const RaceLogic::Action previousAction = lastAction;

            if (raceResult.finishLineCounted) {
                std::cout << runtimePrefix()
                          << "识别到白色单线第" << raceResult.finishLinePrintCount << "次"
                          << " stopLineNeed=" << raceResult.finishStopLineThreshold
                          << " crossPass=" << raceResult.crossPassCount
                          << " startCrossNeed=" << raceResult.finishStartCrossCount
                          << " segment=" << RaceLogic::segmentName(raceResult.segment)
                          << " action=" << RaceLogic::actionName(raceResult.action)
                          << " encL=" << leftEncoderAccumulated.load()
                          << " encR=" << rightEncoderAccumulated.load()
                          << std::endl;
            }

            if (readFlag(showImg_file)) {
                const int previewY = mLine.empty()
                    ? -1
                    : std::clamp(servoControl.foresee, 0, static_cast<int>(mLine.size()) - 1);
                const int previewX = previewY < 0 ? -1 : mLine[previewY];
                imgProcess.showImg(binarizeImg, lLine, rLine, mLine, cv::Point(previewX, previewY));
            }

            if (raceResult.speechPending) {
                wonderEchoSend(raceResult.speechD1, raceResult.speechD2);
            }

            stopFlag = raceResult.stop || timedFinishDone;
            hardStopFlag = raceResult.raceFinished ||
                           raceResult.action == RaceLogic::Action::RaceEndStop ||
                           timedFinishDone;
            if (timedFinishDone) {
                freezeEncoderAccumulation.store(true);
            }

            // 绿灯放行后，按配置时长让舵机保持回正；电机继续按正常速度运行。
            const bool justGreenReleased =
                (previousAction == RaceLogic::Action::WaitGreen &&
                 raceResult.action != RaceLogic::Action::WaitGreen &&
                 !raceResult.stop &&
                 !raceResult.raceFinished &&
                 !timedFinishDone);
            if (justGreenReleased && greenStraightSecondsConfig() > 0.0) {
                greenStraightActive = true;
                greenStraightStart = std::chrono::steady_clock::now();
            }
            if (stopFlag || raceResult.raceFinished || timedFinishDone) {
                greenStraightActive = false;
            }

            // 死逻辑避障：不再识别蓝色挡板。
            // 进入“人行道前停车礼让行人”这一刻，认为已经识别到斑马线，开始计时。
            // 到 obstacleStartDelaySeconds 后强制左转；到 obstacleRightStartDelaySeconds 后强制右转。
            // 左/右转期间都不执行巡线舵机控制，动作结束后立刻恢复巡线。
            const bool justEnteredCrosswalkStop =
                (raceResult.action == RaceLogic::Action::StopForCrosswalk &&
                 previousAction != RaceLogic::Action::StopForCrosswalk);
            if (justEnteredCrosswalkStop) {
                obstacleAvoider.onCrosswalkDetected(raceResult.crosswalkIndex);
            }
            const auto obstacleDecision = obstacleAvoider.update(stopFlag || raceResult.raceFinished || timedFinishDone);

            const auto finishNow = std::chrono::steady_clock::now();
            if (finishTimedStopEnabled() && !timedFinishArmed && !timedFinishDone &&
                raceResult.crossPassCount >= raceResult.finishStartCrossCount) {
                timedFinishArmed = true;
                timedFinishStart = finishNow;
                std::cout << runtimePrefix()
                          << "识别到第" << raceResult.crossPassCount << "次十字，开始计时停车"
                          << " delay=" << std::fixed << std::setprecision(2)
                          << finishTimedStopDelaySeconds() << "s"
                          << std::endl;
            }

            if (timedFinishArmed && !timedFinishDone) {
                const double finishElapsed = std::chrono::duration<double>(finishNow - timedFinishStart).count();
                const double finishDelay = finishTimedStopDelaySeconds();
                if (finishElapsed >= finishDelay) {
                    timedFinishDone = true;
                    stopFlag = true;
                    hardStopFlag = true;
                    freezeEncoderAccumulation.store(true);
                    std::cout << runtimePrefix()
                              << "第二次十字后计时到达，直接停车结束"
                              << " used=" << std::fixed << std::setprecision(2) << finishElapsed << "s"
                              << std::endl;
                }
            }

            if (raceResult.raceFinished && !finishLogged) {
                std::cout << runtimePrefix() << "两圈完成，终点线停车" << std::endl;
                finishLogged = true;
            }

            const auto now = std::chrono::steady_clock::now();
            if (raceResult.action == RaceLogic::Action::WaitGreen) {
                if (!redWaitActive) {
                    redWaitStart = now;
                    redWaitActive = true;
                }

                const auto elapsedMs =
                    std::chrono::duration_cast<std::chrono::milliseconds>(now - redWaitStart).count();
                std::ostringstream logLine;
                logLine << "红灯等待中 "
                        << std::fixed << std::setprecision(1)
                        << (elapsedMs / 1000.0) << "s";
                std::cout << runtimePrefix() << logLine.str() << std::endl;
            } else if (redWaitActive && lastAction == RaceLogic::Action::WaitGreen) {
                const auto elapsedMs =
                    std::chrono::duration_cast<std::chrono::milliseconds>(now - redWaitStart).count();
                std::ostringstream logLine;
                logLine << "绿灯放行 计时结束 "
                        << std::fixed << std::setprecision(1)
                        << (elapsedMs / 1000.0) << "s";
                std::cout << runtimePrefix() << logLine.str() << std::endl;
                redWaitActive = false;
            }
            lastAction = raceResult.action;

            bool servoHandled = false;
            if (!stopFlag && greenStraightActive) {
                const double straightElapsed = std::chrono::duration<double>(
                    std::chrono::steady_clock::now() - greenStraightStart).count();
                if (straightElapsed < greenStraightSecondsConfig()) {
                    // 使用实时校准的 servoMid 回正，并暂时阻止巡线 PID/避障接管舵机。
                    servo.setDutyCycle(static_cast<unsigned int>(servo_mid));
                    servoHandled = true;
                } else {
                    greenStraightActive = false;
                }
            }

            if (!servoHandled) {
                if (!stopFlag && obstacleDecision.overrideServo) {
                    servo.setDutyCycle(static_cast<unsigned int>(obstacleDecision.pwm));
                } else if (!stopFlag && !mLine.empty()) {
                    servoControl.servoControl(mLine);
                }
            }

            if (timedFinishDone) {
                running.store(false);
            }

            imgProcess.fpsUpdate();

        }
        // 退出主循环后先停车，再把舵机主动回中并保持一段时间。
        // 这样 Ctrl+C 停程序时，不会把最后一帧的弯道打角留在舵机上。
        stopFlag = true;
        hardStopFlag = true;
        centerServoAndHold(800);

        MortorTimer.stop();

        ControlExit();

        // 电机资源释放后再写一次回中，防止退出阶段其它动作影响舵机位置。
        centerServoAndHold(300);

        cameraDeInit();

        // vl53l0xStop();
        // std::cout << "Vl53l0x Service stopped!\n";
    }
    return 0;
}
