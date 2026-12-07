#include "common.h"
#include "ultra64.h"
#include "car.h"
#include "race.h"
#include "hud.h"

/* Language table indices (gLangText) used by HUD overlays and results. */
enum {
    LANG_DEMO_MODE = 214, /* "DEMO MODE" */
    LANG_DNF       = 215, /* "DNF" */
    LANG_WRONG_WAY = 216, /* "WRONG WAY" */
    LANG_POINTS    = 217, /* "Points" */
    LANG_TIME      = 289, /* "TIME" */
    LANG_BEST      = 290, /* "BEST" */
    LANG_SCORE     = 291, /* "POINTS" */
    LANG_TURBO     = 292, /* "Turbo" */
    LANG_TURBOS    = 293  /* "Turbos" */
};

/* Sliding half-line animation state for a trick popup banner (0x10). */
typedef struct {
    /* 0x00 */ s16 minX;
    /* 0x02 */ s16 maxX;
    /* 0x04 */ s16 x;
    /* 0x06 */ u16 y;
    /* 0x08 */ s16 dx;
    /* 0x0A */ u16 width;
    /* 0x0C */ u8 centered;
    /* 0x0D */ u8 done;
    /* 0x0E */ u8 gap;
    /* 0x0F */ u8 pad0F;
} HudSlide; /* size = 0x10 */

/* Interlaced left/right slide pair for one trick banner line (0x20). */
typedef struct {
    /* 0x00 */ HudSlide left;
    /* 0x10 */ HudSlide right;
} HudSlidePair; /* size = 0x20 */

/* Per-player HUD overlay state: wrong-way, lap popup, and 3-line trick banner (0xF0). */
typedef struct {
    /* 0x00 */ s32 wrongWayTime;
    /* 0x04 */ s32 trickHoldTime;
    /* 0x08 */ s32 lapPopupTime;
    /* 0x0C */ s32 lapPopupStart;
    /* 0x10 */ s32 trickPts;
    /* 0x14 */ HudSlidePair trickSlide[3];
    /* 0x74 */ u8 trickLines[3][0x28];
    /* 0xEC */ u8 wrongWayOn;
    /* 0xED */ u8 trickActive;
    /* 0xEE */ u8 lapPopupActive;
    /* 0xEF */ u8 lapPopupBest;
} HudState; /* size = 0xF0 */

/* Per-player falling turbo-segment gauge animation (0xC). */
typedef struct {
    /* 0x00 */ s32 startTime;
    /* 0x04 */ u8 base;
    /* 0x05 */ u8 gained;
    /* 0x06 */ s8 animPos;
    /* 0x07 */ u8 flash;
    /* 0x08 */ u8 iconLit;
    /* 0x09 */ u8 pad09[3];
} HudTurboAnim; /* size = 0xC */

typedef struct {
    u8 r;
    u8 g;
    u8 b;
} HudRgb;

typedef struct {
    u8 order[3];
} HudLineOrder;

extern HudState gHudState[2];
extern s32 gHudPlayerMode[2];
extern HudTurboAnim gHudTurboAnim[2];
extern s32 gHudTimeLimit;
extern u16 gHudFlags[2];
extern u16 gHudSavedFlags[2];
extern u8 gHudVisBtn[2];
extern u8 gHudStuntMode;
extern u8 gHudCountdown;
extern u8 gHudRacer[2];
extern u8 gHudPlayerCount;
extern u8 gHudRacerCount;
extern u8 gHudLapCount;
extern s8 gHudBestLapRacer;
extern u8 gHudTurboBarY[2][10];
extern HudRgb gHudTurboBarColors[10];

extern s8 gHudResultOrder[6];
extern u8 gHudRacerCar[6];
extern char gPlayer1Name[];
extern char gPlayer2Name[];
extern char *gCarDisplayNames[];
extern char *gLangText[];
extern s32 gGameState;

extern char sHudFontName[];
extern char sHudOverlay1PName[];
extern char sHudOverlay2PName[];
extern char sHudIntFmt[];
extern char sHudRatioFmt[];
extern char sHudTimeFmt[];
extern char sHudBlankTime[];
extern char sHudCarHeader[];
extern char sHudStrFmt[];
extern HudLineOrder sHudLineOrder;
extern char sHudPtsFmt[];
extern char sHudTurbosFmt[];

extern u8 (*svcFontLoad)(s32, char *);
extern s32 (*svcFontFree)(s32);
extern s32 (*svcFontGetCharWidth)(s32, u8);
extern s32 (*svcFontDrawChar)(s32, s32, u16, u16, s32);
extern void (*svcDraw2DSetColor)(s32, s32, s32);
extern s32 (*audSfxPlay)(s32, s32, f32, f32);

s32 RaceClock_Get(void);
s8 Font_GetKerning(u8 font, u8 a, u8 b);
void Trick_GetName(u16 id, u8 *buf);
u32 strlen(const char *);
char *strcpy(char *dst, const char *src);

void Hud_DrawSlideFromLeft(u8 *text, HudSlide *e, u8 mod, u8 cnt);
void Hud_DrawSlideFromRight(u8 *text, HudSlide *e, u8 mod, u8 cnt);
void Hud_DrawResults(void);
void Hud_DrawScoreboard(void);

