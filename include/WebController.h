#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include "MotorShield.h"
#include "ServoController.h"
#include "PoseStorage.h"
class WebController {
public:
 WebController(MotorShield& motors,ServoController& servos,PoseStorage& storage);
 void begin();
 void update();
private:
 WebServer http_{80};
 WebSocketsServer ws_{81};
 MotorShield& motors_; ServoController& servos_; PoseStorage& storage_;
 int controller_=-1;
 uint32_t lastDrive_=0, lastPoseChange_=0;
 bool poseDirty_=false;
 void event(uint8_t client,WStype_t type,uint8_t* payload,size_t length);
 void sendState(uint8_t client);
 void broadcastState();
};
