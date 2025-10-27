#include "include/string.h"
#include <stdarg.h>

// Статична змінна для збереження стану між викликами
static char* strtok_state = NULL;

size_t strlen(const char* str) {
    size_t len = 0;
    while (str[len]) len++;
    return len;
}

char* strcpy(char* dest, const char* src) {
    char* tmp = dest;
    while ((*dest++ = *src++) != '\0');
    return tmp;
}

char* strncpy(char* dest, const char* src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i] != '\0'; i++)
        dest[i] = src[i];
    for (; i < n; i++)
        dest[i] = '\0';
    return dest;
}

int strcmp(const char* s1, const char* s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char*)s1 - *(unsigned char*)s2;
}

int strncmp(const char* s1, const char* s2, size_t n) {
    while (n && *s1 && (*s1 == *s2)) {
        ++s1;
        ++s2;
        --n;
    }
    if (n == 0) return 0;
    return *(unsigned char*)s1 - *(unsigned char*)s2;
}

char* trim(char* str) {
    // Skip leading whitespace
    while (*str == ' ' || *str == '\t') str++;
    
    // If string is empty after trim
    if (*str == 0) return str;
    
    // Find end of string
    char* end = str + strlen(str) - 1;
    // Trim trailing whitespace
    while (end > str && (*end == ' ' || *end == '\t')) end--;
    *(end + 1) = 0;
    
    return str;
}

void* memset(void* s, int c, size_t n) {
    unsigned char* p = s;
    while (n--) *p++ = (unsigned char)c;
    return s;
}

void* memcpy(void* dest, const void* src, size_t n) {
    unsigned char* d = dest;
    const unsigned char* s = src;
    while (n--) *d++ = *s++;
    return dest;
}

void* memmove(void* dest, const void* src, size_t n) {
    unsigned char* d = dest;
    const unsigned char* s = src;
    
    if (d < s) {
        // Copy forwards
        while (n--) {
            *d++ = *s++;
        }
    } else if (d > s) {
        // Copy backwards to handle overlapping regions
        d += n;
        s += n;
        while (n--) {
            *--d = *--s;
        }
    }
    
    return dest;
}

// Simple sscanf implementation for our calculator needs
int sscanf(const char* str, const char* format, ...) {
    va_list args;
    va_start(args, format);
    
    int count = 0;
    int* num1 = va_arg(args, int*);
    char* op = va_arg(args, char*);
    int* num2 = va_arg(args, int*);
    
    // Skip leading whitespace
    while (*str == ' ') str++;
    
    // Parse first number
    *num1 = 0;
    if (*str < '0' || *str > '9') {
        va_end(args);
        return 0;
    }
    while (*str >= '0' && *str <= '9') {
        *num1 = *num1 * 10 + (*str - '0');
        str++;
    }
    count++;
    
    // Skip whitespace and get operator
    while (*str == ' ') str++;
    *op = *str++;
    if (*op == '+' || *op == '-' || *op == '*' || *op == '/' || *op == '^') {
        count++;
    } else {
        va_end(args);
        return count;
    }
    
    // Skip whitespace and parse second number
    while (*str == ' ') str++;
    *num2 = 0;
    if (*str < '0' || *str > '9') {
        va_end(args);
        return count;
    }
    while (*str >= '0' && *str <= '9') {
        *num2 = *num2 * 10 + (*str - '0');
        str++;
    }
    count++;
    
    va_end(args);
    return count;
}

void int_to_str(int num, char* str) {
    int i = 0;
    int is_negative = 0;
    
    if (num == 0) {
        str[i++] = '0';
        str[i] = '\0';
        return;
    }
    
    if (num < 0) {
        is_negative = 1;
        num = -num;
    }
    
    while (num != 0) {
        str[i++] = '0' + (num % 10);
        num = num / 10;
    }
    
    if (is_negative) {
        str[i++] = '-';
    }
    
    str[i] = '\0';
    
    // Reverse the string
    int j;
    for (j = 0; j < i / 2; j++) {
        char temp = str[j];
        str[j] = str[i - j - 1];
        str[i - j - 1] = temp;
    }
}

int snprintf(char* str, size_t size, const char* format, ...) {
    va_list args;
    va_start(args, format);
    
    size_t written = 0;
    
    while (*format && written < size - 1) {
        if (*format == '%') {
            format++;
            if (*format == 's') {
                char* s = va_arg(args, char*);
                while (*s && written < size - 1) {
                    str[written++] = *s++;
                }
            } else if (*format == 'd') {
                int num = va_arg(args, int);
                char num_str[32];
                int_to_str(num, num_str);
                char* s = num_str;
                while (*s && written < size - 1) {
                    str[written++] = *s++;
                }
            }
            format++;
        } else {
            str[written++] = *format++;
        }
    }
    
    str[written] = '\0';
    va_end(args);
    return written;
}

char* strsep(char** stringp, const char* delim) {
    char* start = *stringp;
    char* p;

    if (!start)
        return NULL;

    p = start;
    while (*p) {
        char* q = (char*)delim;
        while (*q) {
            if (*p == *q) {
                *p = '\0';
                *stringp = p + 1;
                return start;
            }
            q++;
        }
        p++;
    }
    
    *stringp = NULL;
    return start;
}

char* strrchr(const char* str, int c) {
    const char* last = NULL;
    
    while (*str) {
        if (*str == (char)c) {
            last = str;
        }
        str++;
    }
    
    return (char*)last;
}

char* strchr(const char* str, int ch) {
    while (*str != '\0') {
        if (*str == (char)ch) {
            return (char*)str;
        }
        str++;
    }
    if (ch == '\0') {
        return (char*)str;
    }
    return NULL;
}

char* strtok(char* str, const char* delim) {
    // Якщо передано NULL, використовуємо попередній стан
    if (str == NULL) {
        str = strtok_state;
        if (str == NULL) return NULL;
    }
    
    // Пропускаємо початкові роздільники
    while (*str && strchr(delim, *str)) {
        str++;
    }
    
    if (*str == '\0') {
        strtok_state = NULL;
        return NULL;
    }
    
    // Знаходимо кінець поточного токена
    char* token = str;
    while (*str && !strchr(delim, *str)) {
        str++;
    }
    
    // Якщо досягли кінця рядка
    if (*str == '\0') {
        strtok_state = NULL;
    } else {
        // Замінюємо роздільник на нульовий символ
        *str = '\0';
        strtok_state = str + 1;
    }
    
    return token;
}
