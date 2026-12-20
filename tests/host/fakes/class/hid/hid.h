#pragma once
#include <cstdint>
struct hid_keyboard_report_t { uint8_t modifier, reserved, keycode[6]; };
