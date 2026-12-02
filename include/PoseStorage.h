#pragma once
#include <Arduino.h>
class PoseStorage {
public:
 void load(uint8_t pose[4]);
 void save(const uint8_t pose[4]);
 void clear();
};
