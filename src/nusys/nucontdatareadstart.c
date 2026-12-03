#include "common.h"
#include "ultra64.h"
#include "include_asm.h"
extern u8 nuContDataReadStart_mesg;
extern OSMesgQueue nuSiMgrMesgQ;

void nuContDataReadStart(void) {
    osSendMesg(&nuSiMgrMesgQ, &nuContDataReadStart_mesg, 1);
}
