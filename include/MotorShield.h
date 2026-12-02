#pragma once
#include <Arduino.h>
class MotorShield {
public:
 void begin();
 void setMotor(uint8_t motor, int speed); // motor 1..4; -255..255
 void drive(int left, int right); // M1/M2 left, M3/M4 right; adjust wiring if needed
 void stop();
private:
 uint8_t state_=0;
 void writeShift();
};
