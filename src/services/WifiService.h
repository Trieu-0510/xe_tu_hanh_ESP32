/*===========================
  Giao diện service Wi-Fi và trạng thái mạng đang được thử
=============================*/
#pragma once
#include <Arduino.h>

/*===========================
  Kết nối Wi-Fi dự phòng theo danh sách, không chặn vòng lặp điều khiển
=============================*/
class WifiService {
public:
  void begin();
  void update();
private:
  bool connected_ = false;
  uint8_t networkIndex_ = 0;
  unsigned long lastAttemptMs_ = 0;
  void connectCurrentNetwork();
  void reportConnection();
};