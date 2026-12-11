#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include <opencv2/core.hpp>

#include "element.hpp"

class RaceLogic {
public:
    enum class Segment {
        WaitStart,
        ToCrosswalk,
        ToLight,
        ToCenter,
        ToFinish,
        Finished,
    };

    enum class Action {
        FollowLine,
        StopForCrosswalk,
        WaitGreen,
        HandleCross,
        RaceEndStop,
    };

    struct Result {
        bool stop = false;
        bool raceFinished = false;
        bool shouldUseCrossStrategy = false;
        bool speechPending = false;
        bool sidewalkDetected = false;
        bool crosswalkArmed = false;
        int sidewalkNearestRow = -1;
        double sidewalkTotalArea = 0.0;
        bool crossDetected = false;
        bool finishDetected = false;
        bool finishArmed = false;
        int finishHitFrames = 0;
        int finishMissFrames = 0;
        bool finishStopGateOpen = false;
        bool finishLineCounted = false;        // 本帧是否已经把一条白色单线计为有效停车候选
        int finishLinePrintCount = 0;         // 用于终端打印“识别到白色单线第x次”
        int finishStopLineCount = 0;
        int finishStopLineThreshold = 1;
        int finishStableFrames = 3;
        int finishStartCrossCount = 2;
        int crossPassCount = 0;
        Element::TrafficLightState trafficLightState = Element::TrafficLightState::None;
        uint8_t speechD1 = 0x00;
        uint8_t speechD2 = 0x00;
        int lapCount = 0;
        int finishPassCount = 0;
        int crosswalkIndex = 0;
        Segment segment = Segment::ToCrosswalk;
        Action action = Action::FollowLine;
        std::string debugText;
    };

    RaceLogic();

    void reset();
    void beginRace(std::chrono::steady_clock::time_point programStartTime);

    // 每帧调用一次。
    // 调试顺序建议：
    // 1. 先只看 debugText 和 lapCount/segment/action 是否符合预期，不要急着让它控制停车。
    // 2. 确认赛段切换正常后，再打开 stopFlag 接管。
    // 3. 最后才接入十字修正和终点计圈。
    Result step(cv::Mat &frame,
                cv::Mat &binarizeImg,
                std::vector<int> &lLine,
                std::vector<int> &rLine,
                std::vector<int> &mLine,
                Element &element,
                int foresee);

    static const char* segmentName(Segment segment);
    static const char* actionName(Action action);

private:
    using Clock = std::chrono::steady_clock;

    void updateDetections(cv::Mat &frame,
                          cv::Mat &binarizeImg,
                          std::vector<int> &lLine,
                          std::vector<int> &rLine,
                          Element &element);

    void updateSegment();
    void updateAction();
    void applyCrossStrategy(std::vector<int> &mLine, Element &element, int foresee);
    void queueSpeech(uint8_t d1, uint8_t d2);
    bool consumeSpeech(uint8_t &d1, uint8_t &d2);
    void markFinishLinePassed();
    bool stableTrigger(int counter, int threshold) const;

private:
    Segment segment_ = Segment::ToCrosswalk;
    Action action_ = Action::FollowLine;

    int lapCount_ = 0;
    int finishPassCount_ = 0;
    int finishStopLineCount_ = 0;
    int crossPassCount_ = 0;
    int crosswalkPassCount_ = 0;
    int lightPassCount_ = 0;
    bool raceStarted_ = false;
    bool crosswalkDoneThisLap_ = false;
    bool crosswalkArmed_ = false;
    bool crosswalkSuppressionActive_ = false;
    bool crosswalkAsRedTimerActive_ = false;
    bool crosswalkAsRedTriggeredThisLap_ = false;
    bool lightDoneThisLap_ = false;
    bool centerDoneThisLap_ = false;
    bool finishArmed_ = false;
    bool crossCountedThisCenter_ = false;
    bool finishLineLatched_ = false;
    bool finishLineCountedThisFrame_ = false;
    int finishLinePrintCount_ = 0;

    int crosswalkHitFrames_ = 0;
    int redHitFrames_ = 0;
    int greenHitFrames_ = 0;
    int crossHitFrames_ = 0;
    int finishHitFrames_ = 0;
    int finishMissFrames_ = 0;
    int noCrossFrames_ = 0;

    bool sidewalkDetected_ = false;
    int sidewalkNearestRow_ = -1;
    double sidewalkTotalArea_ = 0.0;
    bool finishDetected_ = false;
    bool crossDetected_ = false;
    Element::TrafficLightState trafficLightState_ = Element::TrafficLightState::None;

    Clock::time_point actionStartTime_ {};
    Clock::time_point segmentStartTime_ {};
    Clock::time_point raceStartTime_ {};
    Clock::time_point firstRaceStartTime_ {};
    Clock::time_point lastCrossPassTime_ {};
    Clock::time_point firstCrossPassTime_ {};
    Clock::time_point firstGreenReleaseTime_ {};
    Clock::time_point crosswalkAsRedStartTime_ {};
    bool firstRaceStartTimeSet_ = false;
    bool firstCrossPassTimeSet_ = false;
    bool firstGreenReleaseTimeSet_ = false;

    bool speechPending_ = false;
    uint8_t speechD1_ = 0x00;
    uint8_t speechD2_ = 0x00;
};
