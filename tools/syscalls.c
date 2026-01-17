#include "syscalls.h"

// Linux x86_64 syscall numbers
#define __NR_open     2
#define __NR_read     0
#define __NR_write    1
#define __NR_lseek    8
#define __NR_close    3
#define __NR_exit     60
#define __NR_openat   257

// Generic syscall macro for calling syscalls via inline assembly
static inline long syscall(long number, long a1, long a2, long a3, long a4, long a5, long a6) {
    long ret;
    long r10_val = a4;
    long r8_val = a5;
    long r9_val = a6;
    __asm__ volatile(
        "movq %4, %%r10\n\t"
        "movq %5, %%r8\n\t"
        "movq %6, %%r9\n\t"
        "syscall"
        : "=a" (ret)
        : "a" (number), "D" (a1), "S" (a2), "d" (a3), "r" (r10_val), "r" (r8_val), "r" (r9_val)
        : "rcx", "r11", "r10", "r8", "r9", "memory"
    );
    return ret;
}

// Thin wrappers around syscalls

int open(const char* path, int flags, ...) {
    int mode = 0;
    if (flags & O_CREAT) {
        __asm__ volatile("" : : "r" (0)); // dummy to access third argument
        mode = 0644;  // default mode
    }
    return (int)syscall(__NR_open, (long)path, (long)flags, (long)mode, 0, 0, 0);
}

ssize_t read(int fd, void* buf, size_t count) {
    return (ssize_t)syscall(__NR_read, (long)fd, (long)buf, (long)count, 0, 0, 0);
}

ssize_t write(int fd, const void* buf, size_t count) {
    return (ssize_t)syscall(__NR_write, (long)fd, (long)buf, (long)count, 0, 0, 0);
}

off_t lseek(int fd, off_t offset, int whence) {
    return (off_t)syscall(__NR_lseek, (long)fd, (long)offset, (long)whence, 0, 0, 0);
}

int close(int fd) {
    return (int)syscall(__NR_close, (long)fd, 0, 0, 0, 0, 0);
}

void exit(int status) {
    syscall(__NR_exit, (long)status, 0, 0, 0, 0, 0);
    // Should never reach here
    while (1);
}
