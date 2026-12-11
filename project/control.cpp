/*
 * @Author: ilikara 3435193369@qq.com
 * @Date: 2024-10-10 09:02:10
 * @LastEditors: ilikara 3435193369@qq.com
 * @LastEditTime: 2025-04-05 09:02:37
 * @FilePath: /smartcar/src/control.cpp
 * @Description:
 *
 * Copyright (c) 2024 by ${git_name_email}, All Rights Reserved.
 */
#include "control.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

#include "GPIO.h"
#include "MotorController.h"
#include "global.h"
#include "camera.h" 

static MotorController* motorController[2] = { nullptr, nullptr };
static GPIO mortorEN(73);
double mortor_kp = 1000;
double mortor_ki = 300;
double mortor_kd = 0;
extern bool cross_mark ;

std::atomic<bool> stopFlag(false);
std::atomic<bool> startEnabled(true);
std::atomic<bool> hardStopFlag(false);
std::atomic<bool> freezeEncoderAccumulation(false);
std::atomic<long long> leftEncoderAccumulated(0);
std::atomic<long long> rightEncoderAccumulated(0);
static long long encoderAccumulated[2] = { 0, 0 };

void controlMain()
{
    const bool stop = stopFlag.load();
    const bool hardStop = hardStopFlag.load();
    const bool freezeAccumulation = freezeEncoderAccumulation.load();
    target_speed = stop ? 0.0 : readDoubleFromFile(speed_file);
    mortor_kp = readDoubleFromFile(mortor_kp_file);
    mortor_ki = readDoubleFromFile(mortor_ki_file);
    mortor_kd = readDoubleFromFile(mortor_kd_file);

    for (int i = 0; i < 2; ++i) {
        motorController[i]->pidController.setPID(mortor_kp, mortor_ki, mortor_kd);
        if (hardStop) {
            // 人行道停车/比赛结束：直接把占空比拉成 0。
            motorController[i]->updateduty(0);
        } else {
            // 红绿灯等待：目标速度=0，继续通过速度环把车刹停。
            motorController[i]->updateTarget(target_speed);
            motorController[i]->updateSpeed();
            if (!freezeAccumulation) {
                encoderAccumulated[i] += static_cast<long long>(
                    std::llround(motorController[i]->getLastEncoderReading()));
            }
        }
    }

    leftEncoderAccumulated.store(encoderAccumulated[0]);
    rightEncoderAccumulated.store(encoderAccumulated[1]);

    mortorEN.setValue(1);
    return;
}

void ControlInit()
{
    mortorEN.setDirection("out");
    mortorEN.setValue(1);
    const int pwmchip[2] = { 8, 8 };
    const int pwmnum[2] = { 2, 1 };
    const int gpioNum[2] = { 12, 13 };
    const int encoder_pwmchip[2] = { 0, 3 };
    const int encoder_gpioNum[2] = { 75, 72 };
    const int encoder_dir[2] = { -1, 1 };
    const unsigned int period_ns = 50000; // 20 kHz

    for (int i = 0; i < 2; ++i) {
        motorController[i] = new MotorController(pwmchip[i], pwmnum[i], gpioNum[i], period_ns,
            mortor_kp, mortor_ki, mortor_kd, 0,
            encoder_pwmchip[i], encoder_gpioNum[i], encoder_dir[i]);
        encoderAccumulated[i] = 0;
    }
    leftEncoderAccumulated.store(0);
    rightEncoderAccumulated.store(0);
    freezeEncoderAccumulation.store(false);
}

void ControlMain()
{
    if (startEnabled.load() && !cross_mark) {
        target_speed = readDoubleFromFile(speed_file);
        mortor_kp = readDoubleFromFile(mortor_kp_file);
        mortor_ki = readDoubleFromFile(mortor_ki_file);
        mortor_kd = readDoubleFromFile(mortor_kd_file);

        for (int i = 0; i < 2; ++i) {
            motorController[i]->pidController.setPID(mortor_kp, mortor_ki, mortor_kd);
            motorController[i]->updateTarget(target_speed);
            motorController[i]->updateSpeed();
            
        }
        mortorEN.setValue(1);
    } else {
        for (int i = 0; i < 2; ++i) {
            motorController[i]->updateduty(0);
        }
        mortorEN.setValue(0);
    }
    return;
}

void ControlExit()
{
    for (int i = 0; i < 2; ++i) {
        delete motorController[i];
    }
    mortorEN.setValue(0);
}
