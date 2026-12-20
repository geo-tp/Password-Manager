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
    size_t currentIndex = 0;
    std::string query;
    std::vector<size_t> rows;
    std::vector<std::string> values, labels, keys;
    bool redraw = true;
    const auto refilter = [&] {
        rows.clear();
        values.clear();
        labels.clear();
        keys.clear();
        const auto needle = toLowerCase(query);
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
            display.topBar(query.empty() ? title : query, subMenu, searchBar);
            display.verticalSelection(values, currentIndex, 4, labels, keys, visibleMention);
            redraw = false;
        }
        const char key = input.handler();
        if (key == KEY_NONE) continue;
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
            case KEY_DEL:
                if (searchBar && !query.empty()) {
                    query.pop_back();
                    refilter();
                }
                break;
            default:
                if (searchBar && query.size() < 128 && std::isalnum(static_cast<unsigned char>(key))) {
                    query += key;
                    refilter();
                }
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

