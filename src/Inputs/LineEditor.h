#pragma once

#include "InputKeys.h"
#include <cctype>
#include <cstddef>
#include <string>

// One line of printable keyboard input. Offsets are byte positions, including
// the end of the string. Skip UTF-8 continuation bytes in existing values.
class LineEditor {
public:
    enum class DisplayMode { Text, Masked, VisiblePassword };
    explicit LineEditor(const std::string& initial = "", bool clearSuggestion = false,
                        DisplayMode mode = DisplayMode::Text)
        : value(initial), cursor(initial.size()), suggestion(clearSuggestion && !initial.empty()), mode(mode) {}

    const std::string& text() const { return value; }
    size_t position() const { return cursor; }
    bool isSuggestion() const { return suggestion; }
    static bool fitsPasswordGrid(const std::string& text) {
        if (text.size() > 128) return false;
        for (unsigned char c : text) if (c < 32 || c > 126) return false;
        return true;
    }
    bool showFullPassword() const {
        return mode == DisplayMode::VisiblePassword && fitsPasswordGrid(value);
    }

    bool edit(char key, size_t limit, bool alnumOnly = false) {
        if (key == KEY_CARET_LEFT || key == KEY_CARET_RIGHT) {
            const size_t old = cursor;
            cursor = key == KEY_CARET_LEFT ? previous(cursor) : next(cursor);
            const bool changed = old != cursor || suggestion;
            suggestion = false;
            return changed;
        }
        if (key == KEY_DEL) {
            if (!cursor) return false;
            const auto start = suggestion ? 0 : previous(cursor);
            value.erase(start, cursor - start);
            cursor = start;
        } else {
            if (key < ' ' || key > '~' || value.size() >= limit ||
                (alnumOnly && !std::isalnum(static_cast<unsigned char>(key)))) return false;
            value.insert(cursor, 1, key);
            ++cursor;
        }
        suggestion = false;
        return true;
    }

    // Keep the caret between glyphs, never in the saved string. Occupy the
    // full width near either edge and keep some right-hand context mid-line.
    struct Window {
        static constexpr size_t width = 18;
        char cells[width]{};
        size_t count = 0, column = 0;
        bool left = false, right = false;
    };

    Window window() const {
        Window out;
        size_t end = cursor;
        for (size_t i = 0; i < Window::width / 2 && end < value.size(); ++i) end = next(end);
        for (size_t i = 0; i < Window::width && end; ++i) end = previous(end);
        out.left = end > 0;
        while (end < value.size() && out.count < Window::width) {
            if (end < cursor) ++out.column;
            const char c = value[end];
            out.cells[out.count++] = mode == DisplayMode::Masked ? '*' : (c >= ' ' && c <= '~' ? c : '?');
            end = next(end);
        }
        out.right = end < value.size();
        return out;
    }

private:
    std::string value;
    size_t cursor;
    bool suggestion;
    DisplayMode mode;

    bool continuation(size_t pos) const {
        return (static_cast<unsigned char>(value[pos]) & 0xc0) == 0x80;
    }
    size_t previous(size_t pos) const {
        if (pos) --pos;
        while (pos && continuation(pos)) --pos;
        return pos;
    }
    size_t next(size_t pos) const {
        if (pos < value.size()) ++pos;
        while (pos < value.size() && continuation(pos)) ++pos;
        return pos;
    }
};
