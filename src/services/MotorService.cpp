/*===========================
  Điều khiển chiều quay và công suất PWM qua L298N
=============================*/
#include "MotorService.h"
#include "AppConfig.h"

namespace {
  constexpr uint8_t MOTOR_PINS[] = {AppConfig::PIN_MOTOR_IN1, AppConfig::PIN_MOTOR_IN2,
                                  AppConfig::PIN_MOTOR_IN3, AppConfig::PIN_MOTOR_IN4};
}

/*===========================
  PWM truc tiep tren IN1..IN4; giu nguyen day L298N
=============================*/
bool MotorService::begin() {
  for (uint8_t pin : MOTOR_PINS) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  for (uint8_t pin : MOTOR_PINS) {
    if (!ledcAttach(pin, AppConfig::MOTOR_PWM_FREQUENCY, AppConfig::MOTOR_PWM_RESOLUTION)) {
      detachPwm();
      return false;
    }
    attachedCount_++;
    ledcWrite(pin, 0);
  }
  speedPercent_ = AppConfig::DEFAULT_SPEED_PERCENT;
  stop();
  return true;
}

void MotorService::detachPwm() {
  for (uint8_t i = 0; i < attachedCount_; i++) ledcDetach(MOTOR_PINS[i]);
  attachedCount_ = 0;
  for (uint8_t pin : MOTOR_PINS) digitalWrite(pin, LOW);
}

/*===========================
  Thay PWM và giữ nguyên hướng; xe đang dừng không tự chạy
=============================*/
void MotorService::setSpeed(uint8_t percent) {
  speedPercent_ = percent > AppConfig::MAX_SPEED_PERCENT ? AppConfig::MAX_SPEED_PERCENT : percent;
  if (speedPercent_ == 0) stop();
  else execute(currentCmd_);
}

uint8_t MotorService::getSpeedPercent() const {
  return speedPercent_;
}

/*===========================
  Điều hướng lệnh chạy động cơ
=============================*/
void MotorService::execute(char cmd) {
  switch (cmd) {
    case 'F': moveForward(); break;
    case 'B': moveBackward(); break;
    case 'L': turnLeft(); break;
    case 'R': turnRight(); break;
    default:  stop(); break;
  }
}

void MotorService::moveForward() {
  currentCmd_ = 'F';
  writePins(HIGH, LOW, HIGH, LOW);
}

void MotorService::moveBackward() {
  currentCmd_ = 'B';
  writePins(LOW, HIGH, LOW, HIGH);
}

/*===========================
  Hiệu chỉnh rẽ trái theo chiều quay thực tế của xe; giữ nguyên lệnh L
=============================*/
void MotorService::turnLeft() {
  currentCmd_ = 'L';
  writePins(HIGH, LOW, LOW, HIGH);
}

/*===========================
  Hiệu chỉnh rẽ phải theo chiều quay thực tế của xe; giữ nguyên lệnh R
=============================*/
void MotorService::turnRight() {
  currentCmd_ = 'R';
  writePins(LOW, HIGH, HIGH, LOW);
}

void MotorService::stop() {
  currentCmd_ = 'S';
  writePins(LOW, LOW, LOW, LOW);
}

char MotorService::getCurrentCommand() const {
  return currentCmd_;
}

/*===========================
  Tắt các nhánh trước khi cấp PWM cho nhánh theo chiều quay
=============================*/
void MotorService::writePins(uint8_t in1, uint8_t in2, uint8_t in3, uint8_t in4) {
  const uint8_t levels[] = {in1, in2, in3, in4};
  uint32_t duty = (speedPercent_ * AppConfig::MOTOR_PWM_MAX_DUTY + AppConfig::MAX_SPEED_PERCENT / 2)
                  / AppConfig::MAX_SPEED_PERCENT;
  for (uint8_t pin : MOTOR_PINS) ledcWrite(pin, 0);
  for (uint8_t i = 0; i < sizeof(MOTOR_PINS); i++)
    if (levels[i] == HIGH) ledcWrite(MOTOR_PINS[i], duty);
}
