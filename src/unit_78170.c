#include "common.h"
#include "ultra64.h"
#include "include_asm.h"
extern OSMesgQueue nuSiMesgQ;
s32 contReadData(void *data, s32 mask);
extern s32 (*nuContReadFunc)(s16);
extern OSMesgQueue nuContWaitMesgQ;
extern s32 nuContDataLockKey;
extern u8 nuContData;
extern OSMesgQueue nuContDataMutexQ;

s32 nuSiCallBackRemove(s32 *);
extern s32 nuContCallBack;

extern OSContStatus nuContStatus[4];
extern OSMesg nuContWaitMesgBuf;
extern OSMesg nuContDataMutexBuf;
extern s32 nuContNum;
void nuContDataOpen(void);
void nuContQueryRead(void);
s32 nuSiCallBackAdd(void *);

u8 nuContMgrInit(void) {
    s32 i;
    s32 pattern;
    s32 bit;

    nuContDataOpen();
    osCreateMesgQueue(&nuContWaitMesgQ, &nuContWaitMesgBuf, 1);
    osCreateMesgQueue(&nuContDataMutexQ, &nuContDataMutexBuf, 1);
    nuSiCallBackAdd(&nuContCallBack);
    nuContQueryRead();
    bit = 1;
    pattern = 0;
    nuContNum = 0;
    for (i = 0; i < 4; i++) {
        if (nuContStatus[i].errno != 0) {
            continue;
        }
        if ((nuContStatus[i].type & 0x1F07) == 5) {
            nuContNum++;
            pattern |= bit;
        }
        bit <<= 1;
    }
    return pattern;
}

void nuContMgrRemove(void) {
    nuSiCallBackRemove(&nuContCallBack);
}

void nuContDataLock(void) {
    osSendMesg(&nuContDataMutexQ, 0, 1);
}

void nuContDataUnLock(void) {
    osRecvMesg(&nuContDataMutexQ, 0, 1);
}

s32 contReadData(void *data, s32 mask) {
    s32 r = osContStartReadData(&nuSiMesgQ);

    if (r != 0) {
        return r;
    }
    osRecvMesg(&nuSiMesgQ, 0, 1);
    if (mask & nuContDataLockKey) {
        return 0;
    }
    nuContDataLock();
    osContGetReadData(data);
    nuContDataUnLock();
    return 0;
}

s32 contQuery(void) {
    s32 ret = osContStartQuery(&nuSiMesgQ);

    if (ret != 0) {
        return ret;
    }
    osRecvMesg(&nuSiMesgQ, 0, 1);
    osContGetQuery(nuContStatus);
    return 0;
}

s32 contRetrace(s16 *arg0) {
    if (nuContDataLockKey == 0) {
        osRecvMesg(&nuContWaitMesgQ, 0, 0);
        contReadData(&nuContData, 1);
        if (nuContReadFunc != NULL) {
            nuContReadFunc(*arg0);
        }
        osSendMesg(&nuContWaitMesgQ, 0, 0);
    }
    return 0;
}

void contRead(u8 *mesg) {
    contReadData(*(void **)(mesg + 0xC), 0);
}

s32 contReadNW(s16 *p) {
    s32 r;

    osRecvMesg(&nuContWaitMesgQ, 0, 0);
    r = contReadData(&nuContData, 0);
    if (r != 0) {
        return r;
    }
    if (nuContReadFunc != NULL) {
        nuContReadFunc(*p);
    }
    return 0;
}
