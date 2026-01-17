#include "include/kernel.h"
#include "include/keyboard.h"
#include "include/terminal.h"
#include "include/shell.h"
#include "include/memory.h"
#include "include/string.h"
#include "fs/simple_fs.h"

// Terminal state - exposed for shell.c
size_t terminal_row;
size_t terminal_column;
uint8_t terminal_color;
uint16_t* terminal_buffer;

// System memory info
#define HEAP_START ((void*)0x100000)  // Start at 1MB
#define INITIAL_HEAP_SIZE (1024 * 1024)  // 1MB initial heap

// ASCII Logo
#define LOGO_LINES 7
const char* ascii_logo[] = {
    "            __   __  _____    ____    __  __ ",
    "     /\\     \\ \\ / / |_   _|  / __ \\  |  \\/  |",
    "    /  \\     \\ V /    | |   | |  | | | \\  / |",
    "   / /\\ \\     > <     | |   | |  | | | |\\/| |",
    "  / ____ \\   / . \\   _| |_  | |__| | | |  | |",
    " /_/    \\_\\ /_/ \\_\\ |_____|  \\____/  |_|  |_|",
    "                                             "
};

// Спрощена функція для градієнту з використанням VGA кольорів
static uint8_t get_gradient_color(int line, int total_lines) {
    // Простий градієнт між трьома кольорами
    if (line < total_lines / 3) {
        return VGA_COLOR_LIGHT_RED;
    } else if (line < (total_lines * 2) / 3) {
        return VGA_COLOR_LIGHT_MAGENTA;
    } else {
        return VGA_COLOR_LIGHT_BLUE;
    }
}

void terminal_write(const char* data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        if (data[i] == '\n') {
            terminal_column = 0;
            terminal_row++;
            terminal_scroll_if_needed();
        } else if (data[i] == '\b') {
            if (terminal_column > 0) {
                terminal_column--;
                terminal_putchar_at_buffer(' ', terminal_color, terminal_column, terminal_row);
            }
        } else {
            terminal_putchar_at_buffer(data[i], terminal_color, terminal_column, terminal_row);
            terminal_column++;
            if (terminal_column >= VGA_WIDTH) {
                terminal_column = 0;
                terminal_row++;
                terminal_scroll_if_needed();
            }
        }
    }
    terminal_refresh();
}

void terminal_writestring(const char* data) {
    terminal_write(data, strlen(data));
}

void terminal_write_error(const char* data) {
    uint8_t old_color = terminal_color;
    terminal_color = ERROR_COLOR;
    terminal_writestring(data);
    terminal_color = old_color;
    sound_error_beep(); // Add sound feedback for errors
}

void terminal_write_system(const char* data) {
    uint8_t old_color = terminal_color;
    terminal_color = SYSTEM_COLOR;
    terminal_writestring(data);
    terminal_color = old_color;
}

void terminal_write_user(const char* data) {
    uint8_t old_color = terminal_color;
    terminal_color = USER_COLOR;
    terminal_writestring(data);
    terminal_color = old_color;
}

void kernel_main(void) {
    // Initialize memory manager FIRST (before anything that uses malloc)
    memory_initialize(HEAP_START, INITIAL_HEAP_SIZE);
    
    // Initialize hardware
    sound_initialize();
    terminal_initialize();
    terminal_clear();
    
    // Виводимо логотип з градієнтом
    uint8_t old_color = terminal_color;
    for (int i = 0; i < LOGO_LINES; i++) {
        terminal_color = get_gradient_color(i, LOGO_LINES);
        terminal_writestring(ascii_logo[i]);
        terminal_writestring("\n");
    }
    terminal_color = old_color;  // Відновлюємо оригінальний колір
    
    // Ініціалізація файлової системи
    fs_init();
    
    // Ініціалізація клавіатури
    keyboard_initialize();
    
    // Виводимо привітання
    terminal_write("Welcome to Axiom OS!\n", 21);
    terminal_write("Type 'help' for available commands\n", 34);
    terminal_write("\naxiom> ", 7);

    // Головний цикл
    while (1) {
        if (keyboard_get_status()) {
            char c = keyboard_get_char();
            if (c != 0) {
                shell_handle_input(c);
            }
        }
    }
}

