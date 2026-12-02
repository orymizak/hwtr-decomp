/* Character class table: 0x02 = upper case, 0x04 = lower case. */
extern unsigned char __ctype[];

int toupper(int c) {
    if (__ctype[c & 0xFF] & 4) {
        c -= 0x20;
    }
    return c;
}
