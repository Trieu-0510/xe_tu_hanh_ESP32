/*===========================
  Luân phiên mạng Wi-Fi dự phòng, không chặn vòng lặp điều khiển
=============================*/
#include "WifiService.h"
#include "AppConfig.h"
#include <ESPmDNS.h>
#include <WiFi.h>

/*===========================
  Khởi tạo STA và thử mạng ưu tiên đầu tiên trong danh sách
=============================*/
void WifiService::begin() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.setSleep(false);
  networkIndex_ = 0;
  connected_ = false;
  connectCurrentNetwork();
}

/*===========================
  Bắt đầu một lần kết nối; không đợi Wi-Fi trong hàm này
=============================*/
void WifiService::connectCurrentNetwork() {
  const AppConfig::WifiNetwork& network = AppConfig::WIFI_NETWORKS[networkIndex_];
  lastAttemptMs_ = millis();
  WiFi.disconnect(false, false);
  WiFi.begin(network.ssid, network.password);
  Serial.printf("Connecting Wi-Fi: %s; motors remain stopped.\n", network.ssid);
}

/*===========================
  Thông báo mạng và IP thật để WinForms kết nối khi đổi router/hotspot
=============================*/
void WifiService::reportConnection() {
  MDNS.end();
  if (MDNS.begin("xetuhanh")) {
    MDNS.addService("http", "tcp", AppConfig::HTTP_PORT);
    Serial.println("mDNS: http://xetuhanh.local/");
  }
  Serial.printf("Connected Wi-Fi: %s\n", WiFi.SSID().c_str());
  Serial.printf("ESP32 HTTP: http://%s/\n", WiFi.localIP().toString().c_str());
  Serial.println("Laptop must use the same Wi-Fi; heartbeat interval <= 250 ms.");
}

/*===========================
  Giữ mạng đang hoạt động; mất mạng thì thử lại và luân phiên sau timeout
=============================*/
void WifiService::update() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!connected_) reportConnection();
    connected_ = true;
    return;
  }
  if (connected_) {
    connected_ = false;
    Serial.println("Wi-Fi lost; stopping motors and reconnecting.");
    connectCurrentNetwork();
    return;
  }
  if (millis() - lastAttemptMs_ < AppConfig::WIFI_RETRY_MS) return;
  networkIndex_ = (networkIndex_ + 1) % AppConfig::WIFI_NETWORK_COUNT;
  connectCurrentNetwork();
}