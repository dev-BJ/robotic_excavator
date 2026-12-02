#include "ServoController.h"
#include "Config.h"
#include <Wire.h>

void ServoController::writeAngle(uint8_t j, uint8_t angle)
{
    uint16_t us = map(angle, 0, 180, Config::SERVO_MIN_US[j], Config::SERVO_MAX_US[j]);

    if (j != 2)
        us = map(angle, 0, 180, Config::SERVO_MAX_US[j], Config::SERVO_MIN_US[j]);
    // PCA9685 50 Hz => 20,000 us period; 4096 ticks
    uint16_t ticks = (uint32_t(us) * 4096 + 10000) / 20000;
    pwm_.setPWM(Config::SERVO_CHANNELS[j], 0, ticks);
    // pwm_.writeMicroseconds(Config::SERVO_CHANNELS[j], us);
}

void ServoController::begin(const uint8_t initial[4])
{
    Wire.begin(Config::SDA_PIN, Config::SCL_PIN);
    pwm_.begin();
    pwm_.setPWMFreq(50);
    for (uint8_t j = 0; j < 4; j++)
    {
        target_[j] = current_[j] = constrain(initial[j], Config::SERVO_MIN_ANGLE[j], Config::SERVO_MAX_ANGLE[j]);
        writeAngle(j, current_[j]);
    }
}

bool ServoController::setTarget(uint8_t joint, int angle)
{
    if (joint >= 4 || angle < Config::SERVO_MIN_ANGLE[joint] || angle > Config::SERVO_MAX_ANGLE[joint])
        return false;
    if (target_[joint] == angle)
        return false;
    target_[joint] = angle;
    return true;
}

void ServoController::update()
{
    uint32_t now = millis();
    if (now - lastStep_ < 20)
        return;
    lastStep_ = now;
    for (uint8_t j = 0; j < 4; j++)
    {
        if (current_[j] < target_[j])
            current_[j]++;
        else if (current_[j] > target_[j])
            current_[j]--;
        else
            continue;
        writeAngle(j, current_[j]);
    }
}
