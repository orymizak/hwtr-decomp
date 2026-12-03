#include "common.h"
#include "nusys.h"
#include "include_asm.h"
typedef struct { NUContPakFile *file; s32 a; s32 b; s32 pad; } MsgF_;
s32 nuSiSendMesg(s32 cmd, void *args);

void nuContPakFileNum(NUContPakFile *file, s32 a, s32 b) {
    MsgF_ m;

    m.file = file;
    m.a = a;
    m.b = b;
    file->error = nuSiSendMesg(0x207, &m);
}
