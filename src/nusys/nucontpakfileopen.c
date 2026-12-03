#include "common.h"
#include "nusys.h"
#include "include_asm.h"

typedef struct { NUContPakFile *file; u8 *name; u8 *ext; s32 a; s32 b; } PakArgsB_;
s32 nuSiSendMesg(u16 cmd, void *args);

void nuContPakFileOpen(NUContPakFile *file, u8 *name, u8 *ext, s32 b, s32 a) {
    PakArgsB_ args;
    u8 nameBuf[16];
    u8 extBuf[4];
    u8 *ep;
    PakArgsB_ *msg;
    u8 *np;

    if (file->type != 0) {
        msg = &args;
        np = nameBuf;
        ep = extBuf;
        bcopy(name, np, 16);
        bzero(ep, 4);
        ep[0] = *ext;
        msg->file = file;
        msg->name = np;
        msg->ext = ep;
        msg->a = a;
        msg->b = b;
        file->error = nuSiSendMesg(0x203, msg);
    } else {
        file->error = 1;
    }
}
