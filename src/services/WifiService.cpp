#include "WifiService.h"
#include "AppConfig.h"
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

namespace {
constexpr unsigned long JOIN_TIMEOUT_MS = 15000;
const IPAddress setupIp(192, 168, 4, 1);
const IPAddress setupMask(255, 255, 255, 0);
constexpr char hostName[] = "xetuhanh-nhom11";
}

void WifiService::begin() {
  enabled_ = true;
  Preferences store;
  if (store.begin("vehicle-net", true)) {
    ssid_ = store.getString("ssid");
    password_ = store.getString("password");
    store.end();
  }
  if (ssid_.isEmpty()) startSetup();
  else startJoin();
}

void WifiService::startJoin() {
  WiFi.mode(setup_ ? WIFI_AP_STA : WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(ssid_.c_str(), password_.c_str());
  joining_ = true;
  changedAt_ = millis();
}

void WifiService::startSetup() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  setup_ = WiFi.softAPConfig(setupIp, setupIp, setupMask) &&
           WiFi.softAP(AppConfig::AP_SSID, AppConfig::AP_PASSWORD);
  joining_ = false;
  changedAt_ = millis();
  Serial.println(setup_ ? "Wi-Fi setup: http://192.168.4.1/wifi" : "Wi-Fi setup AP failed; retrying");
}

void WifiService::registerSetup(WebServer& server) {
  server.on("/wifi/result", HTTP_GET, [this, &server]() {
    if (!setup_ || server.client().localIP() != setupIp) {
      server.send(404, "text/plain", "Setup unavailable");
      return;
    }
    server.sendHeader("Cache-Control", "no-store");
    if (online_) server.send(200, "text/plain", WiFi.localIP().toString());
    else if (joining_) server.send(202, "text/plain", "Joining");
    else server.send(409, "text/plain", "Could not join Wi-Fi");
  });
  server.on("/wifi/networks", HTTP_GET, [this, &server]() {
    if (!setup_ || joining_ || WiFi.status() == WL_CONNECTED) {
      server.send(403, "text/plain", "Setup unavailable");
      return;
    }
    if (WiFi.getMode() != WIFI_AP_STA) WiFi.mode(WIFI_AP_STA);
    int count = WiFi.scanComplete();
    if (count == WIFI_SCAN_FAILED) {
      WiFi.scanNetworks(true);
      server.send(202, "text/plain", "Scanning");
      return;
    }
    if (count == WIFI_SCAN_RUNNING) {
      server.send(202, "text/plain", "Scanning");
      return;
    }
    // One hex-encoded UTF-8 SSID per line, including punctuation and spaces.
    String result;
    for (int i = 0; i < count; i++) {
      String ssid = WiFi.SSID(i);
      for (unsigned int j = 0; j < ssid.length(); j++) {
        char hex[3];
        snprintf(hex, sizeof(hex), "%02X", static_cast<unsigned char>(ssid[j]));
        result += hex;
      }
      result += '\n';
    }
    WiFi.scanDelete();
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain", result);
  });

  server.on("/wifi", HTTP_GET, [this, &server]() {
    if (!setup_ || WiFi.status() == WL_CONNECTED) {
      server.send(404, "text/plain", "Wi-Fi setup is closed.");
      return;
    }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/html; charset=utf-8", R"HTML(
<!doctype html><html lang="vi"><meta charset="utf-8"><meta name="viewport" content="width=device-width">
<title>Cài Wi-Fi cho xe</title><h1>Cài Wi-Fi cho xe Nhóm 11</h1>
<form method="post" action="/wifi"><p><label>Tên Wi-Fi <input name="ssid" required maxlength="32"></label></p>
<p><label>Mật khẩu <input name="password" required type="password" minlength="8" maxlength="63"></label></p>
<button>Kết nối xe vào Wi-Fi</button></form></html>
)HTML");
  });
  server.on("/wifi", HTTP_POST, [this, &server]() {
    if (!setup_ || joining_ || WiFi.status() == WL_CONNECTED ||
        !server.hasArg("ssid") || !server.hasArg("password")) {
      server.send(403, "text/plain", "Wi-Fi setup is unavailable.");
      return;
    }
    String ssid = server.arg("ssid");
    String password = server.arg("password");
    if (ssid.isEmpty() || ssid.length() > 32 || password.length() < 8 || password.length() > 63) {
      server.send(400, "text/plain; charset=utf-8", "Tên Wi-Fi hoặc mật khẩu không hợp lệ.");
      return;
    }
    ssid_ = ssid;
    password_ = password;
    saveOnConnect_ = true;
    server.send(202, "text/plain; charset=utf-8",
      "Xe đang thử vào mạng. Nếu Wi-Fi của xe biến mất, kết nối máy tính vào mạng vừa nhập rồi mở WinForms. Nếu mạng cài đặt vẫn còn sau 15 giây, kiểm tra mật khẩu và thử lại.");
    startJoin();
  });
}

void WifiService::update() {
  if (!enabled_) return;
  if (WiFi.status() == WL_CONNECTED) {
    if (online_ && setup_ && millis() - changedAt_ >= 20000) {
      WiFi.softAPdisconnect(true);
      setup_ = false;
    }
    if (!online_) {
      online_ = true;
      joining_ = false;
      if (saveOnConnect_) {
        Preferences store;
        if (store.begin("vehicle-net", false)) {
          store.putString("password", password_);
          store.putString("ssid", ssid_);
          store.end();
        }
        saveOnConnect_ = false;
      }
      changedAt_ = millis();
      if (MDNS.begin(hostName)) MDNS.addService("http", "tcp", AppConfig::HTTP_PORT);
      Serial.printf("Vehicle HTTP: http://%s.local/ (%s)\n", hostName, WiFi.localIP().toString().c_str());
    }
    return;
  }
  if (online_) {
    online_ = false;
    MDNS.end();
    startJoin();
  } else if (joining_ && millis() - changedAt_ >= JOIN_TIMEOUT_MS) {
    saveOnConnect_ = false;
    startSetup();
  } else if (!joining_ && !setup_ && millis() - changedAt_ >= 2000) {
    startSetup();
  }
}