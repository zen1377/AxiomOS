#ifndef DISK_H
#define DISK_H

#include <stdint.h>

// Disk I/O functions
extern void disk_read_sector(uint32_t lba, uint8_t* buffer);
extern void disk_write_sector(uint32_t lba, uint8_t* buffer);

#endif