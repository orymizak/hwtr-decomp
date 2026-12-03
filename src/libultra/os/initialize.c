#include "common.h"
#include "include_asm.h"
#include "PR/os_pi.h"
#include "PR/rcp.h"
typedef struct { u32 inst1; u32 inst2; u32 inst3; u32 inst4; } ExcVecI_;
extern ExcVecI_ __osExceptionPreamble;
extern u32 __osFinalrom;
extern u64 osClockRate;
extern s32 osViClock;
extern s32 osResetType;
extern s32 osTvType;
extern u8 osAppNMIBuffer[];
u32 __osGetSR(void);
void __osSetSR(u32);
void __osSetFpcCsr(u32);
void __osSetWatchLo(u32);
s32 __osSiRawReadIo(u32, u32 *);
s32 __osSiRawWriteIo(u32, u32);
void osWritebackDCache(void *, s32);
void osInvalICache(void *, s32);
void osUnmapTLBAll(void);
void osMapTLBRdb(void);
void bzero(void *, s32);
u32 __osGetCause(void);
extern OSPiHandle __Dom1SpeedParam;
extern OSPiHandle __Dom2SpeedParam;



u32 osGetMemSize(void) {
    volatile u32 *ptr;
    u32 size = 0x400000;
    u32 data0;
    u32 data1;

    while (size < 0x800000) {
        ptr = (volatile u32 *)(0xA0000000 + size);
        data0 = *ptr;
        data1 = ptr[0x100000 / 4 - 1];
        *ptr ^= ~0;
        ptr[0x100000 / 4 - 1] ^= ~0;
        if ((*ptr != (data0 ^ ~0)) || (ptr[0x100000 / 4 - 1] != (data1 ^ ~0))) {
            return size;
        }
        *ptr = data0;
        ptr[0x100000 / 4 - 1] = data1;
        size += 0x100000;
    }
    return size;
}

void __createSpeedParam(void);
void osInitialize(void) {
    u32 pifdata;

    __osFinalrom = 1;
    __osSetSR(__osGetSR() | 0x20000000);
    __osSetFpcCsr(0x01000800);
    __osSetWatchLo(0x04900000);
    while (__osSiRawReadIo(0x1FC007FC, &pifdata)) {
    }
    while (__osSiRawWriteIo(0x1FC007FC, pifdata | 8)) {
    }
    *(ExcVecI_ *)0x80000000 = __osExceptionPreamble;
    *(ExcVecI_ *)0x80000080 = __osExceptionPreamble;
    *(ExcVecI_ *)0x80000100 = __osExceptionPreamble;
    *(ExcVecI_ *)0x80000180 = __osExceptionPreamble;
    osWritebackDCache((void *)0x80000000, 0x190);
    osInvalICache((void *)0x80000000, 0x190);
    __createSpeedParam();
    osUnmapTLBAll();
    osMapTLBRdb();
    osClockRate = osClockRate * 3 / 4;
    if (osResetType == 0) {
        bzero(osAppNMIBuffer, 0x40);
    }
    if (osTvType == 0) {
        osViClock = 0x2F5B2D2;
    } else if (osTvType == 2) {
        osViClock = 0x2E6025C;
    } else {
        osViClock = 0x2E6D354;
    }
    if (__osGetCause() & 0x1000) {
        while (1) {
        }
    }
    *(volatile u32 *)0xA4500008 = 1;
    *(volatile u32 *)0xA4500010 = 0x3FFF;
    *(volatile u32 *)0xA4500014 = 0xF;
}

void __createSpeedParam(void) {
    __Dom1SpeedParam.type = DEVICE_TYPE_INIT;
    __Dom2SpeedParam.type = DEVICE_TYPE_INIT;
    __Dom1SpeedParam.latency = IO_READ(PI_BSD_DOM1_LAT_REG);
    __Dom1SpeedParam.pulse = IO_READ(PI_BSD_DOM1_PWD_REG);
    __Dom1SpeedParam.pageSize = IO_READ(PI_BSD_DOM1_PGS_REG);
    __Dom1SpeedParam.relDuration = IO_READ(PI_BSD_DOM1_RLS_REG);
    __Dom2SpeedParam.latency = IO_READ(PI_BSD_DOM2_LAT_REG);
    __Dom2SpeedParam.pulse = IO_READ(PI_BSD_DOM2_PWD_REG);
    __Dom2SpeedParam.pageSize = IO_READ(PI_BSD_DOM2_PGS_REG);
    __Dom2SpeedParam.relDuration = IO_READ(PI_BSD_DOM2_RLS_REG);
}
