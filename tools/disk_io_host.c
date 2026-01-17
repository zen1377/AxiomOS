#include "types.h"
#include "syscalls.h"

// Global file descriptor for disk image
static int g_disk_fd = -1;

// Set the disk file descriptor
void disk_set_fd(int fd) {
    g_disk_fd = fd;
}

// Read a 512-byte sector from disk
void disk_read_sector(uint32_t lba, uint8_t* buffer) {
    if (g_disk_fd < 0) return;
    
    off_t offset = (off_t)lba * 512;
    lseek(g_disk_fd, offset, SEEK_SET);
    read(g_disk_fd, buffer, 512);
}

// Write a 512-byte sector to disk
void disk_write_sector(uint32_t lba, const uint8_t* buffer) {
    if (g_disk_fd < 0) return;
    
    off_t offset = (off_t)lba * 512;
    lseek(g_disk_fd, offset, SEEK_SET);
    write(g_disk_fd, buffer, 512);
}

// Helper: Read bytes from disk at given offset
ssize_t disk_read_bytes(off_t offset, uint8_t* buffer, size_t size) {
    if (g_disk_fd < 0) return -1;
    
    lseek(g_disk_fd, offset, SEEK_SET);
    return read(g_disk_fd, buffer, size);
}

// Helper: Write bytes to disk at given offset
ssize_t disk_write_bytes(off_t offset, const uint8_t* buffer, size_t size) {
    if (g_disk_fd < 0) return -1;
    
    lseek(g_disk_fd, offset, SEEK_SET);
    return write(g_disk_fd, buffer, size);
}

// Helper: Get file size
off_t disk_get_size(void) {
    if (g_disk_fd < 0) return -1;
    return lseek(g_disk_fd, 0, SEEK_END);
}
