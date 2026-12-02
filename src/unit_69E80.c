#include "common.h"
#include "ultra64.h"
#include "math.h"

/* Menu per-character glyph slot (0x0A). */
typedef struct {
    /* 0x00 */ u8 c;
    /* 0x01 */ u8 pad01[9];
} MenuChar; /* size = 0x0A */

/* Static text entry inside a MenuObj (0x2C). */
typedef struct {
    /* 0x00 */ char str[0x18];
    /* 0x18 */ u8 nChars;
    /* 0x19 */ u8 pad19[3];
    /* 0x1C */ MenuChar *chars;
    /* 0x20 */ u8 pad20[0xC];
} MenuText; /* size = 0x2C */

/* Localized sprite/button text entry inside a MenuObj (0x18). */
typedef struct {
    /* 0x00 */ u16 langId;
    /* 0x02 */ u8 len;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ MenuChar *chars;
    /* 0x08 */ u8 pad08[0x10];
} MenuSprite; /* size = 0x18 */

/* Editable input field entry inside a MenuObj (0x14). */
typedef struct {
    /* 0x00 */ char *buf;
    /* 0x04 */ s16 len;
    /* 0x06 */ u8 pad06[0xB];
    /* 0x11 */ u8 cursor;
    /* 0x12 */ u8 pad12[2];
} MenuField; /* size = 0x14 */

/* Top-level menu screen resource descriptor (entries of gMenuObjs[33]). */
typedef struct {
    /* 0x00 */ u8 nText;
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ MenuText *text;
    /* 0x08 */ u8 nSprites;
    /* 0x09 */ u8 pad09[3];
    /* 0x0C */ MenuSprite *sprites;
    /* 0x10 */ u8 nButtons;
    /* 0x11 */ u8 pad11[3];
    /* 0x14 */ MenuSprite *buttons;
    /* 0x18 */ u8 nFields;
    /* 0x19 */ u8 pad19[3];
    /* 0x1C */ MenuField *fields;
    /* 0x20 */ u8 nModels;
    /* 0x21 */ u8 pad21[3];
    /* 0x24 */ void *modelNames;
    /* 0x28 */ void *modelStates;
} MenuObj;

/* Track 3D sound event descriptor loaded from the .SCN file (0x0C). */
typedef struct {
    /* 0x00 */ u16 flags;   /* bit 0: disabled, bit 1: active, bit 2: dual track, 0x28: one-shot, 0x10: looping */
    /* 0x02 */ u16 animA;   /* primary anim track id */
    /* 0x04 */ u16 animB;   /* secondary anim track id (used when flags & 4) */
    /* 0x06 */ u16 seekKey; /* keyframe passed to AnimTrack_SeekKey */
    /* 0x08 */ u8 sfxA;     /* primary 3D sound bank index (SndSrc_Play) */
    /* 0x09 */ u8 sfxB;     /* secondary 3D sound bank index */
    /* 0x0A */ u8 volA;     /* primary volume (0-255) */
    /* 0x0B */ u8 volB;     /* secondary volume (0-255) */
} TrackSfxDef; /* size = 0x0C */

/* Finite state machine transition rule (0x04). */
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
    /* 0x16 */ s16 trigger;
} Fsm; /* size = 0x18 */

extern MenuObj *gMenuObjs[];
extern char *gLangText[];
extern char sTuningPrmName[];
extern s32 (*sysFileGetSize)(char *);
extern s32 (*sysFileLoad)(char *, void *);
extern u8 gTuning[];
extern s32 gTrackSfxCount;
extern TrackSfxDef *gTrackSfxDefs;
extern u8 *gTrackSfxHandles;

void *Memory_Alloc(s32);
void Memory_Free(void *);
u32 strlen(const char *);
void AnimTrack_SeekKey(u16, u16, s32);
void AnimTrack_GetPos(u16, Vec3f *);
u8 RaceSfx_Play(Vec3f, u8, u8, s32);
s32 RaceSfx_Stop(u8);
void RaceSfx_SetPosition(u8, Vec3f);

void MenuFields_AllocBuffers(void);
s32 MenuTexts_Alloc(void);
s32 MenuTexts_Free(void);

