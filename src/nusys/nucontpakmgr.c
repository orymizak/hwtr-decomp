#include "common.h"
#include "ultra64.h"
#include "nusys.h"
#include "include_asm.h"
/* nusys Controller Pak manager types (NUSiCommonMesg / NUContPakFile). */
typedef struct { u8 p0[0xC]; void *data; } NuSiMesg_;
typedef struct { NUContPakFile *file; u8 *name; u8 *ext; s32 size; s32 create; } ArgsS_;
typedef struct { u8 p0[0xC]; ArgsS_ *args; } ReqS_;
typedef struct { NUContPakFile *file; s32 offset; s32 size; u8 flag; u8 *buffer; } ReqArgB_;
typedef struct { u8 p0[0xC]; ReqArgB_ *args; } ReqB_;
s32 nuContDataLock();
s32 nuContDataUnLock();
extern u8 nuContData;

s32 nuSiCallBackAdd(s32 *);
extern s32 nuContPakCallBack;
s32 nuSiCallBackRemove(s32 *);
extern OSMesgQueue nuSiMesgQ;
extern u16 nuContPakCompanyCode;
extern u32 nuContPakGameCode;

void nuContDataGetAll(s32 arg0) {
    nuContDataLock();
    bcopy(&nuContData, (void *)arg0, 0x18);
    nuContDataUnLock();
}

void nuContPakMgrInit(void) {
    nuSiCallBackAdd(&nuContPakCallBack);
}

void nuContPakMgrRemove(void) {
    nuSiCallBackRemove(&nuContPakCallBack);
}

s32 contPakOpen(NuSiMesg_ *mesg) {
    NUContPakFile *file = mesg->data;
    s32 ret;

    file->type = 0;
    ret = osPfsInitPak(&nuSiMesgQ, file->pfs, file->pfs->channel);
    if (ret == 0) {
        file->type = 1;
    }
    return ret;
}

void contPakFree(NuSiMesg_ *mesg) {
    osPfsFreeBlocks(*(OSPfs **)((NUContPakFile *)mesg->data)->pfs, &((NUContPakFile *)mesg->data)->file_no);
}

s32 contPakFileReadWrite(ReqB_ *r) {
    ReqArgB_ *a = r->args;
    return ((s32 (*)(void *pfs, s32 file_no, u8 flag, s32 offset, s32 size, u8 *data_buffer))osPfsReadWriteFile)(a->file->pfs, a->file->file_no, a->flag, a->offset, a->size, a->buffer);
}

s32 contPakFileOpen(ReqS_ *r) {
    ArgsS_ *a = r->args;
    NUContPakFile *f = a->file;
    s32 ret;

    ret = osPfsFindFile(f->pfs, nuContPakCompanyCode, nuContPakGameCode, a->name, a->ext, &f->file_no);
    if (ret == 5 && a->create == 1) {
        ret = osPfsAllocateFile(f->pfs, nuContPakCompanyCode, nuContPakGameCode, a->name, a->ext, a->size, &f->file_no);
    }
    return ret;
}

void contPakFileDelete(NuSiMesg_ *mesg) {
    ArgsS_ *a = mesg->data;

    osPfsDeleteFile(a->file->pfs, nuContPakCompanyCode, nuContPakGameCode, a->name, a->ext);
}

void contPakFileState(NuSiMesg_ *mesg) {
    ArgsS_ *a = mesg->data;

    osPfsFileState(a->file->pfs, a->file->file_no, (OSPfsState *)a->name);
}

void contPakFileNum(NuSiMesg_ *mesg) {
    ArgsS_ *a = mesg->data;

    osPfsNumFiles(a->file->pfs, (s32 *)a->name, (s32 *)a->ext);
}

void contPakRepairId(NuSiMesg_ *mesg) {
    osPfsRepairId(((NUContPakFile *)mesg->data)->pfs);
}
