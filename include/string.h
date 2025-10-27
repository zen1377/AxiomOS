#ifndef STRING_H
#define STRING_H

#include <stddef.h>

// Базові функції для роботи з рядками
size_t strlen(const char* str);
void* memset(void* dest, int val, size_t count);
void* memcpy(void* dest, const void* src, size_t count);
void* memmove(void* dest, const void* src, size_t count);
int memcmp(const void* ptr1, const void* ptr2, size_t count);
char* strcpy(char* dest, const char* src);
char* strncpy(char* dest, const char* src, size_t count);
char* strcat(char* dest, const char* src);
int strcmp(const char* str1, const char* str2);
int strncmp(const char* str1, const char* str2, size_t count);
char* strchr(const char* str, int ch);
char* strtok(char* str, const char* delim);

// Функції для роботи з числами
void int_to_str(int num, char* str);
void uint_to_str(unsigned int num, char* str);
void hex_to_str(unsigned int num, char* str);

char* trim(char* str);
int sscanf(const char* str, const char* format, ...);
int snprintf(char* str, size_t size, const char* format, ...);
char* strsep(char** stringp, const char* delim);
char* strrchr(const char* str, int c);

#endif
