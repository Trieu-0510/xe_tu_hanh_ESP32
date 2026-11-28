/*===========================
  Chuỗi demo theo thời gian; không khởi động trong luồng điều khiển HTTP
=============================*/
#include "AutoDemoService.h"
#include "AppConfig.h"

namespace {
  const DriveStep DEMO_SEQUENCE[] = {
    {'F', AppConfig::DEMO_MOVE_DURATION_MS, "DI THANG"},
    {'L', AppConfig::DEMO_TURN_DURATION_MS, "RE TRAI"},
    {'F', AppConfig::DEMO_MOVE_DURATION_MS, "DI THANG SAU RE TRAI"},
    {'B', AppConfig::DEMO_MOVE_DURATION_MS, "DI LUI"},
    {'R', AppConfig::DEMO_TURN_DURATION_MS, "RE PHAI"},
    {'F', AppConfig::DEMO_MOVE_DURATION_MS, "DI THANG SAU RE PHAI"},
    {'S', AppConfig::DEMO_STOP_DURATION_MS, "DUNG"}
  };

  constexpr size_t DEMO_STEP_COUNT = sizeof(DEMO_SEQUENCE) / sizeof(DEMO_SEQUENCE[0]);
}

AutoDemoService::AutoDemoService(MotorService& motorService)
  : motorService_(motorService) {}

/*===========================
  Bắt đầu chu trình tự chạy
=============================*/
void AutoDemoService::begin() {
  stepIndex_ = 0;
  applyCurrentStep();
}

/*===========================
  Cập nhật trạng thái theo thời gian
=============================*/
void AutoDemoService::update() {
  unsigned long elapsed = millis() - stepStartMs_;
  if (elapsed >= DEMO_SEQUENCE[stepIndex_].durationMs) {
    advanceStep();
  }
}

/*===========================
  Áp dụng bước demo hiện tại và ghi mốc thời gian bắt đầu
=============================*/
void AutoDemoService::applyCurrentStep() {
  const DriveStep& step = DEMO_SEQUENCE[stepIndex_];
  stepStartMs_ = millis();
  motorService_.execute(step.cmd);
  Serial.printf("[AutoDemo] %s (%lu ms)\n", step.label, step.durationMs);
}

void AutoDemoService::advanceStep() {
  stepIndex_ = (stepIndex_ + 1) % DEMO_STEP_COUNT;
  applyCurrentStep();
}
