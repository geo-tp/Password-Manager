#pragma once
#include <esp_event.h>
#define ARDUINO_USB_ON_BOOT 0

struct FakeUSB {
    esp_event_handler_t event = nullptr;
    bool mounted = false, startOK = true, hidStarted = false;
    bool setupSeen = false;
    bool suspended = false, attachOnRetry = false, attachOnStart = false;
    bool disconnectOK = true, connectOK = true;
    int disconnects = 0, connects = 0;
    int starts = 0;
    void onEvent(esp_event_handler_t cb) { event = cb; }
    void productName(const char*) {}
    void attach() { mounted = true; event(nullptr, nullptr, 0, nullptr); }
    void detach() { mounted = false; event(nullptr, nullptr, 0, nullptr); }
    bool begin() {
        ++starts;
        if (!hidStarted || !startOK) return false;
        if (attachOnStart) attach();
        return true;
    }
    explicit operator bool() const { return mounted; }
};
inline FakeUSB USB;
