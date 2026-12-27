#pragma once

constexpr int WL_CONNECTED = 3;
constexpr int WL_DISCONNECTED = 6;
extern int fakeStationCount;

struct FakeWifi {
  int status() const { return fakeStationCount > 0 ? WL_CONNECTED : WL_DISCONNECTED; }
};
extern FakeWifi WiFi;