#include "race_logic.hpp"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

#include "control.h"
#include "global.h"
#include "timed_crosswalk_logic.hpp"

namespace {
constexpr int kLightStableFrames = 3;
// 十字稳定参数改为运行时配置，默认更稳：
// stable=2：更早进入十字处理；leave=18：避免短暂丢识别就退出。
constexpr int kFinishReleaseFrames = 5;

constexpr auto kCrosswalkIgnoreAfterStart = std::chrono::milliseconds(500);
constexpr auto kFinishArmDelay = std::chrono::seconds(8);

int readIntConfigQuiet(const std::string &filename, int defaultValue, int minValue, int maxValue)
{
    std::ifstream file(filename);
    int value = defaultValue;
    if (file.is_open()) {
        file >> value;
        if (file.fail()) {
            value = defaultValue;
        }
    }
    return std::clamp(value, minValue, maxValue);
}

double readDoubleConfigQuiet(const std::string &filename, double defaultValue, double minValue, double maxValue)
{
    std::ifstream file(filename);
    double value = defaultValue;
    if (file.is_open()) {
        file >> value;
        if (file.fail()) {
            value = defaultValue;
        }
    }
    return std::clamp(value, minValue, maxValue);
}

int crossStableFramesConfig()
{
    return readIntConfigQuiet(cross_stable_frames_file, 2, 1, 10);
}

int crosswalkStableFramesConfig()
{
    return readIntConfigQuiet(crosswalk_stable_frames_file, 3, 1, 30);
}

double crosswalkTimedStopLap1SecondsConfig()
{
    return readDoubleConfigQuiet(crosswalk_timed_stop_lap1_seconds_file, 2.0, 0.0, 600.0);
}

double crosswalkTimedStopLap2AfterCrossSecondsConfig()
{
    return readDoubleConfigQuiet(
        crosswalk_timed_stop_lap2_after_cross_seconds_file,
        12.0,
        0.0,
        600.0);
}

int crosswalkTimedStopLap2StartModeConfig()
{
    return readIntConfigQuiet(crosswalk_timed_stop_lap2_start_mode_file, 1, 1, 2);
}

double crosswalkStopDurationSecondsConfig()
{
    return readDoubleConfigQuiet(crosswalk_stop_duration_seconds_file, 3.0, 0.1, 30.0);
}

bool crosswalkAsRedEnableConfig()
{
    return readIntConfigQuiet(crosswalk_as_red_enable_file, 1, 0, 1) != 0;
}

double crosswalkAsRedDelaySecondsConfig()
{
    return readDoubleConfigQuiet(crosswalk_as_red_delay_seconds_file, 5.0, 0.0, 60.0);
}

int crossLeaveFramesConfig()
{
    return readIntConfigQuiet(cross_leave_frames_file, 18, 3, 60);
}

double crossMinHandleSecondsConfig()
{
    return readDoubleConfigQuiet(cross_min_handle_seconds_file, 0.8, 0.0, 5.0);
}

double crosswalkDisableAfterCrossSecondsConfig()
{
    return readDoubleConfigQuiet(crosswalk_disable_after_cross_seconds_file, 11.0, 0.0, 60.0);
}

int finishStartCrossCountConfig()
{
    // 默认识别到第二次十字后，才把白色单线作为停车候选线。
    return readIntConfigQuiet(finish_start_cross_count_file, 2, 0, 10);
}

int finishStopLineCountConfig()
{
    // 默认停车候选开启后，识别到第 1 条白色单线就停车。
    return readIntConfigQuiet(finish_stop_line_count_file, 1, 1, 10);
}

int finishStableFramesConfig()
{
    // 连续多少帧识别到白色单线，才认为有效。
    return readIntConfigQuiet(finish_stable_frames_file, 3, 1, 30);
}

bool finishTimedStopEnableConfig()
{
    // 默认启用“第二次十字后计时停车”。启用后，起点识别仍保留，完赛停车不再依赖白色单线。
    return readIntConfigQuiet(finish_timed_stop_enable_file, 1, 0, 1) != 0;
}
}

RaceLogic::RaceLogic()
{
    reset();
}

