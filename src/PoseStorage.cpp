#include "PoseStorage.h"
#include "Config.h"
#include <Preferences.h>

void PoseStorage::load(uint8_t pose[4])
{
    Preferences p;
    p.begin("excavator", true);
    for (uint8_t i = 0; i < 4; i++)
    {
        char key[8];
        snprintf(key, sizeof(key), "joint%u", i);
        uint8_t value = p.getUChar(key, Config::SERVO_HOME[i]);
        pose[i] = constrain(value, Config::SERVO_MIN_ANGLE[i], Config::SERVO_MAX_ANGLE[i]);
    }
    p.end();
}

void PoseStorage::save(const uint8_t pose[4])
{
    Preferences p;
    p.begin("excavator", false);
    for (uint8_t i = 0; i < 4; i++)
    {
        char key[8];
        snprintf(key, sizeof(key), "joint%u", i);
        if (p.getUChar(key, 255) != pose[i])
            p.putUChar(key, pose[i]);
    }
    p.end();
}

void PoseStorage::clear()
{
    Preferences p;
    p.begin("excavator", false);
    p.clear();
    p.end();
}
