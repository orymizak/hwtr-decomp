#include "common.h"
#include "math.h"
#include "menu.h"
#include "include_asm.h"
/*
 * The pause menu is a MenuObj: its sprites are the title lines and its buttons the selectable
 * items. Each line is a MenuSprite whose glyph buffer is built from gLangText on demand, and
 * whose slide byte says where the glyphs start (PAUSE_PLACE_*).
 */
enum {
    PAUSE_PLACE_HOME    = 0, /* already at the target */
    PAUSE_PLACE_RIGHT   = 1, /* slides in from the right */
    PAUSE_PLACE_SCATTER = 2  /* gathers from random screen points */
};
void PauseUi_PlaceItem2(MenuSprite *t);
extern s32 (*svcRandRange)(s32);
void PauseUi_PlaceItem(MenuSprite *t);
extern void (*svcWorldUpdate)(s32);
extern void (*svcScreenBeginFrame)(void);
extern void (*svcScreenBeginScene)(void);
extern void (*svcCameraSetPerspective)(f32, f32, f32, f32);
extern void (*svcDraw2DBeginPrim)(s32, s32, s32, s32);
void RaceView_DrawScene(s32);
void PauseUi_CenterItem2(MenuSprite *t);
extern s32 (*svcFontGetCharWidth)(s32, u8);
s8 Font_GetKerning(u8 font, u8 a, u8 b);
void PauseUi_CenterItem(MenuSprite *t);
void PauseUi_BuildText(MenuSprite *);
void PauseUi_BuildText2(MenuSprite *);

extern u32 gPauseTextUsed;
extern u8 gPauseFadeTarget;
extern s8 gPauseFadeAlpha;
extern s32 (*svcScreenEndFrame)();
extern s32 (*svcScreenEndScene)();

    /* TODO (Bug check / Clean version): [evaluated 2026-11-18: point 3 tried as a wrapper over
    an inline PauseUi_CenterItem: changes the ROM; the guard of point 1 too]
    1. If character count t[2] is 0, loop conditions and indexing into items[0] cause out-of-bounds access. Add guard:
        if (t[2] == 0) return;
    2. Horizontal text centering: centers text string between min_x (*(s16*)(t+8)) and max_x (*(s16*)(t+0xA)).
    3. PauseUi_CenterItem2 below is an identical duplicate of this function.
    */
void PauseUi_CenterItem(MenuSprite *t) {
    u8 i;
    s32 w;
    s32 x;
    s32 y;

    if (t->x1 > 320) {
        t->x1 = 320;
    }
    i = 0;
    w = 0;
    x = (t->x0 + t->x1) / 2;
    y = t->y;
    for (; i < t->nChars - 1; i++) {
        w += svcFontGetCharWidth(0, t->chars[i].ch) + Font_GetKerning(0, t->chars[i].ch, t->chars[i + 1].ch);
    }
    w += svcFontGetCharWidth(0, t->chars[i].ch);
    w /= 2;
    x -= w;
    t->chars[0].target.x = x;
    t->chars[0].target.y = y;
    for (i = 1; i < t->nChars; i++) {
        x += svcFontGetCharWidth(0, t->chars[i - 1].ch) + Font_GetKerning(0, t->chars[i - 1].ch, t->chars[i].ch);
        t->chars[i].target.x = x;
        t->chars[i].target.y = y;
    }
}

void PauseUi_CenterItem2(MenuSprite *t) {
    u8 i;
    s32 w;
    s32 x;
    s32 y;

    if (t->x1 > 320) {
        t->x1 = 320;
    }
    i = 0;
    w = 0;
    x = (t->x0 + t->x1) / 2;
    y = t->y;
    for (; i < t->nChars - 1; i++) {
        w += svcFontGetCharWidth(0, t->chars[i].ch) + Font_GetKerning(0, t->chars[i].ch, t->chars[i + 1].ch);
    }
    w += svcFontGetCharWidth(0, t->chars[i].ch);
    w /= 2;
    x -= w;
    t->chars[0].target.x = x;
    t->chars[0].target.y = y;
    for (i = 1; i < t->nChars; i++) {
        x += svcFontGetCharWidth(0, t->chars[i - 1].ch) + Font_GetKerning(0, t->chars[i - 1].ch, t->chars[i].ch);
        t->chars[i].target.x = x;
        t->chars[i].target.y = y;
    }
}

