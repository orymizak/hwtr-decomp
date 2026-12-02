#include <string.h>

/* Copies a word at a time when src and dst share the same alignment. */
char *strcpy(char *dst, const char *src) {
    char *d = dst;
    unsigned int w;

    if (((unsigned int)src - (unsigned int)dst) & 3) {
        while ((*d++ = *src++) != 0) {
        }
        return dst;
    }
    while ((unsigned int)d & 3) {
        if ((*d++ = *src++) == 0) {
            return dst;
        }
    }
    for (;;) {
        w = *(unsigned int *)src;
        src += 4;
        if (!(w & 0xFF000000)) {
            *d = 0;
            return dst;
        }
        if (!(w & 0xFF0000)) {
            *(unsigned short *)d = w >> 16;
            return dst;
        }
        if (!(w & 0xFF00)) {
            *(unsigned short *)d = w >> 16;
            d[2] = 0;
            return dst;
        }
        *(unsigned int *)d = w;
        d += 4;
        if (!(w & 0xFF)) {
            return dst;
        }
    }
}
