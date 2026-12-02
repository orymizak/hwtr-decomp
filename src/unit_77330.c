#include "common.h"
#include "nusys.h"
#include "include_asm.h"
typedef struct { NUContPakFile *file; s32 res; } MsgC_;
s32 nuSiSendMesg(s32 cmd, void *args);

s32 nuContPakGetFree(NUContPakFile *file) {
    MsgC_ m;

    m.file = file;
    file->error = nuSiSendMesg(0x202, &m);
    return m.res;
}
