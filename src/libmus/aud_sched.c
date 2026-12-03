#include "common.h"
#include "ultra64.h"
#include "PR/sched.h"
#include "include_asm.h"
/* Scheduler client of the audio thread: retrace/PRENMI messages arrive on msgQ, the end of an
 * audio RSP task on taskMsgQ. */
typedef struct {
    /* 0x00 */ OSScClient client;
    /* 0x08 */ OSMesgQueue msgQ;
    /* 0x20 */ OSMesg msgBuf[4];
    /* 0x30 */ OSMesgQueue taskMsgQ;
    /* 0x48 */ OSMesg taskMsgBuf[4];
} AudClient; /* size = 0x58 */
typedef struct { void *data; u32 size; void *ucode; void *ucode_data; } AudInfoT_;
void *SndHeap_Alloc(s32 size);
extern AudClient *gAudClient;

extern OSSched *gAudSched;

void Snd_SetScheduler(OSSched *sc) {
    gAudSched = sc;
}

void AudClient_Init(void) {
    AudClient *c;

    c = SndHeap_Alloc(sizeof(AudClient));
    gAudClient = c;
    osCreateMesgQueue(&c->msgQ, c->msgBuf, 4);
    osCreateMesgQueue(&gAudClient->taskMsgQ, gAudClient->taskMsgBuf, 4);
    osScAddClient(gAudSched, &gAudClient->client, &gAudClient->msgQ);
}

void AudClient_WaitRetrace(void) {
    s16 *msg;

    do {
        osRecvMesg(&gAudClient->msgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
        osRecvMesg(&gAudClient->msgQ, NULL, OS_MESG_NOBLOCK);
    } while (*msg != OS_SC_RETRACE_MSG);
}

void AudClient_RunTask(AudInfoT_ *a) {
    OSScTask t;
    u8 msg[0x20];

    t.next = 0;
    t.msgQ = &gAudClient->taskMsgQ;
    t.msg = msg;
    t.flags = OS_SC_NEEDS_RSP;
    t.list.t.data_ptr = a->data;
    t.list.t.data_size = a->size;
    t.list.t.type = M_AUDTASK;
    t.list.t.ucode_boot = (u64 *)rspbootTextStart;
    t.list.t.ucode_boot_size = (u8 *)rspbootTextEnd - (u8 *)rspbootTextStart;
    t.list.t.flags = 0;
    t.list.t.ucode = a->ucode;
    t.list.t.ucode_data = a->ucode_data;
    t.list.t.ucode_size = 0x1000;
    t.list.t.ucode_data_size = 0x800;
    t.list.t.dram_stack = NULL;
    t.list.t.dram_stack_size = 0;
    t.list.t.output_buff = NULL;
    t.list.t.output_buff_size = NULL;
    t.list.t.yield_data_ptr = NULL;
    t.list.t.yield_data_size = 0;
    osSendMesg(osScGetCmdQ(gAudSched), &t, OS_MESG_BLOCK);
    osRecvMesg(&gAudClient->taskMsgQ, NULL, OS_MESG_BLOCK);
}
