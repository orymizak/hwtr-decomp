#include "common.h"
#include "ultra64.h"
#include "nusys.h"
#include "include_asm.h"

extern OSThread GfxThread;
extern u64 GfxStack[0x2000 / sizeof(u64)];
extern OSMesg nuGfxMesgBuf[8];
extern OSMesgQueue nuGfxMesgQ;
void nuGfxThread(void *arg);

extern s32 osTvType;
extern OSViMode osViModeTable[];
extern u64 nuScStack[0x2000 / sizeof(u64)];
extern u64 nuScAudioStack[0x2000 / sizeof(u64)];
extern u64 nuScGraphicsStack[0x2000 / sizeof(u64)];
extern u32 nuScRetraceCounter;
extern void (*nuScPreNMIFunc)(void);
extern u8 nuScPreNMIFlag;

void nuScEventHandler(void);
void nuScExecuteAudio(void);
void nuScExecuteGraphics(void);
void nuScEventBroadcast(s16 *msg);
void nuScWaitTaskReady(NUScTask *task);

void nuScCreateScheduler(u8 mode, u8 numFields) {
    nusched.curGraphicsTask = NULL;
    nusched.curAudioTask = NULL;
    nusched.graphicsTaskSuspended = NULL;
    nusched.clientList = NULL;
    nusched.retraceMsg = 1;
    nusched.prenmiMsg = 2;
    nusched.retraceCount = numFields;
    nusched.frameBufferNum = 2;
    if (osTvType == 0) {
        nusched.frameRate = 50;
    } else {
        nusched.frameRate = 60;
    }
    nuScPreNMIFlag = 0;
    osCreateMesgQueue(&nusched.retraceMQ, nusched.retraceBuf, 8);
    osCreateMesgQueue(&nusched.rspMQ, nusched.rspBuf, 8);
    osCreateMesgQueue(&nusched.rdpMQ, nusched.rdpBuf, 8);
    osCreateMesgQueue(&nusched.graphicsRequestMQ, nusched.graphicsRequestBuf, 8);
    osCreateMesgQueue(&nusched.audioRequestMQ, nusched.audioRequestBuf, 8);
    osCreateMesgQueue(&nusched.waitMQ, nusched.waitBuf, 8);
    osCreateViManager(0xFE);
    osViSetMode(&osViModeTable[mode]);
    osViBlack(1);
    osViSetEvent(&nusched.retraceMQ, (OSMesg)0x29A, numFields);
    osSetEventMesg(4, &nusched.rspMQ, (OSMesg)0x29B);
    osSetEventMesg(9, &nusched.rdpMQ, (OSMesg)0x29C);
    osSetEventMesg(0xE, &nusched.retraceMQ, (OSMesg)0x29D);
    osCreateThread(&nusched.schedulerThread, 19, (void (*)(void *))nuScEventHandler, &nusched, nuScStack + 0x2000 / sizeof(u64), 120);
    osStartThread(&nusched.schedulerThread);
    osCreateThread(&nusched.audioThread, 18, (void (*)(void *))nuScExecuteAudio, &nusched, nuScAudioStack + 0x2000 / sizeof(u64), 110);
    osStartThread(&nusched.audioThread);
    osCreateThread(&nusched.graphicsThread, 17, (void (*)(void *))nuScExecuteGraphics, &nusched, nuScGraphicsStack + 0x2000 / sizeof(u64), 100);
    osStartThread(&nusched.graphicsThread);
}

OSMesgQueue *nuScGetAudioMQ(void) {
    return &nusched.audioRequestMQ;
}

OSMesgQueue *nuScGetGfxMQ(void) {
    return &nusched.graphicsRequestMQ;
}

void nuScEventHandler(void) {
    OSMesg msg;
    s32 beforeResetFrame;

    nuScRetraceCounter = 0;
    while (1) {
        osRecvMesg(&nusched.retraceMQ, &msg, 1);
        switch ((s32)msg) {
        case 0x29A:
            nuScRetraceCounter++;
            nuScEventBroadcast(&nusched.retraceMsg);
            if (nuScPreNMIFlag) {
                if (beforeResetFrame) {
                    beforeResetFrame--;
                } else {
                    nuScPreNMIFlag |= 2;
                    osAfterPreNMI();
                    osViSetYScale(1.0f);
                    osViBlack(1);
                }
            }
            break;
        case 0x29D:
            nuScPreNMIFlag = 1;
            nuScEventBroadcast(&nusched.prenmiMsg);
            if (nuScPreNMIFunc) {
                nuScPreNMIFunc();
            }
            beforeResetFrame = (nusched.frameRate >> 1) / nusched.retraceCount - 3;
            break;
        }
    }
}

void nuScAddClient(NUScClient *c, OSMesgQueue *mq, u16 flags) {
    s32 mask;

    mask = osSetIntMask(1);
    c->msgQ = mq;
    c->next = nusched.clientList;
    c->msgType = flags;
    nusched.clientList = c;
    if ((flags & 2) && nuScPreNMIFlag != 0) {
        osSendMesg(mq, &nusched.prenmiMsg, 0);
    }
    osSetIntMask(mask);
}

void nuScResetClientMesgType(NUScClient *c, s16 msgType) {
    s32 mask;

    mask = osSetIntMask(1);
    c->msgType = msgType;
    osSetIntMask(mask);
}

