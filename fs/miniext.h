#ifndef MINIEXT_H
#define MINIEXT_H

// Include types only if not already defined (for userspace tools)
#ifndef TOOLS_TYPES_H
#include <stdint.h>
#include <stddef.h>
#if __STDC_HOSTED__ == 1
#include <sys/types.h>
#endif
#endif

// Freestanding середовище: визначимо ssize_t локально (для ядра)
#if __STDC_HOSTED__ == 0
typedef int32_t ssize_t;
#endif

// On-disk format constants
#define MINIEXT_MAGIC          0xA10F0F02  // валідний 32-бітний магік
#define MINIEXT_VERSION        1
#define MINIEXT_BLOCK_SIZE    4096
#define MINIEXT_INODES_PER_BLOCK  (MINIEXT_BLOCK_SIZE / sizeof(struct miniext_inode))
#define MINIEXT_DIRENT_MAX_NAME 255
#define MINIEXT_DIRENT_FIXED_SIZE  (sizeof(struct miniext_dirent))
#define MINIEXT_DIRENTS_PER_BLOCK  (MINIEXT_BLOCK_SIZE / MINIEXT_DIRENT_FIXED_SIZE)

// Superblock structure (one 4KB block)
struct miniext_superblock {
    uint32_t magic;              // 0xA1X0M02
    uint32_t version;             // Format version
    uint32_t total_blocks;        // Total filesystem size in blocks
    uint32_t block_size;          // Should be 4096
    uint32_t inode_table_start;   // First block of inode table
    uint32_t inode_count;         // Total number of inodes
    uint32_t block_bitmap_start;  // First block of block bitmap
    uint32_t data_block_start;    // First block of data area
    uint32_t journal_start;      // First block of journal area
    uint32_t journal_blocks;      // Size of journal in blocks
    uint32_t checksum;            // Simple checksum for metadata
    uint8_t  padding[4056];       // Pad to 4KB
};

// Inode structure (128 bytes, fits 32 per block)
struct miniext_inode {
    uint32_t mode;                // File type and permissions
    uint32_t uid;
    uint32_t gid;
    uint32_t size;                // File size in bytes
    uint64_t atime;               // Access time
    uint64_t mtime;               // Modification time
    uint64_t ctime;               // Creation time
    uint32_t nlinks;              // Number of hard links
    uint32_t direct[12];          // Direct block pointers
    uint32_t indirect;            // Single indirect block
    uint32_t flags;               // Inode flags
    uint32_t padding;             // Future expansion
};

// Directory entry structure
struct miniext_dirent {
    uint32_t ino;                 // Inode number
    uint16_t rec_len;             // Directory record length
    uint8_t  name_len;            // Length of filename
    uint8_t  file_type;           // File type (see MINIEXT_FT_*)
    char     name[MINIEXT_DIRENT_MAX_NAME]; // Filename
};

// Dirent file types (1 byte)
#define MINIEXT_FT_UNKNOWN  0
#define MINIEXT_FT_FILE     1
#define MINIEXT_FT_DIR      2

// Journal entry types
#define JOURNAL_ENTRY_WRITE  1
#define JOURNAL_ENTRY_DELETE 2

// Journal header
struct journal_header {
    uint32_t magic;               // Journal magic
    uint32_t seq;                 // Sequence number
    uint32_t nblocks;             // Number of blocks in this entry
    uint32_t target_block;        // First target block
    uint32_t crc32;              // CRC of payload
};

// Journal commit record
struct journal_commit {
    uint32_t seq;                 // Sequence number
    uint32_t status;              // Status (0=committed, 1=aborted)
    uint32_t crc32;               // CRC of entry
};

// File type flags
#define MINIEXT_MODE_DIR   0x4000
#define MINIEXT_MODE_FILE  0x8000
#define MINIEXT_MODE_PERM_MASK 0xFFF

// Filesystem operations
int miniext_mount(void* disk_buffer, size_t disk_size);
int miniext_unmount(void);
int miniext_format(size_t total_blocks);

// File operations
int miniext_open(const char* path, int flags);
int miniext_close(int fd);
ssize_t miniext_read(int fd, void* buf, size_t count);
ssize_t miniext_write(int fd, const void* buf, size_t count);
int miniext_stat(const char* path, struct miniext_inode* inode);

// Directory operations
int miniext_mkdir(const char* path);
int miniext_rmdir(const char* path);
int miniext_readdir(const char* path, struct miniext_dirent* entries, size_t count);

// Block operations (internal)
int allocate_block(void);
void free_block(uint32_t block);
int journaled_write_blocks(uint32_t* target_blocks, void* data, size_t nblocks);
int journal_replay(void);

// Utility
uint32_t calculate_checksum(void* data, size_t size);
void read_superblock(struct miniext_superblock* sb);

// External disk I/O (must be implemented in disk driver)
extern void disk_read_sector(uint32_t lba, uint8_t* buffer);
extern void disk_write_sector(uint32_t lba, uint8_t* buffer);

#endif // MINIEXT_H

