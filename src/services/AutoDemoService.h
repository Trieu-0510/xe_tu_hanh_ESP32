/*===========================
  Bước chạy và trạng thái của chuỗi demo theo thời gian
=============================*/
#ifndef AUTO_DEMO_SERVICE_H
#define AUTO_DEMO_SERVICE_H

#include <Arduino.h>
#include "MotorService.h"

struct DriveStep {
  char cmd;
  unsigned long durationMs;
  const char* label;
};

class AutoDemoService {
public:
  explicit AutoDemoService(MotorService& motorService);
  void begin();
  void update();

private:
  MotorService& motorService_;
  size_t stepIndex_ = 0;
  unsigned long stepStartMs_ = 0;

  void applyCurrentStep();
  void advanceStep();
};

#endif
