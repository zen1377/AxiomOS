#include "miniext.h"
#include "../include/string.h"
#include "../include/memory.h"
#include "../include/io.h"

// Filesystem state
static struct miniext_superblock* sb = NULL;
static uint8_t* block_bitmap = NULL;
static struct miniext_inode* inode_table = NULL;
static void* data_blocks = NULL;
static void* fs_buffer = NULL;
static size_t fs_buffer_size = 0;
static int mounted = 0;

// File descriptor table
#define MAX_FDS 32
static struct {
    uint32_t ino;
    size_t offset;
    int flags;
} fd_table[MAX_FDS];
static int num_fds = 0;

// Read a block from disk
static void read_block(uint32_t block_no, void* buffer) {
    // Read sectors for this block
    size_t sectors_per_block = MINIEXT_BLOCK_SIZE / 512;
    uint8_t* dst = (uint8_t*)buffer;
    
    for (size_t i = 0; i < sectors_per_block; i++) {
        disk_read_sector(block_no * sectors_per_block + i, dst);
        dst += 512;
    }
}

// Write a block to disk
static void write_block(uint32_t block_no, const void* buffer) {
    // Write sectors for this block
    size_t sectors_per_block = MINIEXT_BLOCK_SIZE / 512;
    const uint8_t* src = (const uint8_t*)buffer;
    
    for (size_t i = 0; i < sectors_per_block; i++) {
        disk_write_sector(block_no * sectors_per_block + i, (uint8_t*)(src + i * 512));
    }
}

// Calculate simple checksum
uint32_t calculate_checksum(void* data, size_t size) {
    uint32_t sum = 0;
    uint8_t* ptr = (uint8_t*)data;
    for (size_t i = 0; i < size; i++) {
        sum += ptr[i] * (i + 1);
    }
    return sum;
}

// Find inode by path
static uint32_t find_inode(const char* path) {
    if (!mounted) return 0;
    
    // Start from root inode
    uint32_t current_ino = 1;
    
    if (!path || strcmp(path, "/") == 0) {
        return current_ino;
    }
    
    const char* p = path;
    if (*p == '/') p++;
    
    char component[256] __attribute__((unused));
    int i = 0;
    
    while (*p) {
        if (*p == '/') {
            component[i] = '\0';
            // Look up component in current inode's directory
            uint32_t found_ino = 0;
            // TODO: Implement directory lookup
            if (!found_ino) return 0;
            current_ino = found_ino;
            i = 0;
            p++;
        } else {
            if (i < 255) component[i++] = *p;
            p++;
        }
    }
    
    if (i > 0) {
        component[i] = '\0';
        // TODO: Final lookup
    }
    
    return current_ino;
}

// Mount filesystem
int miniext_mount(void* disk_buffer, size_t disk_size) {
    if (mounted) return -1;
    
    fs_buffer = disk_buffer;
    fs_buffer_size = disk_size;
    
    // Read superblock (always at block 0)
    read_block(0, disk_buffer);
    sb = (struct miniext_superblock*)disk_buffer;
    
    // Verify magic
    if (sb->magic != MINIEXT_MAGIC) {
        return -1;
    }
    
    // Calculate bitmap and inode table locations (use virtual addresses)
    block_bitmap = (uint8_t*)((char*)disk_buffer + (sb->block_bitmap_start * MINIEXT_BLOCK_SIZE));
    inode_table = (struct miniext_inode*)((char*)disk_buffer + (sb->inode_table_start * MINIEXT_BLOCK_SIZE));
    data_blocks = (void*)((char*)disk_buffer + (sb->data_block_start * MINIEXT_BLOCK_SIZE));
    
    mounted = 1;
    return 0;
}

// Unmount filesystem
int miniext_unmount(void) {
    if (!mounted) return -1;
    mounted = 0;
    sb = NULL;
    block_bitmap = NULL;
    inode_table = NULL;
    data_blocks = NULL;
    return 0;
}

// Format filesystem
int miniext_format(size_t total_blocks) {
    if (!fs_buffer || fs_buffer_size < total_blocks * MINIEXT_BLOCK_SIZE) {
        return -1;
    }
    
    // Initialize superblock
    sb = (struct miniext_superblock*)fs_buffer;
    memset(sb, 0, MINIEXT_BLOCK_SIZE);
    
    sb->magic = MINIEXT_MAGIC;
    sb->version = MINIEXT_VERSION;
    sb->total_blocks = total_blocks;
    sb->block_size = MINIEXT_BLOCK_SIZE;
    sb->inode_table_start = 1;
    sb->inode_count = (total_blocks / 10); // 10% inodes
    sb->block_bitmap_start = 2;
    sb->data_block_start = 3;
    sb->journal_start = 4;
    sb->journal_blocks = 16; // 16 blocks for journal
    
    // Create root directory inode
    inode_table = (struct miniext_inode*)((char*)fs_buffer + (sb->inode_table_start * MINIEXT_BLOCK_SIZE));
    memset(inode_table, 0, sizeof(struct miniext_inode) * sb->inode_count);
    
    // Root inode (ino = 1)
    inode_table[1].mode = MINIEXT_MODE_DIR | 0755;
    inode_table[1].uid = 0;
    inode_table[1].gid = 0;
    inode_table[1].size = MINIEXT_BLOCK_SIZE;
    inode_table[1].nlinks = 2;
    inode_table[1].direct[0] = allocate_block();
    
    // Initialize bitmap
    block_bitmap = (uint8_t*)fs_buffer + (sb->block_bitmap_start * MINIEXT_BLOCK_SIZE);
    memset(block_bitmap, 0, MINIEXT_BLOCK_SIZE);
    
    // Write superblock
    write_block(0, sb);
    
    return 0;
}