s32 MenuTexts_Alloc(void) {
    s32 i;
    s32 j;
    s32 k;
    MenuText *t;
    MenuSprite *s;

    /* TODO(match-debt): integer address math (offset first) for element pointers; &array[j] swaps addu operands. */
    for (i = 0; i < 33; i++) {
        for (j = 0; j < gMenuObjs[i]->nText; j++) {
            {
                MenuText *n = (MenuText *)(j * sizeof(MenuText) + (s32)gMenuObjs[i]->text);

                n->chars = (MenuChar *)Memory_Alloc(0xF0);
            }
            t = (MenuText *)(j * sizeof(MenuText) + (s32)gMenuObjs[i]->text);
            t->nChars = strlen(t->str);
            if (t->nChars != 0) {
                if (t->nChars > 24) {
                    t->nChars = 24;
                }
                for (k = 0; k < t->nChars; k++) {
                    t->chars[k].c = t->str[k];
                }
            }
        }
        for (j = 0; j < gMenuObjs[i]->nSprites; j++) {
            s = (MenuSprite *)(j * sizeof(MenuSprite) + (s32)gMenuObjs[i]->sprites);
            if (s->chars == NULL) {
                s->len = strlen(gLangText[s->langId]);
                if (s->len != 0) {
                    s->chars = (MenuChar *)Memory_Alloc(s->len * sizeof(MenuChar));
                    for (k = 0; k < s->len; k++) {
                        s->chars[k].c = gLangText[s->langId][k];
                    }
                }
            }
        }
        for (j = 0; j < gMenuObjs[i]->nButtons; j++) {
            s = (MenuSprite *)(j * sizeof(MenuSprite) + (s32)gMenuObjs[i]->buttons);
            if (s->chars == NULL) {
                s->len = strlen(gLangText[s->langId]);
                s->chars = (MenuChar *)Memory_Alloc(s->len * sizeof(MenuChar));
                for (k = 0; k < s->len; k++) {
                    s->chars[k].c = gLangText[s->langId][k];
                }
            }
        }
    }
}

s32 MenuTexts_Free(void) {
    s32 i;
    s32 j;

    /* TODO(match-debt): integer address math (offset first) for element pointers; &array[j] swaps addu operands. */
    for (i = 0; i < 33; i++) {
        for (j = 0; j < gMenuObjs[i]->nText; j++) {
            MenuText *t = (MenuText *)(j * sizeof(MenuText) + (s32)gMenuObjs[i]->text);

            if (t->chars != NULL) {
                Memory_Free(t->chars);
                t->chars = NULL;
            }
        }
        for (j = 0; j < gMenuObjs[i]->nSprites; j++) {
            MenuSprite *s = (MenuSprite *)(j * sizeof(MenuSprite) + (s32)gMenuObjs[i]->sprites);

            if (s->chars != NULL) {
                Memory_Free(s->chars);
                s->chars = NULL;
            }
        }
        for (j = 0; j < gMenuObjs[i]->nButtons; j++) {
            MenuSprite *s = (MenuSprite *)(j * sizeof(MenuSprite) + (s32)gMenuObjs[i]->buttons);

            if (s->chars != NULL) {
                Memory_Free(s->chars);
                s->chars = NULL;
            }
        }
    }
}

/* Allocates every menu text field that has no buffer yet and fills it with '_'. */
void MenuFields_AllocBuffers(void) {
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 33; i++) {
        for (j = 0; j < gMenuObjs[i]->nFields; j++) {
            if (gMenuObjs[i]->fields[j].buf == NULL) {
                gMenuObjs[i]->fields[j].buf = (char *)Memory_Alloc(gMenuObjs[i]->fields[j].len);
                for (k = 0; k < gMenuObjs[i]->fields[j].len; k++) {
                    gMenuObjs[i]->fields[j].buf[k] = '_';
                }
                gMenuObjs[i]->fields[j].cursor = 0;
            }
        }
    }
}

void MenuObjs_CopyTexts(void) {
    s32 i;
    s32 j;
    s32 k;
    MenuText *t;

    for (i = 0; i < 33; i++) {
        for (j = 0; j < gMenuObjs[i]->nText; j++) {
            /* TODO(match-debt): integer address math (offset first) instead of &text[j];
             * only this operand order matches the original addu. */
            t = (MenuText *)(j * sizeof(MenuText) + (s32)gMenuObjs[i]->text);
            t->nChars = strlen(t->str);
            if (t->nChars != 0) {
                if (t->nChars > 24) {
                    t->nChars = 24;
                }
                for (k = 0; k < t->nChars; k++) {
                    t->chars[k].c = t->str[k];
                }
            }
        }
    }
}

void MenuObjs_Alloc(void) {
    s32 i;
    MenuObj *m;

    MenuTexts_Alloc();
    for (i = 0; i < 33; i++) {
        m = gMenuObjs[i];
        if (m->nModels != 0 && m->modelStates == NULL) {
            gMenuObjs[i]->modelStates = Memory_Alloc(m->nModels * 0x34);
        }
    }
    MenuFields_AllocBuffers();
}

void Menu_FreeAll(void) {
    s32 i;
    s32 j;

    MenuTexts_Free();
    for (i = 0; i < 33; i++) {
        if (gMenuObjs[i]->nModels) {
            Memory_Free(gMenuObjs[i]->modelStates);
            gMenuObjs[i]->modelStates = NULL;
        }
    }
    for (i = 0; i < 33; i++) {
        for (j = 0; j < gMenuObjs[i]->nFields; j++) {
            if (gMenuObjs[i]->fields[j].buf != NULL) {
                Memory_Free(gMenuObjs[i]->fields[j].buf);
                gMenuObjs[i]->fields[j].buf = NULL;
            }
        }
    }
}

