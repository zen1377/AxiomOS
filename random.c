#include "include/random.h"

static uint32_t rng_state = 123456789;

// Simple xorshift32 PRNG
uint32_t random(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

uint32_t random_seed(uint32_t seed) {
    uint32_t old = rng_state;
    if (seed == 0) {
        // Use RDTSC or similar if available
        seed = 123456789;
    }
    rng_state = seed;
    return old;
}

void srandom(uint32_t seed) {
    random_seed(seed);
}

