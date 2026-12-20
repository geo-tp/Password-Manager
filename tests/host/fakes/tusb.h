#pragma once
#include <USB.h>

inline bool tud_connected() { return USB.mounted || USB.setupSeen; }
inline bool tud_mounted() { return USB.mounted; }
inline bool tud_suspended() { return USB.suspended; }
inline bool tud_ready() { return tud_mounted() && !tud_suspended(); }
inline bool tud_disconnect() {
    ++USB.disconnects;
    return USB.disconnectOK;
}
inline bool tud_connect() {
    ++USB.connects;
    if (!USB.connectOK) return false;
    if (USB.attachOnRetry) USB.attach();
    return true;
}
