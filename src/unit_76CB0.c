#include "common.h"
#include "ultra64.h"
#include "include_asm.h"

extern u32 *nuGfxCfb;
extern u32 nuGfxCfbNum;
extern u32 nuGfxCfbCounter;
extern u32 nuGfxCfb_ptr;
void nuGfxRetraceWait(s32);
void nuScSetFrameBufferNum(u8);

void nuGfxSetCfb(u32 *fb, u32 num) {
    u32 i;

    nuGfxCfb = fb;
    nuGfxCfbNum = num;
    nuGfxCfbCounter = 0;
    nuGfxCfb_ptr = fb[0];
    nuGfxRetraceWait(1);
    nuScSetFrameBufferNum(num);
    if (num > 1) {
        for (i = 0; i < num - 1; i++) {
            if (nuGfxCfb[i] != nuGfxCfb[i + 1]) {
                break;
            }
        }
        if (i == num - 1) {
            nuScSetFrameBufferNum(1);
        } else {
            for (i = 0; i < num; i++) {
                if (osViGetCurrentFramebuffer() != (void *)nuGfxCfb[i]) {
                    nuGfxCfbCounter = i;
                    nuGfxCfb_ptr = nuGfxCfb[i];
                    break;
                }
            }
        }
    }
}
