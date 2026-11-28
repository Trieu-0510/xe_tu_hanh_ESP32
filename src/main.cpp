/*===========================
  Điểm vào firmware: khởi tạo xe dừng và điều phối các service
=============================*/
#include <Arduino.h>
#include "AppConfig.h"
#include "services/MotorService.h"
#include "services/WifiService.h"
#include "services/SafetyService.h"
#include "services/HttpControlService.h"

MotorService motorService;
WifiService wifiService;
SafetyService safetyService(motorService);
HttpControlService httpService(safetyService);

/*===========================
  Khoi dong o trang thai dung, cho lenh HTTP
=============================*/
void setup() {
  Serial.begin(AppConfig::SERIAL_BAUD_RATE);
  if (!motorService.begin()) {
    Serial.println("Motor PWM initialization failed. HTTP disabled; restart ESP32.");
    return;
  }
  if (!safetyService.begin()) {
    Serial.println("Safety task failed. HTTP control disabled; restart ESP32.");
    return;
  }
  wifiService.begin();
  httpService.begin();
}

/*===========================
  Xu ly mang; safety task giam sat doc lap
=============================*/
void loop() {
  wifiService.update();
  httpService.update();
  delay(1);
}
