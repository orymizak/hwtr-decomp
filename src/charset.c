#include "common.h"
#include "ultra64.h"
#include "include_asm.h"
extern char sCharsetFmt[];
extern s32 (*sysFileGetSize)(char *);
extern u32 (*sysFileLoad)(char *, void *);
extern u8 gKeyboardCharset[];
extern u8 gCharsetFileBuf[];



u8 Keyboard_LoadCharset(char *name) {
    char buf[0x100];
    s32 size;
    u32 n;
    u32 i;
    u8 k;
    u8 c;

    sprintf(buf, sCharsetFmt, name);
    size = sysFileGetSize(buf);
    if (size == 0) {
        return 0;
    }
    if (gKeyboardCharset == NULL) {
        return 0;
    }
    n = sysFileLoad(buf, gCharsetFileBuf);
    if (n != size) {
        return 0;
    }
    k = 0;
    for (i = 0; i < n; i++) {
        c = gCharsetFileBuf[i];
        if (c != '\n' && c != '\r') {
            gKeyboardCharset[k] = c;
            k++;
        }
    }
    return k;
}

void Keyboard_FreeCharset(void) {

}
