#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include "../fs/miniext.h"

// Calculate simple checksum
uint32_t calculate_checksum(void* data, size_t size) {
    uint32_t sum = 0;
    uint8_t* ptr = (uint8_t*)data;
    for (size_t i = 0; i < size; i++) {
        sum += ptr[i] * (i + 1);
    }
    return sum;
}

void usage(const char* progname) {
    printf("Usage: %s <image_file> [size_mb]\n", progname);
    printf("  Create a new miniEXT filesystem\n");
    printf("  If size_mb is not specified, uses existing file size\n");
}

int main(int argc, char** argv) {
    if (argc < 2) {
        usage(argv[0]);
        return 1;
    }
    
    const char* image_file = argv[1];
    size_t size_mb = 0;
    
    if (argc >= 3) {
        size_mb = atoi(argv[2]);
    }
    
    int fd = open(image_file, O_RDWR | O_CREAT, 0644);
    if (fd < 0) {
        perror("Cannot open image file");
        return 1;
    }
    
    size_t image_size;
    if (size_mb > 0) {
        // Create new image
        image_size = size_mb * 1024 * 1024;
        if (ftruncate(fd, image_size) < 0) {
            perror("Cannot truncate file");
            close(fd);
            return 1;
        }
        printf("Created %zu MB image\n", size_mb);
    } else {
        // Use existing file
        off_t pos = lseek(fd, 0, SEEK_END);
        image_size = pos;
        printf("Using existing file, size: %zu bytes\n", image_size);
        lseek(fd, 0, SEEK_SET);
    }
    
    size_t total_blocks = image_size / MINIEXT_BLOCK_SIZE;
    printf("Total blocks: %zu\n", total_blocks);
    
    // Allocate buffer for filesystem
    void* fs_buffer = malloc(image_size);
    if (!fs_buffer) {
        printf("Cannot allocate memory for filesystem\n");
        close(fd);
        return 1;
    }
    
    memset(fs_buffer, 0, image_size);
    
    // Format filesystem in memory
    struct miniext_superblock* sb = (struct miniext_superblock*)fs_buffer;
    sb->magic = MINIEXT_MAGIC;
    sb->version = MINIEXT_VERSION;
    sb->total_blocks = total_blocks;
    sb->block_size = MINIEXT_BLOCK_SIZE;
    sb->inode_table_start = 1;
    sb->inode_count = total_blocks / 10; // 10% for inodes
    sb->block_bitmap_start = 2;
    sb->data_block_start = 3;
    sb->journal_start = 4;
    sb->journal_blocks = 16;
    
    // Calculate bitmap size
    size_t bitmap_blocks = (total_blocks + MINIEXT_BLOCK_SIZE * 8 - 1) / (MINIEXT_BLOCK_SIZE * 8);
    uint8_t* bitmap = (uint8_t*)((char*)fs_buffer + sb->block_bitmap_start * MINIEXT_BLOCK_SIZE);
    
    // Mark blocks 0-3 as used (superblock, etc)
    for (uint32_t i = 0; i < 4; i++) {
        bitmap[i / 8] |= (1 << (i % 8));
    }
    
    // Initialize inode table
    struct miniext_inode* inode_table = (struct miniext_inode*)((char*)fs_buffer + sb->inode_table_start * MINIEXT_BLOCK_SIZE);
    
    // Clear inode table
    memset(inode_table, 0, sb->inode_count * sizeof(struct miniext_inode));
    
    // Create root directory inode (ino = 1)
    struct miniext_inode* root_inode = &inode_table[1];
    root_inode->mode = MINIEXT_MODE_DIR | 0755;
    root_inode->uid = 0;
    root_inode->gid = 0;
    root_inode->size = MINIEXT_BLOCK_SIZE;
    root_inode->nlinks = 2;
    
    // Allocate first data block for root directory
    uint32_t root_block = 4 + bitmap_blocks; // After journal
    root_inode->direct[0] = root_block;
    bitmap[root_block / 8] |= (1 << (root_block % 8));
    
    // Initialize root directory entries
    struct miniext_dirent* root_dir = (struct miniext_dirent*)((char*)fs_buffer + root_block * MINIEXT_BLOCK_SIZE);
    
    // "." entry
    root_dir[0].ino = 1;
    root_dir[0].rec_len = MINIEXT_DIRENT_FIXED_SIZE;
    root_dir[0].name_len = 1;
    root_dir[0].file_type = MINIEXT_FT_DIR;
    root_dir[0].name[0] = '.';
    root_dir[0].name[1] = '\0';
    
    // ".." entry  
    root_dir[1].ino = 1;
    root_dir[1].rec_len = MINIEXT_DIRENT_FIXED_SIZE;
    root_dir[1].name_len = 2;
    root_dir[1].file_type = MINIEXT_FT_DIR;
    root_dir[1].name[0] = '.';
    root_dir[1].name[1] = '.';
    root_dir[1].name[2] = '\0';
    
    // Calculate checksum
    sb->checksum = calculate_checksum(sb, MINIEXT_BLOCK_SIZE - 4);
    
    // Write filesystem to disk
    printf("Writing filesystem to disk...\n");
    
    size_t written = 0;
    const uint8_t* ptr = (const uint8_t*)fs_buffer;
    
    while (written < image_size) {
        size_t to_write = image_size - written;
        if (to_write > 8192) to_write = 8192;
        
        ssize_t ret = write(fd, ptr + written, to_write);
        if (ret < 0) {
            perror("Write failed");
            close(fd);
            free(fs_buffer);
            return 1;
        }
        written += ret;
    }
    
    close(fd);
    free(fs_buffer);
    
    printf("miniEXT filesystem created successfully!\n");
    printf("  Total blocks: %zu\n", total_blocks);
    printf("  Inode count: %u\n", sb->inode_count);
    printf("  Journal blocks: %u\n", sb->journal_blocks);
    
    return 0;
}

