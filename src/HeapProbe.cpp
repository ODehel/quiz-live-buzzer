#include <Arduino.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "HeapProbe.h"

namespace
{
    constexpr uint32_t InternalHeap = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
}

void LogHeap(const char *stage)
{
    Serial.printf("HEAP: %s free=%u lowest=%u stack=%u\n", stage, static_cast<unsigned>(heap_caps_get_free_size(InternalHeap)),
                  static_cast<unsigned>(heap_caps_get_minimum_free_size(InternalHeap)), static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
}
