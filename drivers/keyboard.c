#include "../include/keyboard.h"
#include "../include/io.h"
#include "../include/terminal.h"

// Keyboard state
static int shift_pressed = 0;
static int ctrl_pressed = 0;
static int caps_lock_on = 0;
static int num_lock_on = 0;

// Control key scan codes
#define SCANCODE_LEFT_CTRL  0x1D
#define SCANCODE_RIGHT_CTRL 0x1D  // Same on most keyboards
#define SCANCODE_CAPS_LOCK  0x3A
#define SCANCODE_NUM_LOCK   0x45

// Numpad scan codes
#define SCANCODE_NUMPAD_7 0x47
#define SCANCODE_NUMPAD_8 0x48
#define SCANCODE_NUMPAD_9 0x49
#define SCANCODE_NUMPAD_MINUS 0x4A
#define SCANCODE_NUMPAD_4 0x4B
#define SCANCODE_NUMPAD_5 0x4C
#define SCANCODE_NUMPAD_6 0x4D
#define SCANCODE_NUMPAD_PLUS 0x4E
#define SCANCODE_NUMPAD_1 0x4F
#define SCANCODE_NUMPAD_2 0x50
#define SCANCODE_NUMPAD_3 0x51
#define SCANCODE_NUMPAD_0 0x52
#define SCANCODE_NUMPAD_DOT 0x53
#define SCANCODE_NUMPAD_STAR 0x37
#define SCANCODE_NUMPAD_SLASH 0x35

// Спеціальні коди для стрілок та шифту
#define SCANCODE_LEFT_SHIFT  0x2A
#define SCANCODE_RIGHT_SHIFT 0x36
#define SCANCODE_UP_ARROW    0x48
#define SCANCODE_DOWN_ARROW  0x50
#define SCANCODE_LEFT_ARROW  0x4B
#define SCANCODE_RIGHT_ARROW 0x4D

// Конвертація сканкодів в ASCII та спеціальні коди
static char scancode_to_ascii[128] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' '
};

void update_keyboard_leds(void) {
    uint8_t led_state = 0;
    if (num_lock_on) led_state |= LED_NUM_LOCK;
    if (caps_lock_on) led_state |= LED_CAPS_LOCK;
    
    // Send LED update command
    outb(KEYBOARD_DATA_PORT, 0xED);
    // Small delay
    for(volatile int i = 0; i < 1000; i++);
    // Send LED state
    outb(KEYBOARD_DATA_PORT, led_state);
}

void keyboard_initialize(void) {
    // Очищаємо буфер клавіатури
    while (keyboard_get_status() & 0x01) {
        inb(KEYBOARD_DATA_PORT);
    }
    shift_pressed = 0;
    caps_lock_on = 0;
    num_lock_on = 0;
}

uint8_t keyboard_get_status(void) {
    return inb(KEYBOARD_STATUS_PORT);
}

