#include <memory.h>

/* Fills n bytes at s with c: single bytes up to a word boundary, then words, then the tail. */
void *memset(void *s, int c, size_t n) {
    unsigned char *p;
    size_t w;

    if (n == 0) {
        return s;
    }
    c &= 0xFF;
    c |= c << 8;
    c |= c << 16;
    p = s;
    if ((unsigned int)p & 1) {
        *p++ = c;
        n--;
    }
    if (n >= 2 && ((unsigned int)p & 2)) {
        *(unsigned short *)p = c;
        p += 2;
        n -= 2;
    }
    w = n >> 2;
    while (w-- != 0) {
        *(unsigned int *)p = c;
        p += 4;
    }
    if (n & 2) {
        *(unsigned short *)p = c;
        p += 2;
    }
    if (n & 1) {
        *p = c;
    }
    return s;
}

/* memset with the length and value swapped (declared in KMC's <memory.h>). */
void setmem(void *s, unsigned n, int c) {
    memset(s, c, n);
}