// Allocate a new block
int allocate_block(void) {
    if (!mounted || !block_bitmap) return 0;
    
    for (uint32_t i = 1; i < sb->total_blocks; i++) {
        size_t byte_idx = i / 8;
        size_t bit_idx = i % 8;
        if (!(block_bitmap[byte_idx] & (1 << bit_idx))) {
            block_bitmap[byte_idx] |= (1 << bit_idx);
            return i;
        }
    }
    return 0;
}

// Free a block
void free_block(uint32_t block) {
    if (!mounted || !block_bitmap || block == 0) return;
    
    size_t byte_idx = block / 8;
    size_t bit_idx = block % 8;
    block_bitmap[byte_idx] &= ~(1 << bit_idx);
}

// Journal replay
int journal_replay(void) {
    // Simplified: no journal support for now
    return 0;
}

// Journaled write
int journaled_write_blocks(uint32_t* target_blocks, void* data, size_t nblocks) {
    // Simplified: write directly without journal
    for (size_t i = 0; i < nblocks; i++) {
        write_block(target_blocks[i], (char*)data + i * MINIEXT_BLOCK_SIZE);
    }
    return 0;
}

// Open file
int miniext_open(const char* path, int flags) {
    if (!mounted) return -1;
    
    uint32_t ino = find_inode(path);
    if (!ino) return -1;
    
    // Find free fd
    for (int i = 0; i < MAX_FDS; i++) {
        if (fd_table[i].ino == 0) {
            fd_table[i].ino = ino;
            fd_table[i].offset = 0;
            fd_table[i].flags = flags;
            num_fds++;
            return i;
        }
    }
    
    return -1;
}

// Close file
int miniext_close(int fd) {
    if (fd < 0 || fd >= MAX_FDS || fd_table[fd].ino == 0) {
        return -1;
    }
    
    fd_table[fd].ino = 0;
    num_fds--;
    return 0;
}

// Read from file
ssize_t miniext_read(int fd, void* buf, size_t count) {
    if (fd < 0 || fd >= MAX_FDS || fd_table[fd].ino == 0 || !mounted) {
        return -1;
    }
    
    struct miniext_inode* inode = &inode_table[fd_table[fd].ino];
    size_t offset = fd_table[fd].offset;
    
    if (offset >= inode->size) return 0;
    
    size_t to_read = count;
    if (offset + to_read > inode->size) {
        to_read = inode->size - offset;
    }
    
    // Read from direct blocks
    uint32_t block_idx = offset / MINIEXT_BLOCK_SIZE;
    uint32_t block_offset = offset % MINIEXT_BLOCK_SIZE;
    
    if (block_idx < 12) {
        uint32_t block = inode->direct[block_idx];
        if (block == 0) return 0;
        
        void* block_data = (void*)((char*)fs_buffer + block * MINIEXT_BLOCK_SIZE);
        size_t bytes_in_block = MINIEXT_BLOCK_SIZE - block_offset;
        if (bytes_in_block > to_read) bytes_in_block = to_read;
        
        memcpy(buf, (char*)block_data + block_offset, bytes_in_block);
        fd_table[fd].offset += bytes_in_block;
        return bytes_in_block;
    }
    
    return 0;
}

// Write to file
ssize_t miniext_write(int fd, const void* buf, size_t count) {
    if (fd < 0 || fd >= MAX_FDS || fd_table[fd].ino == 0 || !mounted) {
        return -1;
    }
    
    struct miniext_inode* inode = &inode_table[fd_table[fd].ino];
    size_t offset = fd_table[fd].offset;
    
    // Calculate needed blocks
    size_t end_offset = offset + count;
    uint32_t start_block = offset / MINIEXT_BLOCK_SIZE;
    uint32_t end_block = (end_offset - 1) / MINIEXT_BLOCK_SIZE;
    
    // Allocate blocks if needed
    for (uint32_t i = start_block; i <= end_block && i < 12; i++) {
        if (inode->direct[i] == 0) {
            inode->direct[i] = allocate_block();
            if (inode->direct[i] == 0) return -1;
        }
    }
    
    // Write data
    size_t written = 0;
    size_t remain = count;
    uint8_t* src = (uint8_t*)buf;
    
    while (written < count && start_block <= end_block && start_block < 12) {
        uint32_t block = inode->direct[start_block];
        uint32_t block_offset = offset % MINIEXT_BLOCK_SIZE;
        
        void* block_data = (void*)((char*)fs_buffer + block * MINIEXT_BLOCK_SIZE);
        size_t to_write = MINIEXT_BLOCK_SIZE - block_offset;
        if (to_write > remain) to_write = remain;
        
        memcpy((char*)block_data + block_offset, src + written, to_write);
        written += to_write;
        offset += to_write;
        start_block++;
    }
    
    fd_table[fd].offset = offset;
    
    // Update file size
    if (offset > inode->size) {
        inode->size = offset;
    }
    
    return written;
}

// Stat file
int miniext_stat(const char* path, struct miniext_inode* inode) {
    uint32_t ino = find_inode(path);
    if (!ino || !inode) return -1;
    
    memcpy(inode, &inode_table[ino], sizeof(struct miniext_inode));
    return 0;
}

// Read superblock
void read_superblock(struct miniext_superblock* sb_out) {
    if (mounted && sb_out && sb) {
        memcpy(sb_out, sb, sizeof(struct miniext_superblock));
    }
}

