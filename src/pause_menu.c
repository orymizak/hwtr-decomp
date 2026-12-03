#include "common.h"
#include "input.h"
#include "save.h"
#include "menu.h"
#include "fsm.h"
#include "include_asm.h"
s32 Jukebox_GetArtist(s32);
s32 Jukebox_GetTitle(s32);
void PauseUi_DrawText(u8 *text, u16 cx, u16 y, u8 r, u8 g, u8 b);
void PauseUi_ResetTextBuffer(void);
void PauseUi_Load(MenuObj *);
void PauseUi_FadeIn(void);
void PauseUi_Unload(MenuObj *);
extern s32 gPauseRepeatLeft;
extern s32 gPauseRepeatRight;
extern void (*audSfxPlay)(s32, s32, f32, f32);
u8 Volume_StepUp(u8);
extern u8 (*sysInputIsKeyHeld)(s32, s32);
extern u32 gPauseButtons;
extern u8 (*sysInputIsPad1Connected)(void);
s32 PauseUi_BeginFrame();
s32 PauseUi_EndFrame();
void PauseUi_DrawMenu(MenuObj *, u8);
extern Fsm gPauseFsm;

extern s8 gPausePlayer;
s32 Pause_RequestQuit();
s32 Pause_RequestRestart();
void PauseUi_Animate(MenuObj *);
void PauseUi_Open(MenuObj *);
extern u8 gPauseStartReleasedP1;
extern u8 gPauseStartReleasedP2;
/* The pause screens, loaded and unloaded together. */
enum {
    PAUSE_MENU_MAIN    = 0,
    PAUSE_MENU_OPTIONS = 1,
    PAUSE_MENU_AUDIO   = 2,
    PAUSE_MENU_JUKEBOX = 3,
    PAUSE_MENU_CONFIRM = 4,
    PAUSE_MENU_COUNT   = 5
};
extern MenuObj *gPauseMenus[PAUSE_MENU_COUNT];
void *Save_GetActiveProfile();
extern s32 (*sysAudioSetSfxVolume)(s32);
u8 Volume_StepDown(u8);
extern s32 (*sysAudioSetVoiceVolume)(s32);
extern s32 (*sysAudioSetMusicVolume)(s32);
extern s32 (*audMusicPlayTrack)(s32);
extern s32 (*audMusicGetTrack)();
extern s32 (*audMusicStop)();

s32 Pause_StateHasEvent(s16 id) {
    FsmTrans *p = gPauseFsm.cur->trans;
    u8 i;

    for (i = 0; i < gPauseFsm.cur->nTrans; i++, p++) {
        if (p->id == id) {
            return 1;
        }
    }
    return 0;
}


extern u8 gPauseKeyDown[2][14]; /* per pad, KEY_UP..KEY_A_OR_START: key was down at the last check */
extern void (*sysInputUpdate)(s32);

static inline u8 Pause_EdgeKey(s32 pad, s32 btn) {
    if (sysInputIsKeyHeld(pad, btn)) {
        if (gPauseKeyDown[pad][btn - KEY_UP] != 0) {
            return 0;
        }
        gPauseKeyDown[pad][btn - KEY_UP] = 1;
        return 1;
    }
    gPauseKeyDown[pad][btn - KEY_UP] = 0;
    return 0;
}

#define PAUSE_EDGE0(pad, btn, lbl) ({ \
    s32 _r; \
    if (sysInputIsKeyHeld(pad, btn)) { \
        p = &gPauseKeyDown[pad][btn - KEY_UP]; \
        if (*p != 0) { \
            _r = 0; \
            goto lbl; \
        } \
        *p = 1; \
        _r = 1; \
        goto lbl; \
    } \
    gPauseKeyDown[pad][btn - KEY_UP] = 0; \
    _r = 0; \
lbl: \
    (u8)_r; \
})

static inline u8 Pause_HeldKey(s32 pad, s32 btn) {
    return sysInputIsKeyHeld(pad, btn);
}

static inline u8 Pause_HasEventInline(s16 id) {
    FsmTrans *p = gPauseFsm.cur->trans;
    u8 i;

    for (i = 0; i < gPauseFsm.cur->nTrans; i++, p++) {
        if (p->id == id) {
            return 1;
        }
    }
    return 0;
}

