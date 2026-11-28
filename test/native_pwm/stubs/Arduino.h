#pragma once
#include <cstdint>
#include <cstring>
constexpr uint8_t LOW=0, HIGH=1, OUTPUT=1;
unsigned long millis();
void pinMode(uint8_t, uint8_t);
void digitalWrite(uint8_t, uint8_t);
bool ledcAttach(uint8_t, uint32_t, uint8_t);
bool ledcDetach(uint8_t);
bool ledcWrite(uint8_t, uint32_t);

struct FakeSerial {
  void println(const char*) {}
  template<typename... Args> void printf(const char*, Args...) {}
};
inline FakeSerial Serial;
