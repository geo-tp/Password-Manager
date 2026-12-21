#pragma once

#include <cstddef>

// Font0 on the K132. Wrap visually without inserting line breaks.
// Reserve a gap at the caret, including at the end of a full final row.
struct PasswordLayout {
    struct Point { int x, y; };
    const size_t length, caret, columns;
    const int pitch, rowHeight, glyphHeight, top;
    const bool editing;

    PasswordLayout(size_t length, size_t caret, bool editing)
        : length(length), caret(caret), columns(length <= 40 ? 20 : 32),
          pitch(columns == 20 ? 10 : 6), rowHeight(columns == 20 ? 15 : 9),
          glyphHeight(columns == 20 ? 12 : 8),
          top((editing ? 76 : 60) - (length ? int((length + columns - 1) / columns) : 1) * rowHeight / 2),
          editing(editing) {}

    Point position(size_t i) const {
        const size_t row = (i && i == length) ? (i - 1) / columns : i / columns;
        const int col = int(i - row * columns);
        const bool shift = editing && i < length && i >= caret && row == caret / columns;
        return {120 - (int(columns) * pitch + 4) / 2 + col * pitch + (shift ? 4 : 0),
                top + int(row) * rowHeight};
    }
};
