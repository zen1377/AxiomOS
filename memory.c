#include "include/memory.h"
#include "include/kernel.h"
#include "include/string.h"

static block_header_t* heap_start = NULL;
static size_t total_memory_size = 0;

void memory_initialize(void* start, size_t size) {
    heap_start = (block_header_t*)start;
    heap_start->size = size - sizeof(block_header_t);
    heap_start->is_free = 1;
    heap_start->next = NULL;
    total_memory_size = size;
}

static block_header_t* find_free_block(block_header_t** last, size_t size) {
    block_header_t* current = heap_start;
    while (current && !(current->is_free && current->size >= size)) {
        *last = current;
        current = current->next;
    }
    return current;
}

static block_header_t* request_space(block_header_t* last, size_t size) {
    block_header_t* block = last->next = (block_header_t*)((char*)last + last->size + sizeof(block_header_t));
    block->size = size;
    block->is_free = 0;
    block->next = NULL;
    return block;
}

void* malloc(size_t size) {
    block_header_t* block;
    
    // No heap initialized
    if (heap_start == NULL) {
        return NULL;
    }

    if (size == 0) {
        return NULL;
    }

    // Align size to 8 bytes
    size = (size + 7) & ~7;

    block_header_t* last = heap_start;
    block = find_free_block(&last, size);

    if (block) {
        // Split block if too large
        if ((block->size - size) >= (sizeof(block_header_t) + 8)) {
            block_header_t* new_block = (block_header_t*)((char*)block + sizeof(block_header_t) + size);
            new_block->size = block->size - size - sizeof(block_header_t);
            new_block->is_free = 1;
            new_block->next = block->next;
            
            block->size = size;
            block->next = new_block;
        }
        block->is_free = 0;
    } else {
        // No free block found
        block = request_space(last, size);
        if (!block) {
            return NULL;
        }
    }

    return (void*)(block + 1);
}

void free(void* ptr) {
    if (!ptr) {
        return;
    }

    block_header_t* header = ((block_header_t*)ptr) - 1;
    header->is_free = 1;

    // Coalesce with next block if it's free
    if (header->next && header->next->is_free) {
        header->size += sizeof(block_header_t) + header->next->size;
        header->next = header->next->next;
    }
}

void* calloc(size_t num, size_t size) {
    size_t total = num * size;
    void* block = malloc(total);
    if (block) {
        memset(block, 0, total);
    }
    return block;
}

void* realloc(void* ptr, size_t size) {
    if (!ptr) {
        return malloc(size);
    }

    block_header_t* header = ((block_header_t*)ptr) - 1;
    if (header->size >= size) {
        return ptr;
    }

    void* new_ptr = malloc(size);
    if (new_ptr) {
        memcpy(new_ptr, ptr, header->size);
        free(ptr);
    }
    return new_ptr;
}

size_t get_total_memory(void) {
    return total_memory_size;
}

size_t get_free_memory(void) {
    size_t free_mem = 0;
    block_header_t* current = heap_start;
    
    while (current) {
        if (current->is_free) {
            free_mem += current->size;
        }
        current = current->next;
    }
    
    return free_mem;
}

void print_memory_stats(void) {
    size_t total = get_total_memory();
    size_t free = get_free_memory();
    size_t used = total - free;
    
    // Convert to KB for display
    total /= 1024;
    free /= 1024;
    used /= 1024;
    
    terminal_writestring("\nMemory Statistics:\n");
    terminal_writestring("  Total: ");
    // TODO: Add integer to string conversion and print numbers
    terminal_writestring(" KB\n");
    terminal_writestring("  Used:  ");
    terminal_writestring(" KB\n");
    terminal_writestring("  Free:  ");
    terminal_writestring(" KB\n");
}
