/*===========================
  Giám sát timeout và mất Wi-Fi ở tác vụ độc lập để dừng động cơ
=============================*/
#include "SafetyService.h"
#include "AppConfig.h"
#include <WiFi.h>

/*===========================
  Giam sat doc lap de HTTP cham khong tri hoan dung xe
=============================*/
bool SafetyService::begin() {
  mutex_ = xSemaphoreCreateMutex();
  if (!mutex_) return false;
  sensorAvailable_ = obstacle_.begin();
  obstacleState_ = obstacle_.snapshot();
  lastCommandMs_ = millis();
  return xTaskCreate(run, "vehicleSafety", AppConfig::SAFETY_TASK_STACK,
                     this, 2, &task_) == pdPASS;
}

void SafetyService::run(void* context) {
  auto* self = static_cast<SafetyService*>(context);
  for (;;) {
    self->update();
    vTaskDelay(pdMS_TO_TICKS(AppConfig::SAFETY_INTERVAL_MS));
  }
}

/*===========================
  Ép dừng khi quá hạn lệnh hoặc mất Wi-Fi trong vùng đã khóa
=============================*/
void SafetyService::checkLocked() {
  if (obstacleState_.scanning || (obstacleState_.obstacleDetected && motor_.getCurrentCommand() == 'F')) {
    motor_.stop();
  }
  bool expired = millis() - lastCommandMs_ >= AppConfig::CMD_TIMEOUT_MS;
  if (motor_.getCurrentCommand() == 'S') return;
  if (!expired && WiFi.softAPgetStationNum() > 0) return;
  motor_.stop();
  failsafe_ = true;
}

void SafetyService::update() {
  if (sensorAvailable_) obstacle_.tick();
  xSemaphoreTake(mutex_, portMAX_DELAY);
  if (sensorAvailable_) obstacleState_ = obstacle_.snapshot();
  checkLocked();
  xSemaphoreGive(mutex_);
}

/*===========================
  Cập nhật động cơ và heartbeat trong cùng một khóa
=============================*/
bool SafetyService::apply(char cmd) {
  if (!task_ || !strchr("FBLRS", cmd) || cmd == '\0') return false;
  xSemaphoreTake(mutex_, portMAX_DELAY);
  /*===========================
    Chụp trạng thái nhất quán sau khi kiểm tra điều kiện dừng
  =============================*/
  bool blocked = obstacleState_.scanning || (obstacleState_.obstacleDetected && cmd == 'F');
  bool allowed = cmd == 'S' || (!blocked && WiFi.softAPgetStationNum() > 0);
  if (allowed) {
    motor_.execute(cmd);
    lastCommandMs_ = millis();
    failsafe_ = false;
  } else motor_.stop();
  xSemaphoreGive(mutex_);
  return allowed;
}

/*===========================
  Doi PWM khong khoi dong lai xe da bi failsafe
=============================*/
bool SafetyService::setSpeed(uint8_t percent) {
  if (!task_ || percent > AppConfig::MAX_SPEED_PERCENT) return false;
  xSemaphoreTake(mutex_, portMAX_DELAY);
  checkLocked();
  motor_.setSpeed(percent);
  lastCommandMs_ = millis();
  xSemaphoreGive(mutex_);
  return true;
}

void SafetyService::touch() {
  xSemaphoreTake(mutex_, portMAX_DELAY);
  checkLocked();
  lastCommandMs_ = millis();
  xSemaphoreGive(mutex_);
}

VehicleStatus SafetyService::status() {
  xSemaphoreTake(mutex_, portMAX_DELAY);
  checkLocked();
  VehicleStatus result{
      motor_.getCurrentCommand(), failsafe_, millis() - lastCommandMs_,
      motor_.getSpeedPercent(), obstacleState_.distanceCm, sensorAvailable_,
      obstacleState_.obstacleDetected, obstacleState_.scanning,
      obstacleState_.servoAngle, obstacleState_.leftDistanceCm,
      obstacleState_.rightDistanceCm, obstacleState_.clearDirection};
  xSemaphoreGive(mutex_);
  return result;
}
