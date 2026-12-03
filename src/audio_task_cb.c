#include "common.h"
#include "ultra64.h"

extern void (*gAudioTaskCallback)(s16, s32);

/* Sets the audio task event callback with interrupts masked (OS_IM_NONE). */
void AudioTask_SetCallback(void (*callback)(s16, s32)) {
    OSIntMask mask;

    mask = osSetIntMask(OS_IM_NONE);
    gAudioTaskCallback = callback;
    osSetIntMask(mask);
}
