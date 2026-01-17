#include "stdio_custom.h"
#include "syscalls.h"
#include <stdarg.h>

// Write character to stdout
void my_putchar(char c) {
    write(STDOUT_FILENO, &c, 1);
}

// Write string to stdout
void my_puts(const char* str) {
    if (!str) return;
    while (*str) {
        write(STDOUT_FILENO, str, 1);
        str++;
    }
    write(STDOUT_FILENO, "\n", 1);
}

// Convert unsigned integer to string with given base
void my_uint_to_str(unsigned int num, char* str, int base) {
    const char* digits = "0123456789abcdef";
    char buffer[32];
    int i = 0;
    
    if (num == 0) {
        str[0] = '0';
        str[1] = '\0';
        return;
    }
    
    while (num > 0) {
        buffer[i++] = digits[num % base];
        num /= base;
    }
    
    int j = 0;
    while (i > 0) {
        str[j++] = buffer[--i];
    }
    str[j] = '\0';
}

// Convert signed integer to string with given base
void my_int_to_str(int num, char* str, int base) {
    if (num < 0 && base == 10) {
        str[0] = '-';
        my_uint_to_str(-num, str + 1, base);
    } else {
        my_uint_to_str(num, str, base);
    }
}

// Minimal printf implementation
void my_printf(const char* fmt, ...) {
    if (!fmt) return;
    
    va_list args;
    va_start(args, fmt);
    
    while (*fmt) {
        if (*fmt == '%' && *(fmt + 1)) {
            fmt++;
            switch (*fmt) {
                case 'd': {
                    int val = va_arg(args, int);
                    char buffer[32];
                    my_int_to_str(val, buffer, 10);
                    const char* p = buffer;
                    while (*p) {
                        write(STDOUT_FILENO, p, 1);
                        p++;
                    }
                    break;
                }
                case 'u': {
                    unsigned int val = va_arg(args, unsigned int);
                    char buffer[32];
                    my_uint_to_str(val, buffer, 10);
                    const char* p = buffer;
                    while (*p) {
                        write(STDOUT_FILENO, p, 1);
                        p++;
                    }
                    break;
                }
                case 'x': {
                    unsigned int val = va_arg(args, unsigned int);
                    char buffer[32];
                    my_uint_to_str(val, buffer, 16);
                    const char* p = buffer;
                    while (*p) {
                        write(STDOUT_FILENO, p, 1);
                        p++;
                    }
                    break;
                }
                case 'X': {
                    unsigned int val = va_arg(args, unsigned int);
                    char buffer[32];
                    my_uint_to_str(val, buffer, 16);
                    const char* p = buffer;
                    while (*p) {
                        char c = *p;
                        if (c >= 'a' && c <= 'f') {
                            c = c - 'a' + 'A';
                        }
                        write(STDOUT_FILENO, &c, 1);
                        p++;
                    }
                    break;
                }
                case 's': {
                    const char* str = va_arg(args, const char*);
                    if (str) {
                        while (*str) {
                            write(STDOUT_FILENO, str, 1);
                            str++;
                        }
                    }
                    break;
                }
                case 'c': {
                    char c = (char)va_arg(args, int);
                    write(STDOUT_FILENO, &c, 1);
                    break;
                }
                case '%': {
                    write(STDOUT_FILENO, "%", 1);
                    break;
                }
                default:
                    write(STDOUT_FILENO, "%", 1);
                    write(STDOUT_FILENO, fmt, 1);
                    break;
            }
        } else if (*fmt == '\\' && *(fmt + 1) == 'n') {
            write(STDOUT_FILENO, "\n", 1);
            fmt++;
        } else {
            write(STDOUT_FILENO, fmt, 1);
        }
        fmt++;
    }
    
    va_end(args);
}

// Read character from stdin
int my_getchar(void) {
    unsigned char c;
    ssize_t ret = read(STDIN_FILENO, &c, 1);
    return (ret > 0) ? c : EOF;
}

// Read line from stdin
char* my_gets(char* str, size_t size) {
    if (!str || size == 0) return NULL;
    
    size_t i = 0;
    while (i < size - 1) {
        int c = my_getchar();
        if (c == EOF || c == '\n') {
            break;
        }
        str[i++] = (char)c;
    }
    str[i] = '\0';
    return str;
}
