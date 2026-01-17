#include "../include/vfs.h"
#include "../include/memory.h"
#include "../include/string.h"
#include "../include/disk.h"

static vfs_ino_t alloc_inode(void);
static uint32_t alloc_block(void);
static void vfs_sync_block(void* block_addr);
static void vfs_load_block(void* block_addr);

static void* fs_base;
static struct vfs_superblock* sb;
static uint32_t* inode_bitmap;
static uint32_t* block_bitmap;
static struct vfs_inode* inode_table;
static void* data_blocks;

// Initialize filesystem on disk

static void vfs_sync_block(void* block_addr) {
    uint32_t block_offset = (uint8_t*)block_addr - (uint8_t*)fs_base;
    uint32_t lba = block_offset / 512;
    uint32_t count = VFS_BLOCK_SIZE / 512;
    
    for(uint32_t i = 0; i < count; i++) {
        disk_write_sector(lba + i, (uint8_t*)block_addr + (i * 512));
    }
}

static void vfs_load_block(void* block_addr) {
    uint32_t block_offset = (uint8_t*)block_addr - (uint8_t*)fs_base;
    uint32_t lba = block_offset / 512;
    uint32_t count = VFS_BLOCK_SIZE / 512;
    
    for(uint32_t i = 0; i < count; i++) {
        disk_read_sector(lba + i, (uint8_t*)block_addr + (i * 512));
    }
}

void vfs_init(void* disk_start, size_t disk_size) {
    if (!disk_start || disk_size < VFS_BLOCK_SIZE * 4) {
        return; // Invalid parameters
    }

    fs_base = disk_start;
    
    // Load superblock from disk
    vfs_load_block(fs_base);
    
    // Initialize or verify superblock
    sb = (struct vfs_superblock*)fs_base;
    if (sb->magic != VFS_MAGIC) {
        // New filesystem, initialize it
        sb->magic = VFS_MAGIC;
        sb->block_size = VFS_BLOCK_SIZE;
        sb->block_count = disk_size / VFS_BLOCK_SIZE;
        sb->inode_count = sb->block_count / 10; // 10% for inodes
        sb->free_inodes = sb->inode_count;
        sb->free_blocks = sb->block_count - (3 + sb->inode_count / (VFS_BLOCK_SIZE / sizeof(struct vfs_inode)));
    } // Closing brace for if (sb->magic != VFS_MAGIC)
    
    // Setup bitmap locations
    inode_bitmap = (uint32_t*)((char*)fs_base + VFS_BLOCK_SIZE);
    block_bitmap = (uint32_t*)((char*)inode_bitmap + VFS_BLOCK_SIZE);
    
    // Setup inode table
    inode_table = (struct vfs_inode*)((char*)block_bitmap + VFS_BLOCK_SIZE);
    
    // Setup data blocks
    data_blocks = (void*)((char*)inode_table + (sb->inode_count * sizeof(struct vfs_inode)));
    
    // Create root directory
    sb->root_inode = vfs_create("/", VFS_TYPE_DIR | VFS_PERM_READ | VFS_PERM_WRITE | VFS_PERM_EXEC);
}

// Allocate new inode
static vfs_ino_t alloc_inode(void) {
    for (uint32_t i = 0; i < sb->inode_count; i++) {
        if (!(inode_bitmap[i / 32] & (1 << (i % 32)))) {
            inode_bitmap[i / 32] |= (1 << (i % 32));
            sb->free_inodes--;
            return i;
        }
    }
    return 0;
}

// Allocate new data block
static uint32_t alloc_block(void) {
    for (uint32_t i = 0; i < sb->block_count; i++) {
        if (!(block_bitmap[i / 32] & (1 << (i % 32)))) {
            block_bitmap[i / 32] |= (1 << (i % 32));
            sb->free_blocks--;
            return i;
        }
    }
    return 0;
}

