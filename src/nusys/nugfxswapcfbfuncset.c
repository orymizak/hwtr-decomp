#include "common.h"
#include "ultra64.h"
#include "include_asm.h"

extern s32 nuGfxSwapCfbFunc;

void nuGfxSwapCfbFuncSet(s32 arg0) {
    s32 mask;

    mask = osSetIntMask(1);
    nuGfxSwapCfbFunc = arg0;
    osSetIntMask(mask);
}
