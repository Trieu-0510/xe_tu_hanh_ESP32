#include <iostream>
#include <limits>
#include <stdexcept>
#include "AppConfig.h"
#include "WifiService.h"
#include <WiFi.h>

unsigned long fakeTime=0;
int fakeWifiStatus=0;
FakeWifi WiFi;
int passed=0;
unsigned long millis() { return fakeTime; }
void check(bool valid,const char* name) {
  if (!valid) throw std::runtime_error(name);
  passed++; std::cout << "PASS: " << name << '\n';
}
void checkFallback(WifiService& service) {
  service.begin();
  check(WiFi.attempts.size()==1 && WiFi.attempts.back().first==AppConfig::WIFI_NETWORKS[0].ssid,"Start with primary WiFi");
  check(WiFi.modeValue==WIFI_STA && !WiFi.autoReconnect && !WiFi.sleep,"Manual profile retry owns STA reconnect");
  fakeTime=AppConfig::WIFI_RETRY_MS-1; service.update();
  check(WiFi.attempts.size()==1,"No retry before timeout");
  fakeTime++; service.update();
  check(WiFi.attempts.size()==2 && WiFi.SSID()=="Redmi Note 11","Fallback to Redmi Note 11 after timeout");
  check(WiFi.attempts.back().second==AppConfig::WIFI_NETWORKS[1].password,"Fallback uses configured password without printing it");
  fakeTime+=AppConfig::WIFI_RETRY_MS; service.update();
  check(WiFi.attempts.size()==3 && WiFi.SSID()==AppConfig::WIFI_NETWORKS[0].ssid,"Cycle back to primary if both are unavailable");
}
void checkStableAndLoss(WifiService& service) {
  fakeTime+=AppConfig::WIFI_RETRY_MS; service.update();
  fakeWifiStatus=WL_CONNECTED; service.update();
  size_t attempts=WiFi.attempts.size();
  fakeTime+=AppConfig::WIFI_RETRY_MS*5; service.update();
  check(WiFi.attempts.size()==attempts && WiFi.SSID()=="Redmi Note 11","Keep working hotspot without switching networks");
  fakeWifiStatus=0; service.update();
  check(WiFi.attempts.size()==attempts+1 && WiFi.SSID()=="Redmi Note 11","Lost WiFi retries the same profile immediately");
  fakeTime+=AppConfig::WIFI_RETRY_MS; service.update();
  check(WiFi.SSID()==AppConfig::WIFI_NETWORKS[0].ssid,"Failed reconnect moves to the alternate profile");
}
void checkTimerRollover() {
  WiFi.attempts.clear(); fakeWifiStatus=0;
  fakeTime=std::numeric_limits<unsigned long>::max()-5000;
  WifiService service; service.begin();
  fakeTime=4998; service.update();
  check(WiFi.attempts.size()==1,"Retry timing survives millis rollover before deadline");
  fakeTime=4999; service.update();
  check(WiFi.attempts.size()==2 && WiFi.SSID()=="Redmi Note 11","Retry occurs at deadline across millis rollover");
}
int main() {
  try {
    check(AppConfig::WIFI_NETWORK_COUNT==2,"Two configured WiFi profiles");
    WifiService service;
    checkFallback(service);
    checkStableAndLoss(service);
    checkTimerRollover();
    std::cout << "PASS: " << passed << " WiFi fallback checks\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "FAILED: " << error.what() << '\n'; return 1;
  }
}
