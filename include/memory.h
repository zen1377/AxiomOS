#ifndef MEMORY_H
#define MEMORY_H

#include <stddef.h>
#include <stdint.h>

// Memory block header structure
typedef struct block_header {
    size_t size;                  // Size of the block
    uint8_t is_free;             // 1 if block is free, 0 if used
    struct block_header* next;    // Pointer to next block
} block_header_t;

// Memory management functions
void memory_initialize(void* start, size_t size);
void* malloc(size_t size);
void free(void* ptr);
void* calloc(size_t num, size_t size);
void* realloc(void* ptr, size_t size);

// Memory information
size_t get_total_memory(void);
size_t get_free_memory(void);
void print_memory_stats(void);

#endif
