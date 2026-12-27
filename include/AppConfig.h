/*===========================
  Cấu hình tập trung: Wi-Fi, HTTP, chân động cơ, PWM và thời gian an toàn
=============================*/
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <Arduino.h>

namespace AppConfig {
  constexpr unsigned long SERIAL_BAUD_RATE = 115200;
  constexpr char AP_SSID[] = "XeTuHanh-Nhom11";
  constexpr char AP_PASSWORD[] = "xe11nhom";
  constexpr uint16_t HTTP_PORT = 80;
  constexpr unsigned long CMD_TIMEOUT_MS = 800;
  constexpr unsigned long SAFETY_INTERVAL_MS = 10;
  constexpr uint32_t SAFETY_TASK_STACK = 4096;

  // Sơ đồ chân thực tế L298N nối với ESP32 30 chân
  constexpr uint8_t PIN_MOTOR_IN1 = 12;
  constexpr uint8_t PIN_MOTOR_IN2 = 14;
  constexpr uint8_t PIN_MOTOR_IN3 = 27;
  constexpr uint8_t PIN_MOTOR_IN4 = 26;
  constexpr uint32_t MOTOR_PWM_FREQUENCY = 20000;
  constexpr uint8_t MOTOR_PWM_RESOLUTION = 8;
  constexpr uint16_t MOTOR_PWM_MAX_DUTY = 255;
  constexpr uint8_t DEFAULT_SPEED_PERCENT = 85;
  constexpr uint8_t MAX_SPEED_PERCENT = 100;

  // Chân cảm biến siêu âm HC-SR04 & Servo quét vật cản
  constexpr uint8_t PIN_ULTRA_TRIG = 4;
  constexpr uint8_t PIN_ULTRA_ECHO = 5;
  constexpr uint8_t PIN_SERVO = 18;
  constexpr int OBSTACLE_STOP_CM = 10;
  constexpr int OBSTACLE_HYSTERESIS_CM = 20;
  constexpr unsigned long ULTRA_INTERVAL_MS = 60;
  constexpr unsigned long ULTRA_TIMEOUT_US = 25000;
  constexpr int ULTRA_NO_ECHO_CM = 400;
  constexpr unsigned long SCAN_COOLDOWN_MS = 2500;
  constexpr uint32_t SERVO_PWM_FREQ = 50;
  constexpr uint8_t SERVO_PWM_RES = 16;
  constexpr uint16_t SERVO_MIN_US = 500;
  constexpr uint16_t SERVO_MAX_US = 2500;
  constexpr uint8_t SERVO_CENTER_DEG = 90;
  constexpr uint8_t SERVO_LEFT_DEG = 165;
  constexpr uint8_t SERVO_RIGHT_DEG = 15;
  constexpr unsigned long SERVO_SETTLE_MS = 550;
}

#endif
