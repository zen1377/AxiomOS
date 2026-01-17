#include "types.h"
#include "syscalls.h"
#include "stdio_custom.h"
#include "../fs/miniext.h"
#include "../include/string.h"

// Calculate simple checksum (for userspace)
uint32_t calculate_checksum(void* data, size_t size) {
    uint32_t sum = 0;
    uint8_t* ptr = (uint8_t*)data;
    for (size_t i = 0; i < size; i++) {
        sum += ptr[i] * (i + 1);
    }
    return sum;
}

// Simple malloc/free implementation for userspace tools
static void* simple_malloc(size_t size) {
    // Use system malloc for now, but could be replaced with custom allocator
    extern void* malloc(size_t);
    return malloc(size);
}

static void simple_free(void* ptr) {
    extern void free(void*);
    free(ptr);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        my_printf("Usage: %s <image_file>\n", argc > 0 ? argv[0] : "fsck_miniext");
        exit(1);
    }
    
    const char* image_file = argv[1];
    
    int fd = open(image_file, O_RDONLY);
    if (fd < 0) {
        my_printf("Error: Cannot open image file %s\n", image_file);
        exit(1);
    }
    
    // Read first block (superblock)
    struct miniext_superblock sb;
    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        my_printf("Error: Cannot read superblock\n");
        close(fd);
        exit(1);
    }
    
    my_printf("miniEXT Filesystem Check\n");
    my_printf("=======================\n\n");
    
    // Check magic
    if (sb.magic != MINIEXT_MAGIC) {
        my_printf("[ERROR] Invalid magic number: 0x%X (expected 0x%X)\n", 
               sb.magic, MINIEXT_MAGIC);
        close(fd);
        exit(1);
    }
    
    my_printf("[OK] Magic number: 0x%X\n", sb.magic);
    my_printf("[OK] Version: %u\n", sb.version);
    my_printf("[OK] Total blocks: %u\n", sb.total_blocks);
    my_printf("[OK] Block size: %u\n", sb.block_size);
    my_printf("[OK] Inode count: %u\n", sb.inode_count);
    my_printf("[OK] Inode table start: %u\n", sb.inode_table_start);
    my_printf("[OK] Block bitmap start: %u\n", sb.block_bitmap_start);
    my_printf("[OK] Data block start: %u\n", sb.data_block_start);
    my_printf("[OK] Journal start: %u\n", sb.journal_start);
    my_printf("[OK] Journal blocks: %u\n", sb.journal_blocks);
    
    // Check checksum
    uint32_t stored_checksum = sb.checksum;
    sb.checksum = 0;
    uint32_t calculated_checksum = calculate_checksum(&sb, MINIEXT_BLOCK_SIZE);
    
    if (stored_checksum != calculated_checksum) {
        my_printf("[ERROR] Checksum mismatch: stored=0x%X, calculated=0x%X\n",
               stored_checksum, calculated_checksum);
        close(fd);
        exit(1);
    }
    
    my_printf("[OK] Checksum: 0x%X\n", stored_checksum);
    
    // Allocate buffer for full image
    size_t image_size = (size_t)sb.total_blocks * MINIEXT_BLOCK_SIZE;
    void* image_buffer = simple_malloc(image_size);
    if (!image_buffer) {
        my_printf("Error: Cannot allocate memory for filesystem\n");
        close(fd);
        exit(1);
    }
    
    // Read entire filesystem
    lseek(fd, 0, SEEK_SET);
    ssize_t bytes_read = read(fd, image_buffer, image_size);
    if (bytes_read != (ssize_t)image_size) {
        my_printf("Error: Cannot read full filesystem\n");
        simple_free(image_buffer);
        close(fd);
        exit(1);
    }
    close(fd);
    
    // Check bitmap
    uint8_t* bitmap = (uint8_t*)((char*)image_buffer + sb.block_bitmap_start * MINIEXT_BLOCK_SIZE);
    uint32_t allocated_blocks = 0;
    
    for (uint32_t i = 0; i < sb.total_blocks; i++) {
        size_t byte_idx = i / 8;
        size_t bit_idx = i % 8;
        if (bitmap[byte_idx] & (1 << bit_idx)) {
            allocated_blocks++;
        }
    }
    
    my_printf("\n[OK] Allocated blocks in bitmap: %u\n", allocated_blocks);
    
    // Check inode table
    struct miniext_inode* inode_table = (struct miniext_inode*)((char*)image_buffer + sb.inode_table_start * MINIEXT_BLOCK_SIZE);
    uint32_t used_inodes = 0;
    
    for (uint32_t i = 0; i < sb.inode_count; i++) {
        if (inode_table[i].mode != 0) {
            used_inodes++;
        }
    }
    
    my_printf("[OK] Used inodes: %u\n", used_inodes);
    
    // Check root inode
    if (inode_table[1].mode & MINIEXT_MODE_DIR) {
        my_printf("[OK] Root directory inode is valid\n");
    } else {
        my_printf("[ERROR] Root directory inode is invalid\n");
        simple_free(image_buffer);
        exit(1);
    }
    
    my_printf("\nFilesystem check completed successfully!\n");
    
    simple_free(image_buffer);
    return 0;
}

