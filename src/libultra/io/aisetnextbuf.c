#include "common.h"
#include "include_asm.h"
extern u8 osAiSetNextBuffer_hdwrBugFlag;
s32 __osAiDeviceBusy(void);
u32 osVirtualToPhysical(void *);



s32 osAiSetNextBuffer(void *bufPtr, u32 size) {
    char *bptr;

    if (__osAiDeviceBusy()) {
        return -1;
    }
    bptr = bufPtr;
    if (osAiSetNextBuffer_hdwrBugFlag != 0) {
        bptr -= 0x2000;
    }
    if ((((u32)bufPtr + size) & 0x1FFF) == 0) {
        osAiSetNextBuffer_hdwrBugFlag = 1;
    } else {
        osAiSetNextBuffer_hdwrBugFlag = 0;
    }
    *(volatile u32 *)0xA4500000 = osVirtualToPhysical(bptr);
    *(volatile u32 *)0xA4500004 = size;
    return 0;
}
