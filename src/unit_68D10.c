#include "common.h"
#include "input.h"
#include "include_asm.h"
u8 Menu_HandlePad1(u16 mask);
extern void (*sysSfxPlay)(s32, s32, f32, f32);
u8 Menu_HandlePad2(u16 mask);
extern void (*sysInputUpdate)(s32);
extern u8 gMenuKeyDown[4][14]; /* per pad, KEY_UP..KEY_A_OR_START: key was down at the last check */
s32 Fsm_Trigger(void *,s32);
extern u8 gMenuFsm;

extern s32 (*sysInputIsKeyHeld)(s32);
extern s32 gCheatBufferP1;
extern s32 gCheatBufferP2;
extern s32 gMenuIdleTime;
extern s32 (*sysTimeGetMillis)();
extern s32 gMenuTimer;

void Menu_Advance(void) {
    Fsm_Trigger(&gMenuFsm, 0x11);
}

s32 Menu_IsKeyHeld(s32 arg0) {
    return sysInputIsKeyHeld(arg0 & 0xFF) & 0xFF;
}

s32 *Cheat_GetBufferP1(void) {
    return &gCheatBufferP1;
}

s32 *Cheat_GetBufferP2(void) {
    return &gCheatBufferP2;
}

void Cheat_ClearP1(void) {
    u32 i;

    for (i = 0; i < 8; i++) {
        ((u8 *)&gCheatBufferP1)[i] = ' ';
    }
}

void Cheat_ClearP2(void) {
    u32 i;

    for (i = 0; i < 8; i++) {
        ((u8 *)&gCheatBufferP2)[i] = ' ';
    }
}

void Cheat_PushKey(u8 player, s8 c) {
    u8 *buf;
    u8 *p;

    buf = (u8 *)&gCheatBufferP2;
    p = (u8 *)&gCheatBufferP2;
    if (!player) {
        buf = (u8 *)&gCheatBufferP1;
        p = (u8 *)&gCheatBufferP1;
    }
    do {
        p[0] = p[1];
        p++;
    } while (p < buf + 7);
    buf[7] = c;
    buf[8] = 0;
}

u8 Input_PressedOnce(u8 i, s32 k) {
    s32 j = k - KEY_UP;

    if ((u8)sysInputIsKeyHeld(i) != 0) {
        if (gMenuKeyDown[i][j] == 0) {
            gMenuKeyDown[i][j] = 1;
            return 1;
        }
        return 0;
    }
    gMenuKeyDown[i][j] = 0;
    return 0;
}


void Menu_TickEverySecond(void) {
    s32 (**fp)() = &sysTimeGetMillis;

    if ((u32)((*fp)() - gMenuTimer) >= 1000) {
        gMenuTimer = (*fp)();
        Fsm_Trigger(&gMenuFsm, 0x7C);
    }
}

void Menu_Timeout3s(void) {
    s32 (**fp)() = &sysTimeGetMillis;

    if ((u32)((*fp)() - gMenuTimer) >= 3000) {
        gMenuTimer = (*fp)();
        Fsm_Trigger(&gMenuFsm, 0x2D);
    }
}


void Menu_Timeout5s(void) {
    s32 (**fp)() = &sysTimeGetMillis;

    if ((u32)((*fp)() - gMenuTimer) >= 5000) {
        gMenuTimer = (*fp)();
        Fsm_Trigger(&gMenuFsm, 0x18);
    }
}


void Menu_Timeout30s(void) {
    s32 (**fp)() = &sysTimeGetMillis;

    if ((u32)((*fp)() - gMenuTimer) >= 30000) {
        gMenuTimer = (*fp)();
        Fsm_Trigger(&gMenuFsm, 0x2E);
    }
}


void Menu_CheckIdleTimeout(void) {
    if ((u32) (sysTimeGetMillis() - gMenuIdleTime) >= 0x1388U) {
        Fsm_Trigger(&gMenuFsm, 0x10);
    }
}

void Menu_IdleTimeout30s(void) {
    if ((u32) (sysTimeGetMillis() - gMenuIdleTime) >= 0x7530U) {
        Fsm_Trigger(&gMenuFsm, 0x38);
    }
}

void Menu_ResetIdleTimer(void) {
    gMenuIdleTime = sysTimeGetMillis();
}

void Menu_StartTimer(void) {
    gMenuTimer = sysTimeGetMillis();
}

/* Menu input for controller 1: newly pressed buttons allowed by mask play the menu sound and a
 * voice line; the other buttons feed the cheat-code buffer. Returns 1 if anything was pressed. */
