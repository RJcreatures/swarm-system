#pragma once
// 0 = standalone driving car + phone dashboard (start here)
// 1 = dedicated ESP-NOW gateway + phone dashboard, no motor outputs
// 2 = ESP-NOW driving car, paired with role 1
#ifndef DEVICE_ROLE
#define DEVICE_ROLE 0
#endif
#define AP_NAME "Swarm-Step1"
#define AP_PASSWORD "CHANGE-ME-1234" // choose your own >=8 characters
// Station MACs (printed in Serial Monitor). Set the other board's MAC for roles 1/2.
static constexpr uint8_t PEER_MAC[6] = {0,0,0,0,0,0};
static constexpr uint8_t RADIO_CHANNEL = 6;
// One L298N: A left, B right. Classic ESP32-WROOM DevKit.
static constexpr uint8_t LEFT_EN=25, LEFT_IN1=26, LEFT_IN2=27;
static constexpr uint8_t RIGHT_EN=33, RIGHT_IN1=32, RIGHT_IN2=23;
static constexpr bool INVERT_LEFT=false, INVERT_RIGHT=false;
// Initial motion MODEL only, not measurements. Tune on supervised test course.
static constexpr int DRIVE_PWM=95;
static constexpr int TURN_PWM=95;
static constexpr float NOMINAL_CM_S=10.0f;
static constexpr float NOMINAL_DEG_S=60.0f;
static constexpr uint32_t MAX_RUN_MS=5000;
static constexpr uint32_t BROWSER_TIMEOUT_MS=900;
static constexpr uint32_t RADIO_TIMEOUT_MS=450;
