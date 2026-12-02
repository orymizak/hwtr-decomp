#include <string.h>

/* Compares byte by byte until both pointers are word aligned, then a word at a time; on a
 * difference the mask keeps only the bytes up to the end of s1. */
int strcmp(const char *s1, const char *s2) {
    const unsigned char *a = (const unsigned char *)s1;
    const unsigned char *b = (const unsigned char *)s2;
    unsigned int c, w1, w2;
    int d;

    if (((unsigned int)a - (unsigned int)b) & 3) {
        for (;;) {
            c = *a++;
            d = c - *b++;
            if (d != 0 || c == 0) {
                return d;
            }
        }
    }
    while ((unsigned int)a & 3) {
        c = *a++;
        d = c - *b++;
        if (d != 0 || c == 0) {
            return d;
        }
    }
    for (;;) {
        w1 = *(unsigned int *)a;
        a += 4;
        w2 = *(unsigned int *)b;
        b += 4;
        d = w1 - w2;
        if (d != 0) {
            if (!(w1 & 0xFF000000)) {
                d = 0xFF000000;
            } else if (!(w1 & 0xFF0000)) {
                d = 0xFFFF0000;
            } else if (!(w1 & 0xFF00)) {
                d = 0xFFFFFF00;
            } else {
                return d;
            }
            return (w1 & d) - (w2 & d);
        }
        if (!(w1 << 24) || !(w1 & 0xFF00) || !(w1 & 0xFF0000) || !(w1 & 0xFF000000)) {
            return d;
        }
    }
}
