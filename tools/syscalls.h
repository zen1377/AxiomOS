#ifndef TOOLS_SYSCALLS_H
#define TOOLS_SYSCALLS_H

#include "types.h"

// Flags for open()
#define O_RDONLY   0x0000
#define O_WRONLY   0x0001
#define O_RDWR     0x0002
#define O_APPEND   0x0008
#define O_CREAT    0x0040
#define O_EXCL     0x0080
#define O_TRUNC    0x0200
#define O_NOCTTY   0x0400
#define O_NONBLOCK 0x0800

// seek whence constants
#define SEEK_SET   0
#define SEEK_CUR   1
#define SEEK_END   2

// Standard file descriptors
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

// Mode bits for file permissions
#define S_IRUSR 0x0100  // read permission, owner
#define S_IWUSR 0x0080  // write permission, owner
#define S_IXUSR 0x0040  // execute/search permission, owner
#define S_IRGRP 0x0020  // read permission, group
#define S_IWGRP 0x0010  // write permission, group
#define S_IXGRP 0x0008  // execute/search permission, group
#define S_IROTH 0x0004  // read permission, others
#define S_IWOTH 0x0002  // write permission, others
#define S_IXOTH 0x0001  // execute/search permission, others

// System calls declarations
int open(const char* path, int flags, ...);
ssize_t read(int fd, void* buf, size_t count);
ssize_t write(int fd, const void* buf, size_t count);
off_t lseek(int fd, off_t offset, int whence);
int close(int fd);
void exit(int status) __attribute__((noreturn));

#endif // TOOLS_SYSCALLS_H