void TrackSfx_Init(s32 count, TrackSfxDef *defs) {
    gTrackSfxCount = count;
    if (count != 0) {
        gTrackSfxDefs = defs;
        gTrackSfxHandles = (u8 *)Memory_Alloc(count * 2);
        memset(gTrackSfxHandles, 0, gTrackSfxCount * 2);
    }
}

void TrackSfx_Shutdown(void) {
    if (gTrackSfxCount != 0) {
        Memory_Free(gTrackSfxHandles);
        gTrackSfxHandles = NULL;
        gTrackSfxDefs = NULL;
        gTrackSfxCount = 0;
    }
}

void TrackSfx_Trigger(s32 i) {
    TrackSfxDef *e = &gTrackSfxDefs[i];
    u8 *s = gTrackSfxHandles + i * 2;
    Vec3f pos;
    u16 f = e->flags;

    if (f & 1) {
        return;
    }
    if (f & 2) {
        AnimTrack_SeekKey(e->animA, e->seekKey, i);
        AnimTrack_GetPos(e->animA, &pos);
        if (e->flags & 0x28) {
            RaceSfx_Play(pos, e->sfxA, e->volA, 0);
        } else if (e->flags & 0x10) {
            s[0] = RaceSfx_Play(pos, e->sfxA, e->volA, 1);
        }
        if (e->flags & 4) {
            AnimTrack_SeekKey(e->animB, e->seekKey, i);
            AnimTrack_GetPos(e->animB, &pos);
            if (e->flags & 0x28) {
                RaceSfx_Play(pos, e->sfxB, e->volB, 0);
            } else if (e->flags & 0x10) {
                s[1] = RaceSfx_Play(pos, e->sfxB, e->volB, 1);
            }
        }
    }
}

void TrackSfx_Stop(s32 i) {
    TrackSfxDef *e = &gTrackSfxDefs[i];
    u8 *s = gTrackSfxHandles + i * 2;

    if (e->flags & 2) {
        if (e->flags & 0x10) {
            if (s[0] != 0xFF) {
                RaceSfx_Stop(s[0]);
            }
            if (e->flags & 4) {
                if (s[1] != 0xFF) {
                    RaceSfx_Stop(s[1]);
                }
            }
        }
    }
}

void TrackSfx_UpdatePos(s32 i) {
    Vec3f pos;
    TrackSfxDef *e = &gTrackSfxDefs[i];
    u8 *s = &gTrackSfxHandles[i * 2];

    if (e->flags & 2) {
        if (e->flags & 0x10) {
            if (s[0] != 0xFF) {
                AnimTrack_GetPos(e->animA, &pos);
                RaceSfx_SetPosition(s[0], pos);
            }
            if ((e->flags & 4) && s[1] != 0xFF) {
                AnimTrack_GetPos(e->animB, &pos);
                RaceSfx_SetPosition(s[1], pos);
            }
        }
    }
}

s32 Tuning_Load(void) {
    char buf[80];

    sprintf(buf, sTuningPrmName);
    if (sysFileGetSize(buf) == 0x100) {
        return sysFileLoad(buf, gTuning) == 0x100;
    }
    return 0;
}

s32 Fsm_Reset(Fsm *f) {
    f->cur = f->states[f->startState];
    f->end = f->states[f->endState];
    f->trigger = -1;
    f->phase = 0;
    f->next = NULL;
    return 0;
}

s32 Fsm_Trigger(Fsm *f, s32 id) {
    s32 i;

    if (f->trigger == -1) {
        for (i = 0; i < f->cur->nTrans; i++) {
            if (f->cur->trans[i].id == id) {
                f->trigger = id;
                break;
            }
        }
    }
    return 0;
}

s32 Fsm_Update(Fsm *f) {
    s32 i;

    if (f->phase == 3) {
        return 2;
    }
    switch (f->phase) {
    case 0:
        for (i = 0; i < f->cur->nEnter; i++) {
            f->cur->enter[i]();
        }
        f->phase = 1;
        break;
    case 1:
        for (i = 0; i < f->cur->nUpdate; i++) {
            f->cur->update[i]();
        }
        if (f->cur == f->end) {
            f->phase = 2;
            break;
        }
        if (f->trigger != -1) {
            for (i = 0; i < f->cur->nTrans; i++) {
                if (f->trigger == f->cur->trans[i].id) {
                    f->next = f->states[f->cur->trans[i].target];
                    f->phase = 2;
                    f->trigger = -1;
                    if (f->cur->nExit == 0) {
                        if (f->cur != f->end) {
                            f->cur = f->next;
                            if (f->cur->nEnter > 0) {
                                f->phase = 0;
                            } else {
                                f->phase = 1;
                            }
                        } else {
                            f->phase = 3;
                        }
                    }
                }
            }
        }
        break;
    case 2:
        for (i = 0; i < f->cur->nExit; i++) {
            f->cur->exit[i]();
        }
        if (f->cur != f->end) {
            f->cur = f->next;
            if (f->cur->nEnter > 0) {
                f->phase = 0;
            } else {
                f->phase = 1;
            }
        } else {
            f->phase = 3;
        }
        break;
    }
    return (f->phase == 3) * 2;
}