void Pause_Input(void) {
    u8 v;
    u8 *p;

    if ((u8)gPausePlayer == 1) {
        sysInputUpdate(0);
        if (PAUSE_EDGE0(0, KEY_UP, _l0) && Pause_HasEventInline(4)) {
            audSfxPlay(0x20, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 4);
        }
        if (Pause_EdgeKey(0, KEY_DOWN) && Pause_HasEventInline(5)) {
            audSfxPlay(0x1F, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 5);
        }
        if (Pause_EdgeKey(0, KEY_A) && Pause_HasEventInline(3)) {
            audSfxPlay(0x21, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 3);
        }
        if (Pause_EdgeKey(0, KEY_B) && Pause_HasEventInline(9)) {
            audSfxPlay(0x22, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 9);
        }
        if (Pause_EdgeKey(0, KEY_RIGHT) && Pause_HasEventInline(1)) {
            audSfxPlay(0x31, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 1);
        }
        if (Pause_EdgeKey(0, KEY_LEFT) && Pause_HasEventInline(2)) {
            audSfxPlay(0x30, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 2);
        }
        v = Pause_HeldKey(0, KEY_START);
        if (v != 0 && gPauseStartReleasedP1 != 0 && sysInputIsPad1Connected()) {
            Fsm_Trigger(&gPauseFsm, 6);
        }
        if (v == 0 && gPauseStartReleasedP1 == 0) {
            gPauseStartReleasedP1 = 1;
        }
    } else {
        sysInputUpdate(1);
        if (PAUSE_EDGE0(1, KEY_UP, _l1) && Pause_HasEventInline(4)) {
            audSfxPlay(0x20, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 4);
        }
        if (Pause_EdgeKey(1, KEY_DOWN) && Pause_HasEventInline(5)) {
            audSfxPlay(0x1F, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 5);
        }
        if (Pause_EdgeKey(1, KEY_A) && Pause_HasEventInline(3)) {
            audSfxPlay(0x21, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 3);
        }
        if (Pause_EdgeKey(1, KEY_B) && Pause_HasEventInline(9)) {
            audSfxPlay(0x22, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 9);
        }
        if (Pause_EdgeKey(1, KEY_RIGHT) && Pause_HasEventInline(1)) {
            audSfxPlay(0x31, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 1);
        }
        if (Pause_EdgeKey(1, KEY_LEFT) && Pause_HasEventInline(2)) {
            audSfxPlay(0x30, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gPauseFsm, 2);
        }
        v = Pause_HeldKey(1, KEY_START);
        if (v != 0 && gPauseStartReleasedP2 != 0 && sysInputIsPad1Connected()) {
            Fsm_Trigger(&gPauseFsm, 6);
        }
        if (v == 0 && gPauseStartReleasedP2 == 0) {
            gPauseStartReleasedP2 = 1;
        }
    }
}

    /* TODO (Clean version): [evaluated 2026-11-18: direct calls change the ROM]
    Indirect call via 'fp' is a matching artifact to pin sysInputIsKeyHeld in a register.
    Logic performs edge detection for buttons 0x10 and 0x11 (bits 1 and 4 represent newly pressed state):
    u32 r = 0;
    s32 pad = ((u8)gPausePlayer != 1);
    if (sysInputIsKeyHeld(pad, 0x10)) r |= 0x1;
    if (sysInputIsKeyHeld(pad, 0x11)) r |= 0x8;
    if ((r & 0x1) != (gPauseButtons & 0x1)) r |= 0x2;
    if ((r & 0x8) != (gPauseButtons & 0x8)) r |= 0x10;
    gPauseButtons = r;
    return r;
    */
u32 Pause_ReadLeftRight(void) {
    u8 (**fp)(s32, s32);
    s32 pad;
    u32 r;
    u32 old;

    pad = (u8)gPausePlayer != 1;
    fp = &sysInputIsKeyHeld;
    r = (*fp)(pad, KEY_LEFT) != 0;
    if ((*fp)(pad, KEY_RIGHT)) {
        r |= 8;
    }
    old = gPauseButtons;
    r = ((r & 1) != (old & 1)) ? r | 2 : r;
    r = ((r & 8) != (old & 8)) ? r | 0x10 : r;
    gPauseButtons = r;
    return r;
}

void Pause_SetPlayer(s8 arg0) {
    gPausePlayer = arg0;
}

void Pause_Quit(void) {
    Pause_RequestQuit();
}

void Pause_Restart(void) {
    Pause_RequestRestart();
}

void Pause_Advance(void) {
    Fsm_Trigger(&gPauseFsm, 0);
}

void Confirm_DrawYes(void) {
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_CONFIRM], 1);
    PauseUi_EndFrame();
}