void RaceLogic::reset()
{
    segment_ = Segment::WaitStart;
    action_ = Action::FollowLine;

    lapCount_ = 0;
    finishPassCount_ = 0;
    finishStopLineCount_ = 0;
    crossPassCount_ = 0;
    crosswalkPassCount_ = 0;
    lightPassCount_ = 0;
    raceStarted_ = false;
    crosswalkDoneThisLap_ = false;
    crosswalkArmed_ = false;
    crosswalkSuppressionActive_ = false;
    crosswalkAsRedTimerActive_ = false;
    crosswalkAsRedTriggeredThisLap_ = false;
    lightDoneThisLap_ = false;
    centerDoneThisLap_ = false;
    finishArmed_ = false;
    crossCountedThisCenter_ = false;
    finishLineLatched_ = false;
    finishLineCountedThisFrame_ = false;
    finishLinePrintCount_ = 0;

    crosswalkHitFrames_ = 0;
    redHitFrames_ = 0;
    greenHitFrames_ = 0;
    crossHitFrames_ = 0;
    finishHitFrames_ = 0;
    finishMissFrames_ = 0;
    noCrossFrames_ = 0;

    sidewalkDetected_ = false;
    sidewalkNearestRow_ = -1;
    sidewalkTotalArea_ = 0.0;
    finishDetected_ = false;
    crossDetected_ = false;
    trafficLightState_ = Element::TrafficLightState::None;

    const auto now = Clock::now();
    actionStartTime_ = now;
    segmentStartTime_ = now;
    raceStartTime_ = now;
    firstRaceStartTime_ = now;
    firstRaceStartTimeSet_ = false;
    lastCrossPassTime_ = now;
    firstCrossPassTime_ = now;
    firstGreenReleaseTime_ = now;
    firstCrossPassTimeSet_ = false;
    firstGreenReleaseTimeSet_ = false;
    crosswalkAsRedStartTime_ = now;
    freezeEncoderAccumulation.store(false);

    speechPending_ = false;
    speechD1_ = 0x00;
    speechD2_ = 0x00;
}

void RaceLogic::beginRace(std::chrono::steady_clock::time_point programStartTime)
{
    if (raceStarted_) {
        return;
    }

    const auto now = Clock::now();
    raceStarted_ = true;
    finishPassCount_ = 0;
    finishStopLineCount_ = 0;
    crossPassCount_ = 0;
    lapCount_ = 0;
    finishHitFrames_ = 0;
    finishMissFrames_ = 0;
    finishLineLatched_ = false;
    finishArmed_ = false;
    actionStartTime_ = now;
    segmentStartTime_ = now;
    raceStartTime_ = now;
    firstRaceStartTime_ = programStartTime;
    firstRaceStartTimeSet_ = true;
    segment_ = Segment::ToCrosswalk;
    action_ = Action::FollowLine;

    std::cout << "[斑马线计时][第一圈] 程序启动计时已生效"
              << " elapsed=" << std::fixed << std::setprecision(2)
              << std::chrono::duration<double>(now - programStartTime).count() << "s"
              << " target=" << std::fixed << std::setprecision(2)
              << crosswalkTimedStopLap1SecondsConfig() << "s"
              << " stopDuration=" << crosswalkStopDurationSecondsConfig() << "s"
              << std::endl;
}

