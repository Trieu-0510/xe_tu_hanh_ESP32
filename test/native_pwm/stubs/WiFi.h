#pragma once
#include <cstdint>
#include <string>
constexpr int WIFI_AP=2;
extern int fakeStationCount;
struct IPAddress {
  uint8_t a=0,b=0,c=0,d=0;
  IPAddress()=default;
  IPAddress(uint8_t a,uint8_t b,uint8_t c,uint8_t d):a(a),b(b),c(c),d(d){}
  std::string toString() const {
    return std::to_string(a)+"."+std::to_string(b)+"."+std::to_string(c)+"."+std::to_string(d);
  }
};
struct FakeWifi {
  bool sleep=true, configOK=true, apOK=true, hidden=false;
  int modeValue=0, configCalls=0, apCalls=0, channel=0, maxClients=0;
  IPAddress ip, gateway, subnet;
  std::string ssid;
  void mode(int value) { modeValue=value; }
  void setSleep(bool value) { sleep=value; }
  bool softAPConfig(IPAddress addr, IPAddress gw, IPAddress mask) {
    ++configCalls; ip=addr; gateway=gw; subnet=mask; return configOK;
  }
  bool softAP(const char* name,const char*,int ch,bool hide,int max) {
    ++apCalls; ssid=name; channel=ch; hidden=hide; maxClients=max; return apOK;
  }
  IPAddress softAPIP() const { return ip; }
  int softAPgetStationNum() const { return fakeStationCount; }
};
extern FakeWifi WiFi;
