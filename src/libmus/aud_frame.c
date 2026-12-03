#include "common.h"

extern s32 gSndFrameAdjustOk;
extern s32 gSndFrameSamples;
extern s32 gSndMinFrameSamples;
extern s32 gSndMaxFrameSamples;
extern u32 gSndExtraSamples;

s32 Snd_InitFrameSize(s32 a0, s32 a1, u32 a2, s32 a3) {
    u32 samples;
    u32 extra;
    s32 step;
    s32 frame;

    samples = ((u32)(((a0 * a1) + a2) - 1)) / a2;
    frame = ((samples / 184) + 1) * 184;
    extra = ((u32)(frame * a3)) / 100;
    gSndFrameSamples = frame;
    step = 184;
    gSndMinFrameSamples = frame - 184;
    gSndMaxFrameSamples = frame + step;
    gSndExtraSamples = extra;
    return frame + (extra + step);
}

s32 Snd_GetFrameSamples(u32 arg0) {
    if ((u32)(gSndExtraSamples + 0xB8) < arg0) {
        if (gSndFrameAdjustOk != 0) {
            gSndFrameAdjustOk = 0;
            return gSndMinFrameSamples;
        }
        goto block_7;
    }
    if (arg0 < (u32)gSndExtraSamples) {
        if (gSndFrameAdjustOk != 0) {
            gSndFrameAdjustOk = 0;
            return gSndMaxFrameSamples;
        }
        goto block_7;
    }
    gSndFrameAdjustOk = 1;
block_7:
    return gSndFrameSamples;
}
