#ifndef MENU_H
#define MENU_H

#include "common.h"
#include "math.h"

/* Menu per-character glyph slot (0x0A): current position, eased towards the target each frame. */
/* Screen position of a menu glyph. */
typedef struct {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
} MenuPos; /* size = 0x04 */

typedef struct {
    /* 0x00 */ u8 ch;
    /* 0x01 */ u8 pad01;
    /* 0x02 */ MenuPos pos;
    /* 0x06 */ MenuPos target;
} MenuChar; /* size = 0x0A */

/* How a menu item enters and leaves the screen (MenuText.slide, MenuSprite.slide). */
enum {
    MENU_SLIDE_NONE  = 0,
    MENU_SLIDE_LEFT  = 1, /* enters from / leaves to the left */
    MENU_SLIDE_RIGHT = 2  /* enters from / leaves to the right */
};

/* Static text entry inside a MenuObj (0x2C). */
typedef struct {
    /* 0x00 */ char text[0x18];
    /* 0x18 */ u8 nChars;
    /* 0x19 */ u8 pad19[3];
    /* 0x1C */ MenuChar *chars;
    /* 0x20 */ s16 x;
    /* 0x22 */ s16 y;
    /* 0x24 */ s16 z;
    /* 0x26 */ u8 slide;    /* MENU_SLIDE_* */
    /* 0x27 */ u8 centered; /* 0: x is the left edge; else x is the centre */
    /* 0x28 */ u8 sheet;
    /* 0x29 */ u8 r;
    /* 0x2A */ u8 g;
    /* 0x2B */ u8 b;
} MenuText; /* size = 0x2C */

/* Localized sprite/button text entry inside a MenuObj (0x18). */
typedef struct {
    /* 0x00 */ u16 langId;
    /* 0x02 */ u8 nChars;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ MenuChar *chars;
    /* 0x08 */ s16 x0;
    /* 0x0A */ s16 x1;
    /* 0x0C */ s16 y;
    /* 0x0E */ u8 pad0E[2];
    /* 0x10 */ u8 r;
    /* 0x11 */ u8 g;
    /* 0x12 */ u8 b;
    /* 0x13 */ u8 slide; /* MENU_SLIDE_*; buttons are left-aligned at x0 when MENU_SLIDE_LEFT */
    /* 0x14 */ u8 pad14[4];
} MenuSprite; /* size = 0x18 */

/* Editable input field entry inside a MenuObj (0x14). */
typedef struct {
    /* 0x00 */ u8 *buf;
    /* 0x04 */ s16 len;
    /* 0x06 */ s16 x0;
    /* 0x08 */ s16 x1;
    /* 0x0A */ s16 y;
    /* 0x0C */ u8 pad0C[2];
    /* 0x0E */ u8 r;
    /* 0x0F */ u8 g;
    /* 0x10 */ u8 b;
    /* 0x11 */ u8 cursor;
    /* 0x12 */ u8 pad12[2];
} MenuField; /* size = 0x14 */

/* 3D model definition entry inside a MenuObj (0x10). */
typedef struct {
    /* 0x00 */ char *name;
    /* 0x04 */ s16 x; /* menu coordinates (0..1000) */
    /* 0x06 */ s16 y;
    /* 0x08 */ s16 z;
    /* 0x0A */ u8 slide; /* MENU_SLIDE_*: only MENU_SLIDE_RIGHT moves the model */
    /* 0x0B */ u8 pad0B;
    /* 0x0C */ u16 scale;
    /* 0x0E */ u8 pad0E[2];
} MenuModelDef; /* size = 0x10 */

/* 3D model runtime state inside a MenuObj (0x34). */
typedef struct {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 targetX;
    /* 0x10 */ f32 targetY;
    /* 0x14 */ f32 targetZ;
    /* 0x18 */ Vec3f rot;
    /* 0x24 */ Vec3f targetRot;
    /* 0x30 */ s16 targetScale;
    /* 0x32 */ s16 scale;
} MenuModelState; /* size = 0x34 */

/* Garage description of one car: name and four info lines, loaded into gCarNames[41]. */
typedef struct {
    /* 0x00 */ char line[5][20];
} CarInfoText; /* size = 0x64 */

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
    /* 0x24 */ MenuModelDef *models;
    /* 0x28 */ MenuModelState *modelStates;
    /* 0x2C */ u8 hiR;
    /* 0x2D */ u8 hiG;
    /* 0x2E */ u8 hiB;
    /* 0x2F */ u8 pad2F;
} MenuObj;