char keyboard_get_char(void) {
    if (!(keyboard_get_status() & 0x01)) {
        return 0;
    }

    uint8_t scancode = inb(KEYBOARD_DATA_PORT);
    int is_release = scancode & 0x80;
    scancode &= 0x7F;  // Видаляємо біт відпускання

    // Обробка натискання/відпускання шифту
    if (scancode == SCANCODE_LEFT_SHIFT || scancode == SCANCODE_RIGHT_SHIFT) {
        shift_pressed = !is_release;
        return 0;
    }

    // Обробка Ctrl
    if (scancode == SCANCODE_LEFT_CTRL) {
        ctrl_pressed = !is_release;
        return 0;
    }

    // Обробка Caps Lock (тільки при натисканні)
    if (!is_release && scancode == SCANCODE_CAPS_LOCK) {
        keyboard_toggle_caps_lock();
        return 0;
    }

    // Обробка Num Lock (тільки при натисканні)
    if (!is_release && scancode == SCANCODE_NUM_LOCK) {
        keyboard_toggle_num_lock();
        return 0;
    }

    // Обробка Ctrl+C (переривання)
    if (!is_release && ctrl_pressed && scancode == 0x2E) {  // 'c' scancode
        return '\x03';  // ETX (End of Text) - стандартний код для Ctrl+C
    }

    // Обробка стрілок (тільки при натисканні)
    if (!is_release) {
        switch (scancode) {
            case SCANCODE_UP_ARROW:
                return shift_pressed ? '\x1E' : '\x1B';  // Shift+Up або просто Up
            case SCANCODE_DOWN_ARROW:
                return shift_pressed ? '\x1D' : '\x1F';  // Shift+Down або просто Down
            case SCANCODE_LEFT_ARROW:
                return '\x1C';  // Left arrow
            case SCANCODE_RIGHT_ARROW:
                return '\x1A';  // Right arrow
        }
    }

    // Обробка numpad при увімкненому Num Lock
    if (!is_release && num_lock_on) {
        switch (scancode) {
            case SCANCODE_NUMPAD_0: return '0';
            case SCANCODE_NUMPAD_1: return '1';
            case SCANCODE_NUMPAD_2: return '2';
            case SCANCODE_NUMPAD_3: return '3';
            case SCANCODE_NUMPAD_4: return '4';
            case SCANCODE_NUMPAD_5: return '5';
            case SCANCODE_NUMPAD_6: return '6';
            case SCANCODE_NUMPAD_7: return '7';
            case SCANCODE_NUMPAD_8: return '8';
            case SCANCODE_NUMPAD_9: return '9';
            case SCANCODE_NUMPAD_DOT: return '.';
            case SCANCODE_NUMPAD_SLASH: return '/';
            case SCANCODE_NUMPAD_STAR: return '*';
            case SCANCODE_NUMPAD_MINUS: return '-';
            case SCANCODE_NUMPAD_PLUS: return '+';
        }
    }

    // Звичайні символи (тільки при натисканні)
    if (!is_release) {
        char c = scancode_to_ascii[scancode];
        // Обробка великих літер: якщо натиснутий Shift або увімкнений Caps Lock
        if (c >= 'a' && c <= 'z') {
            if (shift_pressed ^ caps_lock_on) {  // XOR: велика літера якщо Shift XOR Caps Lock
                c = c - 'a' + 'A';
            }
        }
        // Обробка символів з Shift (наприклад, цифри з символами)
        else if (shift_pressed && c >= '0' && c <= '9') {
            switch (c) {
                case '1': return '!';
                case '2': return '@';
                case '3': return '#';
                case '4': return '$';
                case '5': return '%';
                case '6': return '^';
                case '7': return '&';
                case '8': return '*';
                case '9': return '(';
                case '0': return ')';
            }
        }
        // Обробка інших символів з Shift
        else if (shift_pressed) {
            switch (c) {
                case ';': return ':';  // Shift+; = :
                case '\'': return '"'; // Shift+' = "
                case '`': return '~';  // Shift+` = ~
                case ',': return '<';  // Shift+, = <
                case '.': return '>';  // Shift+. = >
                case '/': return '?';  // Shift+/ = ?
                case '[': return '{';  // Shift+[ = {
                case ']': return '}';  // Shift+] = }
                case '\\': return '|'; // Shift+\ = |
                case '-': return '_';  // Shift+- = _
                case '=': return '+';  // Shift+= = +
            }
        }
        return c;
    }

    return 0;
}

void update_cursor(int row, int col) {
    uint16_t pos = row * VGA_WIDTH + col;
 
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t) (pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t) ((pos >> 8) & 0xFF));
}

int is_caps_lock_on(void) {
    return caps_lock_on;
}

int is_num_lock_on(void) {
    return num_lock_on;
}

char keyboard_scancode_to_char(uint8_t scancode) {
    // Видаляємо біт відпускання клавіші
    scancode &= 0x7F;
    
    // Перевіряємо чи це звичайний символ
    if (scancode < sizeof(scancode_to_ascii)) {
        char c = scancode_to_ascii[scancode];
        // Обробка великих літер: використовуємо ту саму логіку що і в keyboard_get_char
        if (c >= 'a' && c <= 'z') {
            if (shift_pressed ^ caps_lock_on) {  // XOR: велика літера якщо Shift XOR Caps Lock
                c = c - 'a' + 'A';
            }
        }
        return c;
    }
    
    return 0;
}

void keyboard_toggle_caps_lock(void) {
    caps_lock_on = !caps_lock_on;
    update_keyboard_leds();
}

void keyboard_toggle_num_lock(void) {
    num_lock_on = !num_lock_on;
    update_keyboard_leds();
}
