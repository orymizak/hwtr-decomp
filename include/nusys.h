#ifndef NUSYS_H
#define NUSYS_H

#include "ultra64.h"

/* NuSystem scheduler event message IDs and client mask bits. */
#define NU_SC_RETRACE_MSG 1
#define NU_SC_PRENMI_MSG  2
#define NU_SC_RETRACE_N   1
#define NU_SC_PRENMI_N    2

/* NuSystem scheduler task (nusys.h): an OSTask plus the scheduler's bookkeeping. */
typedef struct NUScTask_s {
    /* 0x00 */ struct NUScTask_s *next;
    /* 0x04 */ u32 state;
    /* 0x08 */ u32 flags;
    /* 0x0C */ void *framebuffer;
    /* 0x10 */ OSTask list;
    /* 0x50 */ OSMesgQueue *msgQ;
    /* 0x54 */ OSMesg msg;
} NUScTask; /* size = 0x58 */

typedef struct NUScClient_s {
    /* 0x00 */ struct NUScClient_s *next;
    /* 0x04 */ OSMesgQueue *msgQ;
    /* 0x08 */ s16 msgType;
} NUScClient; /* size = 0x0C */

typedef struct NUSched_s {
    /* 0x000 */ s16 retraceMsg;
    /* 0x002 */ s16 prenmiMsg;
    /* 0x004 */ OSMesgQueue audioRequestMQ;
    /* 0x01C */ OSMesg audioRequestBuf[8];
    /* 0x03C */ OSMesgQueue graphicsRequestMQ;
    /* 0x054 */ OSMesg graphicsRequestBuf[8];
    /* 0x074 */ OSMesgQueue retraceMQ;
    /* 0x08C */ OSMesg retraceBuf[8];
    /* 0x0AC */ OSMesgQueue rspMQ;
    /* 0x0C4 */ OSMesg rspBuf[8];
    /* 0x0E4 */ OSMesgQueue rdpMQ;
    /* 0x0FC */ OSMesg rdpBuf[8];
    /* 0x11C */ OSMesgQueue waitMQ;
    /* 0x134 */ OSMesg waitBuf[8];
    /* 0x158 */ OSThread schedulerThread;
    /* 0x308 */ OSThread audioThread;
    /* 0x4B8 */ OSThread graphicsThread;
    /* 0x668 */ NUScClient *clientList;
    /* 0x66C */ NUScTask *curGraphicsTask;
    /* 0x670 */ NUScTask *curAudioTask;
    /* 0x674 */ NUScTask *graphicsTaskSuspended;
    /* 0x678 */ u32 retraceCount;
    /* 0x67C */ u8 frameRate;
    /* 0x67D */ u8 frameBufferNum;
} NUSched; /* size = 0x680 */

typedef struct NUContPakFile_s {
    /* 0x00 */ OSPfs *pfs;
    /* 0x04 */ s32 file_no;
    /* 0x08 */ s32 error;
    /* 0x0C */ u32 type;
} NUContPakFile; /* size = 0x10 */

typedef struct NUContRmbCtl_s {
    /* 0x00 */ u16 freq;
    /* 0x02 */ u16 frame;
    /* 0x04 */ u16 counter;
    /* 0x06 */ u8 state;
    /* 0x07 */ u8 mode;
    /* 0x08 */ u8 autorun;
    /* 0x09 */ u8 type;
} NUContRmbCtl; /* size = 0x0A */

typedef struct NUSiCallBackList_s {
    /* 0x00 */ struct NUSiCallBackList_s *next;
    /* 0x04 */ void **func;
    /* 0x08 */ u16 majorNo;
    /* 0x0A */ u8 funcNum;
} NUSiCallBackList; /* size = 0x0C */

extern NUSched nusched;

#endif
