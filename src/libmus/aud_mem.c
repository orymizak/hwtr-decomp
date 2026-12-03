#include "common.h"
#include "ultra64.h"
#include "PR/libaudio.h"
#include "include_asm.h"

extern ALHeap gSndHeap;

void Snd_MemSet(void *arg0, u8 arg1, s32 arg2);

void SndHeap_Init(s32 arg0, s32 arg1) {
    Snd_MemSet((void *) arg0, 0U, arg1);
    alHeapInit(&gSndHeap, (u8 *) arg0, arg1);
}

void *SndHeap_Alloc(s32 arg0) {
    return alHeapDBAlloc(NULL, 0, &gSndHeap, 1, arg0);
}

s32 SndHeap_GetUsed(void) {
    return gSndHeap.cur - gSndHeap.base;
}

ALHeap *SndHeap_Get(void) {
    return &gSndHeap;
}

void Snd_MemSet(void *arg0, u8 arg1, s32 arg2) {
    u8 unused[1];
    u8 *p = arg0;
    s32 i;

    for (i = arg2 - 1; i != -1; i--) {
        *p++ = arg1;
    }
}

void Snd_MemMove(u8 *dst, u8 *src, s32 n) {
    if (src < dst) {
        dst += n;
        src += n;
        for (n--; n != -1; n--) {
            *--dst = *--src;
        }
    } else {
        for (n--; n != -1; n--) {
            *dst++ = *src++;
        }
    }
}
