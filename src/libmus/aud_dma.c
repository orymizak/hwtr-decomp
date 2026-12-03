#include "common.h"
#include "ultra64.h"

/* Cached ROM DMA buffer (sample data for the synthesizer). The in-use list is sorted by address. */
typedef struct AudDmaBuffer_s {
    /* 0x00 */ struct AudDmaBuffer_s *prev;
    /* 0x04 */ struct AudDmaBuffer_s *next;
    /* 0x08 */ s32 frame;      /* frames left before it can be reused */
    /* 0x0C */ u32 addr;       /* ROM address of the cached data */
    /* 0x10 */ u8 *ptr;        /* the buffer */
} AudDmaBuffer;
#include "include_asm.h"
extern AudDmaBuffer *gAudDmaUsedList; /* buffers in use */
extern AudDmaBuffer *gAudDmaFreeList; /* free buffers */
extern s32 gAudDmaPendingCount;
extern OSMesgQueue gAudDmaMesgQ;

AudDmaBuffer *AudDma_Find();
u32 AudDma_Callback(u32 addr);

extern OSPiHandle *gAudDmaRomHandle;
extern s32 gAudDmaBufSize;
extern OSIoMesg *gAudDmaIoMesgs;
extern AudDmaBuffer *gAudDmaBuffers;
extern OSMesg *gAudDmaMesgBuf;
void *SndHeap_Alloc(s32);
void Snd_MemSet(void *, u8, s32);
s32 *AudDma_New(void);
/* Sets up the ROM DMA cache: n buffers of size bytes in a doubly linked free list, plus the PI
 * message queue; returns the cached-DMA callback. */
void *AudDma_Init(s32 n, s32 size) {
    s32 i;

    gAudDmaRomHandle = osCartRomInit();
    gAudDmaIoMesgs = SndHeap_Alloc(n * 48);
    gAudDmaMesgBuf = SndHeap_Alloc(n * 8);
    gAudDmaBuffers = SndHeap_Alloc(n * 20);
    Snd_MemSet(gAudDmaBuffers, 0, n * 20);
    for (i = 0; i < n - 1; i++) {
        gAudDmaBuffers[i].next = &gAudDmaBuffers[i] + 1;
        gAudDmaBuffers[i].next->prev = &gAudDmaBuffers[i];
        gAudDmaBuffers[i].ptr = (u8 *)SndHeap_Alloc(size);
        gAudDmaBuffers[i].addr = -1;
    }
    gAudDmaBuffers[i].ptr = (u8 *)SndHeap_Alloc(size);
    gAudDmaBuffers[i].addr = -1;
    gAudDmaBufSize = size;
    gAudDmaPendingCount = 0;
    gAudDmaUsedList = NULL;
    gAudDmaFreeList = gAudDmaBuffers;
    osCreateMesgQueue(&gAudDmaMesgQ, gAudDmaMesgBuf, n * 2);
    return AudDma_New;
}

/* Once per frame: drains the finished DMA messages and frees the buffers not used for 2 frames. */
void AudDma_Update(void) {
    s32 msg;
    AudDmaBuffer *b;
    AudDmaBuffer *next;

    if (gAudDmaPendingCount != 0) {
        do {
            osRecvMesg(&gAudDmaMesgQ, (OSMesg *)&msg, OS_MESG_NOBLOCK);
        } while (--gAudDmaPendingCount != 0);
    }
    b = gAudDmaUsedList;
    if (b != NULL) {
        do {
            if (--b->frame == 0) {
                /* unused for long enough: unlink it and put it on the free list */
                next = b->next;
                if (next != NULL) {
                    next->prev = b->prev;
                }
                if (b->prev != NULL) {
                    b->prev->next = b->next;
                } else {
                    gAudDmaUsedList = b->next;
                }
                b->prev = NULL;
                {
                    AudDmaBuffer *free = gAudDmaFreeList;

                    gAudDmaFreeList = b;
                    b->next = free;
                }
                b = next;
            } else {
                b = b->next;
            }
        } while (b != NULL);
    }
}

s32 *AudDma_New(void) {
    return (s32 *)AudDma_Callback;
}

u32 AudDma_Callback(u32 addr) {
    AudDmaBuffer *s = AudDma_Find(addr);

    if (s == 0) {
        return osVirtualToPhysical((void *)addr);
    }
    if ((addr & 0xFF000000) == 0xFF000000) {
        addr &= 0xFFFFFF;
        addr += 0x140000;
    }
    return osVirtualToPhysical((void *)(s->ptr + addr - s->addr));
}

extern OSPiHandle *gSndDiskRomHandle;
extern s32 gSndControlFlag;

AudDmaBuffer *AudDma_Find(u32 addr, s32 len) {
    OSPiHandle *h;
    AudDmaBuffer *dp;
    AudDmaBuffer *last;
    AudDmaBuffer *fp;
    AudDmaBuffer *n;
    u32 end;
    OSIoMesg *m;

    if ((addr & 0xFF000000) == 0xFF000000) {
        h = gSndDiskRomHandle;
        addr &= 0xFFFFFF;
        addr += 0x140000;
    } else {
        if (gSndControlFlag & 1) {
            return NULL;
        }
        h = gAudDmaRomHandle;
    }
    end = addr + len;
    last = NULL;
    for (dp = gAudDmaUsedList; dp != NULL; dp = dp->next) {
        if (addr < dp->addr) {
            break;
        }
        if (!(dp->addr + gAudDmaBufSize < end)) {
            dp->frame = 2;
            return dp;
        }
        last = dp;
    }
    fp = gAudDmaFreeList;
    if (fp == NULL) {
        return gAudDmaUsedList;
    }
    gAudDmaFreeList = fp->next;
    if (last != NULL) {
        n = last->next;
        fp->next = n;
        if (n != NULL) {
            n->prev = fp;
        }
        fp->prev = last;
        last->next = fp;
    } else {
        fp->prev = NULL;
        fp->next = gAudDmaUsedList;
        if (gAudDmaUsedList != NULL) {
            gAudDmaUsedList->prev = fp;
        }
        gAudDmaUsedList = fp;
    }
    fp->addr = addr & ~1;
    fp->frame = 2;
    m = &gAudDmaIoMesgs[gAudDmaPendingCount++];
    m->hdr.pri = OS_MESG_PRI_NORMAL;
    m->hdr.retQueue = &gAudDmaMesgQ;
    m->dramAddr = fp->ptr;
    m->devAddr = fp->addr;
    m->size = gAudDmaBufSize;
    osEPiStartDma(h, m, OS_READ);
    return fp;
}
