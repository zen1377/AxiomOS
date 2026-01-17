#ifndef RANDOM_H
#define RANDOM_H

#include <stdint.h>

// XorShift random number generator
uint32_t random(void);
uint32_t random_seed(uint32_t seed);
void srandom(uint32_t seed);

#endif

