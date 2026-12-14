#ifndef ENUM_KEY_CODE_HPP
#define ENUM_KEY_CODE_HPP

namespace cppengine {
    enum class KeyCode {
        INVALID = -2,

        // Mouse buttons
        MOUSE_BUTTON_BEGIN = -1,
        MOUSE_LEFT,             // 0
        MOUSE_RIGHT,            // 1
        MOUSE_MIDDLE,           // 2
        MOUSE_BUTTON_END,       // 3

        // Keyboard: starts where the mouse range ends, so the two never overlap
        KEYBOARD_BEGIN = MOUSE_BUTTON_END,

        // Letters
        A, B, C, D, E, F, G, H, I, J, K, L, M,
        N, O, P, Q, R, S, T, U, V, W, X, Y, Z,

        // Number keys
        NUM_0, NUM_1, NUM_2, NUM_3, NUM_4,
        NUM_5, NUM_6, NUM_7, NUM_8, NUM_9,

        // Function keys
        F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

        // Arrow keys
        UP_ARROW, DOWN_ARROW, LEFT_ARROW, RIGHT_ARROW,

        // Modifier keys
        LEFT_SHIFT, RIGHT_SHIFT,
        LEFT_CONTROL, RIGHT_CONTROL,
        LEFT_ALT, RIGHT_ALT,
        LEFT_SUPER, RIGHT_SUPER,

        // Special keys
        SPACE, ENTER, ESCAPE, TAB, BACKSPACE,
        INSERT, DELETE, HOME, END, PAGE_UP, PAGE_DOWN,

        // Punctuation and symbols
        MINUS, EQUAL, LEFT_BRACKET, RIGHT_BRACKET, SEMICOLON,
        APOSTROPHE, COMMA, PERIOD, SLASH, BACKSLASH, GRAVE_ACCENT,

        // Keypad keys
        KP_0, KP_1, KP_2, KP_3, KP_4, KP_5, KP_6, KP_7, KP_8, KP_9,
        KP_DECIMAL, KP_DIVIDE, KP_MULTIPLY, KP_SUBTRACT,
        KP_ADD, KP_ENTER, KP_EQUAL,

        // Lock keys
        CAPS_LOCK, NUM_LOCK, SCROLL_LOCK,

        // Miscellaneous
        PRINT_SCREEN, PAUSE, MENU,

        KEYBOARD_END
    };
}

#endif