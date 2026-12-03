#include "common.h"
#include "ultra64.h"
#include "nusys.h"
#include "include_asm.h"

typedef struct { u16 freq; u16 frame; u8 p4[2]; u8 state; u8 pad[9]; } PakInfoQ_;
typedef struct { u8 ch; u8 p1[7]; PakInfoQ_ *info; } ArgsQ_;
typedef struct { u8 p0[0xC]; ArgsQ_ *args; } ReqQ_;
typedef struct { u8 p0[0xC]; u8 *args; } ReqG_;

extern NUContRmbCtl nuContRmbCtl[4];
extern OSMesgQueue nuSiMesgQ;
extern OSPfs nuContPfs[];
extern u32 nuContRmbSearchTime;
extern NUSiCallBackList nuContRmbCallBack;

void nuSiCallBackAdd(NUSiCallBackList *a);
void nuSiCallBackRemove(NUSiCallBackList *a);
s32 nuSiSendMesg(u16 cmd, void *args);

void nuContRmbMgrInit(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        nuContRmbCtl[i].state = 2;
        nuContRmbCtl[i].mode = 0;
        nuContRmbCtl[i].counter = i;
    }
    nuSiCallBackAdd(&nuContRmbCallBack);
}

void nuContRmbMgrRemove(void) {
    nuSiCallBackRemove(&nuContRmbCallBack);
}

s32 contRmbControl(NUContRmbCtl *r, u32 ch) {
    s32 ret;
    u32 n;

    ret = 0;
    switch (r->state) {
    case 2:
        break;
    case 1:
        if (r->counter != 0) {
            ret = __osMotorAccess(&nuContPfs[ch], 0);
        } else {
            r->state = 2;
        }
        r->counter--;
        break;
    case 3:
        if (r->frame != 0) {
            r->counter += r->freq;
            n = r->counter >> 8;
            r->counter &= 0xFF;
            if (n != 0) {
                ret = __osMotorAccess(&nuContPfs[ch], 1);
            } else {
                ret = __osMotorAccess(&nuContPfs[ch], 0);
            }
        } else {
            ret = __osMotorAccess(&nuContPfs[ch], 0);
            r->state = 1;
            r->counter = 2;
        }
        r->frame--;
        break;
    case 4:
        ret = osMotorInit(&nuSiMesgQ, &nuContPfs[ch], ch);
        if (ret == 0) {
            __osMotorAccess(&nuContPfs[ch], 0);
        }
        r->state = 1;
        r->counter = 2;
        break;
    }
    return ret;
}

s32 contRmbRetrace(void *mesg) {
    u32 i;
    NUContRmbCtl *r;

    for (i = 0; i < 4; i++) {
        r = &nuContRmbCtl[i];
        switch (r->mode) {
        case 0:
            break;
        case 1:
            if (contRmbControl(r, i)) {
                r->mode = 0;
            }
            break;
        case 2:
            if (!r->autorun) {
                if (!(r->counter % nuContRmbSearchTime)) {
                    if (!osMotorInit(&nuSiMesgQ, &nuContPfs[i], i)) {
                        r->autorun = 1;
                        r->type = 2;
                    }
                }
                r->counter++;
            } else {
                if (contRmbControl(r, i)) {
                    r->counter = i;
                    r->autorun = 0;
                    r->type = 0;
                }
            }
            break;
        case 0x81:
        case 0x82:
            if (r->type == 2) {
                contRmbControl(r, i);
            }
            break;
        }
    }
    return 0;
}

s32 contRmbCheckMesg(ReqG_ *r) {
    u8 ch = r->args[0];
    return osMotorInit(&nuSiMesgQ, &nuContPfs[ch], ch);
}

s32 contRmbForceStopMesg(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        nuContRmbCtl[i].state = 4;
        nuContRmbCtl[i].mode |= 0x80;
    }
    return 0;
}

s32 contRmbForceStopEndMesg(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        nuContRmbCtl[i].mode &= 0x7F;
    }
    return 0;
}

s32 contRmbStartMesg(ReqQ_ *r) {
    ArgsQ_ *a = r->args;
    PakInfoQ_ *info = a->info;

    nuContRmbCtl[a->ch].state = info->state;
    nuContRmbCtl[a->ch].frame = info->frame;
    nuContRmbCtl[a->ch].freq = info->freq;
    nuContRmbCtl[a->ch].counter = 0;
    return 0;
}

s32 contRmbStopMesg(ReqG_ *r) {
    nuContRmbCtl[r->args[0]].frame = 0;
    return 0;
}

void nuContRmbStart(u32 contNo, u16 freq, u16 frame) {
    PakInfoQ_ info;
    ArgsQ_ args;

    if (!(nuContRmbCtl[contNo].mode & 0x80)) {
        info.state = 3;
        info.freq = freq;
        info.frame = frame;
        args.ch = contNo;
        args.info = &info;
        nuSiSendMesg(0x302, &args);
    }
}
