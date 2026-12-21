#include "StringPromptSelector.h"
#include <Managers/InactivityManager.h>

StringPromptSelector::StringPromptSelector(IView& display, IInput& input)
    : display(display), input(input) {}

std::string StringPromptSelector::select(
    const std::string& title, 
    const std::string& label, 
    const std::string& value, 
    bool backButton, 
    bool maxInput, 
    bool isalnumOnly, 
    size_t minLength, 
    bool autoDelete
) {
    return run(title, label, value, backButton, maxInput, isalnumOnly, minLength, autoDelete, LineEditor::DisplayMode::Text);
}

std::string StringPromptSelector::accountPassword(const std::string& title,
        const std::string& initial, bool suggested) {
    return run(title, "Password visible", initial, false, true, false, 3, suggested,
               LineEditor::DisplayMode::VisiblePassword);
}

std::string StringPromptSelector::secret(const std::string& title, const std::string& label,
                                         const std::string& initial, bool suggested) {
    const bool hide = globalState.getPasswordMask().hideMaster;
    return run(title, hide ? label : "Master visible", initial, false, true, false, 3, suggested,
               hide ? LineEditor::DisplayMode::Masked : LineEditor::DisplayMode::VisiblePassword);
}

std::string StringPromptSelector::run(const std::string& title, const std::string& label,
    const std::string& value, bool backButton, bool maxInput, bool isalnumOnly,
    size_t minLength, bool autoDelete, LineEditor::DisplayMode mode) {
    if (globalState.getVaultIsLocked()) return {};
    InactivityManager idle(display);
    LineEditor line(value, autoDelete, mode);
    const size_t limit = getMaxInputLimit(maxInput);
    display.topBar(title, false, false);
    display.stringPrompt(label, backButton);
    display.editLine(line, minLength);

    while (true) {
        idle.update();
        if (idle.getVaultIsLocked()) return {};
        const char key = input.editKey();
        if (key == KEY_NONE) continue;
        if (key == KEY_OK && line.text().size() >= minLength) return line.text();
        if (backButton && (key == KEY_ESC_CUSTOM ||
            (isalnumOnly && (key == KEY_ARROW_LEFT || key == KEY_BACKTICK)))) return {};
        if (line.edit(key, limit, isalnumOnly)) {
            idle.reset();
            display.editLine(line, minLength);
        }
        delay(5);
    }
}

size_t StringPromptSelector::getMaxInputLimit(bool password) const {
    return password ? globalState.getMaxInputCharPasswordCount() : globalState.getMaxInputCharCount();
}
