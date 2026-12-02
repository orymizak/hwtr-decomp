/* Character class table: 0x02 = upper case, 0x04 = lower case. */
extern unsigned char D_800FCA20[];

int tolower(int c) {
    if (D_800FCA20[c & 0xFF] & 2) {
        c += 0x20;
    }
    return c;
}
