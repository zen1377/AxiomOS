#ifndef KERNEL_H
#define KERNEL_H

#include <stddef.h>
#include <stdint.h>
#include "sound.h"
#include "disk.h"

// VGA text mode constants
#define VGA_WIDTH 80   // Standard VGA width
#define VGA_HEIGHT 25  // Standard VGA height
#define VGA_BUFFER 0xB8000

// Scroll buffer settings
#define SCROLL_BUFFER_SIZE (VGA_HEIGHT * 4)  // Буфер для скролу на 4 екрани
#define VISIBLE_START_LINE 0                  // Поточний рядок з якого починається відображення

// Input buffer settings
#define INPUT_BUFFER_SIZE 256

// VGA colors
#define VGA_COLOR_BLACK 0
#define VGA_COLOR_BLUE 1
#define VGA_COLOR_GREEN 2
#define VGA_COLOR_CYAN 3
#define VGA_COLOR_RED 4
#define VGA_COLOR_MAGENTA 5
#define VGA_COLOR_BROWN 6
#define VGA_COLOR_LIGHT_GREY 7
#define VGA_COLOR_DARK_GREY 8
#define VGA_COLOR_LIGHT_BLUE 9
#define VGA_COLOR_LIGHT_GREEN 10
#define VGA_COLOR_LIGHT_CYAN 11
#define VGA_COLOR_LIGHT_RED 12
#define VGA_COLOR_LIGHT_MAGENTA 13
#define VGA_COLOR_LIGHT_BROWN 14
#define VGA_COLOR_WHITE 15

// Custom color combinations
#define ERROR_COLOR (VGA_COLOR_RED | (VGA_COLOR_BLACK << 4))
#define SYSTEM_COLOR (VGA_COLOR_LIGHT_GREY | (VGA_COLOR_BLACK << 4))
#define USER_COLOR (VGA_COLOR_WHITE | (VGA_COLOR_BLACK << 4))

// Terminal state
extern size_t terminal_row;
extern size_t terminal_column;
extern uint8_t terminal_color;
extern uint16_t* terminal_buffer;

// Terminal functions
void terminal_initialize(void);
void terminal_set_color(uint8_t color);
void terminal_writestring(const char* data);
void terminal_write_error(const char* data);
void terminal_write_system(const char* data);
void terminal_write_user(const char* data);
void terminal_put_entry_at(char c, uint8_t color, size_t x, size_t y);
void terminal_put_char(char c);
void terminal_write(const char* data, size_t size);

// Mouse functions
void mouse_initialize(void);
int mouse_handler(void);
void mouse_get_state(int32_t* x, int32_t* y, uint8_t* buttons);
int mouse_get_scroll_offset(void);
void mouse_reset_scroll(void);

void kernel_main(void);

#endif
