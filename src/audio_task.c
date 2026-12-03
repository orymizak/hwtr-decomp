#include "common.h"
#include "ultra64.h"
#include "nusys.h"

extern NUScTask gAudioTask;
extern u8 gAudioTaskFrame;
extern void (*gAudioTaskCallback)(s16, u8);
extern s8 gAudioTaskEnabled;
extern void *gAudioTaskHooks[];
extern OSMesg gAudioTaskSchedMesgBuf[4];
extern OSMesg gAudioTaskReplyMesgBuf[1];
extern OSMesgQueue gAudioTaskReplyMesgQ;
extern NUScClient gAudioTaskClient;
extern OSMesgQueue gAudioTaskSchedMesgQ;

s32 Snd_Init(void *);
s32 Snd_SetTaskHooks(void *);
void nuScAddClient(NUScClient *, OSMesgQueue *, u16);

void AudioTask_Init(void *config) {
    u8 *start = (u8 *)rspbootTextStart;

    gAudioTaskEnabled = 1;
    gAudioTask.msgQ = &gAudioTaskReplyMesgQ;
    gAudioTask.list.t.type = M_AUDTASK;
    gAudioTask.list.t.ucode_boot_size = (u8 *)rspbootTextEnd - start;
    gAudioTask.msg = NULL;
    gAudioTask.list.t.ucode_boot = (u64 *)start;
    gAudioTask.list.t.ucode_data_size = SP_UCODE_DATA_SIZE;
    gAudioTask.list.t.dram_stack = NULL;
    gAudioTask.list.t.dram_stack_size = 0;
    gAudioTask.list.t.output_buff = NULL;
    gAudioTask.list.t.output_buff_size = 0;
    gAudioTask.list.t.yield_data_ptr = NULL;
    gAudioTask.list.t.yield_data_size = 0;
    Snd_SetTaskHooks(gAudioTaskHooks);
    Snd_Init(config);
}

void AudioTask_CreateQueues(void) {
    osCreateMesgQueue(&gAudioTaskSchedMesgQ, gAudioTaskSchedMesgBuf, 4);
    osCreateMesgQueue(&gAudioTaskReplyMesgQ, gAudioTaskReplyMesgBuf, 1);
    nuScAddClient(&gAudioTaskClient, &gAudioTaskSchedMesgQ, NU_SC_RETRACE_N | NU_SC_PRENMI_N);
}

void AudioTask_WaitRetrace(void) {
    s16 *msg;

    for (;;) {
        osRecvMesg(&gAudioTaskSchedMesgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
        if (*msg == NU_SC_RETRACE_MSG) {
            return;
        }
        if (*msg == NU_SC_PRENMI_MSG) {
            if (gAudioTaskCallback != NULL) {
                gAudioTaskCallback(NU_SC_PRENMI_MSG, gAudioTaskFrame);
            }
            gAudioTaskFrame++;
        }
    }
}

void AudioTask_Run(u32 *a) {
    if ((*(u8 *)&gAudioTaskEnabled) == 1) {
        gAudioTask.list.t.data_ptr = (u64 *)a[0];
        gAudioTask.list.t.data_size = a[1];
        gAudioTask.list.t.ucode = (u64 *)a[2];
        gAudioTask.list.t.ucode_data = (u64 *)a[3];
        osSendMesg(&nusched.audioRequestMQ, &gAudioTask, OS_MESG_BLOCK);
        osRecvMesg(&gAudioTaskReplyMesgQ, NULL, OS_MESG_BLOCK);
    }
    if (gAudioTaskCallback != NULL && gAudioTaskFrame != 0) {
        gAudioTaskCallback(NU_SC_RETRACE_MSG, gAudioTaskFrame);
        gAudioTaskFrame++;
    }
}
