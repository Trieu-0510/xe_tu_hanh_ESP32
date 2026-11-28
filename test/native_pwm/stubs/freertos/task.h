#pragma once
#include "FreeRTOS.h"
inline int xTaskCreate(void (*)(void*), const char*, uint32_t, void*, int, TaskHandle_t* task) {
  *task=reinterpret_cast<void*>(1); return pdPASS;
}
inline void vTaskDelay(uint32_t) {}
