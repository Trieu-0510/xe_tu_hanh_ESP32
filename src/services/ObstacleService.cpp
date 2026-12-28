/*===========================
  Đo khoảng cách HC-SR04, điều khiển Servo quay trái/phải và chọn hướng thoáng
=============================*/
#include "ObstacleService.h"
#include "AppConfig.h"

/*===========================
  Khởi tạo chân HC-SR04 và PWM 50Hz cho Servo về góc giữa 90 độ
=============================*/
bool ObstacleService::begin() {
  pinMode(AppConfig::PIN_ULTRA_TRIG, OUTPUT);
  pinMode(AppConfig::PIN_ULTRA_ECHO, INPUT);
  digitalWrite(AppConfig::PIN_ULTRA_TRIG, LOW);
  if (!ledcAttach(AppConfig::PIN_SERVO, AppConfig::SERVO_PWM_FREQ, AppConfig::SERVO_PWM_RES)) {
    return false;
  }
  setServoAngle(AppConfig::SERVO_CENTER_DEG);
  return true;
}

/*===========================
  Xuất xung PWM 50Hz (500..2500us) theo góc 0..180 độ
=============================*/
void ObstacleService::setServoAngle(uint8_t angle) {
  uint8_t clamped = angle > 180 ? 180 : angle;
  uint32_t pulseUs = AppConfig::SERVO_MIN_US +
      (static_cast<uint32_t>(clamped) * (AppConfig::SERVO_MAX_US - AppConfig::SERVO_MIN_US)) / 180U;
  uint32_t maxDuty = (1UL << AppConfig::SERVO_PWM_RES) - 1UL;
  uint32_t duty = (pulseUs * maxDuty) / 20000UL;
  ledcWrite(AppConfig::PIN_SERVO, duty);
  state_.servoAngle = clamped;
}

/*===========================
  Đo 1 lần bằng HC-SR04; trả về ULTRA_NO_ECHO_CM nếu quá tầm hoặc không có phản hồi
=============================*/
int ObstacleService::measureSingleCm() {
  digitalWrite(AppConfig::PIN_ULTRA_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(AppConfig::PIN_ULTRA_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(AppConfig::PIN_ULTRA_TRIG, LOW);
  unsigned long duration = pulseIn(AppConfig::PIN_ULTRA_ECHO, HIGH, AppConfig::ULTRA_TIMEOUT_US);
  if (duration == 0) return AppConfig::ULTRA_NO_ECHO_CM;
  int cm = static_cast<int>((duration * 343UL + 10000UL) / 20000UL);
  return cm < 1 ? 1 : cm;
}

/*===========================
  Lấy trung vị 3 lần đo liên tiếp để giảm nhiễu khi servo quay
=============================*/
int ObstacleService::measureMedianCm() {
  int a = measureSingleCm();
  delay(20);
  int b = measureSingleCm();
  delay(20);
  int c = measureSingleCm();
  if (a > b) { int t = a; a = b; b = t; }
  if (b > c) { int t = b; b = c; c = t; }
  if (a > b) { int t = a; a = b; b = t; }
  return b;
}

/*===========================
  Cập nhật đo phía trước và điều phối chu trình quét Trái/Phải 1 lần khi gặp vật cản
=============================*/
bool ObstacleService::tick() {
  unsigned long now = millis();
  if (scanState_ != ScanState::Idle) {
    stepScan(now);
    return false;
  }
  if (now - lastMeasureMs_ < AppConfig::ULTRA_INTERVAL_MS) return false;
  lastMeasureMs_ = now;
  int cm = measureSingleCm();
  state_.distanceCm = cm;
  // Missing echo is unknown, not evidence that the obstacle has cleared.
  if (cm == AppConfig::ULTRA_NO_ECHO_CM) {
    hitCount_ = 0;
    clearCount_ = 0;
    return false;
  }
  if (cm <= AppConfig::OBSTACLE_STOP_CM) {
    hitCount_ = hitCount_ < 2 ? hitCount_ + 1 : 2;
    clearCount_ = 0;
    if (hitCount_ >= 2) {
      state_.obstacleDetected = true;
      bool cooldownReady = lastScanDoneMs_ == 0 || (now - lastScanDoneMs_ >= AppConfig::SCAN_COOLDOWN_MS);
      if (!scanLatched_ && cooldownReady) {
        startScan();
        return true;
      }
    }
    return false;
  }
  hitCount_ = 0;
  if (cm > AppConfig::OBSTACLE_HYSTERESIS_CM) {
    clearCount_ = clearCount_ < 8 ? clearCount_ + 1 : 8;
    if (clearCount_ >= 8) {
      state_.obstacleDetected = false;
      scanLatched_ = false;
    }
  } else clearCount_ = 0;
  return false;
}

/*===========================
  Bắt đầu quét vật cản: quay servo sang Trái trước
=============================*/
void ObstacleService::startScan() {
  scanLatched_ = true;
  clearCount_ = 0;
  state_.scanning = true;
  state_.leftDistanceCm = -1;
  state_.rightDistanceCm = -1;
  state_.clearDirection = "SCANNING";
  scanState_ = ScanState::WaitLeft;
  stateStartMs_ = millis();
  setServoAngle(AppConfig::SERVO_LEFT_DEG);
  Serial.printf("[Obstacle] Vat can <= %dcm (%dcm) -> Dung xe, quay servo TRAI...\n",
                AppConfig::OBSTACLE_STOP_CM, state_.distanceCm);
}

/*===========================
  Chuyển bước quét: đo Trái -> quay Phải -> đo Phải -> về giữa
=============================*/
void ObstacleService::stepScan(unsigned long now) {
  if (now - stateStartMs_ < AppConfig::SERVO_SETTLE_MS) return;
  if (scanState_ == ScanState::WaitLeft) {
    state_.leftDistanceCm = measureMedianCm();
    scanState_ = ScanState::WaitRight;
    stateStartMs_ = millis();
    setServoAngle(AppConfig::SERVO_RIGHT_DEG);
  } else if (scanState_ == ScanState::WaitRight) {
    state_.rightDistanceCm = measureMedianCm();
    scanState_ = ScanState::WaitCenter;
    stateStartMs_ = millis();
    setServoAngle(AppConfig::SERVO_CENTER_DEG);
  } else if (scanState_ == ScanState::WaitCenter) {
    finishScan();
  }
}

/*===========================
  Xác định hướng thông thoáng hơn và báo kết quả ra Serial
=============================*/
void ObstacleService::finishScan() {
  int left = state_.leftDistanceCm;
  int right = state_.rightDistanceCm;
  bool leftOk = left > AppConfig::OBSTACLE_STOP_CM;
  bool rightOk = right > AppConfig::OBSTACLE_STOP_CM;
  if (left == AppConfig::ULTRA_NO_ECHO_CM || right == AppConfig::ULTRA_NO_ECHO_CM)
    state_.clearDirection = "UNKNOWN";
  else if (leftOk && rightOk) state_.clearDirection = "BOTH";
  else if (leftOk) state_.clearDirection = "LEFT";
  else if (rightOk) state_.clearDirection = "RIGHT";
  else state_.clearDirection = "BACK";
  state_.scanning = false;
  scanState_ = ScanState::Idle;
  lastScanDoneMs_ = millis();
  lastMeasureMs_ = lastScanDoneMs_;
  Serial.printf("[Obstacle] Quet xong: Trai=%dcm | Phai=%dcm -> Huong di duoc: %s\n",
                left, right, state_.clearDirection);
}

ObstacleSnapshot ObstacleService::snapshot() const {
  return state_;
}
