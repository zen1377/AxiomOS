#ifndef SIMPLE_FS_H
#define SIMPLE_FS_H

#include <stdint.h>
#include <stddef.h>

#define FS_MAX_FILES 64
#define FS_MAX_FILENAME 64
#define FS_MAX_FILESIZE (64 * 1024)  // 64 KB per file
#define FS_MAX_PATH 256

typedef enum {
    FS_TYPE_FILE = 1,
    FS_TYPE_DIR = 2
} fs_type_t;

typedef struct {
    char name[FS_MAX_FILENAME];
    fs_type_t type;
    uint32_t size;
    uint8_t* data;  // Data buffer for files
    uint8_t in_use;
} fs_node_t;

// Initialize filesystem
void fs_init(void);

// Create file or directory
int fs_create(const char* path, fs_type_t type);

// Delete file or directory
int fs_delete(const char* path);

// List directory contents
int fs_list(const char* path, fs_node_t** entries);

// Open file for reading
int fs_open(const char* path);

// Close file
int fs_close(int fd);

// Read from file
int fs_read(int fd, void* buf, size_t count);

// Write to file
int fs_write(int fd, const void* buf, size_t count);

// Get file info
int fs_stat(const char* path, fs_node_t* out);

// Check if path exists
int fs_exists(const char* path);

// Get file node by index (for listing)
fs_node_t* fs_get_node(int index);

#endif
