#include "common.h"
#include "nusys.h"
#include "include_asm.h"
typedef struct { NUContPakFile *file; s32 a; s32 b; s32 pad[3]; } MsgD_;
s32 nuSiSendMesg(s32 cmd, void *args);

void nuContPakFileDelete(NUContPakFile *file, s32 a, s32 b) {
    MsgD_ m;

    m.file = file;
    m.a = a;
    m.b = b;
    file->error = nuSiSendMesg(0x205, &m);
}
