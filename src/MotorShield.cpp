#include "MotorShield.h"
#include "Config.h"
// AFMotor V1 shield 74HC595 bit mapping: M1 A/B, M2 A/B, M3 A/B, M4 A/B
static constexpr uint8_t A[4] = {2, 1, 5, 0};
static constexpr uint8_t B[4] = {3, 4, 7, 6};

void MotorShield::writeShift()
{
    digitalWrite(Config::SHIFT_LATCH, LOW);
    shiftOut(Config::SHIFT_DATA, Config::SHIFT_CLK, MSBFIRST, state_);
    digitalWrite(Config::SHIFT_LATCH, HIGH);
}

void MotorShield::begin()
{
    pinMode(Config::SHIFT_CLK, OUTPUT);
    pinMode(Config::SHIFT_EN, OUTPUT);
    pinMode(Config::SHIFT_DATA, OUTPUT);
    pinMode(Config::SHIFT_LATCH, OUTPUT);
    digitalWrite(Config::SHIFT_EN, HIGH);
    for (int i = 0; i < 4; i++)
    {
        pinMode(Config::PWM_PINS[i], OUTPUT);
        ledcAttach(Config::PWM_PINS[i], 1000, 8);
        ledcWrite(Config::PWM_PINS[i], 0);
    }
    writeShift();
    digitalWrite(Config::SHIFT_EN, LOW);
}

void MotorShield::setMotor(uint8_t motor, int speed)
{
    if (motor < 1 || motor > 4)
        return;
    int i = motor - 1;
    speed = constrain(speed, -255, 255);
    ledcWrite(Config::PWM_PINS[i], 0); // prevent reversal under power
    state_ &= ~((1U << A[i]) | (1U << B[i]));
    if (speed > 0) {
        state_ |= 1U << A[i];
        // bitWrite(state_, A[i], HIGH);
    }
    else if (speed < 0) {
        state_ |= 1U << B[i];
        // bitWrite(state_, B[i], HIGH);
    }

    // Serial.print("State Bytes: ");
    // Serial.println(state_, BIN);
    writeShift();
    ledcWrite(Config::PWM_PINS[i], abs(speed));
}

void MotorShield::drive(int left, int right)
{
    setMotor(1, left);
    setMotor(2, left);
    setMotor(3, right);
    setMotor(4, right);
}

void MotorShield::stop()
{
    for (uint8_t i = 1; i <= 4; i++)
        setMotor(i, 0);
}
