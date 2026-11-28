/*===========================
  Trạng thái xe và giao diện thao tác động cơ có khóa đồng bộ
=============================*/
#pragma once
#include "MotorService.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

struct VehicleStatus {
  char cmd;
  bool failsafe;
  unsigned long commandAgeMs;
  uint8_t speedPercent;
};

class SafetyService {
public:
  explicit SafetyService(MotorService& motor) : motor_(motor) {}
  bool begin();
  bool apply(char cmd);
  bool setSpeed(uint8_t percent);
  void touch();
  VehicleStatus status();
private:
  MotorService& motor_;
  SemaphoreHandle_t mutex_ = nullptr;
  TaskHandle_t task_ = nullptr;
  unsigned long lastCommandMs_ = 0;
  bool failsafe_ = false;
  static void run(void* context);
  void update();
  void checkLocked();
};
