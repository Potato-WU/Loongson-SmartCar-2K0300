#include "servoControl.hpp"
#include "camera.h"
#include "global.h"

#include <algorithm>

ServoControl::ServoControl(PwmController& servo, PIDController& servoPID, cv::Size imgSize, int foresee, int servoMin, int servoMax):
                servo(servo), servoPID(servoPID), imgSize(imgSize), foresee(foresee), servoMin(servoMin), servoMax(servoMax)
{

}

ServoControl::~ServoControl()
{

}

void ServoControl::servoControl(std::vector<int> mLine)
{
    double error = getError(mLine);

    servoPID.setPID(kp, ki, kd);
    int servoduty = servoPID.update(error);
    servoduty += servo_mid;
    servoduty = std::clamp(servoduty, servoMin, servoMax);//舵机打角限制
    servo.setDutyCycle(servoduty);
}

double ServoControl::getError(std::vector<int> mLine)
{
    double error = 0;
    int targetCenterX = std::clamp(centerX, 0, imgSize.width - 1);
    error = ((float)(mLine[foresee] - targetCenterX)) / imgSize.width; // 归一化误差，范围约为 [-0.5, 0.5]
    error *= -2; // 扩大误差范围到 [-1, 1]
    // std::cout << "error: " << error << std::endl;
    return error;
}
