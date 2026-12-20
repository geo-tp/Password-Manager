#pragma once

#include <Inputs/IInput.h>
#include <Services/UsbService.h>
#include <Views/IView.h>
#include <tusb.h>

// Bench build only. Start the same keyboard stack after the cable is in
// place. No vault, text to type, USB reset or GPIO assumptions here.
namespace UsbProbe {
inline const char* status(UsbService& usb) {
    if (tud_suspended()) return "USB paused";
    if (tud_mounted()) return usb.isReady() ? "USB ready" : "HID busy";
    // TinyUSB tracks host traffic since bus reset, not physical VBUS.
    return tud_connected() ? "Setup pending" : "No USB setup";
}

inline void run(UsbService& usb, IInput& input, IView& view) {
    view.topBar("USB probe", false, false);
    view.subMessage("Plug in, then OK", 0);
    while (input.handler() != KEY_OK) delay(10);
    const bool started = usb.begin();
    view.topBar("OK to continue", false, false);
    std::string previous;
    do {
        const char* current = started ? status(usb) : "USB start failed";
        if (previous != current) {
            view.subMessage(current, 0);
            previous = current;
        }
        delay(25);
    } while (input.handler() != KEY_OK);
    // Clear the probe before the normal welcome screen.
    view.initialize();
}
}  // namespace UsbProbe
