#include "FieldActionSelector.h"

FieldActionSelector::FieldActionSelector(IView& display, IInput& input, InactivityManager& inactivityManager)
    : display(display), input(input), inactivityManager(inactivityManager) {}

ActionEnum FieldActionSelector::select(const std::string& label, const std::string& value) {
    if (GlobalState::getInstance().getVaultIsLocked()) return ActionEnum::None;
    char key = KEY_NONE;
    inactivityManager.reset();

    display.topBar(label + " " + GlobalState::getInstance().getSelectedKeyboardLayout(), true, false);
    const auto& mode = GlobalState::getInstance().getPasswordMask();
    const bool timed = label == "Pass" && mode.hideSaved();
    bool visible = false;
    uint32_t shownAt = 0;
    const auto hide = [&] {
        visible = false;
        display.value(label, "v to show (" + std::to_string(mode.seconds) + "s)");
    };
    if (timed) hide();
    else display.value(label, value);

    while (true) {        
        inactivityManager.update();

        if (inactivityManager.getVaultIsLocked()) {
            return ActionEnum::None;
        }

        if (visible && static_cast<uint32_t>(millis() - shownAt) >= mode.seconds * 1000u) hide();
        key = input.handler();

        if (key != KEY_NONE) {
            inactivityManager.reset();
        }

        if (timed && (key == 'v' || key == 'V')) {
            if (visible) hide();
            else {
                visible = true;
                shownAt = millis();
                display.value(label, value);
            }
            continue;
        }
        // Cover the value before editing, leaving or dispatching a USB request.
        if (visible && key != KEY_NONE) hide();
        switch (key) {
            case KEY_BACKTICK:
            case KEY_ESC_CUSTOM:
            case KEY_ARROW_LEFT:
                return ActionEnum::None;
            case KEY_OK:
                return ActionEnum::SendToUsb;
            case 'm':
                return ActionEnum::UpdateField;
        }
    }
}
