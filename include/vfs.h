#ifndef VFS_H
#define VFS_H

#include <stdint.h>
#include <stddef.h>

#define VFS_MAX_FILENAME 255
#define VFS_MAX_PATH 4096
#define VFS_BLOCK_SIZE 4096
#define VFS_MAGIC 0x56465331 // "VFS1"

typedef uint32_t vfs_ino_t;   // inode number
typedef uint32_t vfs_off_t;   // offset type
typedef uint32_t vfs_mode_t;  // file mode

// File types
#define VFS_TYPE_FILE      0x01
#define VFS_TYPE_DIR       0x02
#define VFS_TYPE_SYMLINK   0x03

// File permissions
#define VFS_PERM_READ    0x04
#define VFS_PERM_WRITE   0x02
#define VFS_PERM_EXEC    0x01

// VFS superblock structure
struct vfs_superblock {
    uint32_t magic;          // Filesystem magic number
    uint32_t block_size;     // Size of blocks
    uint32_t inode_count;    // Total number of inodes
    uint32_t block_count;    // Total number of blocks
    uint32_t free_inodes;    // Number of free inodes
    uint32_t free_blocks;    // Number of free blocks
    uint32_t root_inode;     // Root directory inode number
};

// VFS inode structure
struct vfs_inode {
    vfs_ino_t ino;          // Inode number
    vfs_mode_t mode;        // File mode
    uint32_t size;          // File size in bytes
    uint32_t blocks;        // Number of blocks allocated
    uint32_t links;         // Number of hard links
    uint64_t atime;         // Last access time
    uint64_t mtime;         // Last modification time
    uint64_t ctime;         // Creation time
    uint32_t direct[12];    // Direct block pointers
    uint32_t indirect;      // Single indirect block pointer
    uint32_t double_indirect; // Double indirect block pointer
};

// Directory entry structure
struct vfs_dentry {
    vfs_ino_t ino;          // Inode number
    uint16_t rec_len;       // Record length
    uint8_t name_len;       // Name length
    uint8_t file_type;      // File type
    char name[VFS_MAX_FILENAME]; // Filename
};

// VFS operations
void vfs_init(void* disk_start, size_t disk_size);
int vfs_mount(void);
int vfs_unmount(void);

// File operations
vfs_ino_t vfs_create(const char* path, vfs_mode_t mode);
int vfs_unlink(const char* path);
int vfs_read(vfs_ino_t ino, void* buffer, size_t size, vfs_off_t offset);
int vfs_write(vfs_ino_t ino, const void* buffer, size_t size, vfs_off_t offset);

// Directory operations
int vfs_mkdir(const char* path, vfs_mode_t mode);
int vfs_rmdir(const char* path);
int vfs_readdir(vfs_ino_t dir_ino, struct vfs_dentry* dentry, vfs_off_t* offset);

// Path operations
vfs_ino_t vfs_lookup(const char* path);
int vfs_stat(vfs_ino_t ino, struct vfs_inode* inode);

#endif
