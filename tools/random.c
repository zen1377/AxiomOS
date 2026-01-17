#include "types.h"
#include "syscalls.h"
#include "stdio_custom.h"

// Simple string to integer conversion
static int my_atoi(const char* str) {
    int result = 0;
    if (!str) return 0;
    while (*str >= '0' && *str <= '9') {
        result = result * 10 + (*str - '0');
        str++;
    }
    return result;
}

// Simple random number generator (same as in kernel's random.c)
static uint32_t rng_state = 123456789;

uint32_t my_random(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

void usage(const char* progname) {
    my_printf("Usage: %s [n]\n", progname);
    my_printf("  Generate n random numbers (default: 10)\n");
}

int main(int argc, char** argv) {
    int count = 10;
    
    if (argc >= 2) {
        count = my_atoi(argv[1]);
        if (count <= 0) count = 10;
    }
    
    my_printf("Random numbers:\n");
    for (int i = 0; i < count; i++) {
        my_printf("%u ", my_random());
        if ((i + 1) % 10 == 0) my_printf("\n");
    }
    my_printf("\n");
    
    return 0;
}

