#include "common.h"
#include "n_audio.h"
#include "include_asm.h"

/* N64 Sound Tools (libmus) musConfig layout. */
typedef struct {
    /* 0x00 */ u32 controlFlag;
    /* 0x04 */ s32 channels;
    /* 0x08 */ void *sched;
    /* 0x0C */ s32 threadPriority;
    /* 0x10 */ u8 *heap;
    /* 0x14 */ s32 heapLength;
    /* 0x18 */ u8 *ptr;
    /* 0x1C */ u8 *wbk;
    /* 0x20 */ void *defaultFxbank;
    /* 0x24 */ s32 fifoLength;
    /* 0x28 */ s32 synUpdates;
    /* 0x2C */ s32 synOutputRate;
    /* 0x30 */ s32 synRspCmds;
    /* 0x34 */ s32 synRetraceCount;
    /* 0x38 */ s32 synNumDmaBufs;
    /* 0x3C */ s32 synDmaBufSize;
    /* 0x40 */ void *diskromHandle;
} SndConfig;

typedef struct { s32 data; s32 samples; } SndAudioBuf;

extern N_ALSynth gSndGlobals;
extern OSThread gSndManagerThread; /* audio manager thread */
extern s32 gSndCmdList;
extern SndAudioBuf *gSndAudioBufs;
extern s32 gSndManagerStack;
ALDMANew AudDma_Init(s32, s32);
ALHeap *SndHeap_Get(void);
void SndSyn_Init(void *, ALSynConfig *);
s32 Snd_InitFrameSize(s32, s32, s32, s32);
s32 SndHeap_Alloc(s32);
void Snd_ManagerThread(void *);

void Snd_CreateManager(SndConfig *c, s32 a1, u8 fx) {
    ALSynConfig sc;
    u32 i;
    s32 n;

    sc.maxVVoices = sc.maxPVoices = c->channels;
    sc.maxUpdates = c->synUpdates;
    sc.dmaproc = AudDma_Init(c->synNumDmaBufs, c->synDmaBufSize);
    sc.fxType = fx;
    sc.outputRate = osAiSetFrequency(c->synOutputRate);
    sc.heap = SndHeap_Get();
    SndSyn_Init(&gSndGlobals, &sc);
    n = Snd_InitFrameSize(c->synRetraceCount, sc.outputRate, a1, 15);
    gSndCmdList = SndHeap_Alloc(c->synRspCmds << 3);
    gSndAudioBufs = (SndAudioBuf *)SndHeap_Alloc(0x18);
    for (i = 0; i < 3; i++) {
        gSndAudioBufs[i].data = SndHeap_Alloc(n << 2);
    }
    gSndManagerStack = SndHeap_Alloc(0x2000);
    osCreateThread(&gSndManagerThread, 3, Snd_ManagerThread, NULL, (void *)(gSndManagerStack + 0x2000), c->threadPriority);
    osStartThread(&gSndManagerThread);
}


typedef struct { void *data; u32 size; void *ucode; void *ucode_data; } AudInfoT_;
typedef struct {
    void (*init)(void);
    void (*waitRetrace)(void);
    void (*runTask)(AudInfoT_ *);
} SndTaskHooks;
extern SndTaskHooks *gSndTaskHooks;
extern u8 n_aspMainTextStart[];
extern u8 n_aspMainDataStart[];
extern SndAudioBuf *gSndLastAudioBuf;
void AudDma_Update(void);
s32 Snd_GetFrameSamples(u32);

void Snd_ManagerThread(void *arg) {
    AudInfoT_ task;
    s32 cmdCount;
    u32 bufIdx;
    s32 len;
    u32 status;
    SndAudioBuf *buf;
    Acmd *cmdListEnd;

    task.data = (void *)gSndCmdList;
    task.ucode = n_aspMainTextStart;
    task.ucode_data = n_aspMainDataStart;

    bufIdx = 0;
    gSndTaskHooks->init();

    while (1) {
        do {
            gSndTaskHooks->waitRetrace();
            status = osAiGetStatus();
            len = osAiGetLength() >> 2;
        } while (status & 0x80000000);

        AudDma_Update();

        if (gSndLastAudioBuf != NULL && cmdCount != 0) {
            osAiSetNextBuffer((void *)gSndLastAudioBuf->data, gSndLastAudioBuf->samples << 2);
        }

        buf = &gSndAudioBufs[bufIdx];
        buf->samples = Snd_GetFrameSamples(len);
        cmdListEnd = n_alAudioFrame((Acmd *)gSndCmdList, &cmdCount, (s16 *)osVirtualToPhysical((void *)buf->data), buf->samples);

        if (cmdCount != 0) {
            task.size = (cmdListEnd - (Acmd *)gSndCmdList) * sizeof(Acmd);
            gSndTaskHooks->runTask(&task);
            gSndLastAudioBuf = buf;
        }

        bufIdx = (bufIdx + 1) % 3;
    }
}