void Confirm_DrawNo(void) {
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_CONFIRM], 0);
    PauseUi_EndFrame();
}

void Confirm_Animate(void) {
    PauseUi_Animate(gPauseMenus[PAUSE_MENU_CONFIRM]);
}

void Confirm_Open(void) {
    PauseUi_Open(gPauseMenus[PAUSE_MENU_CONFIRM]);
}

    /* TODO (Clean version): [evaluated 2026-11-18: the five menus are separate symbols used by
    name elsewhere (gPauseOptionsMenu...); an array would need a new symbol over them]
    (&gPauseMainMenu)[i] accesses contiguous global variables gPauseMainMenu..gPauseConfirmMenu.
    Declare as an array:
    extern s32 gPauseMainMenu[5];
    PauseUi_Load(gPauseMainMenu[i]);
    */
void Pause_Load(void) {
    u8 i;

    PauseUi_ResetTextBuffer();
    for (i = 0; i < PAUSE_MENU_COUNT; i++) {
        PauseUi_Load(gPauseMenus[i]);
    }
    PauseUi_FadeIn();
}

void Pause_LoadNop(void) {

}

void Pause_Unload(void) {
    u8 i;

    for (i = 0; i < PAUSE_MENU_COUNT; i++) {
        PauseUi_Unload(gPauseMenus[i]);
    }
}


void Pause_UnloadNop(void) {

}

void Pause_ClearRequests(void) {
    gPauseStartReleasedP2 = 0;
    gPauseStartReleasedP1 = 0;
}

void PauseMain_Open(void) {
    PauseUi_Open(gPauseMenus[PAUSE_MENU_MAIN]);
}

void PauseMain_Animate(void) {
    PauseUi_Animate(gPauseMenus[PAUSE_MENU_MAIN]);
}

void PauseMain_OnContinue(void) {
    if (sysInputIsPad1Connected() != 0) {
        Fsm_Trigger(&gPauseFsm, 7);
    } else {
        Fsm_Trigger(&gPauseFsm, 8);
    }
}


void PauseMain_DrawContinue(void) {
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_MAIN], 0);
    PauseUi_EndFrame();
}

void PauseMain_DrawRestart(void) {
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_MAIN], 1);
    PauseUi_EndFrame();
}

void PauseMain_DrawOptions(void) {
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_MAIN], 2);
    PauseUi_EndFrame();
}

void PauseMain_DrawQuit(void) {
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_MAIN], 3);
    PauseUi_EndFrame();
}

void PauseOptions_Open(void) {
    PauseUi_Open(gPauseMenus[PAUSE_MENU_OPTIONS]);
}

void PauseOptions_Animate(void) {
    PauseUi_Animate(gPauseMenus[PAUSE_MENU_OPTIONS]);
}

void PauseOptions_DrawAudio(void) {
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_OPTIONS], 0);
    PauseUi_EndFrame();
}

void PauseOptions_DrawJukebox(void) {
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_OPTIONS], 1);
    PauseUi_EndFrame();
}

void PauseAudio_Open(void) {
    PauseUi_Open(gPauseMenus[PAUSE_MENU_AUDIO]);
}

void PauseAudio_Animate(void) {
    PauseUi_Animate(gPauseMenus[PAUSE_MENU_AUDIO]);
}

/* Same edge detection as Pause_ReadLeftRight; repeats buttons 0x10/0x11 as menu inputs 0xB/0xA. */
void Pause_RepeatLeftRight(void) {
    s32 pad;
    u32 r;
    u32 old;

    pad = (u8)gPausePlayer != 1;
    r = sysInputIsKeyHeld(pad, 0x10) != 0;
    if (sysInputIsKeyHeld(pad, 0x11)) {
        r |= 8;
    }
    old = gPauseButtons;
    r = ((r & 1) != (old & 1)) ? r | 2 : r;
    r = ((r & 8) != (old & 8)) ? r | 0x10 : r;
    gPauseButtons = r;
    if ((r & 9) == 1) {
        if (r & 2) {
            Fsm_Trigger(&gPauseFsm, 0xB);
            gPauseRepeatLeft = -8;
        } else if (gPauseRepeatLeft++ >= 3) {
            Fsm_Trigger(&gPauseFsm, 0xB);
            gPauseRepeatLeft = 0;
        }
    } else if ((r & 9) == 8) {
        if (r & 0x10) {
            Fsm_Trigger(&gPauseFsm, 0xA);
            gPauseRepeatRight = -8;
        } else if (gPauseRepeatRight++ >= 3) {
            Fsm_Trigger(&gPauseFsm, 0xA);
            gPauseRepeatRight = 0;
        }
    }
}