RaceLogic::Result RaceLogic::step(cv::Mat &frame,
                                  cv::Mat &binarizeImg,
                                  std::vector<int> &lLine,
                                  std::vector<int> &rLine,
                                  std::vector<int> &mLine,
                                  Element &element,
                                  int foresee)
{
    finishLineCountedThisFrame_ = false;
    finishLinePrintCount_ = 0;

    updateDetections(frame, binarizeImg, lLine, rLine, element);
    updateSegment();
    updateAction();

    Result result;
    result.segment = segment_;
    result.action = action_;
    result.lapCount = lapCount_;
    result.finishPassCount = finishPassCount_;
    result.crosswalkIndex = crosswalkPassCount_ + 1;
    result.sidewalkDetected = sidewalkDetected_;
    result.crosswalkArmed = crosswalkArmed_;
    result.sidewalkNearestRow = sidewalkNearestRow_;
    result.sidewalkTotalArea = sidewalkTotalArea_;
    result.crossDetected = crossDetected_;
    result.finishDetected = finishDetected_;
    result.finishArmed = finishArmed_;
    result.finishHitFrames = finishHitFrames_;
    result.finishMissFrames = finishMissFrames_;
    result.crossPassCount = crossPassCount_;
    result.finishStopLineCount = finishStopLineCount_;
    result.finishStartCrossCount = finishStartCrossCountConfig();
    result.finishStopLineThreshold = finishStopLineCountConfig();
    result.finishStableFrames = finishStableFramesConfig();
    result.finishStopGateOpen = (crossPassCount_ >= result.finishStartCrossCount);
    result.finishLineCounted = finishLineCountedThisFrame_;
    result.finishLinePrintCount = finishLinePrintCount_;
    result.trafficLightState = trafficLightState_;

    if (action_ == Action::HandleCross) {
        applyCrossStrategy(mLine, element, foresee);
        result.shouldUseCrossStrategy = true;
    }

    result.stop = (action_ == Action::StopForCrosswalk ||
                   action_ == Action::WaitGreen ||
                   action_ == Action::RaceEndStop ||
                   segment_ == Segment::Finished);

    result.raceFinished = (action_ == Action::RaceEndStop ||
                           segment_ == Segment::Finished);
    result.speechPending = consumeSpeech(result.speechD1, result.speechD2);

    std::ostringstream oss;
    oss << "lap=" << lapCount_
        << " finishPass=" << finishPassCount_
        << " finishStopHit=" << finishStopLineCount_
        << " crossPass=" << crossPassCount_
        << " segment=" << segmentName(segment_)
        << " action=" << actionName(action_)
        << " crosswalkIdx=" << result.crosswalkIndex
        << " lightIdx=" << (lightPassCount_ + (lightDoneThisLap_ ? 0 : 1))
        << " sidewalk=" << sidewalkDetected_
        << " armed=" << crosswalkArmed_
        << " encL=" << leftEncoderAccumulated.load()
        << " encR=" << rightEncoderAccumulated.load()
        << " nearRow=" << sidewalkNearestRow_
        << " area=" << static_cast<int>(sidewalkTotalArea_)
        << " light=";
    switch (trafficLightState_) {
    case Element::TrafficLightState::Red:
        oss << "red";
        break;
    case Element::TrafficLightState::Green:
        oss << "green";
        break;
    default:
        oss << "none";
        break;
    }
    oss << " cross=" << crossDetected_
        << " crossHit=" << crossHitFrames_
        << " noCross=" << noCrossFrames_
        << " crossStableNeed=" << crossStableFramesConfig()
        << " crossLeaveNeed=" << crossLeaveFramesConfig()
        << " finish=" << finishDetected_
        << " finishHit=" << finishHitFrames_
        << " finishMiss=" << finishMissFrames_
        << " finishArmed=" << finishArmed_
        << " finishStopGate=" << (crossPassCount_ >= finishStartCrossCountConfig())
        << " finishNeed=" << finishStopLineCountConfig()
        << " finishStableNeed=" << finishStableFramesConfig();
    result.debugText = oss.str();

    return result;
}

const char* RaceLogic::segmentName(Segment segment)
{
    switch (segment) {
    case Segment::WaitStart:
        return "WaitStart";
    case Segment::ToCrosswalk:
        return "ToCrosswalk";
    case Segment::ToLight:
        return "ToLight";
    case Segment::ToCenter:
        return "ToCenter";
    case Segment::ToFinish:
        return "ToFinish";
    case Segment::Finished:
        return "Finished";
    }
    return "Unknown";
}

const char* RaceLogic::actionName(Action action)
{
    switch (action) {
    case Action::FollowLine:
        return "FollowLine";
    case Action::StopForCrosswalk:
        return "StopForCrosswalk";
    case Action::WaitGreen:
        return "WaitGreen";
    case Action::HandleCross:
        return "HandleCross";
    case Action::RaceEndStop:
        return "RaceEndStop";
    }
    return "Unknown";
}

