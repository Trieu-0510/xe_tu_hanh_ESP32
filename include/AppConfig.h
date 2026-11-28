/*===========================
  Cấu hình tập trung: Wi-Fi, HTTP, chân động cơ, PWM và thời gian an toàn
=============================*/
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <Arduino.h>

namespace AppConfig {
  constexpr unsigned long SERIAL_BAUD_RATE = 115200;
  constexpr char WIFI_SSID[] = u8"T\u1ea7ng 6";
  constexpr char WIFI_PASSWORD[] = "0981039226";

  /*===========================
    Danh sách Wi-Fi: ưu tiên Tầng 6, sau đó thử hotspot điện thoại
  =============================*/
  struct WifiNetwork {
    const char* ssid;
    const char* password;
  };
  // Cấu hình wifi
  constexpr WifiNetwork WIFI_NETWORKS[] = {
    // {WIFI_SSID, WIFI_PASSWORD},
    {"Redmi Note 11", "taodeobiet"}
  };
  constexpr uint8_t WIFI_NETWORK_COUNT = sizeof(WIFI_NETWORKS) / sizeof(WIFI_NETWORKS[0]);
  constexpr uint16_t HTTP_PORT = 80;
  constexpr unsigned long WIFI_RETRY_MS = 10000;
  constexpr unsigned long CMD_TIMEOUT_MS = 800;
  constexpr unsigned long SAFETY_INTERVAL_MS = 10;
  constexpr uint32_t SAFETY_TASK_STACK = 3072;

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

  // Thời gian chạy chu kỳ tự hành (ms)
  constexpr unsigned long DEMO_MOVE_DURATION_MS = 5000;
  constexpr unsigned long DEMO_TURN_DURATION_MS = 600;
  constexpr unsigned long DEMO_STOP_DURATION_MS = 2000;
}

#endif
