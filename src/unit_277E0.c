#include "common.h"
#include "ultra64.h"
#include "include_asm.h"
#include "menu.h"
extern char sCarNamesFmt[];
extern s32 (*sysFileGetSize)(char *);
extern u32 (*sysFileLoad)(char *, void *);
extern u8 gCarNamesFileBuf[];
extern CarInfoText gCarNames[41];



/* Loads "<name>.cdt": 41 entries of 5 strings (up to 20 chars each, '|'-terminated). */
s32 CarNames_Load(char *name) {
    char buf[0x100];
    s32 size;
    u8 *src;
    u8 i;
    u8 j;
    u8 k;
    u8 done;
    u8 c;

    sprintf(buf, sCarNamesFmt, name);
    size = sysFileGetSize(buf);
    if (size == 0) {
        return 0;
    }
    if (gCarNamesFileBuf == NULL || sysFileLoad(buf, gCarNamesFileBuf) != size) {
        return 0;
    }
    src = gCarNamesFileBuf;
    for (i = 0; i < 41; i++) {
        for (j = 0; j < 5; j++) {
            k = 0;
            done = 0;
            do {
                c = *src;
                if (c == '|') {
                    gCarNames[i].line[j][k] = '\0';
                    done = 1;
                    k++;
                } else if (c != '\r' && c != '\n') {
                    gCarNames[i].line[j][k] = c;
                    k++;
                }
                src++;
            } while (k < 20 && !done);
        }
    }
    return 1;
}

void CarNames_Free(void) {

}