// Create new file/directory
vfs_ino_t vfs_create(const char* path, vfs_mode_t mode) {
    vfs_ino_t ino = alloc_inode();
    if (!ino) return 0;
    
    struct vfs_inode* inode = &inode_table[ino];
    memset(inode, 0, sizeof(struct vfs_inode));
    
    inode->ino = ino;
    inode->mode = mode;
    inode->links = 1;
    inode->ctime = inode->mtime = inode->atime = 0; // TODO: Add time support
    
    // For directories, allocate first block
    if ((mode & VFS_TYPE_DIR) == VFS_TYPE_DIR) {
        inode->direct[0] = alloc_block();
        inode->blocks = 1;
        inode->size = VFS_BLOCK_SIZE;
        
        // Initialize directory entries for "." and ".."
        struct vfs_dentry* entries = (struct vfs_dentry*)((char*)data_blocks + inode->direct[0] * VFS_BLOCK_SIZE);
        
        // "." entry
        entries[0].ino = ino;
        entries[0].rec_len = sizeof(struct vfs_dentry);
        entries[0].name_len = 1;
        entries[0].file_type = VFS_TYPE_DIR;
        entries[0].name[0] = '.';
        entries[0].name[1] = '\0';
        
        // ".." entry
        entries[1].ino = ino; // Will be updated when adding to parent
        entries[1].rec_len = sizeof(struct vfs_dentry);
        entries[1].name_len = 2;
        entries[1].file_type = VFS_TYPE_DIR;
        entries[1].name[0] = '.';
        entries[1].name[1] = '.';
        entries[1].name[2] = '\0';
    }
    
    return ino;
}

// Create directory
int vfs_mkdir(const char* path, vfs_mode_t mode) {
    if (!path || !*path) return -1;

    // Get parent directory path
    char parent_path[VFS_MAX_PATH];
    const char* last_slash = strrchr(path, '/');
    if (last_slash) {
        // Has parent path
        size_t parent_len = last_slash - path;
        if (parent_len == 0) {
            // Root is parent
            strcpy(parent_path, "/");
        } else {
            strncpy(parent_path, path, parent_len);
            parent_path[parent_len] = '\0';
        }
    } else {
        // No parent path specified, use current directory
        strcpy(parent_path, "/");
    }

    // Get directory name
    const char* name = last_slash ? last_slash + 1 : path;
    if (strlen(name) >= VFS_MAX_FILENAME) return -1;

    // Lookup parent directory
    vfs_ino_t parent_ino = vfs_lookup(parent_path);
    if (!parent_ino) return -1;

    // Create new directory inode
    vfs_ino_t new_ino = vfs_create(name, mode);
    if (!new_ino) return -1;

    // Get parent directory inode
    struct vfs_inode* parent = &inode_table[parent_ino];
    
    // Find space in parent directory block
    uint32_t block;
    if (!parent->direct[0]) {
        block = alloc_block();
        if (!block) return -1;
        parent->direct[0] = block;
        parent->blocks++;
    } else {
        block = parent->direct[0];
    }

    // Add entry to parent directory
    struct vfs_dentry* entries = (struct vfs_dentry*)((char*)data_blocks + block * VFS_BLOCK_SIZE);
    struct vfs_dentry* new_entry = NULL;
    
    // Find empty slot
    for (size_t i = 0; i < VFS_BLOCK_SIZE / sizeof(struct vfs_dentry); i++) {
        if (entries[i].ino == 0) {
            new_entry = &entries[i];
            break;
        }
    }
    
    if (!new_entry) return -1;

    // Initialize new directory entry
    new_entry->ino = new_ino;
    new_entry->rec_len = sizeof(struct vfs_dentry);
    new_entry->name_len = strlen(name);
    new_entry->file_type = VFS_TYPE_DIR;
    strncpy(new_entry->name, name, VFS_MAX_FILENAME);

    // Update parent directory size
    parent->size += sizeof(struct vfs_dentry);

    return 0;
}