void RaceLogic::updateDetections(cv::Mat &frame,
                                 cv::Mat &binarizeImg,
                                 std::vector<int> &lLine,
                                 std::vector<int> &rLine,
                                 Element &element)
{
    (void)binarizeImg;

    sidewalkDetected_ = false;
    sidewalkNearestRow_ = -1;
    sidewalkTotalArea_ = 0.0;
    finishDetected_ = false;
    crossDetected_ = false;
    trafficLightState_ = Element::TrafficLightState::None;

    if (segment_ == Segment::ToCrosswalk &&
        !crosswalkDoneThisLap_ &&
        crosswalkPassCount_ < 2) {
        const auto now = Clock::now();

        const double disableAfterCrossSeconds = crosswalkDisableAfterCrossSecondsConfig();
        bool suppressAfterCross = false;
        if (crosswalkSuppressionActive_ && disableAfterCrossSeconds > 0.0) {
            const double elapsedSinceCross =
                std::chrono::duration<double>(now - lastCrossPassTime_).count();
            suppressAfterCross = elapsedSinceCross < disableAfterCrossSeconds;
            if (!suppressAfterCross) {
                crosswalkSuppressionActive_ = false;
            }
        }

        // 刚过起终点线时，画面里最容易出现起点白线/近处白块。
        // 这段时间直接忽略人行道检测，避免车一启动就把起点识别人行道。
        // 每次识别到十字后的配置时间内也关闭检测，防止十字区域误触发斑马线停车。
        if (!suppressAfterCross && now - raceStartTime_ >= kCrosswalkIgnoreAfterStart) {
            const Element::SidewalkInfo sidewalkInfo = element.analyzeSidewalk(frame);
            sidewalkDetected_ = sidewalkInfo.detected;
            sidewalkNearestRow_ = sidewalkInfo.nearestRow;
            sidewalkTotalArea_ = sidewalkInfo.totalArea;
            crosswalkHitFrames_ = sidewalkDetected_ ? crosswalkHitFrames_ + 1 : 0;
        } else {
            sidewalkDetected_ = false;
            sidewalkNearestRow_ = -1;
            sidewalkTotalArea_ = 0.0;
            crosswalkHitFrames_ = 0;
        }
    } else {
        crosswalkHitFrames_ = 0;
    }

    if (segment_ == Segment::ToLight && !lightDoneThisLap_) {
        trafficLightState_ = element.detectTrafficLightState(frame);
        redHitFrames_ = (trafficLightState_ == Element::TrafficLightState::Red) ? redHitFrames_ + 1 : 0;
        greenHitFrames_ = (trafficLightState_ == Element::TrafficLightState::Green) ? greenHitFrames_ + 1 : 0;
    } else {
        redHitFrames_ = 0;
        greenHitFrames_ = 0;
    }

    if (segment_ == Segment::ToCenter && !centerDoneThisLap_) {
        // 地图中央十字由黄色虚线方块构成，只使用黄色块检测。
        crossDetected_ = element.findCross1(frame, lLine, rLine);
        crossHitFrames_ = crossDetected_ ? crossHitFrames_ + 1 : 0;
        noCrossFrames_ = crossDetected_ ? 0 : noCrossFrames_ + 1;
    } else {
        crossHitFrames_ = 0;
        noCrossFrames_ = 0;
    }

    const auto now = Clock::now();
    const bool finishStopGateOpen = (crossPassCount_ >= finishStartCrossCountConfig());
    if (!raceStarted_) {
        // 起点线仍然需要识别，用来启动状态机。
        finishDetected_ = element.findFinishLine(frame, lLine, rLine);
        finishHitFrames_ = finishDetected_ ? finishHitFrames_ + 1 : 0;
        finishMissFrames_ = finishDetected_ ? 0 : finishMissFrames_ + 1;
    } else if (!finishTimedStopEnableConfig() &&
               segment_ == Segment::ToFinish &&
               finishStopGateOpen &&
               finishArmed_ &&
               now - raceStartTime_ > kFinishArmDelay) {
        // 只有关闭计时停车时，才继续使用白色单线停车。
        finishDetected_ = element.findFinishLine(frame, lLine, rLine);
        finishHitFrames_ = finishDetected_ ? finishHitFrames_ + 1 : 0;
        finishMissFrames_ = finishDetected_ ? 0 : finishMissFrames_ + 1;
    } else {
        finishHitFrames_ = 0;
        finishMissFrames_ = 0;
    }
}

