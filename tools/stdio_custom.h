#ifndef TOOLS_STDIO_CUSTOM_H
#define TOOLS_STDIO_CUSTOM_H

#include "types.h"

// Custom I/O functions (without stdio.h)
void my_putchar(char c);
void my_puts(const char* str);
void my_printf(const char* fmt, ...);

int my_getchar(void);
char* my_gets(char* str, size_t size);

// Helper for number to string conversion
void my_int_to_str(int num, char* str, int base);
void my_uint_to_str(unsigned int num, char* str, int base);

#endif // TOOLS_STDIO_CUSTOM_H
