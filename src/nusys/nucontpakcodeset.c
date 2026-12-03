#include "common.h"
#include "include_asm.h"
extern u16 nuContPakCompanyCode;
extern u32 nuContPakGameCode;

void nuContPakCodeSet(void *arg0, void *arg1) {
    bcopy(arg0, &nuContPakCompanyCode, 2);
    bcopy(arg1, &nuContPakGameCode, 4);
}