void RaceLogic::updateSegment()
{
    const auto now = Clock::now();

    if (!raceStarted_) {
        segment_ = Segment::WaitStart;

        if (stableTrigger(finishHitFrames_, finishStableFramesConfig())) {
            raceStarted_ = true;
            finishPassCount_ = 0;
            finishStopLineCount_ = 0;
            crossPassCount_ = 0;
            lapCount_ = 0;
            finishHitFrames_ = 0;
            finishMissFrames_ = 0;
            finishLineLatched_ = true;
            finishArmed_ = false;
            actionStartTime_ = now;
            segmentStartTime_ = now;
            raceStartTime_ = now;
            if (!firstRaceStartTimeSet_) {
                firstRaceStartTime_ = now;
                firstRaceStartTimeSet_ = true;
            }
            segment_ = Segment::ToCrosswalk;
        }
        return;
    }

    // 这里不能用“当前没检测到上一个元素，就立刻切到下一个赛段”的写法。
    // 否则车刚起跑时还没到人行道，segment 就会直接跳到 ToLight，
    // 后面整圈都只看红绿灯，人行道/十字/终点都不再参与决策。
    //
    // 正确方式是：赛段一旦进入，就保持到该赛段任务完成，再切到下一个。
    switch (segment_) {
    case Segment::WaitStart:
        segment_ = Segment::ToCrosswalk;
        break;

    case Segment::ToCrosswalk:
        if (crosswalkDoneThisLap_) {
            segment_ = Segment::ToLight;
        }
        break;

    case Segment::ToLight:
        if (lightDoneThisLap_) {
            segment_ = Segment::ToCenter;
        }
        break;

    case Segment::ToCenter:
        if (centerDoneThisLap_) {
            // 只有识别到指定次数十字后，才进入 ToFinish 开始识别白色单线。
            // 默认 finishStartCrossCount=2，也就是第二次十字后才允许白线停车计数。
            if (crossPassCount_ >= finishStartCrossCountConfig()) {
                segment_ = Segment::ToFinish;
            } else {
                // 还没到指定十字次数：直接进入下一圈流程，不识别白色单线，避免误触发停车。
                crosswalkDoneThisLap_ = false;
                crosswalkArmed_ = false;
                crosswalkAsRedTimerActive_ = false;
                crosswalkAsRedTriggeredThisLap_ = false;
                lightDoneThisLap_ = false;
                centerDoneThisLap_ = false;
                crossCountedThisCenter_ = false;
                finishArmed_ = false;
                finishLineLatched_ = false;

                crosswalkHitFrames_ = 0;
                redHitFrames_ = 0;
                greenHitFrames_ = 0;
                crossHitFrames_ = 0;
                finishHitFrames_ = 0;
                finishMissFrames_ = 0;
                noCrossFrames_ = 0;

                actionStartTime_ = now;
                segmentStartTime_ = now;
                raceStartTime_ = now;
                segment_ = Segment::ToCrosswalk;
                action_ = Action::FollowLine;
            }
        }
        break;

    case Segment::ToFinish:
        if (finishStopLineCount_ >= finishStopLineCountConfig()) {
            segment_ = Segment::Finished;
            action_ = Action::RaceEndStop;
        }
        break;

    case Segment::Finished:
        break;
    }

    if (!finishArmed_ && now - raceStartTime_ > kFinishArmDelay) {
        finishArmed_ = true;
    }

    if (finishLineLatched_ && finishMissFrames_ >= kFinishReleaseFrames) {
        finishLineLatched_ = false;
    }

    if (!finishLineLatched_ &&
        stableTrigger(finishHitFrames_, finishStableFramesConfig()) &&
        segment_ == Segment::ToFinish) {
        markFinishLinePassed();
    }
}