extern char sPauseVolumeFmt[];
s32 sprintf(char *, const char *, ...);

inline static void PauseAudio_FormatVolume(char *buf, u32 pct) {
    sprintf(buf, sPauseVolumeFmt, pct);
}

void PauseAudio_DrawSfx(void) {
    char *p;
    char buf[3][8];
    u32 music;
    GameSave *opt = Save_GetActiveProfile();
    u32 sfx;
    u32 voice;

    /* TODO(match-debt): if (buf) branch duplication forces GCC 2.7.2 DAG scheduling */
    if (buf) {
        sfx = (((u32)opt->sfxVolume) * 100) / 255;
        voice = (((u32)opt->voiceVolume) * 100) / 255;
        music = (((u32)opt->musicVolume) * 100) / 255;
        sfx = (sfx / 10) * 10;
        voice = (voice / 10) * 10;
        music = (music / 10) * 10;
        PauseAudio_FormatVolume(buf[0], sfx);
        PauseAudio_FormatVolume(buf[1], voice);
        PauseAudio_FormatVolume(buf[2], music);
        PauseUi_BeginFrame();
        PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_AUDIO], 0);
        p = buf[1];
        PauseUi_DrawText((s32)buf[0], 200, 105, 255, 0, 0);
        PauseUi_DrawText((s32)p, 200, 130, 255, 255, 255);
        music = (s32)buf[2];
        PauseUi_DrawText(music, 200, 155, 255, 255, 255);
        PauseUi_EndFrame();
    } else {
        sfx = (((u32)opt->sfxVolume) * 100) / 255;
        voice = (((u32)opt->voiceVolume) * 100) / 255;
        music = (((u32)opt->musicVolume) * 100) / 255;
        sfx = (sfx / 10) * 10;
        voice = (voice / 10) * 10;
        music = (music / 10) * 10;
        PauseAudio_FormatVolume(buf[0], sfx);
        PauseAudio_FormatVolume(buf[1], voice);
        PauseAudio_FormatVolume(buf[2], music);
        PauseUi_BeginFrame();
        PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_AUDIO], 0);
        p = buf[1];
        PauseUi_DrawText((s32)buf[0], 200, 105, 255, 0, 0);
        PauseUi_DrawText((s32)p, 200, 130, 255, 255, 255);
        music = (s32)buf[2];
        PauseUi_DrawText(music, 200, 155, 255, 255, 255);
        PauseUi_EndFrame();
    }
}

void PauseAudio_DrawVoice(void) {
    char *p;
    char buf[3][8];
    u32 music;
    GameSave *opt = Save_GetActiveProfile();
    u32 sfx;
    u32 voice;

    /* TODO(match-debt): if (buf) branch duplication forces GCC 2.7.2 DAG scheduling */
    if (buf) {
        sfx = (((u32)opt->sfxVolume) * 100) / 255;
        voice = (((u32)opt->voiceVolume) * 100) / 255;
        music = (((u32)opt->musicVolume) * 100) / 255;
        sfx = (sfx / 10) * 10;
        voice = (voice / 10) * 10;
        music = (music / 10) * 10;
        PauseAudio_FormatVolume(buf[0], sfx);
        PauseAudio_FormatVolume(buf[1], voice);
        PauseAudio_FormatVolume(buf[2], music);
        PauseUi_BeginFrame();
        PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_AUDIO], 1);
        p = buf[1];
        PauseUi_DrawText((s32)buf[0], 200, 105, 255, 255, 255);
        PauseUi_DrawText((s32)p, 200, 130, 255, 0, 0);
        music = (s32)buf[2];
        PauseUi_DrawText(music, 200, 155, 255, 255, 255);
        PauseUi_EndFrame();
    } else {
        sfx = (((u32)opt->sfxVolume) * 100) / 255;
        voice = (((u32)opt->voiceVolume) * 100) / 255;
        music = (((u32)opt->musicVolume) * 100) / 255;
        sfx = (sfx / 10) * 10;
        voice = (voice / 10) * 10;
        music = (music / 10) * 10;
        PauseAudio_FormatVolume(buf[0], sfx);
        PauseAudio_FormatVolume(buf[1], voice);
        PauseAudio_FormatVolume(buf[2], music);
        PauseUi_BeginFrame();
        PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_AUDIO], 1);
        p = buf[1];
        PauseUi_DrawText((s32)buf[0], 200, 105, 255, 255, 255);
        PauseUi_DrawText((s32)p, 200, 130, 255, 0, 0);
        music = (s32)buf[2];
        PauseUi_DrawText(music, 200, 155, 255, 255, 255);
        PauseUi_EndFrame();
    }
}

