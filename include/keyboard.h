#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "kernel.h"
#include <stdint.h>

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64
#define KEYBOARD_COMMAND_PORT 0x64

// Regular keyboard scan codes
#define SCANCODE_CAPS_LOCK 0x3A
#define SCANCODE_NUM_LOCK 0x45
#define SCANCODE_LEFT_SHIFT 0x2A
#define SCANCODE_RIGHT_SHIFT 0x36
#define SCANCODE_EQUALS 0x0D
#define SCANCODE_PLUS SCANCODE_EQUALS

// Arrow keys
#define SCANCODE_UP_ARROW 0x48
#define SCANCODE_DOWN_ARROW 0x50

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

// LED control
#define LED_SCROLL_LOCK 0x01
#define LED_NUM_LOCK 0x02
#define LED_CAPS_LOCK 0x04

// Ініціалізація клавіатури
void keyboard_initialize(void);

// Отримання статусу клавіатури
uint8_t keyboard_get_status(void);

// Отримання символу з буфера клавіатури
char keyboard_get_char(void);

// Конвертація сканкоду в символ
char keyboard_scancode_to_char(uint8_t scancode);

void update_cursor(int row, int col);
void handle_input(char c);
void shell_handle_input(char c);
int is_caps_lock_on(void);
int is_num_lock_on(void);
void update_keyboard_leds(void);
void keyboard_toggle_caps_lock(void);
void keyboard_toggle_num_lock(void);

#endif