void PauseUi_PlaceItem(MenuSprite *t) {
    u8 i;

    for (i = 0; i < t->nChars; i++) {
        switch (t->slide) {
        case PAUSE_PLACE_HOME:
            t->chars[i].pos = t->chars[i].target;
            break;
        case PAUSE_PLACE_RIGHT:
            t->chars[i].pos.x = t->chars[i].target.x + 320;
            t->chars[i].pos.y = t->chars[i].target.y;
            break;
        case PAUSE_PLACE_SCATTER:
            /* TODO(match-debt): pos.x/pos.y as plain s16 members schedule the stores differently. */
            ((u16 *)&t->chars[i].pos)[0] = svcRandRange(320);
            ((u16 *)&t->chars[i].pos)[1] = svcRandRange(240);
            break;
        }
    }
}

    /* TODO (Clean version): [evaluated 2026-11-18: a wrapper over an inline PauseUi_PlaceItem
    changes the ROM; the copy stays] PauseUi_PlaceItem2 is an exact duplicate of PauseUi_PlaceItem. Both animate item positions according to mode:
    mode 0: reset to p2
    mode 1: slide in from right (p2.x + 320)
    mode 2: scatter randomly across screen (rand(320), rand(240))
    */
void PauseUi_PlaceItem2(MenuSprite *t) {
    u8 i;

    for (i = 0; i < t->nChars; i++) {
        switch (t->slide) {
        case PAUSE_PLACE_HOME:
            t->chars[i].pos = t->chars[i].target;
            break;
        case PAUSE_PLACE_RIGHT:
            t->chars[i].pos.x = t->chars[i].target.x + 320;
            t->chars[i].pos.y = t->chars[i].target.y;
            break;
        case PAUSE_PLACE_SCATTER:
            /* TODO(match-debt): pos.x/pos.y as plain s16 members schedule the stores differently. */
            ((u16 *)&t->chars[i].pos)[0] = svcRandRange(320);
            ((u16 *)&t->chars[i].pos)[1] = svcRandRange(240);
            break;
        }
    }
}

void PauseUi_Open(MenuObj *t) {
    u8 i;

    for (i = 0; i < t->nSprites; i++) {
        PauseUi_CenterItem(&t->sprites[i]);
        PauseUi_PlaceItem(&t->sprites[i]);
    }
    for (i = 0; i < t->nButtons; i++) {
        PauseUi_CenterItem2(&t->buttons[i]);
        PauseUi_PlaceItem2(&t->buttons[i]);
    }
}


void PauseUi_StepItem(MenuSprite *t, f32 step) {
    u8 i;
    /* TODO(match-debt): the unused p_dummy keeps the original 16-byte stack frame. */
    MenuPos p[2], p_dummy;
    f32 fx;
    f32 fy;
    s32 dx;
    s32 dy;
    s32 near;

    for (i = 0; i < t->nChars; i++) {
        dx = t->chars[i].target.x - t->chars[i].pos.x;
        dy = t->chars[i].target.y - t->chars[i].pos.y;
        fx = ((f32)dx) * step;
        p[0] = t->chars[i].pos;
        fy = ((f32)dy) * step;
        p[1] = t->chars[i].target;
        dx = (s32)fx;
        dy = (s32)fy;
        /* TODO(match-debt): the y bound read from a variable set to 10 keeps the original register use. */
        near = 10;
        near = (((p[0].x < (p[1].x + 10)) && (p[1].x < (p[0].x + 10))) && (p[0].y < (p[1].y + near))) && (p[1].y < (p[0].y + 10));
        if (near) {
            t->chars[i].pos = t->chars[i].target;
        } else {
            t->chars[i].pos.x += dx;
            t->chars[i].pos.y += dy;
        }
    }
}

