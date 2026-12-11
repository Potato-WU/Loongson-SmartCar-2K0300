#ifndef CONTROL_H
#define CONTROL_H

#include <atomic>
#include <unistd.h>

extern std::atomic<bool> stopFlag;
extern std::atomic<bool> startEnabled;
extern std::atomic<bool> hardStopFlag;
extern std::atomic<bool> freezeEncoderAccumulation;
extern std::atomic<long long> leftEncoderAccumulated;
extern std::atomic<long long> rightEncoderAccumulated;

void controlMain();

void ControlInit();
void ControlMain();
void ControlExit();



extern double mortor_kp;
extern double mortor_ki;
extern double mortor_kd;

#endif