void RaceLogic::updateAction()
{
    const auto now = Clock::now();

    if (segment_ == Segment::Finished) {
        action_ = Action::RaceEndStop;
        return;
    }

    switch (segment_) {
    case Segment::WaitStart:
        action_ = Action::FollowLine;
        break;

    case Segment::ToCrosswalk:
        // 斑马线死计时停车：
        // 第一圈从执行程序时计时；第二圈可在终端切换为从第一次十字或第一次绿灯放行时计时。
        // 视觉斑马线不参与停车触发。
        {
            const double elapsedFromFirstRaceStart = firstRaceStartTimeSet_
                ? std::chrono::duration<double>(now - firstRaceStartTime_).count()
                : 0.0;
            const double elapsedFromFirstCross =
                firstCrossPassTimeSet_
                    ? std::chrono::duration<double>(now - firstCrossPassTime_).count()
                    : 0.0;
            const double elapsedFromFirstGreenRelease =
                firstGreenReleaseTimeSet_
                    ? std::chrono::duration<double>(now - firstGreenReleaseTime_).count()
                    : 0.0;
            const bool isFirstLapCrosswalk = crosswalkPassCount_ == 0;
            const bool isSecondLapCrosswalk = crosswalkPassCount_ == 1;
            const auto lap2StartMode =
                timed_crosswalk::lap2TimerStartModeFromConfig(
                    crosswalkTimedStopLap2StartModeConfig());
            const bool lap2TimerReady =
                timed_crosswalk::lap2TimerReady(
                    lap2StartMode,
                    firstCrossPassTimeSet_,
                    firstGreenReleaseTimeSet_);
            const bool timedCrosswalkTimerReady =
                (isFirstLapCrosswalk && firstRaceStartTimeSet_) ||
                (isSecondLapCrosswalk && lap2TimerReady);
            const double elapsedForLap2 =
                timed_crosswalk::lap2TimerElapsed(
                    lap2StartMode,
                    elapsedFromFirstCross,
                    elapsedFromFirstGreenRelease);
            const double elapsedForTimedCrosswalk =
                isSecondLapCrosswalk
                    ? elapsedForLap2
                    : elapsedFromFirstRaceStart;
            const double lap1TriggerSeconds = crosswalkTimedStopLap1SecondsConfig();
            const double lap2TriggerSeconds = crosswalkTimedStopLap2AfterCrossSecondsConfig();
            const double stopDurationSeconds = crosswalkStopDurationSecondsConfig();
            const double activeTriggerSeconds =
                isSecondLapCrosswalk ? lap2TriggerSeconds : lap1TriggerSeconds;
            const bool timedCrosswalkDue =
                timed_crosswalk::shouldTrigger(
                    elapsedForTimedCrosswalk,
                    crosswalkPassCount_,
                    timedCrosswalkTimerReady,
                    segment_ == Segment::ToCrosswalk,
                    crosswalkDoneThisLap_,
                    lap1TriggerSeconds,
                    lap2TriggerSeconds);

            if (!crosswalkDoneThisLap_ &&
                (action_ == Action::StopForCrosswalk ||
                  timedCrosswalkDue)) {
            if (action_ != Action::StopForCrosswalk) {
                const int lapNumber = crosswalkPassCount_ + 1;
                const char *stopLogPrefix = lapNumber == 1
                    ? "[斑马线停车][第一圈] "
                    : "[斑马线停车][第二圈] ";
                crosswalkArmed_ = true;
                action_ = Action::StopForCrosswalk;
                actionStartTime_ = now;
                std::cout << stopLogPrefix
                          << "计时到达，开始硬停车"
                          << " elapsed=" << std::fixed << std::setprecision(2)
                          << elapsedForTimedCrosswalk << "s"
                          << " target=" << activeTriggerSeconds << "s"
                          << " startMode=" << static_cast<int>(lap2StartMode)
                          << " stopDuration=" << stopDurationSeconds << "s"
                          << std::endl;
                if (crosswalkAsRedEnableConfig()) {
                    // 从死计时斑马线停车触发的这一刻开始红灯独立计时。
                    crosswalkAsRedTimerActive_ = true;
                    crosswalkAsRedTriggeredThisLap_ = false;
                    crosswalkAsRedStartTime_ = now;
                } else {
                    crosswalkAsRedTimerActive_ = false;
                    crosswalkAsRedTriggeredThisLap_ = false;
                }
                queueSpeech(0xFF, 0x01);
            }

            const double stopElapsed =
                std::chrono::duration<double>(now - actionStartTime_).count();
            if (timed_crosswalk::stopComplete(
                    stopElapsed,
                    stopDurationSeconds)) {
                const int lapNumber = crosswalkPassCount_ + 1;
                const char *stopLogPrefix = lapNumber == 1
                    ? "[斑马线停车][第一圈] "
                    : "[斑马线停车][第二圈] ";
                std::cout << stopLogPrefix
                          << "停车结束，恢复行驶"
                          << " used=" << std::fixed << std::setprecision(2)
                          << stopElapsed << "s"
                          << " target=" << stopDurationSeconds << "s"
                          << std::endl;
                crosswalkDoneThisLap_ = true;
                crosswalkArmed_ = false;
                crosswalkPassCount_++;
                action_ = Action::FollowLine;
                segmentStartTime_ = now;
            }
            } else if (action_ != Action::StopForCrosswalk) {
                crosswalkArmed_ = false;
                action_ = Action::FollowLine;
            }
        }
        break;

    case Segment::ToLight:
        if (!lightDoneThisLap_) {
            if (crosswalkAsRedEnableConfig()) {
                if (crosswalkAsRedTimerActive_ && !crosswalkAsRedTriggeredThisLap_) {
                    const double elapsedFromCrosswalk =
                        std::chrono::duration<double>(now - crosswalkAsRedStartTime_).count();
                    if (elapsedFromCrosswalk >= crosswalkAsRedDelaySecondsConfig()) {
                        action_ = Action::WaitGreen;
                        actionStartTime_ = now;
                        crosswalkAsRedTriggeredThisLap_ = true;
                        trafficLightState_ = Element::TrafficLightState::Red;
                        // 清空此前偶然累计的绿灯帧，避免计时到点后同帧放行。
                        greenHitFrames_ = 0;
                        redHitFrames_ = 0;
                        queueSpeech(0x00, 0x05);
                    }
                }
            } else {
                if (stableTrigger(redHitFrames_, kLightStableFrames)) {
                    if (action_ != Action::WaitGreen) {
                        action_ = Action::WaitGreen;
                        actionStartTime_ = now;
                        greenHitFrames_ = 0;
                        redHitFrames_ = 0;
                        queueSpeech(0x00, 0x05);
                    }
                }
            }

            if (action_ == Action::WaitGreen &&
                stableTrigger(greenHitFrames_, kLightStableFrames)) {
                lightDoneThisLap_ = true;
                crosswalkAsRedTimerActive_ = false;
                crosswalkAsRedTriggeredThisLap_ = false;
                if (lightPassCount_ == 0 && !firstGreenReleaseTimeSet_) {
                    firstGreenReleaseTime_ = now;
                    firstGreenReleaseTimeSet_ = true;
                    const int selectedMode = crosswalkTimedStopLap2StartModeConfig();
                    std::cout << "[斑马线计时][第二圈] 第一次绿灯稳定放行事件已记录"
                              << " selectedMode=" << selectedMode
                              << " active=" << (selectedMode == 2 ? 1 : 0)
                              << " target=" << std::fixed << std::setprecision(2)
                              << crosswalkTimedStopLap2AfterCrossSecondsConfig() << "s"
                              << std::endl;
                }
                lightPassCount_++;
                if (lightPassCount_ >= 2) {
                    freezeEncoderAccumulation.store(true);
                }
                action_ = Action::FollowLine;
                segmentStartTime_ = now;
            } else if (action_ != Action::WaitGreen) {
                action_ = Action::FollowLine;
            }
        }
        break;

    case Segment::ToCenter:
        if (stableTrigger(crossHitFrames_, crossStableFramesConfig())) {
            if (!crossCountedThisCenter_) {
                crossPassCount_++;
                crossCountedThisCenter_ = true;
                lastCrossPassTime_ = now;
                crosswalkSuppressionActive_ = crosswalkDisableAfterCrossSecondsConfig() > 0.0;
                if (crossPassCount_ == 1) {
                    firstCrossPassTime_ = now;
                    firstCrossPassTimeSet_ = true;
                    const int selectedMode = crosswalkTimedStopLap2StartModeConfig();
                    std::cout << "[斑马线计时][第二圈] 第一次黄色十字稳定识别事件已记录"
                              << " selectedMode=" << selectedMode
                              << " active=" << (selectedMode == 1 ? 1 : 0)
                              << " target=" << std::fixed << std::setprecision(2)
                              << crosswalkTimedStopLap2AfterCrossSecondsConfig() << "s"
                              << " stopDuration=" << crosswalkStopDurationSecondsConfig() << "s"
                              << std::endl;
                }
            }
            if (action_ != Action::HandleCross) {
                action_ = Action::HandleCross;
                actionStartTime_ = now;
            }
        }
        if (action_ == Action::HandleCross) {
            const double handleElapsed = std::chrono::duration<double>(now - actionStartTime_).count();
            if (noCrossFrames_ >= crossLeaveFramesConfig() &&
                handleElapsed >= crossMinHandleSecondsConfig()) {
                centerDoneThisLap_ = true;
                action_ = Action::FollowLine;
                segmentStartTime_ = now;
            }
        }
        if (action_ != Action::HandleCross) {
            action_ = Action::FollowLine;
        }
        break;

    case Segment::ToFinish:
        action_ = Action::FollowLine;
        break;

    case Segment::Finished:
        action_ = Action::RaceEndStop;
        break;
    }
}

