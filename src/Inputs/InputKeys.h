#ifndef INPUT_KEYS_H
#define INPUT_KEYS_H

#define KEY_OK '\n'
#define KEY_DEL '\b'
#define KEY_ESC_CUSTOM '\x1b'
#define KEY_BACKTICK '`'
#define KEY_NONE '\0'
#define KEY_RETURN_CUSTOM '\r'
// Editor-only commands outside the printable range.
constexpr char KEY_CARET_LEFT = '\x02';
constexpr char KEY_CARET_RIGHT = '\x06';
#define KEY_ARROW_UP ';'
#define KEY_ARROW_DOWN '.'
#define KEY_ARROW_LEFT ','
#define KEY_ARROW_RIGHT '/'

#endif // INPUT_KEYS_H
