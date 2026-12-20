#include "ConfirmationSelector.h"
#include <Managers/InactivityManager.h>

ConfirmationSelector::ConfirmationSelector(IView& display, IInput& input)
    : display(display), input(input) {}

bool ConfirmationSelector::select(const std::string& title, const std::string& description) {
    if (GlobalState::getInstance().getVaultIsLocked()) return false;
    InactivityManager idle(display);
    char key = KEY_NONE;
    display.topBar(title, false, false);
    display.confirmationPrompt(description);
    while (true) {
        idle.update();
        if (idle.getVaultIsLocked()) return false;
        key = input.handler();
        if (key != KEY_NONE) idle.reset();
        if (key == KEY_OK) {
            return true;
        }
        if (key == KEY_ESC_CUSTOM || key == KEY_BACKTICK || key == KEY_ARROW_LEFT) {
            return false;
        }
        delay(5);
    }
}
