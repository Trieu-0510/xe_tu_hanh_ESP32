#pragma once
#include <string>
#include <utility>
#include <vector>
constexpr int WL_CONNECTED=3, WIFI_STA=1;
extern int fakeWifiStatus;
struct FakeIp {
  std::string toString() const { return "192.168.43.50"; }
};
struct FakeWifi {
  bool autoReconnect=true, sleep=true;
  int modeValue=0;
  std::vector<std::pair<std::string,std::string>> attempts;
  int status() const { return fakeWifiStatus; }
  void mode(int value) { modeValue=value; }
  void setAutoReconnect(bool value) { autoReconnect=value; }
  void setSleep(bool value) { sleep=value; }
  void disconnect(bool, bool) { fakeWifiStatus=0; }
  void begin(const char* ssid,const char* password) { attempts.emplace_back(ssid,password); fakeWifiStatus=0; }
  std::string SSID() const { return attempts.empty() ? "" : attempts.back().first; }
  FakeIp localIP() const { return {}; }
};
extern FakeWifi WiFi;
