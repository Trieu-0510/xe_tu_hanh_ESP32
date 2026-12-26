/*===========================
  Phát Wi-Fi AP cố định để laptop/WinForms kết nối trực tiếp vào xe
=============================*/
#include "WifiService.h"
#include "AppConfig.h"
#include <ESPmDNS.h>
#include <WiFi.h>

namespace {
const IPAddress AP_IP(192, 168, 4, 1);
const IPAddress AP_GATEWAY(192, 168, 4, 1);
const IPAddress AP_SUBNET(255, 255, 255, 0);
}  // namespace

void WifiService::begin() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  if (!WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET) ||
      !WiFi.softAP(AppConfig::AP_SSID, AppConfig::AP_PASSWORD, 6, false, 4)) {
    Serial.println("Could not start vehicle Wi-Fi access point.");
    return;
  }
  connected_ = false;
  Serial.printf("Vehicle Wi-Fi: %s -> http://%s/\n",
                AppConfig::AP_SSID, WiFi.softAPIP().toString().c_str());
}

void WifiService::reportConnection() {
  if (!mdnsStarted_ && MDNS.begin("xetuhanh")) {
    mdnsStarted_ = true;
    MDNS.addService("http", "tcp", AppConfig::HTTP_PORT);
    Serial.println("mDNS: http://xetuhanh.local/");
  }
  Serial.printf("[%lu ms] Client connected; vehicle HTTP: http://%s/\n", millis(), WiFi.softAPIP().toString().c_str());
}

void WifiService::update() {
  bool hasClient = WiFi.softAPgetStationNum() > 0;
  if (hasClient && !connected_) reportConnection();
  if (!hasClient && connected_) Serial.printf("[%lu ms] Wi-Fi client disconnected; motors will stop.\n", millis());
  connected_ = hasClient;
}