// Get inode by path
vfs_ino_t vfs_lookup(const char* path) {
    if (!path || !*path) return 0;
    
    // Root directory
    if (strcmp(path, "/") == 0) {
        return sb->root_inode;
    }
    
    // Skip leading slash
    if (*path == '/') path++;
    
    vfs_ino_t current = sb->root_inode;
    char component[VFS_MAX_FILENAME];
    int i = 0;
    
    while (*path) {
        // Get next path component
        while (*path && *path != '/' && i < VFS_MAX_FILENAME - 1) {
            component[i++] = *path++;
        }
        component[i] = '\0';
        
        // Skip slash
        if (*path == '/') path++;
        
        // Read directory entries
        struct vfs_dentry dentry;
        vfs_off_t offset = 0;
        int found = 0;
        
        while (vfs_readdir(current, &dentry, &offset) > 0) {
            if (strcmp(dentry.name, component) == 0) {
                current = dentry.ino;
                found = 1;
                break;
            }
        }
        
        if (!found) return 0;
        i = 0;
    }
    
    return current;
}

// Read directory entries
int vfs_readdir(vfs_ino_t dir_ino, struct vfs_dentry* dentry, vfs_off_t* offset) {
    struct vfs_inode* dir = &inode_table[dir_ino];
    
    // Verify this is a directory
    if ((dir->mode & VFS_TYPE_DIR) == 0) {
        return -1;
    }
    
    // Calculate position in block
    uint32_t block_index = *offset / VFS_BLOCK_SIZE;
    uint32_t block_offset = *offset % VFS_BLOCK_SIZE;
    
    // Only support direct blocks for now
    if (block_index >= 12) return 0;
    
    // Get block number
    uint32_t block = dir->direct[block_index];
    if (!block) return 0;
    
    // Get directory entries
    struct vfs_dentry* entries = (struct vfs_dentry*)((char*)data_blocks + block * VFS_BLOCK_SIZE);
    entries = (struct vfs_dentry*)((char*)entries + block_offset);
    
    // Check if we have a valid entry
    if (entries->ino == 0 || block_offset >= VFS_BLOCK_SIZE) {
        return 0;
    }
    
    // Copy entry to caller
    memcpy(dentry, entries, sizeof(struct vfs_dentry));
    
    // Update offset
    *offset += sizeof(struct vfs_dentry);
    
    return 1;
}

// Get inode information
int vfs_stat(vfs_ino_t ino, struct vfs_inode* inode) {
    if (ino >= sb->inode_count) {
        return -1;
    }
    
    memcpy(inode, &inode_table[ino], sizeof(struct vfs_inode));
    return 0;
}

// Read from file
int vfs_read(vfs_ino_t ino, void* buffer, size_t size, vfs_off_t offset) {
    struct vfs_inode* inode = &inode_table[ino];
    
    // Check if this is a regular file
    if ((inode->mode & VFS_TYPE_FILE) == 0) {
        return -1;
    }
    
    // Check offset
    if (offset >= inode->size) {
        return 0;
    }
    
    // Adjust size if needed
    if (offset + size > inode->size) {
        size = inode->size - offset;
    }
    
    // Calculate block index and offset
    uint32_t start_block = offset / VFS_BLOCK_SIZE;
    uint32_t block_offset = offset % VFS_BLOCK_SIZE;
    size_t bytes_read = 0;
    
    while (bytes_read < size) {
        // Get block number
        uint32_t block;
        if (start_block < 12) {
            block = inode->direct[start_block];
        } else {
            // TODO: Handle indirect blocks
            break;
        }
        
        if (!block) break;
        
        // Calculate how much to read from this block
        size_t block_bytes = VFS_BLOCK_SIZE - block_offset;
        if (block_bytes > (size - bytes_read)) {
            block_bytes = size - bytes_read;
        }
        
        // Copy data
        memcpy((char*)buffer + bytes_read,
               (char*)data_blocks + (block * VFS_BLOCK_SIZE) + block_offset,
               block_bytes);
        
        bytes_read += block_bytes;
        block_offset = 0;
        start_block++;
    }
    
    return bytes_read;
}

