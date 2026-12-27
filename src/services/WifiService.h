#pragma once
#include <Arduino.h>
class WebServer;

class WifiService {
public:
  void begin();
  void update();
  void registerSetup(WebServer& server);

private:
  void startSetup();
  void startJoin();
  bool enabled_ = false;
  bool setup_ = false;
  bool joining_ = false;
  bool online_ = false;
  bool saveOnConnect_ = false;
  unsigned long changedAt_ = 0;
  String ssid_;
  String password_;
};