void PauseAudio_DrawMusic(void) {
    char *p;
    char buf[3][8];
    u32 music;
    GameSave *opt = Save_GetActiveProfile();
    u32 sfx;
    u32 voice;

    /* TODO(match-debt): if (buf) branch duplication forces GCC 2.7.2 DAG scheduling */
    if (buf) {
        sfx = (((u32)opt->sfxVolume) * 100) / 255;
        voice = (((u32)opt->voiceVolume) * 100) / 255;
        music = (((u32)opt->musicVolume) * 100) / 255;
        sfx = (sfx / 10) * 10;
        voice = (voice / 10) * 10;
        music = (music / 10) * 10;
        PauseAudio_FormatVolume(buf[0], sfx);
        PauseAudio_FormatVolume(buf[1], voice);
        PauseAudio_FormatVolume(buf[2], music);
        PauseUi_BeginFrame();
        PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_AUDIO], 2);
        p = buf[1];
        PauseUi_DrawText((s32)buf[0], 200, 105, 255, 255, 255);
        PauseUi_DrawText((s32)p, 200, 130, 255, 255, 255);
        music = (s32)buf[2];
        PauseUi_DrawText(music, 200, 155, 255, 0, 0);
        PauseUi_EndFrame();
    } else {
        sfx = (((u32)opt->sfxVolume) * 100) / 255;
        voice = (((u32)opt->voiceVolume) * 100) / 255;
        music = (((u32)opt->musicVolume) * 100) / 255;
        sfx = (sfx / 10) * 10;
        voice = (voice / 10) * 10;
        music = (music / 10) * 10;
        PauseAudio_FormatVolume(buf[0], sfx);
        PauseAudio_FormatVolume(buf[1], voice);
        PauseAudio_FormatVolume(buf[2], music);
        PauseUi_BeginFrame();
        PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_AUDIO], 2);
        p = buf[1];
        PauseUi_DrawText((s32)buf[0], 200, 105, 255, 255, 255);
        PauseUi_DrawText((s32)p, 200, 130, 255, 255, 255);
        music = (s32)buf[2];
        PauseUi_DrawText(music, 200, 155, 255, 0, 0);
        PauseUi_EndFrame();
    }
}

/* Raises a 0-255 level to the next 10% step; plays sound 0x31 on change. */
u8 Volume_StepUp(u8 arg0) {
    s32 v;
    s32 cur;
    s32 target;

    v = arg0;
    cur = v * 100 / 255;
    cur = cur / 10 * 10;
    if (cur >= 100) {
        return 255;
    }
    target = cur + 10;
    if (target >= 100) {
        audSfxPlay(0x31, 1, 1.0f, 1.0f);
        return 255;
    }
    while (cur < target) {
        v++;
        cur = v * 100 / 255;
        cur = cur / 10 * 10;
    }
    /* TODO (Bug check): [evaluated 2026-11-18: the check is in the ROM; removing it changes it]
       'v < 0' is dead code; 'v' starts as u8 and is only incremented. */
    if (v < 0) {
        return 0;
    }
    if (v > 255) {
        return 255;
    }
    audSfxPlay(0x31, 1, 1.0f, 1.0f);
    return v;
}

/* Lowers a 0-255 level to the previous 10% step; plays sound 0x31 on change. */
u8 Volume_StepDown(u8 arg0) {
    s32 v;
    s32 cur;
    s32 target;

    v = arg0;
    cur = v * 100 / 255;
    cur = cur / 10 * 10;
    if (cur <= 0) {
        return 0;
    }
    target = cur - 10;
    if (target <= 0) {
        audSfxPlay(0x31, 1, 1.0f, 1.0f);
        return 0;
    }
    while (target < cur) {
        v--;
        cur = v * 100 / 255;
        cur = cur / 10 * 10;
    }
    if (v <= 0) {
        return 0;
    }
    /* TODO (Bug check): [evaluated 2026-11-18: the check is in the ROM; removing it changes it]
       'v >= 255' is unreachable; 'v' is only decremented from arg0 <= 255. */
    if (v >= 255) {
        return 255;
    }
    audSfxPlay(0x31, 1, 1.0f, 1.0f);
    return v;
}

