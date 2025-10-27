#include "../include/kernel.h"
#include "../include/string.h"
#include "../include/terminal.h"

// Screen buffer to store more lines than visible
static uint16_t screen_buffer[VGA_WIDTH * SCROLL_BUFFER_SIZE];
static size_t buffer_cursor_row = 0;

// External terminal state from kernel.h
extern size_t terminal_row;
extern size_t terminal_column;
extern uint8_t terminal_color;
extern uint16_t* terminal_buffer;

void terminal_initialize(void) {
    terminal_row = 0;
    terminal_column = 0;
    terminal_color = VGA_COLOR_LIGHT_GREY;
    terminal_buffer = (uint16_t*)0xB8000;
    buffer_cursor_row = 0;
    
    // Очищаємо буфер екрану
    for (size_t i = 0; i < VGA_WIDTH * SCROLL_BUFFER_SIZE; i++) {
        screen_buffer[i] = (uint16_t)' ' | (uint16_t)terminal_color << 8;
    }
    
    terminal_clear();
}

void terminal_clear(void) {
    // Очищаємо видиму частину екрану
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            const size_t index = y * VGA_WIDTH + x;
            terminal_buffer[index] = (uint16_t)' ' | (uint16_t)terminal_color << 8;
        }
    }
    
    // Очищаємо буфер екрану
    for (size_t i = 0; i < VGA_WIDTH * SCROLL_BUFFER_SIZE; i++) {
        screen_buffer[i] = (uint16_t)' ' | (uint16_t)terminal_color << 8;
    }
    
    terminal_row = 0;
    terminal_column = 0;
    buffer_cursor_row = 0;
    update_cursor(terminal_row, terminal_column);
}

void terminal_putchar(char c) {
    if (c == '\n') {
        terminal_column = 0;
        terminal_row++;
        terminal_scroll_if_needed();
    } else if (c == '\b') {
        if (terminal_column > 0) {
            terminal_column--;
            terminal_putchar_at_buffer(' ', terminal_color, terminal_column, terminal_row);
        } else if (terminal_row > 0) {
            terminal_row--;
            terminal_column = VGA_WIDTH - 1;
            terminal_putchar_at_buffer(' ', terminal_color, terminal_column, terminal_row);
        }
    } else {
        terminal_putchar_at_buffer(c, terminal_color, terminal_column, terminal_row);
        terminal_column++;
        if (terminal_column >= VGA_WIDTH) {
            terminal_column = 0;
            terminal_row++;
            terminal_scroll_if_needed();
        }
    }
    update_cursor(terminal_row - buffer_cursor_row, terminal_column);
}

void terminal_scroll(int offset) {
    // Конвертуємо offset в size_t для безпечного порівняння
    size_t new_row;
    if (offset < 0 && (size_t)(-offset) > buffer_cursor_row) {
        new_row = 0;
    } else {
        new_row = buffer_cursor_row + offset;
    }
    
    // Перевіряємо верхню межу
    if (new_row > SCROLL_BUFFER_SIZE - VGA_HEIGHT) {
        new_row = SCROLL_BUFFER_SIZE - VGA_HEIGHT;
    }
    
    if (new_row != buffer_cursor_row) {
        buffer_cursor_row = new_row;
        terminal_refresh();
        update_cursor(terminal_row - buffer_cursor_row, terminal_column);
    }
}

void terminal_refresh(void) {
    // Копіюємо видиму частину з буфера екрану в VGA буфер
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            size_t buf_index = (buffer_cursor_row + y) * VGA_WIDTH + x;
            size_t vga_index = y * VGA_WIDTH + x;
            if (buf_index < VGA_WIDTH * SCROLL_BUFFER_SIZE) {
                terminal_buffer[vga_index] = screen_buffer[buf_index];
            } else {
                terminal_buffer[vga_index] = (uint16_t)' ' | (uint16_t)terminal_color << 8;
            }
        }
    }
}

void terminal_putchar_at_buffer(char c, uint8_t color, size_t x, size_t y) {
    if (y >= SCROLL_BUFFER_SIZE) return;
    
    size_t index = y * VGA_WIDTH + x;
    if (index < VGA_WIDTH * SCROLL_BUFFER_SIZE) {
        screen_buffer[index] = (uint16_t)c | (uint16_t)color << 8;
        
        // Оновлюємо VGA буфер, якщо символ у видимій області
        if (y >= buffer_cursor_row && y < buffer_cursor_row + VGA_HEIGHT) {
            size_t vga_index = (y - buffer_cursor_row) * VGA_WIDTH + x;
            terminal_buffer[vga_index] = screen_buffer[index];
        }
    }
}

void terminal_scroll_if_needed(void) {
    if (terminal_row >= SCROLL_BUFFER_SIZE) {
        // Зсуваємо все вгору на один рядок
        memmove(screen_buffer, 
                &screen_buffer[VGA_WIDTH], 
                (SCROLL_BUFFER_SIZE - 1) * VGA_WIDTH * sizeof(uint16_t));
        
        // Очищаємо останній рядок
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            size_t index = (SCROLL_BUFFER_SIZE - 1) * VGA_WIDTH + x;
            screen_buffer[index] = (uint16_t)' ' | (uint16_t)terminal_color << 8;
        }
        
        terminal_row = SCROLL_BUFFER_SIZE - 1;
    }
    
    // Автоматичний скрол для показу нового контенту
    if (terminal_row >= buffer_cursor_row + VGA_HEIGHT) {
        buffer_cursor_row = terminal_row - VGA_HEIGHT + 1;
        terminal_refresh();
    }
}
