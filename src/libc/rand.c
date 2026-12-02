#include <stdlib.h>

/* Seed of the linear congruential generator (in .bss). */
extern int __rand_seed;

int rand(void) {
    __rand_seed = __rand_seed * 1103515245 + 12345;
    return ((__rand_seed + 1) >> 16) & 0x7FFF;
}

void srand(unsigned seed) {
    __rand_seed = seed;
}
