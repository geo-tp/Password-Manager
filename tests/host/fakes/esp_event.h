#pragma once
#include "Arduino.h"
using TickType_t = unsigned;
using esp_err_t = int;
using esp_event_base_t = const char*;
using esp_event_handler_t = void (*)(void*, esp_event_base_t, int32_t, void*);
#define ESP_EVENT_ANY_ID (-1)
#define ESP_EVENT_DECLARE_BASE(n) extern esp_event_base_t n
#define ESP_EVENT_DEFINE_BASE(n) esp_event_base_t n = #n
#define portMAX_DELAY 0xffffffffu
