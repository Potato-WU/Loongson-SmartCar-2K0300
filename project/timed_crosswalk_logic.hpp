#pragma once

namespace timed_crosswalk {

enum class Lap2TimerStartMode {
    FirstCross = 1,
    FirstGreenRelease = 2,
};

inline Lap2TimerStartMode lap2TimerStartModeFromConfig(int configuredMode)
{
    return configuredMode == static_cast<int>(Lap2TimerStartMode::FirstGreenRelease)
        ? Lap2TimerStartMode::FirstGreenRelease
        : Lap2TimerStartMode::FirstCross;
}

inline bool lap2TimerReady(Lap2TimerStartMode mode,
                           bool firstCrossSeen,
                           bool firstGreenReleaseSeen)
{
    return mode == Lap2TimerStartMode::FirstGreenRelease
        ? firstGreenReleaseSeen
        : firstCrossSeen;
}

inline double lap2TimerElapsed(Lap2TimerStartMode mode,
                               double elapsedFromFirstCross,
                               double elapsedFromFirstGreenRelease)
{
    return mode == Lap2TimerStartMode::FirstGreenRelease
        ? elapsedFromFirstGreenRelease
        : elapsedFromFirstCross;
}

inline bool shouldTrigger(double elapsedSeconds,
                          int crosswalkPassCount,
                          bool timerReady,
                          bool inCrosswalkSegment,
                          bool alreadyDoneThisLap,
                          double lap1Seconds,
                          double lap2Seconds)
{
    if (!timerReady || !inCrosswalkSegment || alreadyDoneThisLap) {
        return false;
    }

    double triggerSeconds = -1.0;
    if (crosswalkPassCount == 0) {
        triggerSeconds = lap1Seconds;
    } else if (crosswalkPassCount == 1) {
        triggerSeconds = lap2Seconds;
    }

    return triggerSeconds >= 0.0 && elapsedSeconds >= triggerSeconds;
}

inline bool stopComplete(double stopElapsedSeconds, double stopDurationSeconds)
{
    return stopElapsedSeconds >= stopDurationSeconds;
}

inline bool requiresImmediateHardStop(bool stopForCrosswalk,
                                      bool raceEndStop,
                                      bool timedFinishDone)
{
    return stopForCrosswalk || raceEndStop || timedFinishDone;
}

} // namespace timed_crosswalk
