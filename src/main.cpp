#include <Arduino.h>
#include "MotorShield.h"
#include "ServoController.h"
#include "PoseStorage.h"
#include "WebController.h"

MotorShield motors;
ServoController servos;
PoseStorage storage;
WebController web(motors, servos, storage);

void setup()
{
    Serial.begin(115200);
    // delay(2000); // Give the serial monitor time to open
    motors.begin();
    uint8_t pose[4];
    // storage.clear(); // Clear excavator pose
    storage.load(pose);
    servos.begin(pose);
    web.begin();
}

void loop()
{
    web.update();
    servos.update();
}
