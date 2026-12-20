#pragma once
#include <utility/Keyboard/Keyboard.h>

struct FakeCardputer {
    Keyboard_Class Keyboard;
    struct Button {
        bool down = false;
        bool isPressed() { return down; }
        bool wasPressed() { return down; }
    } BtnA;
    void update() { Keyboard.updateKeyList(); Keyboard.updateKeysState(); }
};
inline FakeCardputer M5Cardputer;
