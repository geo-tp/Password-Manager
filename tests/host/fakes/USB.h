#pragma once
#include <esp_event.h>
#define ARDUINO_USB_ON_BOOT 0

struct FakeUSB {
    esp_event_handler_t event = nullptr;
    bool mounted = false, startOK = true, hidStarted = false;
    int starts = 0;
    void onEvent(esp_event_handler_t cb) { event = cb; }
    void productName(const char*) {}
    bool begin() { ++starts; return hidStarted && startOK; }
    explicit operator bool() const { return mounted; }
};
inline FakeUSB USB;
