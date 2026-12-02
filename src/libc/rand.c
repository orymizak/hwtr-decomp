#include <stdlib.h>

/* Seed of the linear congruential generator (in .bss). */
extern int D_801345A0;

int rand(void) {
    D_801345A0 = D_801345A0 * 1103515245 + 12345;
    return ((D_801345A0 + 1) >> 16) & 0x7FFF;
}

void srand(unsigned seed) {
    D_801345A0 = seed;
}
