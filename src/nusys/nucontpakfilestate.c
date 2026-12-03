#include "common.h"
#include "nusys.h"
#include "include_asm.h"
typedef struct { NUContPakFile *file; s32 a; } MsgE_;
s32 nuSiSendMesg(s32 cmd, void *args);

void nuContPakFileState(NUContPakFile *file, s32 a) {
    MsgE_ m;

    m.file = file;
    m.a = a;
    file->error = nuSiSendMesg(0x206, &m);
}
