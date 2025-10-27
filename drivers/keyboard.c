#include "../include/keyboard.h"
#include "../include/io.h"
#include "../include/terminal.h"

// Keyboard state
static int shift_pressed = 0;
static int caps_lock_on = 0;
static int num_lock_on = 0;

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

    // Звичайні символи (тільки при натисканні)
    if (!is_release) {
        char c = scancode_to_ascii[scancode];
        if (c >= 'a' && c <= 'z' && (shift_pressed || caps_lock_on)) {
            c = c - 'a' + 'A';  // Конвертуємо в верхній регістр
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
        if (c >= 'a' && c <= 'z' && (shift_pressed || caps_lock_on)) {
            c = c - 'a' + 'A';  // Конвертуємо в верхній регістр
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
