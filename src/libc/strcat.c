#include <string.h>

/* Finds the end of dst a word at a time once aligned, then appends src with strcpy. */
char *strcat(char *dst, const char *src) {
    char *p = dst;
    unsigned int w;

    for (; (unsigned int)p & 3; p++) {
        if (*p == 0) {
            goto copy;
        }
    }
    for (w = *(unsigned int *)p; w & 0xFF000000; w = *(unsigned int *)p) {
        if (!(w & 0xFF0000)) {
            p += 1;
            break;
        }
        if (!(w & 0xFF00)) {
            p += 2;
            break;
        }
        if (!(w & 0xFF)) {
            p += 3;
            break;
        }
        p += 4;
    }
copy:
    strcpy(p, src);
    return dst;
}