void nuScRemoveClient(NUScClient *c) {
    s32 mask;
    NUScClient *p;
    NUScClient *prev;

    mask = osSetIntMask(1);
    prev = NULL;
    p = nusched.clientList;
    while (p != NULL) {
        if (p == c) {
            if (prev != NULL) {
                prev->next = p->next;
            } else {
                nusched.clientList = p->next;
            }
            break;
        }
        prev = p;
        p = p->next;
    }
    osSetIntMask(mask);
}

/* nuScEventBroadcast: sends msg to every client whose mask includes its type. */
void nuScEventBroadcast(s16 *msg) {
    NUScClient *p;

    for (p = nusched.clientList; p != NULL; p = p->next) {
        if (p->msgType & *msg) {
            osSendMesg(p->msgQ, msg, 0);
        }
    }
}

void nuScExecuteAudio(void) {
    NUScTask *gfxTask;
    NUScTask *audioTask;
    OSMesg msg;
    u32 yieldFlag;

    while (1) {
        osRecvMesg(&nusched.audioRequestMQ, (OSMesg *)&audioTask, 1);
        if (!(nuScPreNMIFlag & 2)) {
            osWritebackDCacheAll();
            yieldFlag = 0;
            gfxTask = nusched.curGraphicsTask;
            if (gfxTask) {
                osSpTaskYield();
                osRecvMesg(&nusched.rspMQ, &msg, 1);
                if (osSpTaskYielded(&gfxTask->list)) {
                    yieldFlag = 1;
                } else {
                    yieldFlag = 2;
                }
            }
            nusched.curAudioTask = audioTask;
            osSpTaskLoad(&audioTask->list);
            osSpTaskStartGo(&audioTask->list);
            osRecvMesg(&nusched.rspMQ, &msg, 1);
            nusched.curAudioTask = NULL;
            if (nusched.graphicsTaskSuspended) {
                osSendMesg(&nusched.waitMQ, &msg, 1);
            }
            if (yieldFlag == 1) {
                osSpTaskLoad(&gfxTask->list);
                osSpTaskStartGo(&gfxTask->list);
            } else if (yieldFlag == 2) {
                osSendMesg(&nusched.rspMQ, &msg, 1);
            }
        }
        osSendMesg(audioTask->msgQ, audioTask->msg, 1);
    }
}

void nuScExecuteGraphics(void) {
    s32 mask;
    NUScTask *gfxTask;
    OSMesg msg;

    while (1) {
        osRecvMesg(&nusched.graphicsRequestMQ, (OSMesg *)&gfxTask, 1);
        if (!(nuScPreNMIFlag & 2)) {
            nuScWaitTaskReady(gfxTask);
            mask = osSetIntMask(1);
            if (nusched.curAudioTask) {
                nusched.graphicsTaskSuspended = gfxTask;
                osSetIntMask(mask);
                osRecvMesg(&nusched.waitMQ, &msg, 1);
                mask = osSetIntMask(1);
                nusched.graphicsTaskSuspended = NULL;
            }
            osSetIntMask(mask);
            mask = osSetIntMask(1);
            nusched.curGraphicsTask = gfxTask;
            osSetIntMask(mask);
            osSpTaskLoad(&gfxTask->list);
            osSpTaskStartGo(&gfxTask->list);
            osRecvMesg(&nusched.rspMQ, &msg, 1);
            mask = osSetIntMask(1);
            nusched.curGraphicsTask = NULL;
            osSetIntMask(mask);
            if (!(gfxTask->flags & 2)) {
                osRecvMesg(&nusched.rdpMQ, &msg, 1);
            }
        }
        osSendMesg(gfxTask->msgQ, gfxTask, 1);
    }
}

void nuScWaitTaskReady(NUScTask *task) {
    void *fb = task->framebuffer;
    NUScClient c;

    if (nusched.frameBufferNum == 1) {
        return;
    }
    while (osViGetCurrentFramebuffer() == fb || osViGetNextFramebuffer() == fb) {
        nuScAddClient(&c, &nusched.waitMQ, 1);
        osRecvMesg(&nusched.waitMQ, NULL, 1);
        nuScRemoveClient(&c);
    }
}

void nuScSetFrameBufferNum(u8 frameBufferNum) {
    nusched.frameBufferNum = frameBufferNum;
}

u8 nuScGetFrameRate(void) {
    return nusched.frameRate;
}

extern s32 nuGfxTaskSpool;
extern void (*nuGfxFunc)(s32);
extern void (*nuGfxPreNMIFunc)(void);
void nuGfxThread(void *arg) {
    NUScClient c;
    s16 *msg;

    osCreateMesgQueue(&nuGfxMesgQ, nuGfxMesgBuf, 8);
    nuScAddClient(&c, &nuGfxMesgQ, 3);
    while (1) {
        osRecvMesg(&nuGfxMesgQ, (OSMesg *)&msg, 1);
        switch (*msg) {
            case 1:
                if (nuGfxFunc != NULL) {
                    nuGfxFunc(nuGfxTaskSpool);
                }
                break;
            case 2:
                if (nuGfxPreNMIFunc != NULL) {
                    nuGfxPreNMIFunc();
                }
                break;
        }
    }
}

void nuGfxThreadStart(void) {
    osCreateThread(&GfxThread, 4, nuGfxThread, NULL, GfxStack + 0x2000 / sizeof(u64), 0x32);
    osStartThread(&GfxThread);
}
