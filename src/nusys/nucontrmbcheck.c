#include "common.h"
#include "ultra64.h"
#include "nusys.h"
#include "include_asm.h"
typedef struct { u8 ch; u8 pad[0xF]; } MsgR_;

extern NUContRmbCtl nuContRmbCtl[4];
s32 nuSiSendMesg(u16 cmd, void *args);

s32 nuContRmbCheck(s32 ch) {
    MsgR_ m;
    s32 r;
    s32 mask;

    m.ch = ch;
    r = nuSiSendMesg(0x301, &m);
    mask = osSetIntMask(1);
    if (r == 0) {
        nuContRmbCtl[ch].type = 2;
    } else {
        nuContRmbCtl[ch].type = 0;
    }
    osSetIntMask(mask);
    return r;
}

void nuContRmbModeSet(u32 contNo, u8 mode) {
    s32 mask = osSetIntMask(1);
    u8 flags = nuContRmbCtl[contNo].mode & 0x80;

    switch (mode) {
    case 0:
        nuContRmbCtl[contNo].mode = mode | flags;
        break;
    case 1:
        if (nuContRmbCtl[contNo].type == 2) {
            nuContRmbCtl[contNo].mode = mode | flags;
        }
        break;
    case 2:
        nuContRmbCtl[contNo].mode = mode | flags;
        if (nuContRmbCtl[contNo].type == mode) {
            nuContRmbCtl[contNo].autorun = 1;
        } else {
            nuContRmbCtl[contNo].autorun = 0;
        }
        break;
    }
    osSetIntMask(mask);
}
