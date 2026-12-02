#include "common.h"
#include "ultra64.h"
#include "nusys.h"
#include "include_asm.h"

extern NUSiCallBackList *nuSiCallBackList;
extern OSMesgQueue nuSiMesgQ;
extern OSMesg nuSiMesgBuf[8];
extern OSThread siMgrThread;
extern u64 siMgrStack[0x2000 / sizeof(u64)];
extern OSMesgQueue nuSiMgrMesgQ;

void nuSiMgrThread(void *arg);
typedef struct { u16 cmd; OSMesgQueue *mq; s32 result; void *args; } ReqI_;
s32 nuSiSendMesg(u16 cmd, void *args);

void nuContRmbForceStop(void) {
    nuSiSendMesg(0x304, 0);
}

void nuContRmbForceStopEnd(void) {
    nuSiSendMesg(0x305, 0);
}

u8 nuSiMgrInit(void) {
    OSContStatus status[4];
    u8 pattern;

    osCreateMesgQueue(&nuSiMesgQ, nuSiMesgBuf, 8);
    osSetEventMesg(5, &nuSiMesgQ, 0);
    osContInit(&nuSiMesgQ, &pattern, status);
    osCreateThread(&siMgrThread, 5, nuSiMgrThread, 0, siMgrStack + 0x2000 / sizeof(u64), 0x73);
    osStartThread(&siMgrThread);
    return pattern;
}

s32 nuSiSendMesg(u16 cmd, void *args) {
    OSMesgQueue mq;
    ReqI_ req;
    OSMesg msgbuf;

    req.cmd = cmd;
    req.args = args;
    req.mq = &mq;
    osCreateMesgQueue(&mq, &msgbuf, 1);
    osSendMesg(&nuSiMgrMesgQ, &req, 1);
    osRecvMesg(&mq, 0, 1);
    return req.result;
}

void nuSiMgrStop(void) {
    nuSiSendMesg(0x7F00, 0);
}

void nuSiMgrRestart(void) {
    osStartThread(&siMgrThread);
}

typedef struct { s16 mesg; u8 p2[2]; OSMesgQueue *rtnMesgQ; s32 error; } SiMesgT_;
void nuScAddClient(NUScClient *c, OSMesgQueue *mq, u16 flags);
void nuScResetClientMesgType(NUScClient *c, s16 msgType);

void nuSiMgrThread(void *arg) {
    NUScClient client;
    OSMesg buf[8];
    SiMesgT_ *msg;
    NUSiCallBackList **cb;
    s32 ret;
    u16 major;
    u16 minor;

    osCreateMesgQueue(&nuSiMgrMesgQ, buf, 8);
    nuScAddClient(&client, &nuSiMgrMesgQ, 1);
    while (1) {
        osRecvMesg(&nuSiMgrMesgQ, (OSMesg *)&msg, 1);
        cb = &nuSiCallBackList;
        switch (msg->mesg) {
        case 1:
            while (*cb) {
                if ((*cb)->func[0]) {
                    ret = ((s32 (*)(SiMesgT_ *))(*cb)->func[0])(msg);
                }
                if (ret) {
                    break;
                }
                cb = &(*cb)->next;
            }
            break;
        case 0x7F00:
            osSendMesg(msg->rtnMesgQ, 0, 1);
            nuScResetClientMesgType(&client, 0);
            osStopThread(0);
            nuScResetClientMesgType(&client, 1);
            break;
        default:
            major = msg->mesg & 0xFF00;
            minor = msg->mesg & 0xFF;
            while (*cb) {
                if ((*cb)->majorNo == major) {
                    if (minor < (*cb)->funcNum) {
                        msg->error = ((s32 (*)(SiMesgT_ *))(*cb)->func[minor])(msg);
                    }
                    if (msg->rtnMesgQ) {
                        osSendMesg(msg->rtnMesgQ, 0, 1);
                    }
                    break;
                }
                cb = &(*cb)->next;
            }
            break;
        }
    }
}

void nuSiCallBackAdd(NUSiCallBackList *n) {
    NUSiCallBackList **pp = &nuSiCallBackList;
    s32 cnt;
    s32 mask;

    while (*pp != NULL) {
        if ((*pp)->majorNo == n->majorNo) {
            return;
        }
        pp = &(*pp)->next;
    }
    for (cnt = 1; n->func[cnt] != NULL; cnt++) {
    }
    mask = osSetIntMask(1);
    *pp = n;
    n->next = NULL;
    n->funcNum = cnt;
    osSetIntMask(mask);
}

void nuSiCallBackRemove(NUSiCallBackList *n) {
    NUSiCallBackList **pp;
    s32 mask;

    pp = &nuSiCallBackList;
    while (*pp != NULL) {
        if ((*pp)->next == n) {
            mask = osSetIntMask(1);
            (*pp)->next = n->next;
            n->next = NULL;
            osSetIntMask(mask);
            return;
        }
        pp = &(*pp)->next;
    }
}