void PauseAudio_SfxUp(void) {
    GameSave *opt = Save_GetActiveProfile();
    u8 cur = opt->sfxVolume;
    u8 next;

    if (cur != 0xFF) {
        next = Volume_StepUp(cur);
        opt->sfxVolume = next;
        sysAudioSetSfxVolume(next);
    }
}

void PauseAudio_SfxDown(void) {
    GameSave *opt = Save_GetActiveProfile();
    u8 cur = opt->sfxVolume;
    u8 next;

    if (cur != 0) {
        next = Volume_StepDown(cur);
        opt->sfxVolume = next;
        sysAudioSetSfxVolume(next);
    }
}

void PauseAudio_VoiceUp(void) {
    GameSave *opt = Save_GetActiveProfile();
    u8 cur = opt->voiceVolume;
    u8 next;

    if (cur != 0xFF) {
        next = Volume_StepUp(cur);
        opt->voiceVolume = next;
        sysAudioSetVoiceVolume(next);
    }
}

void PauseAudio_VoiceDown(void) {
    GameSave *opt = Save_GetActiveProfile();
    u8 cur = opt->voiceVolume;
    u8 next;

    if (cur != 0) {
        next = Volume_StepDown(cur);
        opt->voiceVolume = next;
        sysAudioSetVoiceVolume(next);
    }
}

void PauseAudio_MusicUp(void) {
    GameSave *opt = Save_GetActiveProfile();
    u8 cur = opt->musicVolume;
    u8 next;

    if (cur != 0xFF) {
        next = Volume_StepUp(cur);
        opt->musicVolume = next;
        sysAudioSetMusicVolume(next);
    }
}

void PauseAudio_MusicDown(void) {
    GameSave *opt = Save_GetActiveProfile();
    u8 cur = opt->musicVolume;
    u8 next;

    if (cur != 0) {
        next = Volume_StepDown(cur);
        opt->musicVolume = next;
        sysAudioSetMusicVolume(next);
    }
}

void Jukebox_Open(void) {
    PauseUi_Open(gPauseMenus[PAUSE_MENU_JUKEBOX]);
    audMusicPlayTrack(audMusicGetTrack());
}

void Jukebox_Animate(void) {
    PauseUi_Animate(gPauseMenus[PAUSE_MENU_JUKEBOX]);
}

    /* TODO (Clean version): [evaluated 2026-11-18: not applicable as written: the original calls
    audMusicGetTrack twice, a single cached value would change behaviour and the ROM]
    'fp' is a matching workaround to cache audMusicGetTrack in a register across calls:
    s32 val = audMusicGetTrack();
    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseJukeboxMenu, 0);
    PauseUi_DrawText(Jukebox_GetArtist(val), 160, 155, 255, 255, 255);
    PauseUi_DrawText(Jukebox_GetTitle(val), 160, 175, 255, 255, 255);
    PauseUi_EndFrame();
    */
void Jukebox_DrawPrev(void) {
    s32 (**fp)() = &audMusicGetTrack;

    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_JUKEBOX], 0);
    PauseUi_DrawText(Jukebox_GetArtist((*fp)()), 160, 155, 255, 255, 255);
    PauseUi_DrawText(Jukebox_GetTitle((*fp)()), 160, 175, 255, 255, 255);
    PauseUi_EndFrame();
}


void Jukebox_DrawNext(void) {
    s32 (**fp)() = &audMusicGetTrack;

    PauseUi_BeginFrame();
    PauseUi_DrawMenu(gPauseMenus[PAUSE_MENU_JUKEBOX], 1);
    PauseUi_DrawText(Jukebox_GetArtist((*fp)()), 160, 155, 255, 255, 255);
    PauseUi_DrawText(Jukebox_GetTitle((*fp)()), 160, 175, 255, 255, 255);
    PauseUi_EndFrame();
}


void Jukebox_StopMusic(void) {
    audMusicStop();
}

void Jukebox_NextTrack(void) {
    s32 next;

    next = audMusicGetTrack() + 1;
    if ((u8)next >= 7) {
        next = 0;
    }
    audMusicStop();
    audMusicPlayTrack(next & 0xFF);
}

void Jukebox_PrevTrack(void) {
    s32 t;
    u8 r;

    t = audMusicGetTrack();
    if ((t & 0xFF) == 0) {
        r = 6;
    } else {
        r = t - 1;
    }
    audMusicStop();
    audMusicPlayTrack(r & 0xFF);
}
