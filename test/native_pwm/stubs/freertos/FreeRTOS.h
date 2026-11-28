#pragma once
#include <cstdint>
using SemaphoreHandle_t=void*;
using TaskHandle_t=void*;
constexpr int pdPASS=1;
constexpr uint32_t portMAX_DELAY=0xffffffff;
#define pdMS_TO_TICKS(ms) (ms)
