/*===========================
  Các endpoint điều khiển, PWM và trạng thái HTTP
=============================*/
#pragma once
#include <WebServer.h>
#include "SafetyService.h"

class HttpControlService {
public:
  explicit HttpControlService(SafetyService& safety);
  void begin(class WifiService& wifi);
  void update();
private:
  SafetyService& safety_;
  WebServer server_;
  bool started_ = false;
  void sendJson(int code, const String& body);
  void handleCommand(const String& command);
  void handleControl();
  void handleSpeed();
  void handleStatus();
  void handleStop();
};