// Write to file
int vfs_write(vfs_ino_t ino, const void* buffer, size_t size, vfs_off_t offset) {
    struct vfs_inode* inode = &inode_table[ino];
    
    // Check if this is a regular file
    if ((inode->mode & VFS_TYPE_FILE) == 0) {
        return -1;
    }
    
    // Calculate needed blocks
    uint32_t start_block = offset / VFS_BLOCK_SIZE;
    uint32_t end_block = (offset + size - 1) / VFS_BLOCK_SIZE;
    uint32_t block_offset = offset % VFS_BLOCK_SIZE;
      // Allocate needed blocks
    for (uint32_t i = start_block; i <= end_block; i++) {
        if (i < 12) {
            if (!inode->direct[i]) {
                inode->direct[i] = alloc_block();
                if (!inode->direct[i]) return -1;
                inode->blocks++;
            }
        } else {
            // TODO: Handle indirect blocks
            return -1;
        }
    }
    
    // Write data
    size_t bytes_written = 0;
    while (bytes_written < size) {
        uint32_t block = inode->direct[start_block];
        
        // Calculate how much to write to this block
        size_t block_bytes = VFS_BLOCK_SIZE - block_offset;
        if (block_bytes > (size - bytes_written)) {
            block_bytes = size - bytes_written;
        }
        
        // Copy data
        memcpy((char*)data_blocks + (block * VFS_BLOCK_SIZE) + block_offset,
               (char*)buffer + bytes_written,
               block_bytes);
        
        bytes_written += block_bytes;
        block_offset = 0;
        start_block++;
    }
    
    // Update file size if needed
    if (offset + bytes_written > inode->size) {
        inode->size = offset + bytes_written;
    }
    
    return bytes_written;
}

// Remove file
int vfs_unlink(const char* path) {
    vfs_ino_t ino = vfs_lookup(path);
    if (!ino) return -1;
    
    struct vfs_inode* inode = &inode_table[ino];
    
    // Check if this is a regular file
    if ((inode->mode & VFS_TYPE_FILE) == 0) {
        return -1;
    }
    
    // Free data blocks
    for (uint32_t i = 0; i < inode->blocks && i < 12; i++) {
        if (inode->direct[i]) {
            block_bitmap[inode->direct[i] / 32] &= ~(1 << (inode->direct[i] % 32));
            sb->free_blocks++;
        }
    }
    
    // Free inode
    inode_bitmap[ino / 32] &= ~(1 << (ino % 32));
    sb->free_inodes++;
    memset(inode, 0, sizeof(struct vfs_inode));
    
    return 0;
}

// Remove directory
int vfs_rmdir(const char* path) {
    vfs_ino_t ino = vfs_lookup(path);
    if (!ino) return -1;
    
    struct vfs_inode* inode = &inode_table[ino];
    
    // Check if this is a directory
    if ((inode->mode & VFS_TYPE_DIR) == 0) {
        return -1;
    }
    
    // Check if directory is empty (only . and .. entries)
    struct vfs_dentry dentry;
    vfs_off_t offset = 0;
    int entry_count = 0;
    
    while (vfs_readdir(ino, &dentry, &offset) > 0) {
        entry_count++;
        if (entry_count > 2) {  // More than . and ..
            return -1;
        }
    }
    
    // Free data blocks
    if (inode->direct[0]) {
        block_bitmap[inode->direct[0] / 32] &= ~(1 << (inode->direct[0] % 32));
        sb->free_blocks++;
    }
    
    // Free inode
    inode_bitmap[ino / 32] &= ~(1 << (ino % 32));
    sb->free_inodes++;
    memset(inode, 0, sizeof(struct vfs_inode));
    
    return 0;
}
