#pragma once
#include <Arduino.h>
namespace Config {
constexpr char AP_SSID[] = "Excavator-Control";
constexpr char AP_PASSWORD[] = "12345678"; // Change before use (8+ chars)
constexpr char HOSTNAME[] = "excavator";
constexpr uint8_t SDA_PIN=21, SCL_PIN=22;
constexpr uint8_t PWM_PINS[4]={16,25,23,27}; // M1..M4
constexpr uint8_t SHIFT_CLK=17, SHIFT_EN=14, SHIFT_DATA=13, SHIFT_LATCH=19;
constexpr uint8_t SERVO_CHANNELS[4]={0,1,2,3};
constexpr uint16_t SERVO_MIN_US[4]={600,600,600,600};
constexpr uint16_t SERVO_MAX_US[4]={2800,2400,2400,2400};
constexpr uint8_t SERVO_MIN_ANGLE[4]={0,20,20,0};
constexpr uint8_t SERVO_MAX_ANGLE[4]={180,160,160,160};
constexpr uint8_t SERVO_HOME[4]={90,90,90,90};
constexpr uint32_t DRIVE_TIMEOUT_MS=500;
constexpr uint32_t POSE_SAVE_IDLE_MS=2000;
}