void PauseUi_StepItem2(MenuSprite *t, f32 step) {
    u8 i;
    /* TODO(match-debt): the unused p_dummy keeps the original 16-byte stack frame. */
    MenuPos p[2], p_dummy;
    f32 fx;
    f32 fy;
    s32 dx;
    s32 dy;
    s32 near;

    for (i = 0; i < t->nChars; i++) {
        dx = t->chars[i].target.x - t->chars[i].pos.x;
        dy = t->chars[i].target.y - t->chars[i].pos.y;
        fx = ((f32)dx) * step;
        p[0] = t->chars[i].pos;
        fy = ((f32)dy) * step;
        p[1] = t->chars[i].target;
        dx = (s32)fx;
        dy = (s32)fy;
        /* TODO(match-debt): the y bound read from a variable set to 10 keeps the original register use. */
        near = 10;
        near = (((p[0].x < (p[1].x + 10)) && (p[1].x < (p[0].x + 10))) && (p[0].y < (p[1].y + near))) && (p[1].y < (p[0].y + 10));
        if (near) {
            t->chars[i].pos = t->chars[i].target;
        } else {
            t->chars[i].pos.x += dx;
            t->chars[i].pos.y += dy;
        }
    }
}

extern u32 gPauseUiTime;
extern u32 (*svcTimeGetMillis)(void);

/* Steps both element lists by elapsed ticks / 100 (0.15 on the first call, 0.1 after a gap of more than 100 ticks). */
void PauseUi_Animate(MenuObj *t) {
    f32 dt;
    u32 now;
    u32 d;
    u8 i;

    if (gPauseUiTime == 0) {
        dt = 0.15f;
        gPauseUiTime = svcTimeGetMillis();
    } else {
        now = svcTimeGetMillis();
        d = now - gPauseUiTime;
        if (d > 100) {
            dt = 0.1f;
        } else {
            dt = d / 100.0f;
        }
        gPauseUiTime = now;
    }
    for (i = 0; i < t->nSprites; i++) {
        PauseUi_StepItem(&t->sprites[i], dt);
    }
    for (i = 0; i < t->nButtons; i++) {
        PauseUi_StepItem2(&t->buttons[i], dt);
    }
}

void PauseUi_ResetTextBuffer(void) {
    gPauseTextUsed = 0;
}

extern char *gLangText[];
extern u8 gPauseTextBuf[];
extern u8 __ctype[]; /* ctype table; bit 2 = lowercase */
u32 strlen(const char *);

/* Takes size bytes from the 0x800-byte text buffer; NULL when it runs out. */
static inline MenuChar *Buf_Alloc(u32 size) {
    MenuChar *p = (MenuChar *)(gPauseTextBuf + gPauseTextUsed);

    gPauseTextUsed += size;
    return (gPauseTextUsed < 0x800) ? p : NULL;
}
/* Builds the uppercase copy of the element's string the first time it is needed. */
void PauseUi_BuildText(MenuSprite *t) {
    s32 i;
    u8 c;

    if (t->chars == NULL) {
        t->nChars = strlen(gLangText[t->langId]);
        t->chars = Buf_Alloc(t->nChars * sizeof(MenuChar));
        for (i = 0; i < t->nChars; i++) {
            c = gLangText[t->langId][i];
            if (__ctype[c] & 4) {
                t->chars[i].ch = c - 0x20;
            } else {
                t->chars[i].ch = c;
            }
        }
    }
}

/* Same as PauseUi_BuildText, for the second list. */
void PauseUi_BuildText2(MenuSprite *t) {
    s32 i;
    u8 c;

    if (t->chars == NULL) {
        t->nChars = strlen(gLangText[t->langId]);
        t->chars = Buf_Alloc(t->nChars * sizeof(MenuChar));
        for (i = 0; i < t->nChars; i++) {
            c = gLangText[t->langId][i];
            if (__ctype[c] & 4) {
                t->chars[i].ch = c - 0x20;
            } else {
                t->chars[i].ch = c;
            }
        }
    }
}

