#include "UsbService.h"
#include <atomic>
#include <tusb.h>

#if !defined(ARDUINO_USB_MODE) || ARDUINO_USB_MODE || ARDUINO_USB_ON_BOOT
#error "The Cardputer keyboard needs USB OTG mode and application-managed USB startup"
#endif

namespace {
// USB events run on a different task. A reconnect or suspend invalidates a
// send even if the next readiness check already sees a configured endpoint.
std::atomic<uint32_t> usbSession{0};

void onUsbEvent(void*, esp_event_base_t, int32_t, void*) {
    ++usbSession;
}
}

void UsbService::setLayout(const uint8_t* newLayout) {
    layout = newLayout;
    keyboard.setLayout(layout);
}

bool UsbService::begin() {
    if (initialized) return true;
    if (!listening) {
        USB.onEvent(onUsbEvent);
        listening = true;
    }
    keyboard.begin(layout);
    USB.productName("Cardputer Keyboard");
    initialized = USB.begin();
    return initialized;
}

bool UsbService::isReady() {
    return initialized && tud_ready() && keyboard.ready();
}

UsbService::Link UsbService::retryConnection() {
    if (!initialized) return Link::Failed;
    // Called only after an explicit request failed before the first report.
    // Give a newly plugged host time to finish setup. A mounted interface
    // may just be busy. Never reset it or wake a sleeping host.
    auto probe = [this]() {
        for (int i = 0; i < 75 && !tud_suspended() && !isReady(); ++i) {
            delay(20);
        }
        if (tud_suspended()) return Link::Suspended;
        if (isReady()) return Link::Ready;
        return tud_mounted() ? Link::Busy : Link::NoHost;
    };
    const auto link = probe();
    if (link != Link::NoHost) return link;

    // One software re-attachment only. No polling resets on battery power,
    // no second USB.begin(), and no field or retry queue in this path.
    if (!tud_disconnect()) return Link::Failed;
    delay(100);
    if (!tud_connect()) return Link::Failed;
    return probe();
}

UsbService::Result UsbService::sendString(const std::string& text) {
    if (text.empty()) return Result::Empty;
    // Validate the whole field before the first report. Never interpret UTF-8
    // bytes or control characters in a stored value as keyboard commands.
    for (unsigned char c : text) {
        if (c < ' ' || c > '~' || !layout || !layout[c]) return Result::Unsupported;
    }

    const auto session = usbSession.load();
    if (!isReady()) return Result::NotReady;
    if (!keyboard.releaseAll()) return Result::Interrupted;

    auto send = [&](unsigned char c) {
        return session == usbSession.load() && isReady() && keyboard.write(c) == 1;
    };
    for (unsigned char c : text) {
        // On standard Brazilian ABNT2 these accents require a trailing Space.
        const bool deadKey = layout == KeyboardLayout_pt_BR && (c == '^' || c == '`' || c == '~');
        if (!send(c) || (deadKey && !send(' ')) || session != usbSession.load()) {
            // A prefix may have reached the host. Only retry a neutral release.
            keyboard.releaseAll();
            return Result::Interrupted;
        }
    }
    return Result::Sent;
}
