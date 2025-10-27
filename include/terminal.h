#ifndef TERMINAL_H
#define TERMINAL_H

#include "kernel.h"

// Terminal dimensions
#define VGA_WIDTH 80
#define VGA_HEIGHT 25

// Core terminal functions
void terminal_initialize(void);
void terminal_set_color(uint8_t color);
void terminal_putchar(char c);
void terminal_write(const char* data, size_t size);
void terminal_clear(void);
void terminal_scroll(int offset);
void terminal_refresh(void);
void terminal_putchar_at_buffer(char c, uint8_t color, size_t x, size_t y);
void terminal_scroll_if_needed(void);

// Output functions
void terminal_writestring(const char* data);
void terminal_write_error(const char* data);
void terminal_write_system(const char* data);
void terminal_write_user(const char* data);

// Cursor functions
void update_cursor(int row, int col);

// Terminal state
extern size_t terminal_row;
extern size_t terminal_column;
extern uint8_t terminal_color;
extern uint16_t* terminal_buffer;

#endif
