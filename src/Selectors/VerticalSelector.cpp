#include "VerticalSelector.h"
#include <algorithm>
#include <cctype>

VerticalSelector::VerticalSelector(IView& display, IInput& input, InactivityManager& inactivityManager)
    : display(display), input(input), inactivityManager(inactivityManager) {}


int VerticalSelector::select(
        const std::string& title, 
        const std::vector<std::string>& options, 
        bool subMenu, 
        bool searchBar, 
        const std::vector<std::string>& options2,
        const std::vector<std::string>& shortcuts, 
        bool visibleMention,
        bool handleInactivity) 
{
    if (globalState.getVaultIsLocked()) return -1;
    size_t currentIndex = 0;
    LineEditor query;
    std::vector<size_t> rows;
    std::vector<std::string> values, labels, keys;
    bool redraw = true;
    const auto refilter = [&] {
        rows.clear();
        values.clear();
        labels.clear();
        keys.clear();
        const auto needle = toLowerCase(query.text());
        for (size_t i = 0; i < options.size(); ++i) {
            if (!needle.empty() && toLowerCase(options[i]).find(needle) == std::string::npos) continue;
            // The display string is not an identifier. Carry the original
            // index and associated labels through every search.
            rows.push_back(i);
            values.push_back(options[i]);
            if (!options2.empty()) labels.push_back(i < options2.size() ? options2[i] : "");
            if (!shortcuts.empty()) keys.push_back(i < shortcuts.size() ? shortcuts[i] : "");
        }
        currentIndex = 0;
        redraw = true;
    };
    refilter();
    inactivityManager.reset();
    while (true) {
        if (handleInactivity) {
            inactivityManager.update();
            if (inactivityManager.getVaultIsLocked()) return -1;
        }
        if (redraw) {
            if (searchBar) display.searchPrompt(title, query, subMenu);
            else display.topBar(title, subMenu, false);
            display.verticalSelection(values, currentIndex, 4, labels, keys, visibleMention);
            redraw = false;
        }
        const char key = searchBar ? input.editKey() : input.handler();
        if (key == KEY_NONE) continue;
        if (key == KEY_CARET_LEFT || key == KEY_CARET_RIGHT) {
            if (searchBar && query.edit(key, 128, true)) {
                if (handleInactivity) inactivityManager.reset();
                display.searchPrompt(title, query, subMenu);
            }
            continue;
        }
        if (handleInactivity) inactivityManager.reset();

        const int shortcut = checkShortcut(keys, key);
        if (shortcut >= 0) return rows[shortcut];
        switch (key) {
            case KEY_ARROW_UP:
            case KEY_ARROW_DOWN:
                if (!rows.empty()) {
                    const size_t step = key == KEY_ARROW_UP ? rows.size() - 1 : 1;
                    currentIndex = (currentIndex + step) % rows.size();
                    redraw = true;
                }
                break;
            case KEY_OK:
                if (!rows.empty()) return rows[currentIndex];
                break;
            case KEY_BACKTICK:
            case KEY_ESC_CUSTOM:
            case KEY_ARROW_LEFT:
                return -1;
            default:
                if (searchBar && query.edit(key, 128, true)) refilter();
        }
    }
}

std::string VerticalSelector::toLowerCase(const std::string& input) {
    std::string result = input;
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return std::tolower(c); });
    return result;
}

int VerticalSelector::checkShortcut(const std::vector<std::string>& shortcuts, char key) {
    for (size_t i = 0; i < shortcuts.size(); ++i) {
        if (!shortcuts[i].empty() && std::tolower(static_cast<unsigned char>(key)) == std::tolower(static_cast<unsigned char>(shortcuts[i][0]))) {
            return i; // Retourne l'index du raccourci correspondant
        }
    }
    return -1; // Aucun raccourci correspondant trouvé
}