/* Sets up the HUD for a race: player count, visible elements and fonts. Returns 0 if a font failed to load. */
u8 Hud_Init(RaceSetup *cfg) {
    u8 (**load)(s32, char *);
    u16 flags;
    u8 i;
    u8 ok;

    flags = 0;
    if (cfg->count == 2 && cfg->p[0].kind == 1 && cfg->p[1].kind == 1) {
        gHudPlayerCount = 2;
        flags = 0xD91;
    } else if (cfg->p[0].kind == 1) {
        gHudPlayerCount = 1;
        flags |= 0xD11;
    } else {
        gHudPlayerCount = 0;
    }
    gHudRacerCount = cfg->count;
    if (cfg->flags & 2) {
        gHudStuntMode = 1;
        flags |= HUD_FLAG_STUNT | HUD_FLAG_TURBOS;
    } else {
        gHudStuntMode = 0;
        flags |= 0x62;
        if (!(cfg->flags & 8)) {
            flags |= HUD_FLAG_POSITION | HUD_FLAG_LAPS;
            gHudLapCount = cfg->f19;
        }
    }
    if (cfg->flags & 4) {
        gHudCountdown = 1;
        gHudTimeLimit = cfg->timeLimit;
    } else {
        gHudCountdown = 0;
    }
    memset(gHudTurboAnim, 0, sizeof(gHudTurboAnim));
    for (i = 0; i < 2; i++) {
        gHudTurboAnim[i].animPos = -1;
        gHudPlayerMode[i] = 0;
        gHudFlags[i] = flags;
        gHudSavedFlags[i] = flags;
        gHudVisBtn[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        gHudResultOrder[i] = -1;
        gHudRacerCar[i] = cfg->p[i].car;
    }
    gHudBestLapRacer = -1;
    load = &svcFontLoad;
    ok = (*load)(0, sHudFontName);
    if (ok) {
        if (gHudPlayerCount == 1) {
            ok = (*load)(1, sHudOverlay1PName);
        } else {
            ok = (*load)(1, sHudOverlay2PName);
        }
    }
    if (ok) {
        memset(gHudState, 0, sizeof(gHudState));
        return 1;
    }
    return 0;
}

s32 Hud_Shutdown(void) {
    s32 (**fp)(s32) = &svcFontFree;
    s32 a = (*fp)(0) & 1;

    return a & (*fp)(1);
}

void Hud_DrawSpeed(u8 arg0, u8 arg1) {
    u8 buf[0x50];
    u8 idx;
    Car *c;
    u16 x;
    u16 y;
    f32 f;
    s32 t;
    s32 v;
    s32 len;
    u8 *p;

    idx = arg0;
    c = Car_Get(gHudRacer[idx]);
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if (!arg1) {
        x = 0;
        y = 0x15;
    } else {
        x = 0;
        y = idx ? 0x7F : 0x15;
    }
    svcFontDrawChar(1, 0, x, y, 2);
    svcDraw2DSetColor(0, 0xFF, 0xFF);
    f = c->speed;
    f *= 0.056818184f;
    if (f <= 80.0f) {
        f *= 100.0f;
        f /= 80.0f;
    } else {
        f -= 80.0f;
        f *= 80.0f;
        f /= 50.0f;
        f += 100.0f;
    }
    t = (s32)f;
    if (t > 180) {
        v = 180;
    } else {
        v = t;
    }
    v = c->frozen == 0 ? v : 0;
    sprintf((char *)buf, sHudIntFmt, (u16)v);
    len = strlen((char *)buf);
    if (!arg1) {
        x = 0x24 - (((s8)len * 12) | 1) / 2;
        y = 0x12;
    } else {
        x = 0x24 - (((s8)len * 12) | 1) / 2;
        if (!arg0) {
            y = 0x12;
        } else {
            y = 0x7C;
        }
    }
    for (p = buf; *p != 0; p++) {
        svcFontDrawChar(1, *p, x, y, 1);
        x += 12;
    }
}

/* Draws the race position as "pos/racers" (yellow while leading). */
void Hud_DrawPosition(u8 idx, u8 flag) {
    u8 buf[80];
    Car *p;
    u8 *c;
    s32 x;
    s32 y;
    s32 pos;

    p = Car_Get(gHudRacer[idx]);
    if (p->flags & 0x4000) {
        return;
    }
    pos = p->position;
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if (flag == 0) {
        x = 0x103;
        y = 0xD7;
    } else {
        x = 0x103;
        y = 0xD7;
        if (idx == 0) {
            y = 0x6B;
        }
    }
    svcFontDrawChar(1, 0, x, y, 2);
    if (pos == 0) {
        svcDraw2DSetColor(0xFF, 0xFF, 0);
    } else {
        svcDraw2DSetColor(0, 0xFF, 0);
    }
    sprintf((char *)buf, sHudRatioFmt, pos + 1, gHudRacerCount);
    if (flag == 0) {
        x = 0x108;
        y = 0xD4;
    } else {
        x = 0x108;
        y = 0xD4;
        if (idx == 0) {
            y = 0x68;
        }
    }
    for (c = buf; *c != 0; c++) {
        svcFontDrawChar(1, *c, x, y, 1);
        if (*c < '0' || *c > '9') {
            x += 9;
        } else {
            x += 13;
        }
    }
}

void Hud_DrawTimeLeft(u8 idx, u8 flag) {
    u8 buf[80];
    Car *p;
    u8 *c;
    s32 x;
    s32 y;
    s32 t;

    p = Car_Get(gHudRacer[idx]);
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if (flag == 0) {
        x = 0xCB;
        y = 0x15;
    } else {
        x = 0xCB;
        y = (-(idx != 0) & 0x7F) | 0x15;
    }
    svcFontDrawChar(1, 1, x, y, 2);
    svcDraw2DSetColor(0, 0xFF, 0);
    t = gHudTimeLimit - (RaceClock_Get() - p->raceStartTime);
    if (t < 0) {
        t = 0;
    }
    sprintf((char *)buf, sHudTimeFmt, t / 60000, (u32)(t % 60000) / 1000, ((u32)(t % 60000) % 1000) / 100, (((u32)(t % 60000) % 1000) % 100) / 10);
    if (flag == 0) {
        x = 0xCF;
        y = 0x12;
    } else {
        x = 0xCF;
        y = 0x7C;
        if (idx == 0) {
            y = 0x12;
        }
    }
    for (c = buf; *c != 0; c++) {
        svcFontDrawChar(1, *c, x, y, 1);
        if (*c < '0' || *c > '9') {
            x += 7;
        } else {
            x += 13;
        }
    }
}

void Hud_DrawLapTimer(u8 idx, u8 flag) {
    u8 buf[80];
    Car *p;
    u8 *c;
    s32 x;
    s32 y;
    u32 t;

    p = Car_Get(gHudRacer[idx]);
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if (flag == 0) {
        x = 0xCB;
        y = 0x15;
    } else {
        x = 0xCB;
        y = (-(idx != 0) & 0x7F) | 0x15;
    }
    svcFontDrawChar(1, 1, x, y, 2);
    svcDraw2DSetColor(0, 0xFF, 0);
    t = RaceClock_Get() - p->lapStart[p->lap - 1];
    sprintf((char *)buf, sHudTimeFmt, t / 60000, (t % 60000) / 1000, ((t % 60000) % 1000) / 100, (((t % 60000) % 1000) % 100) / 10);
    if (flag == 0) {
        x = 0xCF;
        y = 0x12;
    } else {
        x = 0xCF;
        y = 0x7C;
        if (idx == 0) {
            y = 0x12;
        }
    }
    for (c = buf; *c != 0; c++) {
        svcFontDrawChar(1, *c, x, y, 1);
        if (*c < '0' || *c > '9') {
            x += 7;
        } else {
            x += 13;
        }
    }
}

/* Shows the time of the lap just completed for 5 s (blinking every 500 ms; yellow for a best lap). */
u8 Hud_DrawLapTimePopup(u8 idx, u8 flag) {
    u8 buf[80];
    u8 *c;
    s32 x;
    s32 y;
    u8 show;
    u32 t;

    if (gHudState[idx].lapPopupActive == 0) {
        return 0;
    }
    if ((u32)(RaceClock_Get() - gHudState[idx].lapPopupStart) > 5000) {
        gHudState[idx].lapPopupActive = 0;
        return 0;
    }
    show = ((u32)(RaceClock_Get() - gHudState[idx].lapPopupStart) / 500 & 1) ^ 1;
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if (flag == 0) {
        x = 0xCB;
        y = 0x23;
    } else {
        x = 0xCB;
        y = 0x8D;
        if (idx == 0) {
            y = 0x23;
        }
    }
    svcFontDrawChar(1, 1, x, y, 2);
    if (show) {
        if (gHudState[idx].lapPopupBest) {
            svcDraw2DSetColor(0xFF, 0xFF, 0);
        } else {
            svcDraw2DSetColor(0xFF, 0, 0);
        }
        t = gHudState[idx].lapPopupTime;
        sprintf((char *)buf, sHudTimeFmt, t / 60000, (t % 60000) / 1000, ((t % 60000) % 1000) / 100, (((t % 60000) % 1000) % 100) / 10);
        if (flag == 0) {
            x = 0xCF;
            y = 0x20;
        } else {
            x = 0xCF;
            y = 0x8A;
            if (idx == 0) {
                y = 0x20;
            }
        }
        for (c = buf; *c != 0; c++) {
            svcFontDrawChar(1, *c, x, y, 1);
            if (*c < '0' || *c > '9') {
                x += 7;
            } else {
                x += 13;
            }
        }
    }
    return 1;
}

/* Draws car idx's trick score right-aligned on the HUD. */
void Hud_DrawScore(u8 idx, u8 flag) {
    u8 buf[80];
    u8 *c;
    s32 x;
    s32 y;
    s8 i;

    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if (flag == 0) {
        x = 0xCB;
        y = 0x23;
    } else {
        x = 0xCB;
        y = 0x8D;
        if (idx == 0) {
            y = 0x23;
        }
    }
    svcFontDrawChar(1, 1, x, y, 2);
    svcDraw2DSetColor(0xFF, 0, 0);
    sprintf((char *)buf, sHudIntFmt, Car_Get(gHudRacer[idx])->score);
    if (flag == 0) {
        x = 0x11E;
        y = 0x20;
    } else {
        x = 0x11E;
        y = 0x8A;
        if (idx == 0) {
            y = 0x20;
        }
    }
    i = strlen((char *)buf) - 1;
    for (c = &buf[i]; i >= 0; i--, c--) {
        svcFontDrawChar(1, *c, x, y, 1);
        if (*c < '0' || *c > '9') {
            x -= 7;
        } else {
            x -= 13;
        }
    }
}

/* Draws the lap counter as "lap/laps" with its two label glyphs. */
void Hud_DrawLaps(u8 idx, u8 flag) {
    u8 buf[80];
    Car *p;
    u8 *c;
    u16 x;
    u16 y;

    p = Car_Get(gHudRacer[idx]);
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if (flag == 0) {
        x = 0xDC;
        y = 0x23;
    } else {
        x = 0xDC;
        y = 0x8D;
        if (idx == 0) {
            y = 0x23;
        }
    }
    svcFontDrawChar(1, 3, x, y, 2);
    svcDraw2DSetColor(0xFF, 0, 0);
    if (flag == 0) {
        x = 0xE4;
        y = 0x20;
    } else {
        x = 0xE4;
        y = 0x8A;
        if (idx == 0) {
            y = 0x20;
        }
    }
    svcFontDrawChar(1, 4, x, y, 1);
    sprintf((char *)buf, sHudRatioFmt, (u8)(p->lap + 1), gHudLapCount);
    if (flag == 0) {
        x = 0x108;
        y = 0x20;
    } else {
        x = 0x108;
        y = 0x8A;
        if (idx == 0) {
            y = 0x20;
        }
    }
    for (c = buf; *c != 0; c++) {
        svcFontDrawChar(1, *c, x, y, 1);
        if (*c < '0' || *c > '9') {
            x += 9;
        } else {
            x += 13;
        }
    }
}

void Hud_DrawTurbos(u8 idx, u8 two) {
    Car *car;
    u16 x;
    u16 y;
    u8 base;
    u8 count;
    s8 pos;
    u8 turbos;
    u8 i;

    car = Car_Get(gHudRacer[idx]);
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if (!two) {
        x = 0x1E;
        y = 0x9F;
    } else {
        x = 0x1E;
        if (idx == 0) {
            y = 0x43;
        } else {
            y = 0xAF;
        }
    }
    svcFontDrawChar(1, 0x3C, x, y, 3);
    x = 0x1E;

    /* TODO(match-debt): expressing the three -1 constants as pointer diffs reproduces the 3 dead
     * combine (use (reg:SI ...)) slots (+24 B in _alter_reg after turbos at 0x1F($sp), frame 0x68). */
    pos = gHudTurboAnim[idx].animPos;
    base = gHudTurboAnim[idx].base;
    count = gHudTurboAnim[idx].gained;
    turbos = car->turbos;
    {
        u8 *a1 = (u8 *)gHudState + 3, *a2 = (u8 *)gHudState + 4;
        if (pos != (a1 - a2) && turbos <= base + count) {
            if (count == 0 || turbos - base <= 0) {
                u8 *b1 = (u8 *)gHudPlayerMode + 3, *b2 = (u8 *)gHudPlayerMode + 4;
                gHudTurboAnim[idx].animPos = (b1 - b2);
                goto reset;
            }
            if (turbos < base + count) {
                count = (gHudTurboAnim[idx].gained = turbos - base);
            }
            pos -= ((u32)(RaceClock_Get() - gHudTurboAnim[idx].startTime) / 100) % 10;
            if (pos <= base) {
                u8 *c1 = (u8 *)gHudSavedFlags + 3, *c2 = (u8 *)gHudSavedFlags + 4;
                gHudTurboAnim[idx].animPos = (c1 - c2);
                base = turbos;
                count = 0;
                pos = 0;
            }
        } else {
        reset:
            base = turbos;
            count = 0;
            pos = 0;
        }
    }
    for (i = 0; i < base && i < 10; i++) {
        if (!two) {
            y = gHudTurboBarY[gHudPlayerCount - 1][i] + 0x9F;
        } else if (idx == 0) {
            y = gHudTurboBarY[gHudPlayerCount - 1][i] + 0x43;
        } else {
            y = gHudTurboBarY[gHudPlayerCount - 1][i] + 0xAF;
        }
        svcDraw2DSetColor(gHudTurboBarColors[i].r, gHudTurboBarColors[i].g, gHudTurboBarColors[i].b);
        svcFontDrawChar(1, (u8)(i + 0x3D), x, y, 2);
    }

    for (i = 0; i < count && i + pos < 10; i++) {
        if (!two) {
            y = gHudTurboBarY[gHudPlayerCount - 1][i + pos] + 0x9F;
        } else if (idx == 0) {
            y = gHudTurboBarY[gHudPlayerCount - 1][i + pos] + 0x43;
        } else {
            y = gHudTurboBarY[gHudPlayerCount - 1][i + pos] + 0xAF;
        }
        svcDraw2DSetColor(gHudTurboBarColors[i + pos].r, gHudTurboBarColors[i + pos].g, gHudTurboBarColors[i + pos].b);
        svcFontDrawChar(1, (u8)(i + (pos + 0x3D)), x, y, 2);
    }

    if (!two) {
        x = 0x16;
        y = 0x9F;
    } else {
        x = 0x16;
        if (idx == 0) {
            y = 0x43;
        } else {
            y = 0xAF;
        }
    }
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    if ((turbos == 10 || (gHudTurboAnim[idx].flash && (u32)(RaceClock_Get() - gHudTurboAnim[idx].startTime) < 1000)) &&
        (((u32)(RaceClock_Get() - gHudTurboAnim[idx].startTime) / 250) & 1) == 0) {
        if (turbos == 10 && gHudTurboAnim[idx].iconLit == 0) {
            audSfxPlay(0x3C, 1, 1.0f, 1.0f);
        }
        svcFontDrawChar(1, 0x48, x, y, 1);
        gHudTurboAnim[idx].iconLit = 1;
    } else {
        svcFontDrawChar(1, 0x47, x, y, 1);
        gHudTurboAnim[idx].iconLit = 0;
    }
}

/* Draws the HUD elements enabled in gHudFlags[idx] for player idx. */
s32 Hud_DrawPlayer(u8 idx) {
    u8 two;
    u8 done;
    Car *p;
    u16 x;
    u16 y;

    two = gHudPlayerCount == 2;
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    done = 0;
    if (gHudFlags[idx] & HUD_FLAG_SPEED) {
        Hud_DrawSpeed(idx, two);
    }
    if (gHudFlags[idx] & HUD_FLAG_PICKUP) {
        p = Car_Get(gHudRacer[idx]);
        svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
        if (p->pickupIcon != 0) {
            if ((u8)two == 0) {
                x = 0x102;
                y = 0xB2;
            } else {
                x = 0x102;
                y = 0xB2;
                if (idx == 0) {
                    y = 0x46;
                }
            }
            svcFontDrawChar(1, (u8)(p->pickupIcon + 10), x, y, 2);
        }
    }
    if (gHudFlags[idx] & HUD_FLAG_TIMER) {
        if (gHudCountdown != 0) {
            Hud_DrawTimeLeft(idx, two);
        } else {
            Hud_DrawLapTimer(idx, two);
        }
        done = Hud_DrawLapTimePopup(idx, two);
    }
    if (gHudFlags[idx] & HUD_FLAG_STUNT) {
        Hud_DrawTimeLeft(idx, two);
        Hud_DrawScore(idx, two);
    }
    if (gHudFlags[idx] & HUD_FLAG_POSITION) {
        Hud_DrawPosition(idx, two);
    }
    if (((gHudFlags[idx] & HUD_FLAG_LAPS) != 0) & (done == 0)) {
        Hud_DrawLaps(idx, two);
    }
    if (gHudFlags[idx] & HUD_FLAG_TURBOS) {
        Hud_DrawTurbos(idx, two);
    }
    return 1;
}

void Hud_DrawSlideFromLeft(u8 *text, HudSlide *e, u8 mod, u8 cnt) {
    u8 *s = text;
    u16 x = e->x;
    u8 c = cnt;
    u16 y = e->y;
    u8 pad[8]; /* TODO(match-debt): reserves 8 bytes of unused stack frame (0x40 vs 0x38). */
    s32 w;

    while (*s != 0) {
        if ((s16)x > e->maxX) {
            break;
        }
        c++;
        if ((s16)x >= e->minX) {
            if ((u8)c % mod == 0) {
                w = svcFontDrawChar(0, *s, x, y, 1);
            } else {
                w = svcFontGetCharWidth(0, *s);
            }
        } else {
            w = svcFontGetCharWidth(0, *s);
        }
        x += w;
        x += -e->gap + Font_GetKerning(0, *s++, *s);
        /* TODO(match-debt): empty loop acts as a GCC 2.7.2 scheduling barrier between subu and lbu *s. */
        while (0) {}
    }
    if ((s16)x <= e->minX) {
        e->done = 1;
    } else if (e->centered == 0 && (s16)e->x + (e->width >> 1) + e->dx <= (e->minX + e->maxX) / 2) {
        e->centered = 1;
        e->x = -(e->width >> 1) + (e->minX + e->maxX) / 2;
    } else {
        e->x = e->x + e->dx;
    }
}

void Hud_DrawSlideFromRight(u8 *text, HudSlide *e, u8 mod, u8 cnt) {
    u8 *s = text;
    u16 x = e->x;
    u8 c = cnt;
    u16 y = e->y;
    u8 pad[8]; /* TODO(match-debt): reserves 8 bytes of unused stack frame (0x40 vs 0x38). */
    s32 w;

    while (*s != 0) {
        if ((s16)x > e->maxX) {
            break;
        }
        c++;
        if ((s16)x >= e->minX) {
            if ((u8)c % mod == 0) {
                w = svcFontDrawChar(0, *s, x, y, 1);
            } else {
                w = svcFontGetCharWidth(0, *s);
            }
        } else {
            w = svcFontGetCharWidth(0, *s);
        }
        x += w;
        x += -e->gap + Font_GetKerning(0, *s++, *s);
        /* TODO(match-debt): empty loop acts as a GCC 2.7.2 scheduling barrier between subu and lbu *s. */
        while (0) {}
    }
    if (e->x >= e->maxX) {
        e->done = 1;
    } else if (e->centered == 0 && e->x + (e->width >> 1) - e->dx >= (e->minX + e->maxX) / 2) {
        e->centered = 1;
        e->x = (e->minX + e->maxX) / 2 - (e->width >> 1);
    } else {
        e->x = e->x - e->dx;
    }
}

static inline void Hud_DrawKernedText(u8 *c, u16 x, u16 y) {
    s32 one;

    if (*c != 0) {
        one = 1;
        do {
            x += svcFontDrawChar(0, *c, x, y, one);
            x += Font_GetKerning(0, *c++, *c);
        } while (*c != 0);
    }
}

static inline void Hud_DrawKernedTextLoop(u8 *c, u16 x, u16 y) {
    while (*c != 0) {
        x += svcFontDrawChar(0, *c, x, y, 1);
        x += Font_GetKerning(0, *c++, *c);
    }
}

void Hud_DrawResults(void) {
    u8 buf[80];
    u8 i;
    Car *p;
    u32 t;
    u16 y;
    u8 *b;

    svcDraw2DSetColor(0, 0xFF, 0xFF);
    y = 0x3C;
    sprintf((char *)buf, sHudCarHeader);
    Hud_DrawKernedTextLoop(buf, 30, y);
    if (gHudCountdown == 0) {
        sprintf((char *)buf, sHudStrFmt, gLangText[LANG_TIME]);
        Hud_DrawKernedTextLoop(buf, 200, y);
    } else {
        sprintf((char *)buf, sHudStrFmt, gLangText[LANG_BEST]);
        Hud_DrawKernedTextLoop(buf, 200, y);
    }
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    y = 0x50;
    for (i = 0; i < gHudRacerCount; y += 20, i++) {
        if (gHudResultOrder[i] == -1) {
            continue;
        }
        p = Car_Get(gHudResultOrder[i]);
        if (p->flags & 1) {
            svcDraw2DSetColor(0, 0xFF, 0);
            if (p->id == 0) {
                sprintf((char *)buf, sHudStrFmt, gPlayer1Name);
            } else {
                sprintf((char *)buf, sHudStrFmt, gPlayer2Name);
            }
        } else {
            svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
            sprintf((char *)buf, sHudStrFmt, gCarDisplayNames[gHudRacerCar[gHudResultOrder[i]]]);
        }
        Hud_DrawKernedTextLoop(buf, 30, y);
        if (gHudCountdown == 0) {
            t = p->lapStart[gHudLapCount - 1];
            b = buf;
            if (t == 0) {
                sprintf((char *)b, gLangText[LANG_DNF]);
            } else {
                sprintf((char *)b, sHudTimeFmt, t / 60000, (t % 60000) / 1000, ((t % 60000) % 1000) / 100, (((t % 60000) % 1000) % 100) / 10);
            }
            Hud_DrawKernedTextLoop(buf, 200, y);
        } else {
            t = p->bestLap;
            b = buf;
            if (t == 0) {
                sprintf((char *)b, sHudBlankTime);
            } else {
                sprintf((char *)b, sHudTimeFmt, t / 60000, (t % 60000) / 1000, ((t % 60000) % 1000) / 100, (((t % 60000) % 1000) % 100) / 10);
            }
            Hud_DrawKernedTextLoop(buf, 200, y);
        }
    }
}

/* Airtime results: the best time and each player's name and score, leader first. */
void Hud_DrawScoreboard(void) {
    Car *cars[2];
    u8 buf[80];
    u8 *c;
    u16 x;
    u16 y;
    u16 one;
    u8 swap;
    u8 i;
    u32 t;

    cars[0] = Car_Get(0);
    swap = 0;
    if (gHudPlayerCount == 2) {
        cars[1] = Car_Get(1);
        swap = (u32)cars[1]->score > (u32)cars[0]->score;
    } else {
        cars[1] = NULL;
    }
    t = RaceClock_Get() - cars[0]->raceStartTime;
    if (t < gHudTimeLimit) {
        gHudTimeLimit = t;
    }
    svcDraw2DSetColor(0, 0xFF, 0xFF);
    y = 0x3C;
    sprintf((char *)buf, sHudCarHeader);
    x = 0x1E;
    Hud_DrawKernedText(buf, x, y);
    sprintf((char *)buf, sHudStrFmt, gLangText[LANG_SCORE]);
    x = 0xC8;
    Hud_DrawKernedText(buf, x, y);
    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    y = 0x50;
    for (i = 0; i < gHudPlayerCount; i++) {
        one = 1;
        if (i == 0 && swap) {
            y += 0x14;
        }
        if (cars[i]->id == 0) {
            sprintf((char *)buf, sHudStrFmt, gPlayer1Name);
        } else {
            sprintf((char *)buf, sHudStrFmt, gPlayer2Name);
        }
        x = 0x1E;
        c = buf;
        if (*c != 0) {
            do {
                x += svcFontDrawChar(0, *c, x, y, one);
                x += Font_GetKerning(0, *c++, *c);
            } while (*c != 0);
        }
        sprintf((char *)buf, sHudIntFmt, cars[i]->score);
        c = buf;
        x = 0xC8;
        if (*c != 0) {
            do {
                x += svcFontDrawChar(0, *c, x, y, one);
                x += Font_GetKerning(0, *c++, *c);
            } while (*c != 0);
        }
        if (swap == 0) {
            y += 0x14;
        } else {
            y -= 0x14;
        }
    }
}

/* Blinks the "wrong way" text (500 ms phases) until 200 ms after the car stops driving the wrong way. */
void Hud_DrawWrongWay(u8 idx) {
    u8 buf[24];
    u8 *c;
    u16 x;
    u16 y;
    s32 one;
    u8 split;
    s32 phase;

    if (Car_Get(gHudRacer[idx])->wrongWay) {
        gHudState[idx].wrongWayOn = 1;
        gHudState[idx].wrongWayTime = RaceClock_Get();
    }
    if (gHudState[idx].wrongWayOn == 0) {
        return;
    }
    if ((u32)(RaceClock_Get() - gHudState[idx].wrongWayTime) > 200) {
        gHudState[idx].wrongWayOn = 0;
        return;
    }
    phase = (u32)RaceClock_Get() / 500 & 1;
    if (phase == 1) {
        return;
    }
    split = gHudPlayerCount == 2;
    sprintf((char *)buf, gLangText[LANG_WRONG_WAY]);
    if (split == 0) {
        x = 0x4A;
        y = 0x12;
    } else {
        x = 0x4A;
        y = 0x7C;
        if (idx == 0) {
            y = 0x12;
        }
    }
    svcDraw2DSetColor(0xFF, 0, 0);
    c = buf;
    if (*c != 0) {
        one = 1;
        do {
            x += svcFontDrawChar(0, *c, x, y, one);
            /* TODO(match-debt): unsequenced *c++ / *c; gcc 2.7 reads them left to right as the original did. */
            x += Font_GetKerning(0, *c++, *c);
        } while (*c != 0);
    }
}

void Hud_DrawTrickPopup(u8 p) {
    HudSlide *e0;
    HudSlide *e1;
    HudSlide *e2;
    HudSlide *e3;
    HudSlide *e4;
    HudSlide *e5;

    e0 = &gHudState[p].trickSlide[0].left;
    e1 = e0 + 1;
    e2 = e0 + 2;
    e3 = e0 + 3;
    e4 = e0 + 4;
    e5 = e0 + 5;
    if (gHudState[p].trickActive == 0) {
        return;
    }
    if (e0->done && e2->done && e4->done && e1->done && e3->done && e5->done) {
        gHudState[p].trickActive = 0;
        return;
    }
    if (gHudState[p].trickHoldTime == 0) {
        if (e0->centered || e2->centered || e4->centered || e1->centered || e3->centered || e5->centered) {
            gHudState[p].trickHoldTime = RaceClock_Get();
            e0->dx = 0;
            e2->dx = 0;
            e4->dx = 0;
            e1->dx = 0;
            e3->dx = 0;
            e5->dx = 0;
        }
    } else if ((u32)(RaceClock_Get() - gHudState[p].trickHoldTime) > 1000) {
        e0->dx = -20;
        e2->dx = -20;
        e4->dx = -20;
        e1->done = 1;
        e3->done = 1;
        e5->done = 1;
    }
    svcDraw2DSetColor(0xFF, 0xFF, 0);
    if (gHudState[p].trickLines[0][0]) {
        if (!e0->done && !e1->done) {
            Hud_DrawSlideFromLeft(gHudState[p].trickLines[0], e0, 2, 1);
            Hud_DrawSlideFromRight(gHudState[p].trickLines[0], e1, 2, 0);
        } else {
            Hud_DrawSlideFromLeft(gHudState[p].trickLines[0], e0, 1, 0);
        }
    }
    if (gHudState[p].trickLines[1][0]) {
        if (!e0->done && !e1->done) {
            Hud_DrawSlideFromLeft(gHudState[p].trickLines[1], e2, 2, 1);
            Hud_DrawSlideFromRight(gHudState[p].trickLines[1], e3, 2, 0);
        } else {
            Hud_DrawSlideFromLeft(gHudState[p].trickLines[1], e2, 1, 0);
        }
    }
    if (gHudState[p].trickLines[2][0]) {
        if (!e0->done && !e1->done) {
            Hud_DrawSlideFromLeft(gHudState[p].trickLines[2], e4, 2, 1);
            Hud_DrawSlideFromRight(gHudState[p].trickLines[2], e5, 2, 0);
        } else {
            Hud_DrawSlideFromLeft(gHudState[p].trickLines[2], e4, 1, 0);
        }
    }
}

void Hud_SetPlayer(u8 idx, s32 mode, s8 racerId) {
    gHudPlayerMode[idx] = mode;
    gHudRacer[idx] = racerId;
}

/* Draws every player's HUD, the results once all of them finished, and the blinking banner in demo mode. */
void Hud_Draw(void) {
    u8 i;
    u8 finished;
    u8 *c;
    u16 x;
    s32 one;
    u8 ch;

    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    finished = 0;
    if (gGameState != 1) {
        for (i = 0; i < gHudPlayerCount; i++) {
            switch (gHudPlayerMode[i]) {
            case 1:
                Hud_DrawPlayer(i);
                if (gHudFlags[i] & HUD_FLAG_TRICK_POPUP) {
                    Hud_DrawTrickPopup(i);
                }
                Hud_DrawWrongWay(i);
                break;
            case 3:
                finished++;
                break;
            }
        }
    }
    if (finished == gHudPlayerCount) {
        if (gHudPlayerCount != 0) {
            if (gHudStuntMode) {
                Hud_DrawScoreboard();
            } else {
                Hud_DrawResults();
            }
        }
    }
    if (gHudPlayerCount == 0) {
        if (((u32)RaceClock_Get() / 750 & 1) != 0) {
            return;
        }
        svcDraw2DSetColor(0xFF, 0, 0);
        c = (u8 *)gLangText[LANG_DEMO_MODE];
        x = 0x5E;
        if ((ch = *c) != 0) {
            one = 1;
            do {
                x += svcFontDrawChar(0, ch, x, 0x12, one);
                /* TODO(match-debt): unsequenced *c++ / *c (see Hud_DrawWrongWay). */
                x += Font_GetKerning(0, *c++, *c);
            } while ((ch = *c) != 0);
        }
    }
}

void Hud_SetResultRacer(s8 racerId, u8 place) {
    gHudResultOrder[place - 1] = racerId;
}

void Hud_SetBestLapRacer(s8 racerId) {
    gHudBestLapRacer = racerId;
}

void Hud_ShowLapTime(u8 idx, s32 lapTimeMs, s8 isBest) {
    gHudState[idx].lapPopupBest = isBest;
    gHudState[idx].lapPopupActive = 1;
    gHudState[idx].lapPopupTime = lapTimeMs;
    gHudState[idx].lapPopupStart = RaceClock_Get();
}

static inline u16 Hud_MeasureText(u8 *s, u8 gap) {
    u16 w = 0;
    while (*s != '\0') {
        w += svcFontGetCharWidth(0, *s);
        w += Font_GetKerning(0, *s++, *s) - gap;
    }
    return w;
}

void Hud_ShowTrick(u8 idx, s32 pts, u16 trickId, u8 turbos) {
    u8 order[3];
    u8 noPts;
    u8 i;
    u8 swapped;
    u8 tmp;
    u8 *t0;
    u8 *t1;

    *(HudLineOrder *)order = sHudLineOrder;

    t0 = gHudState[idx].trickLines[0];
    t1 = gHudState[idx].trickLines[1];
    noPts = (pts == 0);
    gHudTurboAnim[idx].startTime = RaceClock_Get();
    gHudTurboAnim[idx].base = Car_Get(gHudRacer[idx])->turbos;
    gHudTurboAnim[idx].gained = turbos;
    if (gHudTurboAnim[idx].base + turbos > 10) {
        gHudTurboAnim[idx].gained = 10 - gHudTurboAnim[idx].base;
    }
    gHudTurboAnim[idx].animPos = 9;
    gHudTurboAnim[idx].flash = 1;
    gHudTurboAnim[idx].iconLit = 0;

    memset(t0, 0, 0x28);
    memset(t1, 0, 0x28);
    memset(t0 + 0x50, 0, 0x28);

    gHudState[idx].trickActive = 1;
    gHudState[idx].trickSlide[0].left.centered = 0;
    gHudState[idx].trickSlide[0].left.done = 0;
    gHudState[idx].trickSlide[0].left.gap = 0;
    gHudState[idx].trickSlide[1].left.centered = 0;
    gHudState[idx].trickSlide[1].left.done = 0;
    gHudState[idx].trickSlide[1].left.gap = 0;
    gHudState[idx].trickSlide[2].left.centered = 0;
    gHudState[idx].trickSlide[2].left.done = 0;
    gHudState[idx].trickSlide[2].left.gap = 0;

    gHudState[idx].trickSlide[0].left.dx = -20;
    gHudState[idx].trickSlide[1].left.dx = -20;
    gHudState[idx].trickSlide[2].left.dx = -20;
    gHudState[idx].trickPts = pts;
    gHudState[idx].trickHoldTime = 0;

    if (gHudPlayerCount != 2) {
        gHudState[idx].trickSlide[0].left.minX = 0x41;
        gHudState[idx].trickSlide[0].left.maxX = 0xE4;
        gHudState[idx].trickSlide[0].left.x = 0xE4;
        gHudState[idx].trickSlide[0].left.y = 0xA0;
        gHudState[idx].trickSlide[1].left.minX = 0x41;
        gHudState[idx].trickSlide[1].left.maxX = 0xE4;
        gHudState[idx].trickSlide[1].left.x = 0xE4;
        gHudState[idx].trickSlide[1].left.y = 0xB4;
        gHudState[idx].trickSlide[2].left.minX = 0x41;
        gHudState[idx].trickSlide[2].left.maxX = 0xE4;
        gHudState[idx].trickSlide[2].left.x = 0xE4;
        gHudState[idx].trickSlide[2].left.y = 0xC8;
    } else {
        gHudState[idx].trickSlide[0].left.minX = 0x41;
        gHudState[idx].trickSlide[0].left.maxX = 0xE4;
        gHudState[idx].trickSlide[0].left.x = 0xE4;
        gHudState[idx].trickSlide[1].left.minX = 0x41;
        gHudState[idx].trickSlide[1].left.maxX = 0xE4;
        gHudState[idx].trickSlide[1].left.x = 0xE4;
        gHudState[idx].trickSlide[2].left.minX = 0x41;
        gHudState[idx].trickSlide[2].left.maxX = 0xE4;
        gHudState[idx].trickSlide[2].left.x = 0xE4;
        if (idx == 0) {
            gHudState[0].trickSlide[0].left.y = 0x36;
            gHudState[0].trickSlide[1].left.y = 0x4A;
            gHudState[0].trickSlide[2].left.y = 0x5E;
        } else {
            gHudState[idx].trickSlide[0].left.y = 0xA0;
            gHudState[idx].trickSlide[1].left.y = 0xB4;
            gHudState[idx].trickSlide[2].left.y = 0xC8;
        }
    }

    Trick_GetName(trickId, t1);
    if (gHudState[idx].trickLines[2][0] != '\0') {
        strcpy((char *)gHudState[idx].trickLines[0], (char *)gHudState[idx].trickLines[1]);
        strcpy((char *)gHudState[idx].trickLines[1], (char *)gHudState[idx].trickLines[2]);
    }
    if (!noPts) {
        sprintf((char *)gHudState[idx].trickLines[2], sHudPtsFmt, (s16)pts, gLangText[LANG_POINTS]);
    } else if (turbos == 1) {
        sprintf((char *)gHudState[idx].trickLines[2], sHudTurbosFmt, (s16)turbos, gLangText[LANG_TURBO]);
    } else {
        sprintf((char *)gHudState[idx].trickLines[2], sHudTurbosFmt, (s16)turbos, gLangText[LANG_TURBOS]);
    }

    for (i = 0; i < 3; i++) {
        gHudState[idx].trickSlide[i].left.width = Hud_MeasureText(gHudState[idx].trickLines[i], gHudState[idx].trickSlide[i].left.gap);
    }

    do {
        swapped = 0;
        for (i = 0; i < 2; i++) {
            if (gHudState[idx].trickSlide[order[i]].left.width < gHudState[idx].trickSlide[order[i + 1]].left.width) {
                swapped = 1;
                tmp = order[i];
                order[i] = order[i + 1];
                order[i + 1] = tmp;
            }
        }
    } while (swapped);

    gHudState[idx].trickSlide[order[1]].left.x += (s32)(gHudState[idx].trickSlide[order[0]].left.width - gHudState[idx].trickSlide[order[1]].left.width) / 2;
    gHudState[idx].trickSlide[order[2]].left.x += (s32)(gHudState[idx].trickSlide[order[0]].left.width - gHudState[idx].trickSlide[order[2]].left.width) / 2;

    for (i = 0; i < 3; i++) {
        gHudState[idx].trickSlide[i].right = gHudState[idx].trickSlide[i].left;
        gHudState[idx].trickSlide[i].right.x = (gHudState[idx].trickSlide[i].left.minX - gHudState[idx].trickSlide[i].left.width) -
                                               (gHudState[idx].trickSlide[i].left.x - gHudState[idx].trickSlide[i].left.maxX);
    }

    if (gHudPlayerCount == 2) {
        gHudState[idx].trickLines[0][0] = '\0';
        gHudState[idx].trickLines[1][0] = '\0';
        if (noPts) {
            gHudState[idx].trickLines[2][0] = '\0';
        }
    }
}

void Hud_ShowTurbosGained(u8 idx, s32 count) {
    if (idx < gHudPlayerCount) {
        gHudTurboAnim[idx].startTime = RaceClock_Get();
        gHudTurboAnim[idx].base = Car_Get(gHudRacer[idx])->turbos;
        gHudTurboAnim[idx].gained = count;
        if (gHudTurboAnim[idx].base + (u8)count >= 11) {
            gHudTurboAnim[idx].gained = 10 - gHudTurboAnim[idx].base;
        }
        gHudTurboAnim[idx].animPos = 9;
        gHudTurboAnim[idx].flash = 1;
    }
}

void Hud_SetVisible(u8 idx, u8 pressed) {
    u8 j;

    if (gHudVisBtn[idx] == pressed) {
        return;
    }
    if (pressed != 0) {
        if (gHudFlags[idx] != gHudSavedFlags[idx]) {
            gHudFlags[idx] = gHudSavedFlags[idx];
        } else {
            gHudFlags[idx] = 0;
        }
    }
    gHudVisBtn[idx] = pressed;
    for (j = 0; j < 3; j++) {
        gHudState[idx].trickSlide[j].left.done = 1;
        gHudState[idx].trickSlide[j].right.done = 1;
    }
}
