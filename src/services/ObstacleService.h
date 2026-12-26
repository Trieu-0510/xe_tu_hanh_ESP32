/*===========================
  Giao diện cảm biến HC-SR04 và Servo quét hướng tránh vật cản
=============================*/
#pragma once
#include <Arduino.h>

struct ObstacleSnapshot {
  int distanceCm = -1;
  bool obstacleDetected = false;
  bool scanning = false;
  uint8_t servoAngle = 90;
  int leftDistanceCm = -1;
  int rightDistanceCm = -1;
  const char* clearDirection = "NONE";
};

class ObstacleService {
public:
  bool begin();
  bool tick();
  ObstacleSnapshot snapshot() const;

private:
  enum class ScanState { Idle, WaitLeft, WaitRight, WaitCenter };
  ScanState scanState_ = ScanState::Idle;
  unsigned long lastMeasureMs_ = 0;
  unsigned long stateStartMs_ = 0;
  unsigned long lastScanDoneMs_ = 0;
  uint8_t hitCount_ = 0;
  uint8_t clearCount_ = 0;
  bool scanLatched_ = false;
  ObstacleSnapshot state_;

  void setServoAngle(uint8_t angle);
  int measureSingleCm();
  int measureMedianCm();
  void startScan();
  void stepScan(unsigned long now);
  void finishScan();
};
