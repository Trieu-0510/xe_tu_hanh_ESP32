/*===========================
  Trạng thái xe và giao diện thao tác động cơ có khóa đồng bộ
=============================*/
#pragma once
#include "MotorService.h"
#include "ObstacleService.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

struct VehicleStatus {
  char cmd;
  bool failsafe;
  unsigned long commandAgeMs;
  uint8_t speedPercent;
  int distanceCm;
  bool sensorAvailable;
  bool obstacleDetected;
  bool scanning;
  uint8_t servoAngle;
  int leftDistanceCm;
  int rightDistanceCm;
  const char* clearDirection;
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
  ObstacleService obstacle_;
  ObstacleSnapshot obstacleState_;
  bool sensorAvailable_ = false;
  SemaphoreHandle_t mutex_ = nullptr;
  TaskHandle_t task_ = nullptr;
  unsigned long lastCommandMs_ = 0;
  bool failsafe_ = false;
  static void run(void* context);
  void update();
  void checkLocked();
};
