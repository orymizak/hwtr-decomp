#ifndef FSM_H
#define FSM_H

#include "common.h"

/* Finite state machine transition rule (0x04): on event id, go to states[target]. */
typedef struct {
    /* 0x00 */ s16 id;
    /* 0x02 */ s16 target;
} FsmTrans; /* size = 0x04 */

/* Finite state machine state descriptor (0x14). */
typedef struct {
    /* 0x00 */ void (**enter)(void);
    /* 0x04 */ void (**update)(void);
    /* 0x08 */ void (**exit)(void);
    /* 0x0C */ FsmTrans *trans;
    /* 0x10 */ s8 nEnter;
    /* 0x11 */ s8 nUpdate;
    /* 0x12 */ s8 nExit;
    /* 0x13 */ s8 nTrans;
} FsmState; /* size = 0x14 */

/* Finite state machine runtime instance (0x18). */
typedef struct {
    /* 0x00 */ FsmState **states;
    /* 0x04 */ s16 startState;
    /* 0x06 */ s16 endState;
    /* 0x08 */ FsmState *cur;
    /* 0x0C */ FsmState *next;
    /* 0x10 */ FsmState *end;
    /* 0x14 */ s16 phase;
    /* 0x16 */ s16 trigger; /* pending event id, -1 when none */
} Fsm; /* size = 0x18 */

s32 Fsm_Reset(Fsm *f);
s32 Fsm_Trigger(Fsm *f, s32 id);
s32 Fsm_Update(Fsm *f);

#endif
