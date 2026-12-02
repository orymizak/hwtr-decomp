#include "common.h"
#include "include_asm.h"

extern s32 n_alGlobals;
extern s32 n_syn;

void n_alInit(s32 arg0, s32 arg1) {
    if (n_alGlobals == 0) {
        n_alGlobals = arg0;
        if (n_syn == 0) {
            n_syn = arg0;
            n_alSynNew(arg1);
        }
    }
}

void n_alClose(void) {
    if (n_alGlobals != 0) {
        n_alSynDelete();
        n_alGlobals = 0;
        n_syn = 0;
    }
}
