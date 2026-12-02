int toupper(int c);

/* Case-insensitive strcmp. */
int strcasecmp(const char *s1, const char *s2) {
    const unsigned char *a = (const unsigned char *)s1;
    const unsigned char *b = (const unsigned char *)s2;
    int d;
    unsigned char ca, cb;

    for (;;) {
        cb = *b;
        ca = *a;
        d = toupper(ca) - toupper(cb);
        if (d != 0 || ca == 0) {
            return d;
        }
        a++;
        b++;
    }
}