void PauseUi_Load(MenuObj *t) {
    u8 i;

    for (i = 0; i < t->nSprites; i++) {
        PauseUi_BuildText(&t->sprites[i]);
    }
    for (i = 0; i < t->nButtons; i++) {
        PauseUi_BuildText2(&t->buttons[i]);
    }
}


void PauseUi_Unload(MenuObj *t) {
    u8 i;

    for (i = 0; i < t->nSprites; i++) {
        t->sprites[i].chars = NULL;
    }
    for (i = 0; i < t->nButtons; i++) {
        t->buttons[i].chars = NULL;
    }
}

/* Draws the race behind the pause menu and steps the black overlay alpha toward
 * gPauseFadeTarget (+15 per frame when darkening, -1 when clearing). */
void PauseUi_BeginFrame(void) {
    u8 a;
    u8 b;

    svcWorldUpdate(0);
    svcScreenBeginFrame();
    svcScreenBeginScene();
    RaceView_DrawScene(0);
    svcCameraSetPerspective(CAM_NEAR, CAM_FAR, CAM_FOV_60DEG, CAM_ASPECT_4_3);
    a = gPauseFadeAlpha;
    b = gPauseFadeTarget;
    if (a > b) {
        gPauseFadeAlpha = a - 1;
    } else if (a < b) {
        gPauseFadeAlpha = a + 15;
        if (b < (u8)gPauseFadeAlpha) {
            gPauseFadeAlpha = b;
        }
    }
    svcDraw2DBeginPrim(0, 0, 0, (u8)gPauseFadeAlpha);
}

void PauseUi_FadeIn(void) {
    gPauseFadeTarget = 0x80;
    gPauseFadeAlpha = 0;
}

void PauseUi_FadeOut(void) {
    gPauseFadeTarget = 0;
}

void PauseUi_EndFrame(void) {
    svcScreenEndScene();
    svcScreenEndFrame();
}

extern s32 (*svcFontDrawChar)(s32, u8, u16, u16, s32);
extern void (*svcDraw2DSetColor)(s32, s32, s32);

static inline void PauseUi_DrawLine(MenuSprite *l, u8 selected) {
    u8 j;

    if (selected) {
        svcDraw2DSetColor(0xFF, 0, 0);
    }
    for (j = 0; j < l->nChars; j++) {
        svcFontDrawChar(0, l->chars[j].ch, l->chars[j].pos.x, l->chars[j].pos.y, 0);
    }
    if (selected) {
        svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    }
}

void PauseUi_DrawMenu(MenuObj *m, u8 sel) {
    u8 i;
    u8 j;

    svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    for (i = 0; i < m->nSprites; i++) {
        /* TODO(match-debt): &m->sprites[i] adds base + offset in the other order. */
        MenuSprite *l = (MenuSprite *)(i * sizeof(MenuSprite) + (s32)m->sprites);

        svcDraw2DSetColor(0, 0, 0xFF);
        for (j = 0; j < l->nChars; j++) {
            svcFontDrawChar(0, l->chars[j].ch, l->chars[j].pos.x, l->chars[j].pos.y, 0);
        }
        svcDraw2DSetColor(0xFF, 0xFF, 0xFF);
    }
    for (i = 0; i < m->nButtons; i++) {
        PauseUi_DrawLine(&m->buttons[i], sel == i);
    }
}

static inline s16 PauseUi_MeasureText_(u8 *s) {
    s16 w = 0;

    while (*s != 0) {
        w += svcFontGetCharWidth(0, *s);
        if (s[1] != 0) {
            w += Font_GetKerning(0, *s, s[1]);
        }
        s++;
    }
    return w;
}

void PauseUi_DrawText(u8 *text, u16 cx, u16 y, u8 r, u8 g, u8 b) {
    u8 *s;
    s16 w;
    s16 x;

    w = PauseUi_MeasureText_(text);
    x = cx - (w / 2);
    s = text;
    svcDraw2DSetColor(r, g, b);
    while (*s != 0) {
        x += svcFontDrawChar(0, *s, x, y, 0);
        if (s[1] != 0) {
            x += Font_GetKerning(0, *s, s[1]);
        }
        s++;
    }
}
