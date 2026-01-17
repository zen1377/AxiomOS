#ifndef TOOLS_TYPES_H
#define TOOLS_TYPES_H

// Integer types (without stdint.h)
typedef unsigned char      uint8_t;
typedef unsigned short     uint16_t;
typedef unsigned int       uint32_t;
typedef unsigned long long uint64_t;

typedef signed char        int8_t;
typedef signed short       int16_t;
typedef signed int         int32_t;
typedef signed long long   int64_t;

// Common types
typedef unsigned long      size_t;
typedef signed long        ssize_t;
typedef signed long        off_t;
typedef unsigned long      uintptr_t;
typedef signed long        intptr_t;

// Useful constants
#define NULL ((void*)0)
#define EOF (-1)

#endif // TOOLS_TYPES_H
