/*===========================
  Nhận HTTP từ WinForms, kiểm tra đầu vào và trả trạng thái xe
=============================*/
#include "HttpControlService.h"
#include "AppConfig.h"
#include <WiFi.h>
#include "WifiService.h"

HttpControlService::HttpControlService(SafetyService& safety)
  : safety_(safety), server_(AppConfig::HTTP_PORT) {}

/*===========================
  HTTP API điều khiển xe F/B/L/R/S, PWM và đọc trạng thái cảm biến
=============================*/
void HttpControlService::begin(WifiService& wifi) {
  wifi.registerSetup(server_);
  server_.on("/", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/cmd", HTTP_GET, [this]() { handleCommand(server_.arg("c")); });
  server_.on("/api/speed", HTTP_POST, [this]() { handleSpeed(); });
  server_.on("/api/control", HTTP_POST, [this]() { handleControl(); });
  server_.on("/api/stop", HTTP_POST, [this]() { handleStop(); });
  server_.on("/api/ping", HTTP_GET, [this]() {
    safety_.touch();
    sendJson(200, "{\"ok\":true}");
  });
  server_.onNotFound([this]() { sendJson(404, "{\"error\":\"not_found\"}"); });
  server_.begin();
  started_ = true;
}

void HttpControlService::update() {
  if (started_) server_.handleClient();
}

void HttpControlService::sendJson(int code, const String& body) {
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(code, "application/json; charset=utf-8", body);
}

/*===========================
  Từ chối lệnh sai và chỉ báo thành công khi bộ an toàn chấp nhận
=============================*/
void HttpControlService::handleCommand(const String& command) {
  if (command.length() != 1 || !strchr("FBLRS", command[0])) {
    safety_.apply('S');
    sendJson(400, "{\"error\":\"expected_F_B_L_R_S\"}");
    return;
  }
  if (!safety_.apply(command[0])) {
    VehicleStatus state = safety_.status();
    if (state.obstacleDetected || state.scanning) {
      sendJson(200, String("{\"ok\":false,\"blocked\":true,\"cmd\":\"S\",\"distanceCm\":") +
                    state.distanceCm + ",\"clearDirection\":\"" + state.clearDirection + "\"}");
      return;
    }
    sendJson(503, "{\"error\":\"control_unavailable\"}");
    return;
  }
  sendJson(200, String("{\"ok\":true,\"cmd\":\"") + command + "\"}");
}

void HttpControlService::handleControl() {
  if (!server_.hasArg("cmd") || server_.hasArg("speed")) {
    safety_.apply('S');
    sendJson(400, "{\"error\":\"use_form_cmd_only_set_speed_via_api_speed\"}");
    return;
  }
  handleCommand(server_.arg("cmd"));
}

/*===========================
  POST /api/speed form percent=0..100
=============================*/
void HttpControlService::handleSpeed() {
  String value = server_.arg("percent");
  bool valid = value.length() > 0 && value.length() <= 3;
  for (size_t i = 0; i < value.length(); i++) valid = valid && isDigit(value[i]);
  int percent = value.toInt();
  if (!valid || percent > AppConfig::MAX_SPEED_PERCENT) {
    safety_.apply('S');
    sendJson(400, "{\"error\":\"expected_percent_0_to_100\"}");
    return;
  }
  if (!safety_.setSpeed(static_cast<uint8_t>(percent))) {
    sendJson(503, "{\"error\":\"control_unavailable\"}");
    return;
  }
  sendJson(200, String("{\"ok\":true,\"speedPercent\":") + percent + "}");
}

void HttpControlService::handleStop() {
  safety_.apply('S');
  sendJson(200, "{\"stopped\":true}");
}

/*===========================
  Đóng gói lệnh, PWM, Wi-Fi và trạng thái cảm biến thành JSON
=============================*/
void HttpControlService::handleStatus() {
  VehicleStatus state = safety_.status();
  String body = String("{\"cmd\":\"") + state.cmd + "\",\"failsafe\":";
  body += state.failsafe ? "true" : "false";
  body += ",\"wifiConnected\":";
  body += WiFi.status() == WL_CONNECTED ? "true" : "false";
  body += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
  // WiFi.RSSI() describes a STA uplink, not the laptop attached to this SoftAP.
  body += ",\"rssi\":null";
  body += ",\"uptimeMs\":" + String(millis());
  body += ",\"commandAgeMs\":" + String(state.commandAgeMs);
  body += ",\"timeoutMs\":" + String(AppConfig::CMD_TIMEOUT_MS);
  body += ",\"speedSupported\":true,\"speedPercent\":" + String(state.speedPercent);
  body += ",\"distanceCm\":" + String(state.distanceCm);
  body += ",\"sensorAvailable\":";
  body += state.sensorAvailable ? "true" : "false";
  body += ",\"obstacleDetected\":";
  body += state.obstacleDetected ? "true" : "false";
  body += ",\"scanning\":";
  body += state.scanning ? "true" : "false";
  body += ",\"servoAngle\":" + String(state.servoAngle);
  body += ",\"leftDistanceCm\":" + String(state.leftDistanceCm);
  body += ",\"rightDistanceCm\":" + String(state.rightDistanceCm);
  body += ",\"clearDirection\":\"" + String(state.clearDirection) + "\"}";
  sendJson(200, body);
}
