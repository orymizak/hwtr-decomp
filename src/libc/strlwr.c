#include <string.h>

int tolower(int c);

/* Converts s to lower case in place. */
char *strlwr(char *s) {
    char *p = s;
    char c;

    while ((c = *p) != 0) {
        *p = tolower(c);
        p++;
    }
    return s;
}