void RaceLogic::applyCrossStrategy(std::vector<int> &mLine, Element &element, int foresee)
{
    if (!mLine.empty()) {
        element.crossDeal1(mLine, std::clamp(foresee, 0, static_cast<int>(mLine.size()) - 1));
    }
}

void RaceLogic::queueSpeech(uint8_t d1, uint8_t d2)
{
    if (!speechPending_) {
        speechPending_ = true;
        speechD1_ = d1;
        speechD2_ = d2;
    }
}

bool RaceLogic::consumeSpeech(uint8_t &d1, uint8_t &d2)
{
    if (!speechPending_) {
        return false;
    }
    d1 = speechD1_;
    d2 = speechD2_;
    speechPending_ = false;
    return true;
}

void RaceLogic::markFinishLinePassed()
{
    finishLineLatched_ = true;
    finishHitFrames_ = 0;
    finishMissFrames_ = 0;

    finishPassCount_++;
    lapCount_ = finishPassCount_;

    const int startCrossNeed = finishStartCrossCountConfig();
    const int stopLineNeed = finishStopLineCountConfig();
    const bool stopGateOpen = (crossPassCount_ >= startCrossNeed);

    // 关键逻辑：只有识别到指定次数十字后，白色单线才开始计入停车候选。
    // 默认 startCrossNeed=2，因此第二次十字前不会检测/打印白线；第二次十字后才开始数。
    if (stopGateOpen) {
        finishStopLineCount_++;
        finishLineCountedThisFrame_ = true;
        finishLinePrintCount_ = finishStopLineCount_;

        if (finishStopLineCount_ >= stopLineNeed) {
            segment_ = Segment::Finished;
            action_ = Action::RaceEndStop;
            queueSpeech(0x00, 0x06);
            return;
        }

        // 已经进入停车候选阶段，但候选白线次数还没达到阈值。
        // 继续保持 ToFinish，后面真正的终点白线还能继续被识别到。
        segment_ = Segment::ToFinish;
        action_ = Action::FollowLine;
        return;
    }

    // 理论上现在不会走到这里，因为第二次十字前不会进入 ToFinish 检测白线。
    // 保留兜底逻辑：如果配置改得很特殊导致提前进来，则按下一圈流程处理。
    crosswalkDoneThisLap_ = false;
    crosswalkArmed_ = false;
    crosswalkAsRedTimerActive_ = false;
    crosswalkAsRedTriggeredThisLap_ = false;
    lightDoneThisLap_ = false;
    centerDoneThisLap_ = false;
    crossCountedThisCenter_ = false;
    finishArmed_ = false;

    crosswalkHitFrames_ = 0;
    redHitFrames_ = 0;
    greenHitFrames_ = 0;
    crossHitFrames_ = 0;
    finishHitFrames_ = 0;
    finishMissFrames_ = 0;
    noCrossFrames_ = 0;

    const auto now = Clock::now();
    actionStartTime_ = now;
    segmentStartTime_ = now;
    raceStartTime_ = now;

    segment_ = Segment::ToCrosswalk;
    action_ = Action::FollowLine;
}

bool RaceLogic::stableTrigger(int counter, int threshold) const
{
    return counter >= threshold;
}
