/*
  Keyboard.cpp

  Copyright (c) 2015, Arduino LLC
  Original code (pre-library): Copyright (c) 2011, Peter Barrett

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
*/
#include "USBHID.h"
#include "KeyboardLayout.h"

#if CONFIG_TINYUSB_HID_ENABLED

#include "USBHIDKeyboard.h"

ESP_EVENT_DEFINE_BASE(ARDUINO_USB_HID_KEYBOARD_EVENTS);
esp_err_t arduino_usb_event_post(esp_event_base_t event_base, int32_t event_id, void *event_data, size_t event_data_size, TickType_t ticks_to_wait);
esp_err_t arduino_usb_event_handler_register_with(esp_event_base_t event_base, int32_t event_id, esp_event_handler_t event_handler, void *event_handler_arg);

static const uint8_t report_descriptor[] = {
    TUD_HID_REPORT_DESC_KEYBOARD(HID_REPORT_ID(HID_REPORT_ID_KEYBOARD))
};

USBHIDKeyboard::USBHIDKeyboard(): hid(){
    static bool initialized = false;
    if(!initialized){
        initialized = true;
        hid.addDevice(this, sizeof(report_descriptor));
    }
}

uint16_t USBHIDKeyboard::_onGetDescriptor(uint8_t* dst){
    memcpy(dst, report_descriptor, sizeof(report_descriptor));
    return sizeof(report_descriptor);
}

void USBHIDKeyboard::begin(const uint8_t *layout){
    _asciimap = layout;
    hid.begin();
}

void USBHIDKeyboard::end(){
    hid.end();
}

void USBHIDKeyboard::onEvent(esp_event_handler_t callback){
    onEvent(ARDUINO_USB_HID_KEYBOARD_ANY_EVENT, callback);
}
void USBHIDKeyboard::onEvent(arduino_usb_hid_keyboard_event_t event, esp_event_handler_t callback){
    arduino_usb_event_handler_register_with(ARDUINO_USB_HID_KEYBOARD_EVENTS, event, callback, this);
}

void USBHIDKeyboard::_onOutput(uint8_t report_id, const uint8_t* buffer, uint16_t len){
    if(report_id == HID_REPORT_ID_KEYBOARD && buffer && len){
        arduino_usb_hid_keyboard_event_data_t p;
        p.leds = buffer[0];
        arduino_usb_event_post(ARDUINO_USB_HID_KEYBOARD_EVENTS, ARDUINO_USB_HID_KEYBOARD_LED_EVENT, &p, sizeof(arduino_usb_hid_keyboard_event_data_t), portMAX_DELAY);
    }
}

bool USBHIDKeyboard::sendReport(const KeyReport* keys)
{
    hid_keyboard_report_t report{};
    report.modifier = keys->modifiers;
    memcpy(report.keycode, keys->keys, sizeof(report.keycode));
    return hid.SendReport(HID_REPORT_ID_KEYBOARD, &report, sizeof(report));
}

size_t USBHIDKeyboard::pressRaw(uint8_t k) 
{
    uint8_t i;
    if (k >= 0xE0 && k < 0xE8) {
        // it's a modifier key
        _keyReport.modifiers |= (1u << (k - 0xE0));
    } else if (k && k < 0xA5) {
        // Add k to the key report only if it's not already present
        // and if there is an empty slot.
        if (_keyReport.keys[0] != k && _keyReport.keys[1] != k && 
            _keyReport.keys[2] != k && _keyReport.keys[3] != k &&
            _keyReport.keys[4] != k && _keyReport.keys[5] != k) {
            
            for (i=0; i<6; i++) {
                if (_keyReport.keys[i] == 0x00) {
                    _keyReport.keys[i] = k;
                    break;
                }
            }
            if (i == 6) {
                return 0;
            }   
        }
    } else {
        //not a modifier and not a key
        return 0;
    }
    return sendReport(&_keyReport) ? 1 : 0;
}

size_t USBHIDKeyboard::releaseRaw(uint8_t k) 
{
    uint8_t i;
    if (k >= 0xE0 && k < 0xE8) {
        // it's a modifier key
        _keyReport.modifiers &= ~(1u << (k - 0xE0));
    } else if (k && k < 0xA5) {
        // Test the key report to see if k is present.  Clear it if it exists.
        // Check all positions in case the key is present more than once (which it shouldn't be)
        for (i=0; i<6; i++) {
            if (0 != k && _keyReport.keys[i] == k) {
                _keyReport.keys[i] = 0x00;
            }
        }
    } else {
        //not a modifier and not a key
        return 0;
    }

    return sendReport(&_keyReport) ? 1 : 0;
}

namespace {
struct Stroke {
    uint8_t code;
    uint8_t modifiers;
};

// A layout byte stores a usage, Shift + usage, or AltGr + usage.
// Expand the two ISO/ABNT2 placeholders only after stripping modifier bits.
Stroke decode(const uint8_t* layout, uint8_t key) {
    if (key >= 0x88) return {static_cast<uint8_t>(key - 0x88), 0};
    if (key >= 0x80) return {static_cast<uint8_t>(key - 0x80 + 0xE0), 0};
    if (!layout) return {0, 0};
    uint8_t code = layout[key];
    uint8_t mods = 0;
    if ((code & ALT_GR) == ALT_GR) {
        mods = 0x40;
        code &= 0x3F;
    } else if (code & SHIFT) {
        mods = 0x02;
        code &= 0x7F;
    }
    if (code == ISO_REPLACEMENT) code = ISO_KEY;
    if (code == ABNT2_REPLACEMENT) code = ABNT2_KEY;
    return {code, mods};
}
}

size_t USBHIDKeyboard::press(uint8_t k) {
    const auto key = decode(_asciimap, k);
    _keyReport.modifiers |= key.modifiers;
    return pressRaw(key.code);
}

size_t USBHIDKeyboard::release(uint8_t k) {
    const auto key = decode(_asciimap, k);
    _keyReport.modifiers &= ~key.modifiers;
    return releaseRaw(key.code);
}

bool USBHIDKeyboard::releaseAll() {
    _keyReport = {};
    return sendReport(&_keyReport);
}

size_t USBHIDKeyboard::write(uint8_t c) {
    const bool pressed = press(c);
    delay(15);
    const bool released = release(c);
    delay(15);
    return pressed && released ? 1 : 0;
}

size_t USBHIDKeyboard::write(const uint8_t *buffer, size_t size) {
    size_t n = 0;
    while (size--) {
        if (*buffer != '\r') {
            if (write(*buffer)) {
              n++;
            } else {
              break;
            }
        }
        buffer++;
    }
    return n;
}

#endif /* CONFIG_TINYUSB_HID_ENABLED */
