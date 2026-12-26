/*===========================
  Điểm phát Wi-Fi riêng của xe (XeTuHanh-Nhom12, IP 192.168.4.1)
=============================*/
#pragma once
#include <Arduino.h>

class WifiService {
public:
  void begin();
  void update();

private:
  bool connected_ = false;
  void reportConnection();
};