/* Horizontal scrolling help ticker at the top of menu screens (0x18). */
typedef struct {
    /* 0x00 */ u16 langId;
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ s32 left;
    /* 0x08 */ s32 right;
    /* 0x0C */ s32 y;
    /* 0x10 */ s32 startX;
    /* 0x14 */ f32 x;
} MenuTicker; /* size = 0x18 */

/* Mapping from N64 controller button label to custom button-font glyph codes (0x14). */
typedef struct {
    /* 0x00 */ char *name;
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 pad05[3];
    /* 0x08 */ s32 glyphs[3];
} ButtonGlyphMap; /* size = 0x14 */

/* One line of a scrolling text (credits). */
typedef struct {
    /* 0x00 */ u8 dim; /* drawn grey instead of white */
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ char *str;
} MenuScrollLine; /* size = 0x08 */

/* Vertically scrolling text, centred between x0 and x1 and drawn between top and bottom. */
typedef struct {
    /* 0x00 */ MenuScrollLine *lines;
    /* 0x04 */ s32 x0;
    /* 0x08 */ s32 x1;
    /* 0x0C */ s32 top;
    /* 0x10 */ s32 bottom;
    /* 0x14 */ s32 start; /* y of the first line when it restarts */
    /* 0x18 */ f32 pos;   /* current y of the first line */
    /* 0x1C */ s32 count;
} MenuScroller; /* size = 0x20 */

/* Menu screen indices into gMenuObjs[33]. */
enum {
    MENU_OBJ_BOOT          = 0,
    MENU_OBJ_PAL_ERROR     = 1,
    MENU_OBJ_NO_CONTROLLER = 2,
    MENU_OBJ_PASSWORD      = 3,
    MENU_OBJ_PAK_DIALOG    = 4,
    MENU_OBJ_PAK_REPAIR    = 5,
    MENU_OBJ_LOGO          = 6,
    MENU_OBJ_SPLASH        = 7,
    MENU_OBJ_MAIN          = 8,
    MENU_OBJ_CHAMPIONSHIP  = 9,
    MENU_OBJ_CUP_QUIT      = 10,
    MENU_OBJ_CUP_RESULTS   = 11,
    MENU_OBJ_RACE_WIN      = 12,
    MENU_OBJ_RACE_LOSE     = 13,
    MENU_OBJ_GARAGE_P1     = 14,
    MENU_OBJ_GARAGE_P2     = 15,
    MENU_OBJ_OPTIONS       = 16,
    MENU_OBJ_CONTROLS_ACTIONS_P1 = 17, /* action names (and scroll arrows) */
    MENU_OBJ_CONTROLS_ACTIONS_P2 = 18,
    MENU_OBJ_CONTROLS_KEYS_P1    = 19, /* bound key glyphs */
    MENU_OBJ_CONTROLS_KEYS_P2    = 20,
    MENU_OBJ_CONTROLS_ERROR = 21,
    MENU_OBJ_CREDITS       = 22,
    MENU_OBJ_LOAD_P1       = 23,
    MENU_OBJ_LOAD_P2       = 24,
    MENU_OBJ_LOAD_CONFIRM  = 25,
    MENU_OBJ_LOAD_OPTIONS  = 26,
    MENU_OBJ_DELETE_CONFIRM = 27,
    MENU_OBJ_REGISTER_ERROR = 28,
    MENU_OBJ_REGISTER      = 29, /* name / password keyboard */
    MENU_OBJ_HIGH_SCORES   = 30,
    MENU_OBJ_UNLOCKS       = 32
};

/* Menu resource, layout, animation, input, and scroller helpers (save.c, menu_fsm.c, menu_input.c, lang.c). */
void Menu_LayoutAll(void);
void Menu_PrepareEnter(MenuObj *t);
void Menu_PrepareLeave(MenuObj *t);
void Menu_ResetAllPos(void);
void Menu_Animate(MenuObj *t, u8 i);
void Menu_LoadModels(MenuObj *menu);
void Menu_FreeModels(void);
void Menu_StartEnter(MenuObj *t);
void Menu_StartLeave(MenuObj *t);
void Menu_ResetTexts(MenuObj *t);
void Menu_LayoutTexts(MenuObj *t);
void Menu_ResetState(void);
void Menu_FreeFonts(void);
void Menu_Nop(MenuObj *a);
void Menu_FreeAll(void);
void Menu_Advance(void);
u8 Menu_HandlePad1(u16 mask);
u8 Menu_HandlePad2(u16 mask);
void Scroller_Reset(MenuScroller *s);
void Scroller_Draw(MenuScroller *s, u8 fast);

#endif
