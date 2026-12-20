#include "CardputerInput.h"

namespace inputs {

char CardputerInput::handler() {
    M5Cardputer.update();
    auto& keyboard = M5Cardputer.Keyboard;
    const bool go = M5Cardputer.BtnA.wasPressed();
    uint64_t down = 0;
    char event = KEY_NONE;

    // Track logical key positions. isChange() in M5Cardputer 1.1.1 compares only
    // the number of keys, so it misses swaps and can repeat a key on Shift-up.
    for (const auto& pos : keyboard.keyList()) {
        if (pos.x < 0 || pos.x >= 14 || pos.y < 0 || pos.y >= 4) continue;
        const uint64_t bit = uint64_t{1} << (pos.y * 14 + pos.x);
        down |= bit;
        if ((previousKeys & bit) || event != KEY_NONE) continue;

        // Inspect unshifted control keys first. Shifted '*', '+' and '(' share
        // numeric values with the library's Backspace, Tab and Enter constants.
        switch (static_cast<uint8_t>(keyboard.getKeyValue(pos).value_first)) {
            case KEY_ENTER: event = KEY_OK; break;
            case KEY_BACKSPACE: event = KEY_DEL; break;
            case KEY_FN: case KEY_OPT: case KEY_LEFT_CTRL: case KEY_LEFT_SHIFT:
            case KEY_LEFT_ALT: case KEY_TAB: break;
            default: event = static_cast<char>(keyboard.getKey(pos)); break;
        }
    }
    previousKeys = down;
    if (go) return KEY_ESC_CUSTOM;
    if (event == KEY_NONE) delay(5);
    return event;
}

void CardputerInput::waitPress() {
    // Consume the wake gesture, including its release, on this screen.
    bool pressed = false;
    while (true) {
        M5Cardputer.update();
        if (M5Cardputer.BtnA.isPressed() || M5Cardputer.Keyboard.isPressed()) {
            pressed = true;
        } else if (pressed) {
            previousKeys = 0;
            return;
        }
        delay(10);
    }
}

}