u8 Menu_HandlePad1(u16 mask) {
    u8 hit = 0;

    sysInputUpdate(0);
    if (Input_PressedOnce(0, KEY_UP) && (mask & 0x1)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x2E, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 6);
    }
    if (Input_PressedOnce(0, KEY_DOWN) && (mask & 0x2)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x2F, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 8);
    }
    if (Input_PressedOnce(0, KEY_A) && (mask & 0x10)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x32, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 2);
    }
    if (Input_PressedOnce(0, KEY_B) && (mask & 0x20)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x33, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 0);
    }
    if (Input_PressedOnce(0, KEY_RIGHT) && (mask & 0x8)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x31, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 12);
    }
    if (Input_PressedOnce(0, KEY_LEFT) && (mask & 0x4)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x30, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 10);
    }
    if (Input_PressedOnce(0, KEY_START) && (mask & 0x40)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x32, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 4);
    }
    if (Input_PressedOnce(0, KEY_C_UP)) {
        hit = 1;
        Cheat_PushKey(0, 0x31);
    }
    if (Input_PressedOnce(0, KEY_C_DOWN)) {
        hit = 1;
        Cheat_PushKey(0, 0x32);
    }
    if (Input_PressedOnce(0, KEY_Z)) {
        hit = 1;
        Cheat_PushKey(0, 0x33);
        Fsm_Trigger(&gMenuFsm, 0xE);
    }
    if (Input_PressedOnce(0, KEY_R)) {
        hit = 1;
        Cheat_PushKey(0, 0x34);
        Fsm_Trigger(&gMenuFsm, 0x62);
    }
    if (Input_PressedOnce(0, KEY_C_LEFT)) {
        hit = 1;
        Cheat_PushKey(0, 0x35);
    }
    if (Input_PressedOnce(0, KEY_C_RIGHT)) {
        hit = 1;
        Cheat_PushKey(0, 0x36);
    }
    return hit;
}

/* Menu input for controller 2: newly pressed buttons allowed by mask play the menu sound and a
 * voice line; the other buttons feed the cheat-code buffer. Returns 1 if anything was pressed. */
u8 Menu_HandlePad2(u16 mask) {
    u8 hit = 0;

    sysInputUpdate(1);
    if (Input_PressedOnce(1, KEY_UP) && (mask & 0x1)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x2E, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 7);
    }
    if (Input_PressedOnce(1, KEY_DOWN) && (mask & 0x2)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x2F, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 9);
    }
    if (Input_PressedOnce(1, KEY_A) && (mask & 0x10)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x32, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 3);
    }
    if (Input_PressedOnce(1, KEY_B) && (mask & 0x20)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x33, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 1);
    }
    if (Input_PressedOnce(1, KEY_RIGHT) && (mask & 0x8)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x31, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 13);
    }
    if (Input_PressedOnce(1, KEY_LEFT) && (mask & 0x4)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x30, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 11);
    }
    if (Input_PressedOnce(1, KEY_START) && (mask & 0x40)) {
        Menu_ResetIdleTimer();
        hit = 1;
        sysSfxPlay(0x32, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 5);
    }
    if (Input_PressedOnce(1, KEY_C_UP)) {
        hit = 1;
        Cheat_PushKey(1, 0x31);
    }
    if (Input_PressedOnce(1, KEY_C_DOWN)) {
        hit = 1;
        Cheat_PushKey(1, 0x32);
    }
    if (Input_PressedOnce(1, KEY_Z)) {
        hit = 1;
        Cheat_PushKey(1, 0x33);
        Fsm_Trigger(&gMenuFsm, 0xF);
    }
    if (Input_PressedOnce(1, KEY_R)) {
        hit = 1;
        Cheat_PushKey(1, 0x34);
        Fsm_Trigger(&gMenuFsm, 0x63);
    }
    if (Input_PressedOnce(1, KEY_C_LEFT)) {
        hit = 1;
        Cheat_PushKey(1, 0x35);
    }
    if (Input_PressedOnce(1, KEY_C_RIGHT)) {
        hit = 1;
        Cheat_PushKey(1, 0x36);
    }
    return hit;
}

s32 Menu_HandlePads(u16 a, u16 b) {
    s32 r;

    r = 0;
    if (Menu_HandlePad1(a) || Menu_HandlePad2(b)) {
        r = 1;
    }
    return r;
}

void Controls_WaitRelease(void) {
    void (**fp)(s32) = &sysInputUpdate;
    u8 i;
    u32 k;

    (*fp)(0);
    (*fp)(1);
    for (i = 0; i < 2; i++) {
        for (k = 14; k < 27; k++) {
            if ((u8)((s32 (*)(s32, s32))sysInputIsKeyHeld)(i, k) != 0) {
                return;
            }
        }
    }
    Fsm_Trigger(&gMenuFsm, 0x11);
}
