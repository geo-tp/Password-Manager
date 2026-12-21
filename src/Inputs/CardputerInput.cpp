#include "CardputerInput.h"

namespace inputs {

char CardputerInput::handler() { return readKey(false); }
char CardputerInput::editKey() { return readKey(true); }

char CardputerInput::readKey(bool editing) {
    M5Cardputer.update();
    auto& keyboard = M5Cardputer.Keyboard;
    const bool go = M5Cardputer.BtnA.wasPressed();
    uint64_t down = 0;
    char event = KEY_NONE;
    char held = KEY_NONE;
    const bool fn = editing && keyboard.keysState().fn;

    // Track logical key positions. isChange() in M5Cardputer 1.1.1 compares only
    // the number of keys, so it misses swaps and can repeat a key on Shift-up.
    for (const auto& pos : keyboard.keyList()) {
        if (pos.x < 0 || pos.x >= 14 || pos.y < 0 || pos.y >= 4) continue;
        const uint64_t bit = uint64_t{1} << (pos.y * 14 + pos.x);
        down |= bit;
        const auto base = static_cast<uint8_t>(keyboard.getKeyValue(pos).value_first);
        if (fn && (base == KEY_ARROW_LEFT || base == KEY_ARROW_RIGHT)) {
            const char command = base == KEY_ARROW_LEFT ? KEY_CARET_LEFT : KEY_CARET_RIGHT;
            held = command;
            if (!(previousKeys & bit) && event == KEY_NONE) event = command;
            continue;
        }
        if ((previousKeys & bit) || event != KEY_NONE) continue;

        // Inspect unshifted control keys first. Shifted '*', '+' and '(' share
        // numeric values with the library's Backspace, Tab and Enter constants.
        switch (base) {
            case KEY_ENTER: event = KEY_OK; break;
            case KEY_BACKSPACE: event = KEY_DEL; break;
            case KEY_FN: case KEY_OPT: case KEY_LEFT_CTRL: case KEY_LEFT_SHIFT:
            case KEY_LEFT_ALT: case KEY_TAB: break;
            default: event = static_cast<char>(keyboard.getKey(pos)); break;
        }
    }
    previousKeys = down;
    if (go || held != repeating || event != KEY_NONE) repeating = KEY_NONE;
    if (go) return KEY_ESC_CUSTOM;
    // Repeat only a chord that started on a new arrow press. Releasing Fn
    // first must never type punctuation or start a repeat in another screen.
    if (event == KEY_CARET_LEFT || event == KEY_CARET_RIGHT) {
        repeating = event;
        repeatStart = millis();
        repeatDelay = 400;
    } else if (repeating != KEY_NONE) {
        const uint32_t now = millis();
        if (now - repeatStart >= repeatDelay) {
            repeatStart = now;
            repeatDelay = 85;
            event = repeating;
        }
    }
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
            repeating = KEY_NONE;
            previousKeys = 0;
            return;
        }
        delay(10);
    }
}

}
