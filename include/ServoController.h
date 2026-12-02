#pragma once
#include <Arduino.h>
#include <Adafruit_PWMServoDriver.h>
class ServoController
{
public:
    void begin(const uint8_t initial[4]);
    bool setTarget(uint8_t joint, int angle);
    void update();
    const uint8_t *targets() const { return target_; }

private:
    Adafruit_PWMServoDriver pwm_{0x40};
    uint8_t target_[4] = {90, 90, 90, 90};
    uint8_t current_[4] = {90, 90, 90, 90};
    uint32_t lastStep_ = 0;
    void writeAngle(uint8_t joint, uint8_t angle);
};
