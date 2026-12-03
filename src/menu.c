#include "common.h"
#include "input.h"
#include "pak.h"
#include "save.h"
#include "race.h"
#include "profile.h"
#include "lang.h"
#include "menu.h"

/* Key newly pressed on any of the four pads. */
#define INPUT_PRESSED_ANY_PAD(key) \
    (Input_PressedOnce(0, key) || Input_PressedOnce(1, key) || Input_PressedOnce(2, key) || \
     Input_PressedOnce(3, key))
#include "ultra64.h"
#include "math.h"
#include "include_asm.h"
/* TODO(match-debt): empty loop needed to match (scheduling barrier). Assumed to be a debug hook
 * compiled out in release builds; verify against a real cause when one turns up. */
#define DEBUG_NOP() do { } while (0)

extern void (*sysModelLoadAsync)(s32, char *, s32);
extern void (*sysCarInfoLoad)(char *, void *, void *);
extern void (*sysModelPostLoad)(void); /* Table_FillStubs no-op on N64 */
void HighScores_UpdateArrows(void);
extern void (*sysScreenSetBgAlpha)(s32);
extern u8 (*sysPakRepair)(u8);
extern s32 gNewCarsP1;
extern s32 gNewCarsP2;
extern s32 gNewCars2P1;
extern s32 gNewCars2P2;
extern s32 gNewTracksP1;
extern s32 gNewTracksP2;
extern u8 gNewCup;
extern s32 gTrackNames[][3];
extern void (*sysWorldLoad)(u8, s32);
s8 NameList_Add(void *);
extern u8 gProfileChoice;
extern void (*sysInputSaveBindings)(s32, s32);
u8 Cup_IsUnlocked(u8 i);
extern void (*sysScreenSetClearColor)(s32, s32, s32);
extern void (*sysScreenBeginFrame)(void);
extern void (*sysCameraSetPerspective)(f32, f32, f32, f32);
extern void (*sysAudioSetSfxVolume)(s32);
extern u8 (*sysIsPAL)(void);
extern u8 (*sysInputIsPad1Connected)(void);
extern void (*sysInputUpdate)(s32);
extern u8 (*sysInputBindKey)(s32, s32);
extern u8 (*sysGameEndRace)(void *);
extern u8 (*sysGameUpdate)(void);
extern void (*sysSfxPlay)(s32, s32, f32, f32);
extern Vec3f gMenuCarPos[];
s32 strcmp(const char *, const char *);
u32 SaveSlot_GetCount(u8);
extern u8 gChampProfileChoice;
void Controls_UpdateArrowsP1(void);
u8 Controls_HasConflict(void);
extern u8 gPasswordShowP1;
extern u8 gPasswordShowP2;
extern GameSave gDefaultSave;
extern Profile gDefaultProfileP1;
extern Profile gDefaultProfileP2;
void Save_InitDefault(void *);
void Menu_SetupCamera(void);
extern u8 gNameChangedP1;
extern u8 gNameChangedP2;
extern u32 gPasswordShowTime;
void Menu_LoadModels(MenuObj *);
s32 KeyRepeat_IsDue(u8 i);
s32 Pak_AnyChanged(void);
extern RaceResult gRaceResult;
extern s32 gCupTotalTimes[];
u8 Save_Probe(void);
void KeyRepeat_Accelerate(u8 i);
extern u8 gSaveLoaded;
extern u8 sBgCredits2Name[];
/* Garage stat bars of the selected car (from the car info file, bytes 0x110-0x113). */
typedef struct {
    u8 red;    /* red bar, 0-255 */
    u8 green;  /* green bar */
    u8 blue;   /* blue bar */
    s8 level;  /* class bar 0-3, or -1 for a locked car */
} GarageStats;
extern char sPakDamagedStr[];
extern char sPakAttemptRepairStr[];
extern char sPakDataLostStr[];
extern u8 gMainMenuRepeatP1;
s32 *Cheat_GetBufferP1(void);
void Cheat_ClearP1(void);
void MainMenu_InputP1(s32 id);
extern u8 gMainMenuRepeatP2;
s32 *Cheat_GetBufferP2(void);
void Cheat_ClearP2(void);
s32 Config_CheckCheatCode(char *code, void *cfg);
void MainMenu_InputP2(s32);
extern char sRegisterCursorName[];
void Register_PlaceCursor(s32 x, s32 y);
extern u8 gLoadGameTicker;
s32 Save_CreateOnPak(u32 i);
void Menu_Advance(void);
extern u8 gKeyboardCharset[];
extern u8 gRegisterTicker;
extern char *gControlsArrowNames[];
void Controls_PlaceArrow(u8 which, u8 name, s32 x, s32 y, u8 val);
extern char sLangEnglishName[];
extern char sCarNamesEnglishName[];
u8 Lang_Load(void *);
u8 CarNames_Load(void *);
extern char *gCupNames[3];
extern char *gGameModeNames[5];
extern char *gControlActionNames[13];
extern ButtonGlyphMap gButtonGlyphMap[18];
void Menu_DrawModel(u8, f32, f32, f32, f32, f32, f32, f32);
void Menu_InitViewMtx(f32 (*m)[4]);
extern void (*sysCameraApply)(f32 (*)[4]);
extern u8 gGarageKeyHeldP2;
extern u8 gGarageKeyHeldP1;
void HighScores_PickRandom(void);
extern u8 sMenuEmptyStr[];
void MenuList_Reset(MenuObj *m);
s32 Car_IsUnlocked(u8 i, Profile *p);
extern void (*sysWorldDraw)(u8);
extern void (*sysFontLoad)(s32, void *);
extern u8 sButtonsFontName;
void Music_PlaySong(void);
extern s32 (*sysScreenEndFrame)();
s32 Menu_EndFrame();
s32 Menu_LoadBg(void *a);
extern RaceSetup gRaceSetup;
extern u8 gCarFree[];
extern s32 gWorldNames[];
extern u8 gTrackLaps[][3];
extern s32 sTwinmillCarName[];
extern s32 sTwinmill2CarName[];
extern u8 sSecretCupWorldFmt;
extern u8 sTwinmillCupWorldName;
extern s32 (*sysGameStartRace)(void *);
void *memcpy(void *, const void *, size_t);
extern s32 (*sysFontGetCharWidth)(s32, u8);
s8 Font_GetKerning(s32, u8, u8);
s32 SaveSlot_Add(u32 i, Profile *src);
extern char sArrowDownName[];
s32 *Jukebox_GetArtist(s32);
s32 *Jukebox_GetTitle(s32);
void Options_UpdateSongTexts(void);
extern char sMenuFmtStrColon[];
extern char sBgMainMenuName[];
extern MenuTicker gMainMenuTicker;
u8 Save_ReadAll(void);
void *Save_GetActiveProfile(void);
s32 SaveSlot_FindPlayer(s32);
extern char sPakRepairFailedStr[];
extern char sPakRepairOkStr[];
extern char sPakNoteTitleStr[];
extern char sPakNoteCorruptStr[];
extern char sPakIncompleteSaveStr[];
extern char sPakDontUseStr[];
extern char sMenuBlankStr[];
extern char sPakContNoSaveStr[];
extern char sPakDamagedTitleStr[];
extern char sPakUnsupportedStr[];
extern char sMenuFmtStrIntColon[];
extern char sPakNoteMissingStr[];
extern char sPakCreateFailedStr[];
extern u8 sCtrlErrorLine1;
extern u8 sCtrlErrorLine2Fmt;
extern u8 sCtrlErrorLine3Fmt;
extern u8 sCtrlErrorLine4;
extern u8 gConflictActionA;
extern u8 gConflictActionB;
extern char *gHighScoresArrowNames[];
void HighScores_PlaceArrow(s32 i, s32 x, s32 y, s32 c);
extern char *gChampArrowNames[];
void Championship_PlaceArrow(s32 i, s32 x, s32 y, s32 c);
extern char *gMainMenuArrowNames[];
void MainMenu_PlaceArrow(s32 i, s32 x, s32 y, s32 c);
extern char sMenuFmtStr[];
extern char sMenuFmtStrStr[];
extern char sCupQuitLine1[];
extern char sCupQuitLine2[];
extern s32 sPasswordBlankStr;
extern char sBgChampionshipName[];
extern MenuTicker gChampTicker;
extern GarageStats gGarageStatsP2;
extern char sRaceLoseLine1[];
extern char sRaceLoseLine2Fmt[];
extern char sRaceLoseLine3[];
void Menu_SetText(MenuObj *m, u8 idx, void *str, s32 x, s32 y, s32 z, s32 align, s32 style, u8 sheet, u8 r, u8 g, u8 b);
extern GarageStats gGarageStatsP1;
extern u8 sBgControlsName;
extern MenuTicker gControlsTicker;
extern void (*sysInputLoadBindings)(s32, s32);
extern void (*sysAudioSetMusicVolume)(s32);
extern void (*sysAudioSetVoiceVolume)(s32);
extern void (*sysMenuExitHook)(void);
extern void (*sysScreenFreeBg)(void);
void MenuFont_FreeAll(void);
void Menu_FreeAll(void);
extern u32 gMenuDeltaSecondsTime[];
u8 Input_PressedOnce(u8 i, s32 k);
extern void (*sysAudioSetAmbientVolume)(s32);
void MenuFont_LoadAll(void);
void MenuObjs_Alloc(void);
GameSave *Save_GetProfile(s32);
void Records_SaveRaceResult(void *);
void Track_SelectPrev(void);
extern u8 gPasswordP1;
extern u8 gPasswordP2;
s32 Password_Apply(void *, Profile *);
void Password_Get(s32, s32 *);
void Track_SelectNext(void);
extern char sMenuFmtStrInt[];
void Profile_InitDefault(void *arg0, s32 arg1);
void Controls_UpdateArrowsP2(void);
extern u8 gGarageInfoPageP1;
extern u8 gGarageInfoPageP2;
extern u8 gPakErrorPort;
extern u8 gRegisterTextLen;
extern u8 gCupWon;
extern s8 gCupTracks[][6];
void Garage_SetCarTextsP1(void);
void Garage_SetCarTextsP2(void);
extern Vec3f gCarPreviewOffsetP2;
extern u8 gCarModelReadyP2;
void Menu_ResetTicker(MenuTicker *o);
extern u8 gMainMenuInputFlip;
s32 Menu_IsKeyHeld(s32, s32);
extern u8 gChampRepeatP1;
extern u8 gCarModelReadyP1;
extern void (*sysFontDrawChar)(s32, s32, s32, s32, s32);
extern void (*sysDraw2DSetColor)(s32, s32, s32);
extern void Fsm_Trigger(void *, s32);
extern GameSave *gActiveSave;
void MenuCar_Draw(u8 id, Vec3f off);
void MenuGlobe_Draw(s8);
void Menu_Draw(MenuObj *m, s8 selText, s8 selButton, s32 arg3, s8 selItem, s32 arg5, s32 arg6, u8 noText);
extern Vec3f gCarPreviewOffsetP1;
extern u8 (*sysModelPollLoad)();
extern u8 gRegisterKeyAboveDone;
extern u8 sPasswordCharsetName;
extern s16 gRegisterKeyX[];
extern s16 gRegisterKeyY[];
extern u8 gRegisterKey;
void MenuCar_Show(u8 i);
u8 Keyboard_LoadCharset(s32);
extern u8 sNameCharsetName;
extern u8 gRegisterKeyCount;
extern s8 gRegisterMaxLen;
extern s32 gRegisterMode;
extern u8 gRegisterBackKey;
extern s8 gRegisterSpaceKey;
extern s8 gRegisterDoneKey;
extern s8 gRenamePending;
extern void *gRenameRecord;
void * SaveSlot_Get(u32, u32);
extern s32 gSelectedProfileIdP1;
extern s32 gSelectedProfileIdP2;
extern u8 gKeyboardText;
extern u8 gControlsInputFlip;
extern s8 gControlsRemapP2;
extern s8 gControlsRemapP1;
void Scroller_Reset(MenuScroller *);
extern MenuScroller gCreditsScroller1;
extern MenuScroller gCreditsScroller2;
extern s8 gCreditsPage;
extern u8 gCreditsTicker;
extern u8 sBgCreditsName;
extern u8 gMusicMode;
extern u8 gMenuMusicTrack;
extern u8 gGarageInputFlip;
extern u8 sBgGarageName;
extern s8 gKeyRepeatCountP2;
extern s8 gGarageDirtyP2;
void MenuCar_MoveTo(s32 i, s32 x, s32 y, s32 z);
extern u8 sBgGarage1Name;
extern u8 gKeyRepeatCountP1;
extern s8 gGarageDirtyP1;
extern u8 gGarageReadyP1;
extern u8 gGarageReadyP2;
extern u8 gMainMenuSel;
extern u32 gKeyRepeatTime[2];
void Menu_StartDim(void);
void Menu_StartFadeOut(void);
void Menu_StartFadeIn(void);
s32 Tuning_Load(void);
extern s8 gMenuMusicStarted;
s32 Music_GetSongTrack(u32);
extern s8 gMenuSong;
extern u8 gMenuFsm;
extern char *gCarModelNames[];
extern Vec3f gMenuGlobeTargetPos;
f32 MenuPos_ToWorldX(s32);
f32 MenuPos_ToWorldY(s32);
f32 MenuPos_ToWorldZ(s32);
extern f32 gMenuGlobeAngle;
extern Vec3f gMenuGlobePos;
void MenuGlobe_Hide(void);
extern f32 gMenuGlobeScale;
extern f32 gMenuGlobeTargetAngle;
extern f32 gMenuGlobeTargetScale;
extern u8 gMenuGlobeEaseAngle;
void MenuCar_Hide(u8 i);
/* Per-player car preview scale and rotation angle (current/target, radians). */
extern f32 gMenuCarScale[2];
extern f32 gMenuCarTargetScale[2];
extern f32 gMenuCarAngle[2];
extern f32 gMenuCarTargetAngle[2];
extern u8 gMenuCarEaseAngle[2];

extern s32 (*sysScreenLoadBg)(s32);
extern s8 gPakDialogSel;
s32 Menu_LayoutTexts(void *);
extern s32 (*audMusicStop)();
extern s8 gMusicFadeMode;
extern u32 gAttractStartTime;
extern s32 (*sysTimeGetMillis)();
s32 Menu_FreeModels();
extern s32 (*sysScreenAllocBg)();
s32 Lang_Free();
extern s32 (*sysMenuExit)();
s32 Menu_StartEnter(void *);
extern MenuObj *gMenuObjs[33];
s32 Menu_HandlePad1(s32);
extern char sBgLegalName[];
extern u8 gMenuFadeMode;
extern u8 gMenuFadeLevel;
extern u8 gMenuHideText;
extern char sBgEaLogoName[];
extern char sBgSfsLogoName[];
extern char sBgSplashName[];
extern s8 gSplashSeen;
extern s8 gSplashSfxPlayed;
s32 Menu_ResetTexts(void *);
extern u32 gKeyRepeatDelay[2];
extern s32 (*sysModelAllocBuffers)();
extern s32 (*sysModelFreeBuffers)();
extern s32 (*sysModelFree)(s32);
extern s32 (*sysModelPreFree)(); /* Table_FillStubs no-op on N64 */
s32 NameList_Find(void *);
s32 NameList_Remove(void *);
extern char sTrackPreviewWorldName[];
extern s32 (*sysWorldFree)(s32);
s32 Menu_Nop(void *);
extern s8 gInChampionship;
extern s8 gChampionshipSel;
s32 Menu_StartLeave(void *);
extern char sBgCupResultsName[];
extern char sBgRaceWinName[];
extern u32 gRaceEndShowTime;
extern char sBgRaceLoseName[];
extern s8 gCupQuitChoice;
extern s32 gGarageInfoTimeP1;
extern s32 gGarageInfoTimeP2;
extern u8 gGarageCarP1;
extern Profile *gProfileP1;
extern u8 gNumPlayers;
extern u8 gGarageCarP2;
extern Profile *gProfileP2;
extern s32 gOptionsTicker;
extern s32 sBgOptionsName;
extern u8 gOptionsSel;
extern s32 (*sysFontFree)(s32);
extern u8 gControlsTopP1;
extern u8 gControlsBottomP1;
extern u8 gControlsCursorP1;
extern u8 gControlsTopP2;
extern u8 gControlsBottomP2;
extern u8 gControlsCursorP2;
extern s32 (*sysInputResetLayout)(s32);
s32 Menu_HandlePad2(s32);
s32 Pak_GetStatus(u8);
extern u8 gLoadPakP1;
extern u8 gLoadSlotP1;
extern u8 gLoadPakP2;
extern u8 gLoadSlotP2;
extern s8 gLoadConfirmSel;
extern s8 gLoadOptionsOpen;
extern s8 gDeleteConfirmOpen;
extern s8 gLoadConfirmOpen;
extern u8 gLoadOptionsSel;
extern u8 gLoadPlayer;
extern u8 gDeleteConfirmSel;
s32 Save_Commit();
s32 SaveSlot_Delete(u8, s32);
extern u8 gHighScoresAutoCycle;
extern u8 gHighScoresCycleTicks;
extern u8 gHighScoresPage;
extern s32 sBgUnlocksName;
extern s8 gUnlockCarP1;
extern s8 gUnlockTrackP1;
extern s8 gUnlockCarP2;
extern s8 gUnlockTrackP2;
extern s8 gUnlockCup;
extern s32 sBgHelpFmt;
extern s32 gHelpStartTime;
extern s8 gHelpSfxPlayed;
extern s8 gHelpLeaving;
extern s32 (*sysRandRange)(s32);
s32 strcpy(s32 *, s32);
extern s32 gPlayer2Name;
extern s32 gPlayer1Name;

extern u32 gMenuDeltaTenthsTime[];
extern s32 (*sysTimeGetMillis)();

/* TODO (Bug potential): Discontinuity in delta time calculation. In Menu_DeltaSeconds, delta > 500 clamps to 0.5f (d / 1000.0f).
 * Here, if delta > 100, ret is set to 0.1f instead of 1.0f (delta / 100.0f), causing an abrupt 10x drop during lag spikes.
 * Clean version:
 *   ret = (delta > 100) ? 1.0f : (f32)delta / 100.0f;
 */
f32 Menu_DeltaTenths(u8 arg0) {
    u32 now;
    u32 delta;
    f32 ret;

    if (gMenuDeltaTenthsTime[arg0] == 0) {
        ret = 0.15f;
        gMenuDeltaTenthsTime[arg0] = sysTimeGetMillis();
    } else {
        now = sysTimeGetMillis();
        delta = now - gMenuDeltaTenthsTime[arg0];
        if (delta > 100) {
            ret = 0.1f;
        } else {
            ret = (f32)delta / 100.0f;
        }
        gMenuDeltaTenthsTime[arg0] = now;
    }
    return ret;
}


f32 Menu_DeltaSeconds(u8 i) {
    f32 r;
    u32 now;
    u32 d;

    if (gMenuDeltaSecondsTime[i] == 0) {
        r = 0.15f;
        gMenuDeltaSecondsTime[i] = sysTimeGetMillis();
    } else {
        now = sysTimeGetMillis();
        d = now - gMenuDeltaSecondsTime[i];
        if (d > 500) {
            r = 0.5f;
        } else {
            r = d / 1000.0f;
        }
        gMenuDeltaSecondsTime[i] = now;
    }
    return r;
}


void Menu_SubmitModel(s8 a) {
    if (a >= 0) {
        sysWorldDraw(a);
    }
}


s32 Menu_LoadBg(void *a) {
    return sysScreenLoadBg((s32)a);
}


void Menu_FreeBg(void) {
    sysScreenLoadBg(0);
}

/* Loads the 3x4 identity matrix and moves it back by the camera distance (866 units). */
void Menu_InitViewMtx(f32 (*m)[4]) {
    m[0][0] = m[0][1] = m[0][2] = m[0][3] = m[1][0] = m[1][1] = m[1][2] = m[1][3] = m[2][0] = m[2][1] = m[2][2] = m[2][3] = 0.0f;
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    m[0][3] += m[0][0] * 0.0f + m[0][1] * 0.0f + m[0][2] * -866.0f;
    m[1][3] += m[1][0] * 0.0f + m[1][1] * 0.0f + m[1][2] * -866.0f;
    m[2][3] += m[2][0] * 0.0f + m[2][1] * 0.0f + m[2][2] * -866.0f;
}

void Menu_SetupCamera(void) {
    sysScreenSetClearColor(0, 0, 0);
    sysScreenBeginFrame();
    sysCameraSetPerspective(CAM_NEAR, CAM_FAR, CAM_FOV_60DEG, CAM_ASPECT_4_3);
}


s32 Menu_EndFrame() {
    return sysScreenEndFrame();
}


void Menu_DrawChar(u8 arg0, u8 arg1, s32 arg2, s32 arg3, u8 arg4, u8 arg5, u8 arg6, u8 arg7) {
    s32 n = arg3 + 1;

    sysDraw2DSetColor(arg5, arg6, arg7);
    sysFontDrawChar(arg1, arg0, arg2, n, arg4);
}

/* Places an object: applies the pre-scale translation (shrunk with depth z), uniform scale and X/Y/Z
 * rotations to the current matrix, then submits it. */
void Menu_DrawModel(u8 id, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz, f32 scale) {
    f32 m[3][4];
    f32 k;

    Menu_InitViewMtx(m);
    k = (866.0f - z) / 866.0f;
    scale *= k;
    x *= k;
    y *= k;
    m[0][3] += m[0][0] * x + m[0][1] * y + m[0][2] * z;
    m[1][3] += m[1][0] * x + m[1][1] * y + m[1][2] * z;
    m[2][3] += m[2][0] * x + m[2][1] * y + m[2][2] * z;
    m[0][0] *= scale;
    m[0][1] *= scale;
    m[0][2] *= scale;
    m[1][0] *= scale;
    m[1][1] *= scale;
    m[1][2] *= scale;
    m[2][0] *= scale;
    m[2][1] *= scale;
    m[2][2] *= scale;

    {
        f32 c = cosf(rx);
        f32 s = sinf(rx);
        f32 a, b;

        a = m[0][1] * c + m[0][2] * s;
        b = m[0][2] * c - m[0][1] * s;
        m[0][1] = a;
        m[0][2] = b;
        a = m[1][1] * c + m[1][2] * s;
        b = m[1][2] * c - m[1][1] * s;
        m[1][1] = a;
        m[1][2] = b;
        a = m[2][1] * c + m[2][2] * s;
        b = m[2][2] * c - m[2][1] * s;
        m[2][1] = a;
        m[2][2] = b;
    }
    {
        f32 c = cosf(ry);
        f32 s = sinf(ry);
        f32 a, b;

        a = m[0][0] * c - m[0][2] * s;
        b = m[0][2] * c + m[0][0] * s;
        m[0][0] = a;
        m[0][2] = b;
        a = m[1][0] * c - m[1][2] * s;
        b = m[1][2] * c + m[1][0] * s;
        m[1][0] = a;
        m[1][2] = b;
        a = m[2][0] * c - m[2][2] * s;
        b = m[2][2] * c + m[2][0] * s;
        m[2][0] = a;
        m[2][2] = b;
    }
    {
        f32 c = cosf(rz);
        f32 s = sinf(rz);
        f32 a, b;

        a = m[0][0] * c + m[0][1] * s;
        b = m[0][1] * c - m[0][0] * s;
        m[0][0] = a;
        m[0][1] = b;
        a = m[1][0] * c + m[1][1] * s;
        b = m[1][1] * c - m[1][0] * s;
        m[1][0] = a;
        m[1][1] = b;
        a = m[2][0] * c + m[2][1] * s;
        b = m[2][1] * c - m[2][0] * s;
        m[2][0] = a;
        m[2][1] = b;
    }
    sysCameraApply(m);
    Menu_SubmitModel(id);
}

void Menu_DrawModels(MenuObj *o) {
    u8 i;
    s32 r;

    for (i = 0; i < o->nModels; i++) {
        r = NameList_Find(o->models[i].name);
        Menu_DrawModel(r, o->modelStates[i].pos.x, o->modelStates[i].pos.y, o->modelStates[i].pos.z,
                       o->modelStates[i].rot.x, o->modelStates[i].rot.y, o->modelStates[i].rot.z,
                       o->modelStates[i].scale / 100.0f);
    }
}

void Menu_DrawText(MenuText *t, u8 mode, u8 c) {
    u8 r = 0;
    u8 g = 0;
    u8 b = 0;
    s32 i;

    if (mode == 0) {
        r = t->r;
        g = t->g;
        b = t->b;
    }
    for (i = 0; i < t->nChars; i++) {
        MenuChar *e = &t->chars[i];

        if (mode != 0) {
            Menu_DrawChar(e->ch, t->sheet, e->pos.x, e->pos.y, mode, c, c, c);
        } else {
            Menu_DrawChar(e->ch, t->sheet, e->pos.x, e->pos.y, 0, r, g, b);
        }
    }
}

void Menu_DrawSprite(MenuSprite *t, u8 r, u8 g, u8 b) {
    s32 i;

    for (i = 0; i < t->nChars; i++) {
        MenuChar *e = (MenuChar *)((u8 *)t->chars + i * sizeof(MenuChar));

        Menu_DrawChar(e->ch, 1, e->pos.x, e->pos.y, 0, t->r, t->g, t->b);
    }
}


void Menu_DrawButton(MenuSprite *t, u8 r, s32 g, s32 b, u8 mode, s32 unused, u8 c) {
    s32 one = 1;
    s32 i;

    for (i = 0; i < t->nChars; i++) {
        MenuChar *e = &t->chars[i];

        if (mode != 0) {
            Menu_DrawChar(e->ch, one, e->pos.x, e->pos.y, mode, c, c, c);
        } else {
            Menu_DrawChar(e->ch, one, e->pos.x, e->pos.y, 0, r, g, b);
        }
    }
}


void Menu_DrawItem(MenuObj *m, u8 idx, u8 col) {
    MenuField *it;
    s32 i;
    s32 x;
    s32 y;

    it = &m->fields[idx];
    i = 0;
    y = it->y;
    x = (it->x0 + it->x1) / 2 - (it->len * 15) / 2;
    for (; i < it->len; i++, x += 15) {
        Menu_DrawChar(it->buf[i], 0, x, y, col, it->r, it->g, it->b);
    }
}

/* TODO (Clean version): [evaluated 2026-11-18: the angle is now CAM_FOV_130DEG. A PlayerCam
 * struct array cannot match: the data is laid out as five separate [2] arrays (struct of
 * arrays), so an array of structs would change every address.]
 * Unify per-player camera arrays into a struct and define angle constant:
 *   #define CAM_DEFAULT_FOV_RAD 2.2689264f // 130.0 degrees in radians (130 * M_PI / 180)
 *   typedef struct {
 *       f32 zoomCur; // D_800F60A0
 *       f32 zoomTgt; // D_800F60A8
 *       f32 fovCur;  // D_800F60B0
 *       f32 fovTgt;  // D_800F60B8
 *       u8  active;  // D_800F60C0
 *   } PlayerCam;
 */
void MenuCar_Init(u8 i) {
    gMenuCarEaseAngle[i] = 0;
    gMenuCarAngle[i] = CAM_FOV_130DEG;
    gMenuCarTargetAngle[i] = CAM_FOV_130DEG;
    gMenuCarScale[i] = 1.0f;
    gMenuCarTargetScale[i] = 1.0f;
}

s32 MenuCar_ResetAngle(u8 i) {
    gMenuCarTargetAngle[i] = CAM_FOV_130DEG;
    gMenuCarAngle[i] = CAM_FOV_130DEG;
    return 1;
}

void MenuCar_Show(u8 i) {
    if (i < 2) {
        gMenuCarScale[i] = 0.0f;
        gMenuCarEaseAngle[i] = 0;
        gMenuCarTargetScale[i] = 1.0f;
        gMenuCarTargetAngle[i] = CAM_FOV_130DEG;
    }
}

void MenuCar_Hide(u8 i) {
    if (i < 2) {
        gMenuCarTargetScale[i] = 0.0f;
        gMenuCarEaseAngle[i] = 0;
    }
}

void MenuCar_ScaleTo150(u8 i) {
    if (i < 2) {
        gMenuCarEaseAngle[i] = 0;
        gMenuCarTargetScale[i] = 1.5f;
    }
}

void MenuCar_ScaleTo100(u8 i) {
    if (i < 2) {
        gMenuCarEaseAngle[i] = 0;
        gMenuCarTargetScale[i] = 1.0f;
        gMenuCarTargetAngle[i] = CAM_FOV_130DEG;
    }
}

void MenuCar_ScaleTo175(u8 i) {
    if (i < 2) {
        gMenuCarEaseAngle[i] = 0;
        gMenuCarTargetScale[i] = 1.75f;
    }
}

void MenuCar_ScaleTo200(u8 i) {
    if (i < 2) {
        gMenuCarEaseAngle[i] = 0;
        gMenuCarTargetScale[i] = 2.0f;
    }
}

void MenuCar_SetPos(u8 i, s32 a, s32 b, s32 c) {
    if (i < 2) {
        gMenuCarPos[i].x = MenuPos_ToWorldX(a);
        gMenuCarPos[i].y = MenuPos_ToWorldY(b);
        gMenuCarPos[i].z = MenuPos_ToWorldZ(c);
    }
}


extern Vec3f gMenuCarTarget[];
void MenuCar_MoveTo(s32 arg0, s32 a, s32 b, s32 c) {
    u8 i = arg0;

    if (i < 2) {
        gMenuCarTarget[i].x = MenuPos_ToWorldX(a);
        gMenuCarTarget[i].y = MenuPos_ToWorldY(b);
        gMenuCarTarget[i].z = MenuPos_ToWorldZ(c);
    }
}

extern void (*sysModelRotateAllParts)(u8, f32);
extern void (*sysModelDrawWithLookAt)(u8);

void MenuCar_Draw(u8 id, Vec3f off) {
    Vec3f d;
    f32 m[3][4];
    f32 dt;

    Menu_InitViewMtx(m);
    if (id == 0) {
        dt = Menu_DeltaTenths(0);
    } else {
        dt = Menu_DeltaTenths(1);
    }
    if (gMenuCarEaseAngle[id] != 0) {
        f32 diff = gMenuCarTargetAngle[id] - gMenuCarAngle[id];
        gMenuCarAngle[id] += diff * dt;
    } else {
        {
            f32 ds;
            if (id == 0) {
                ds = Menu_DeltaSeconds(0);
            } else {
                ds = Menu_DeltaSeconds(1);
            }
            gMenuCarAngle[id] += ds * 1.256636f;
        }
        while (gMenuCarAngle[id] > 6.28318f) {
            gMenuCarAngle[id] -= 6.28318f;
        }
        sysModelRotateAllParts(id, gMenuCarAngle[id] * 4.0f);
    }
    {
        f32 diff = gMenuCarTargetScale[id] - gMenuCarScale[id];
        gMenuCarScale[id] += diff * dt;
    }
    if (gMenuCarTargetScale[id] == 0.0f && gMenuCarScale[id] < 1.0f / 3.0f) {
        gMenuCarScale[id] = 0.0f;
    }

    d.x = gMenuCarTarget[id].x - gMenuCarPos[id].x;
    d.y = gMenuCarTarget[id].y - gMenuCarPos[id].y;
    d.z = gMenuCarTarget[id].z - gMenuCarPos[id].z;
    d.x *= dt;
    d.y *= dt;
    d.z *= dt;
    gMenuCarPos[id].x += d.x;
    gMenuCarPos[id].y += d.y;
    gMenuCarPos[id].z += d.z;

    m[0][0] *= gMenuCarScale[id];
    m[0][1] *= gMenuCarScale[id];
    m[0][2] *= gMenuCarScale[id];
    m[1][0] *= gMenuCarScale[id];
    m[1][1] *= gMenuCarScale[id];
    m[1][2] *= gMenuCarScale[id];
    m[2][0] *= gMenuCarScale[id];
    m[2][1] *= gMenuCarScale[id];
    m[2][2] *= gMenuCarScale[id];

    m[0][3] += m[0][0] * gMenuCarPos[id].x + m[0][1] * gMenuCarPos[id].y + m[0][2] * gMenuCarPos[id].z;
    m[1][3] += m[1][0] * gMenuCarPos[id].x + m[1][1] * gMenuCarPos[id].y + m[1][2] * gMenuCarPos[id].z;
    m[2][3] += m[2][0] * gMenuCarPos[id].x + m[2][1] * gMenuCarPos[id].y + m[2][2] * gMenuCarPos[id].z;

    {
        f32 c = cosf(-1.3962624f);
        f32 s = sinf(-1.3962624f);
        f32 a, b;

        a = m[0][1] * c + m[0][2] * s;
        b = m[0][2] * c - m[0][1] * s;
        m[0][1] = a;
        m[0][2] = b;
        a = m[1][1] * c + m[1][2] * s;
        b = m[1][2] * c - m[1][1] * s;
        m[1][1] = a;
        m[1][2] = b;
        a = m[2][1] * c + m[2][2] * s;
        b = m[2][2] * c - m[2][1] * s;
        m[2][1] = a;
        m[2][2] = b;
    }
    {
        f32 c = cosf(gMenuCarAngle[id]);
        f32 s = sinf(gMenuCarAngle[id]);
        f32 a, b;

        a = m[0][0] * c + m[0][1] * s;
        b = m[0][1] * c - m[0][0] * s;
        m[0][0] = a;
        m[0][1] = b;
        a = m[1][0] * c + m[1][1] * s;
        b = m[1][1] * c - m[1][0] * s;
        m[1][0] = a;
        m[1][1] = b;
        a = m[2][0] * c + m[2][1] * s;
        b = m[2][1] * c - m[2][0] * s;
        m[2][0] = a;
        m[2][1] = b;
    }

    m[0][3] += m[0][0] * -off.x + m[0][1] * -off.y + m[0][2] * 0.0f;
    m[1][3] += m[1][0] * -off.x + m[1][1] * -off.y + m[1][2] * 0.0f;
    m[2][3] += m[2][0] * -off.x + m[2][1] * -off.y + m[2][2] * 0.0f;

    sysCameraApply(m);
    sysModelDrawWithLookAt(id);
}

void MenuGlobe_SpinLarge(void) {
    gMenuGlobeEaseAngle = 0;
    gMenuGlobeTargetScale = 0.75f;
}

void MenuGlobe_SpinSmall(void) {
    gMenuGlobeEaseAngle = 0;
    gMenuGlobeTargetScale = 0.5f;
    gMenuGlobeTargetAngle = 2.5307255f;
}

void MenuGlobe_Reset(void) {
    gMenuGlobeScale = 0.0f;
    gMenuGlobeEaseAngle = 0;
    gMenuGlobeTargetScale = 0.5f;
    gMenuGlobeTargetAngle = 2.5307255f;
}

void MenuGlobe_Hide(void) {
    gMenuGlobeTargetScale = 0.0f;
    gMenuGlobeEaseAngle = 0;
}

void MenuGlobe_SetPos(s32 arg0, s32 arg1, s32 arg2) {
    gMenuGlobePos.x = MenuPos_ToWorldX(arg0);
    gMenuGlobePos.y = MenuPos_ToWorldY(arg1);
    gMenuGlobePos.z = MenuPos_ToWorldZ(arg2);
}

void MenuGlobe_MoveTo(s32 arg0, s32 arg1, s32 arg2) {
    gMenuGlobeTargetPos.x = MenuPos_ToWorldX(arg0);
    gMenuGlobeTargetPos.y = MenuPos_ToWorldY(arg1);
    gMenuGlobeTargetPos.z = MenuPos_ToWorldZ(arg2);
}

extern char sMenuGlobeWorldName[];
/* Draws the rotating menu model ("world"): eases its angle, scale and position towards the targets set by
 * MenuGlobe_SpinLarge..MenuGlobe_MoveTo (or spins freely when no target angle is set), then submits it. */
void MenuGlobe_Draw(s8 unused) {
    f32 m[3][4];
    f32 k;
    Vec3f d;

    Menu_InitViewMtx(m);
    k = Menu_DeltaTenths(3);
    if (gMenuGlobeEaseAngle) {
        gMenuGlobeAngle += (gMenuGlobeTargetAngle - gMenuGlobeAngle) * k;
    } else {
        gMenuGlobeAngle += Menu_DeltaSeconds(3) * 1.256636f;
        while (gMenuGlobeAngle > 6.28318f) {
            gMenuGlobeAngle -= 6.28318f;
        }
    }
    gMenuGlobeScale += (gMenuGlobeTargetScale - gMenuGlobeScale) * k;
    if (gMenuGlobeTargetScale == 0.0f && gMenuGlobeScale < 0.33333334f) {
        gMenuGlobeScale = 0.0f;
    }
    d.x = gMenuGlobeTargetPos.x - gMenuGlobePos.x;
    d.y = gMenuGlobeTargetPos.y - gMenuGlobePos.y;
    d.z = gMenuGlobeTargetPos.z - gMenuGlobePos.z;
    d.x *= k;
    d.y *= k;
    d.z *= k;
    gMenuGlobePos.x += d.x;
    gMenuGlobePos.y += d.y;
    gMenuGlobePos.z += d.z;
    m[0][0] *= gMenuGlobeScale;
    m[0][1] *= gMenuGlobeScale;
    m[0][2] *= gMenuGlobeScale;
    m[1][0] *= gMenuGlobeScale;
    m[1][1] *= gMenuGlobeScale;
    m[1][2] *= gMenuGlobeScale;
    m[2][0] *= gMenuGlobeScale;
    m[2][1] *= gMenuGlobeScale;
    m[2][2] *= gMenuGlobeScale;
    m[0][3] += m[0][0] * gMenuGlobePos.x + m[0][1] * gMenuGlobePos.y + m[0][2] * gMenuGlobePos.z;
    m[1][3] += m[1][0] * gMenuGlobePos.x + m[1][1] * gMenuGlobePos.y + m[1][2] * gMenuGlobePos.z;
    m[2][3] += m[2][0] * gMenuGlobePos.x + m[2][1] * gMenuGlobePos.y + m[2][2] * gMenuGlobePos.z;
    {
        f32 c = cosf(-1.2217295f);
        f32 s = sinf(-1.2217295f);
        f32 a, b;

        a = m[0][1] * c + m[0][2] * s;
        b = m[0][2] * c - m[0][1] * s;
        m[0][1] = a;
        m[0][2] = b;
        a = m[1][1] * c + m[1][2] * s;
        b = m[1][2] * c - m[1][1] * s;
        m[1][1] = a;
        m[1][2] = b;
        a = m[2][1] * c + m[2][2] * s;
        b = m[2][2] * c - m[2][1] * s;
        m[2][1] = a;
        m[2][2] = b;
    }
    {
        f32 c = cosf(gMenuGlobeAngle);
        f32 s = sinf(gMenuGlobeAngle);
        f32 a, b;

        a = m[0][0] * c + m[0][1] * s;
        b = m[0][1] * c - m[0][0] * s;
        m[0][0] = a;
        m[0][1] = b;
        a = m[1][0] * c + m[1][1] * s;
        b = m[1][1] * c - m[1][0] * s;
        m[1][0] = a;
        m[1][1] = b;
        a = m[2][0] * c + m[2][1] * s;
        b = m[2][1] * c - m[2][0] * s;
        m[2][0] = a;
        m[2][1] = b;
    }
    sysCameraApply(m);
    sysWorldDraw(NameList_Find(sMenuGlobeWorldName));
}

extern u8 gMenuHighlight;
/* Draws a menu: its texts (selText highlighted), sprites, buttons (selButton highlighted) and
 * items (selItem highlighted), pulsing the highlight colour over time. */
void Menu_Draw(MenuObj *m, s8 selText, s8 selButton, s32 arg3, s8 selItem, s32 arg5, s32 arg6, u8 noText) {
    u32 i;

    gMenuHighlight += (s32)(Menu_DeltaSeconds(8) * 450.0f);
    if (noText == 0) {
        Menu_DrawModels(m);
        for (i = 0; i < m->nText; i++) {
            if (selText == (s8)i) {
                Menu_DrawText(&m->text[i], 1, gMenuHighlight);
            } else {
                Menu_DrawText(&m->text[i], 0, 0);
            }
        }
    }
    for (i = 0; i < m->nSprites; i++) {
        Menu_DrawSprite(&m->sprites[i], m->sprites[i].r, m->sprites[i].g, m->sprites[i].b);
    }
    for (i = 0; i < m->nButtons; i++) {
        if (selButton == (s8)i) {
            Menu_DrawButton(&m->buttons[i], m->hiR, m->hiG, m->hiB, 1, 1, gMenuHighlight);
        } else {
            Menu_DrawButton(&m->buttons[i], m->buttons[i].r, m->buttons[i].g, m->buttons[i].b, 0, 1, gMenuHighlight);
        }
    }
    for (i = 0; i < m->nFields; i++) {
        if ((s8)i == selItem) {
            Menu_DrawItem(m, i, 1);
        } else {
            Menu_DrawItem(m, i, 0);
        }
    }
}

void Menu_SetText(MenuObj *m, u8 idx, void *str, s32 x, s32 y, s32 z, s32 align, s32 style, u8 sheet, u8 r, u8 g, u8 b) {
    MenuText *item;
    char *dst;
    char *src;
    char *end;

    if (idx > (s32)(m->nText - 1)) {
        return;
    }

    item = &m->text[idx];
    if (str == NULL) {
        item->text[0] = sMenuEmptyStr[0];
    } else if (strlen(str) >= 25) {
        dst = item->text;
        src = str;
        end = item->text + 24;
        do {
            *dst++ = *src++;
        } while (dst < end);
    } else {
        strcpy(item->text, str);
    }

    item->x = x;
    item->y = y;
    item->z = z;
    item->r = r;
    item->g = g;
    item->b = b;
    item->slide = align;
    item->centered = style;
    item->sheet = sheet;
}

void MenuList_Reset(MenuObj *l) {
    u8 i;
    u8 *src;

    i = 0;
    if (l->nText != 0) {
        src = sMenuEmptyStr;
        do {
            l->text[i].text[0] = *src;
            l->text[i].nChars = 0;
            i++;
        } while (i < l->nText);
    }
}

void Menu_ResetTicker(MenuTicker *o) {
    o->x = o->startX;
}


void Menu_DrawTicker(MenuTicker *t) {
    u8 *s;
    s32 x;
    s32 n;

    s = (u8 *)gLangText[t->langId];
    x = t->x;
    n = 0;
    for (; *s != 0; s++) {
        if (t->left < x && x < t->right) {
            Menu_DrawChar(*s, 1, x, t->y, 1, 0xF0, 0xF0, 0xF0);
            n++;
        }
        if (s[1] != 0) {
            x += sysFontGetCharWidth(0, *s) + Font_GetKerning(0, *s, s[1]);
        } else {
            x += sysFontGetCharWidth(0, *s);
        }
    }
    if (n == 0 && t->x < t->left) {
        t->x = t->startX;
        return;
    }
    t->x -= Menu_DeltaSeconds(4) * 45.0f;
}

u8 Text_ButtonGlyphs(char *name, u8 *out) {
    u8 i;
    u8 j;

    for (i = 0; i < ARRAY_COUNT(gButtonGlyphMap); i++) {
        if (strcmp(name, gButtonGlyphMap[i].name) == 0) {
            for (j = 0; j < gButtonGlyphMap[i].count; j++) {
                out[j] = gButtonGlyphMap[i].glyphs[j];
            }
            out[j] = 0;
            return 1;
        }
    }
    sprintf((char *)out, sMenuFmtStr, name);
    return 0;
}

s32 CarModel_GetName(u32 arg0) {
    return (s32)gCarModelNames[arg0 & 0xFF];
}

s8 CarModel_FindByName(char *s) {
    u8 i;

    for (i = 0; i < 41; i++) {
        if (gCarModelNames[i] != NULL && strcmp(s, gCarModelNames[i]) == 0) {
            return i;
        }
    }
    return -1;
}


/* Fills a profile (Profile, profile.h) with the defaults for player i: name "Player <i+1>",
 * the initial car and track unlocks, the default key bindings and car 0x1D.
 * TODO (Clean version): [evaluated 2026-11-18: writing it through Profile fields lets gcc load
 * sysInputSaveBindings before the stores (struct stores cannot alias it), which changes the
 * ROM; the byte offsets stay. The proposed "magic" at 0x14 is really carUnlocks[0].] */
void Profile_InitDefault(void *arg0, s32 arg1) {
    u8 *o = arg0;
    s32 buf[4];
    u8 i = arg1;
    u8 j;

    sprintf((char *)buf, sMenuFmtStrInt, gLangText[LANG_PLAYER], i + 1);
    strcpy((s32 *)(o + 8), (s32)buf);
    *(u32 *)(o + 0x14) = 0xB48EE52E;
    *(s32 *)(o + 0x18) = 0x10B;
    *(s32 *)(o + 0x1C) = 0xE3F;
    sysInputResetLayout(i);
    sysInputSaveBindings((s32)(o + 0x40), i);
    o[0x20] = 0x1D;
    o[0x21] = 0;
    o[0x22] = 0;
    o[0x23] = 0;
    for (j = 0; j < 6; j++) {
        ((s32 *)(o + 0x24))[j] = 0;
    }
    *(s32 *)(o + 0x3C) = 0;
}


void Menu_UpdateFade(void);

extern u8 gTuning[];

/* Fills every record table with empty entries and sets the default options.
 * TODO(match-debt): the tables are addressed as g + offset + i * size; &g->raceRecords[i]
 * changes the address arithmetic. */
void Save_InitDefault(void *save) {
    GameSave *g = save;
    SaveRecord a;
    SaveRecord b;
    SaveRecord c;
    u8 i;
    u8 j;
    SaveRecTable *t;
    u8 opt;

    for (i = 0; i < 12; i++) {
        j = 0;
        t = (SaveRecTable *)(i * (s32)sizeof(SaveRecTable) + (s32)g + OFFSETOF(GameSave, raceRecords));
        for (; j < 5; j++) {
            strcpy((s32 *)a.name, (s32)gLangText[LANG_EMPTY]);
            a.value = 0;
            t->e[j] = a;
        }
        j = 0;
        t = (SaveRecTable *)(i * (s32)sizeof(SaveRecTable) + (s32)g + OFFSETOF(GameSave, lapRecords));
        for (; j < 5; j++) {
            strcpy((s32 *)b.name, (s32)gLangText[LANG_EMPTY]);
            b.value = 0;
            t->e[j] = b;
        }
    }
    for (i = 0; i < 3; i++) {
        j = 0;
        t = (SaveRecTable *)(i * (s32)sizeof(SaveRecTable) + (s32)g + OFFSETOF(GameSave, cupRecords));
        for (; j < 5; j++) {
            strcpy((s32 *)c.name, (s32)gLangText[LANG_EMPTY]);
            c.value = 0;
            t->e[j] = c;
        }
    }
    opt = gTuning[0x20];
    g->musicVolume = 0xFF;
    g->sfxVolume = 200;
    g->pad87F = 1;
    g->voiceVolume = 0xFF;
    g->flag874 = 0;
    g->gameMode = 2;
    g->option0 = opt;
}


void Boot_CheckSaveFound(void) {
    if (Save_Probe() != 0) {
        Fsm_Trigger(&gMenuFsm, 0x19);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x1A);
    }
}


void Save_CheckLoaded(void) {
    if (gSaveLoaded != 0) {
        Fsm_Trigger(&gMenuFsm, 0x2F);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x30);
    }
}


void Save_Load(void) {
    void (**fp)(s32, s32);

    Save_InitDefault(&gDefaultSave);
    Profile_InitDefault(&gDefaultProfileP1, 0);
    Profile_InitDefault(&gDefaultProfileP2, 1);
    if (Save_ReadAll() == 0) {
        Fsm_Trigger(&gMenuFsm, 0x23);
        return;
    }
    gActiveSave = Save_GetActiveProfile();
    gProfileP1 = (Profile *)SaveSlot_FindPlayer(0);
    gProfileP2 = (Profile *)SaveSlot_FindPlayer(1);
    if (gActiveSave == NULL) {
        gActiveSave = &gDefaultSave;
        gProfileP1 = &gDefaultProfileP1;
        gProfileP2 = &gDefaultProfileP2;
        Fsm_Trigger(&gMenuFsm, 0x23);
        return;
    }
    if (gProfileP1 == 0) {
        gProfileP1 = &gDefaultProfileP1;
    }
    if (gProfileP2 == 0) {
        gProfileP2 = &gDefaultProfileP2;
    }
    sysAudioSetSfxVolume(0xFF);
    fp = &sysInputLoadBindings;
    (*fp)((s32)gProfileP1->bindings, 0);
    (*fp)((s32)gProfileP2->bindings, 1);
    gSaveLoaded = 1;
    Fsm_Trigger(&gMenuFsm, 0x22);
}

/* TODO (Clean version): [evaluated 2026-11-18: done with INPUT_PRESSED_ANY_PAD and the KEY_*
 * constants of include/input.h. The sound ids were left as numbers: the same id goes with
 * different keys (e.g. 0x2F with KEY_A in PakCheck), so they are not per-key names.]
 */
void PakDialog_Input(void) {
    void (**fp)(s32);

    fp = &sysInputUpdate;
    (*fp)(0);
    (*fp)(1);
    (*fp)(2);
    (*fp)(3);
    if ((u8) gPakDialogSel == 4) {
        if (INPUT_PRESSED_ANY_PAD(KEY_DOWN)) {
            sysAudioSetAmbientVolume(0xFF);
            sysSfxPlay(0x2F, 1, 1.0f, 1.0f);
            Fsm_Trigger(&gMenuFsm, 8);
        }
    } else if (INPUT_PRESSED_ANY_PAD(KEY_UP)) {
        sysAudioSetAmbientVolume(0xFF);
        sysSfxPlay(0x2E, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 6);
    }
    if (INPUT_PRESSED_ANY_PAD(KEY_A)) {
        sysAudioSetAmbientVolume(0xFF);
        sysSfxPlay(0x32, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 2);
    }
}

void PakNotFound_Enter(void) {
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, gLangText[LANG_PAK_TITLE], 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, gLangText[LANG_PAK_NOT_FOUND], 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, gLangText[LANG_PAK_CONT_NO_SAVE_1], 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_PAK_CONT_NO_SAVE_2], 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_RETRY], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, gLangText[LANG_YES], 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakNoNote_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, sMenuFmtStrIntColon, gLangText[LANG_PAK_TITLE], gPakErrorPort);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, buf, 320, 150, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, gLangText[LANG_PAK_NOTE_TITLE], 320, 170, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, gLangText[LANG_PAK_NOT_FOUND], 320, 190, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_PAK_CREATE_NOTE], 320, 210, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_NO], 320, 250, 0, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, gLangText[LANG_YES], 320, 270, 0, 0, 1, 1, 127, 127, 127);
}


void PakNoSave_Enter(void) {
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, gLangText[LANG_PAK_WARN_NO_SAVE_1], 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, gLangText[LANG_PAK_WARN_NO_SAVE_2], 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, gLangText[LANG_PAK_CONT_NO_SAVE_1], 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_PAK_CONT_NO_SAVE_2], 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_NO], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, gLangText[LANG_YES], 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakDamaged_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, sMenuFmtStrIntColon, gLangText[LANG_PAK_TITLE], gPakErrorPort);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, buf, 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, sPakDamagedStr, 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, sMenuBlankStr, 320, 230, 0, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_RETRY], 320, 210, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, sPakAttemptRepairStr, 320, 230, 0, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_REPAIR], 0, sPakDataLostStr, 320, 250, 0, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, sPakContNoSaveStr, 320, 270, 1, 0, 1, 1, 127, 127, 127);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_PAK_REPAIR]);
}

void PakUnsupported_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, sMenuFmtStrIntColon, gLangText[LANG_PAK_TITLE], gPakErrorPort);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, buf, 320, 150, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, sPakDamagedTitleStr, 320, 170, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, sPakUnsupportedStr, 320, 190, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, sMenuBlankStr, 320, 210, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_RETRY], 320, 250, 0, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, sPakContNoSaveStr, 320, 270, 0, 0, 1, 1, 127, 127, 127);
}


void PakRepair_Draw(void) {
    s32 none;

    Menu_SetupCamera();
    Menu_UpdateFade();
    none = -1;
    Menu_Draw(gMenuObjs[MENU_OBJ_PAK_DIALOG], gPakDialogSel, -1, -1, none, none, none, 0);
    if ((u8)gPakDialogSel == 4) {
        Menu_Draw(gMenuObjs[MENU_OBJ_PAK_REPAIR], 0, -1, -1, none, none, none, 0);
    } else {
        Menu_Draw(gMenuObjs[MENU_OBJ_PAK_REPAIR], -1, -1, -1, none, none, none, 0);
    }
    Menu_EndFrame();
}

void PakRepair_Input(void) {
    void (**fp)(s32);

    fp = &sysInputUpdate;
    (*fp)(0);
    (*fp)(1);
    (*fp)(2);
    (*fp)(3);
    if (INPUT_PRESSED_ANY_PAD(KEY_A)) {
        sysAudioSetAmbientVolume(0xFF);
        sysSfxPlay(0x32, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 2);
    }
    if ((u8) gPakDialogSel < 5 && (INPUT_PRESSED_ANY_PAD(KEY_DOWN))) {
        sysAudioSetAmbientVolume(0xFF);
        sysSfxPlay(0x2F, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 8);
    }
    if ((u8) gPakDialogSel >= 4 && (INPUT_PRESSED_ANY_PAD(KEY_UP))) {
        sysAudioSetAmbientVolume(0xFF);
        sysSfxPlay(0x2E, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 6);
    }
}

void PakDialog_MoveUp(void) {
    if ((u8)gPakDialogSel >= 4) {
        gPakDialogSel = (u8)gPakDialogSel - 1;
    }
}


void PakDialog_MoveDown(void) {
    if ((u8)gPakDialogSel < 5) {
        gPakDialogSel = (u8)gPakDialogSel + 1;
    }
}


void PakDialog_Resolve3(void) {
    switch ((u8)gPakDialogSel) {
        case 4:
            Fsm_Trigger(&gMenuFsm, 0x26);
            break;
        case 5:
            Fsm_Trigger(&gMenuFsm, 0x28);
            break;
        case 3:
        default:
            Fsm_Trigger(&gMenuFsm, 0x27);
            break;
    }
}


void PakFull_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, sMenuFmtStrInt, gLangText[LANG_PAK_TITLE], gPakErrorPort);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, buf, 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, gLangText[LANG_PAK_FULL_1], 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, gLangText[LANG_PAK_FULL_2], 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_PAK_FULL_3], 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_YES], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, gLangText[LANG_RETRY], 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakCreateFailed_Enter(void) {
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, gLangText[LANG_PAK_TITLE], 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, sPakCreateFailedStr, 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, gLangText[LANG_PAK_CONT_NO_SAVE_1], 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_PAK_CONT_NO_SAVE_2], 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_YES], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, gLangText[LANG_RETRY], 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakNoteCorrupt_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, sMenuFmtStrInt, gLangText[LANG_PAK_TITLE], gPakErrorPort);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, buf, 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, sPakNoteTitleStr, 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, sPakNoteCorruptStr, 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, sPakIncompleteSaveStr, 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_RETRY], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, sPakDontUseStr, 320, 270, 1, 0, 1, 1, 127, 127, 127);
}




void PakOtherError_Enter(void) {
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, gLangText[LANG_PAK_OTHER_ERR_1], 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, gLangText[LANG_PAK_OTHER_ERR_2], 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, gLangText[LANG_PAK_CONT_NO_SAVE_1], 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_PAK_CONT_NO_SAVE_2], 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_RETRY], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, gLangText[LANG_YES], 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakChanged_Enter(void) {
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, gLangText[LANG_PAK_CHANGED_1], 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, gLangText[LANG_PAK_CHANGED_2], 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, gLangText[LANG_PAK_CONT_NO_SAVE_1], 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_PAK_CONT_NO_SAVE_2], 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_RETRY], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, gLangText[LANG_PAK_DONT_SAVE], 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakNoteMissing_Enter(void) {
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, gLangText[LANG_PAK_TITLE], 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, sPakNoteMissingStr, 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, gLangText[LANG_PAK_CONT_NO_SAVE_1], 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, gLangText[LANG_PAK_CONT_NO_SAVE_2], 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_RETRY], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, gLangText[LANG_YES], 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakRepairOk_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, sMenuFmtStrInt, gLangText[LANG_PAK_TITLE], gPakErrorPort);
    gPakDialogSel = 4;
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, sMenuBlankStr, 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, buf, 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, sPakRepairOkStr, 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, sMenuBlankStr, 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_CONTINUE], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, sMenuBlankStr, 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakRepairFailed_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, sMenuFmtStrInt, gLangText[LANG_PAK_TITLE], gPakErrorPort);
    gPakDialogSel = 4;
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 0, sMenuBlankStr, 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 1, buf, 320, 180, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 2, sPakRepairFailedStr, 320, 200, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 3, sMenuBlankStr, 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 4, gLangText[LANG_CONTINUE], 320, 250, 1, 0, 1, 1, 127, 127, 127);
    Menu_SetText(gMenuObjs[MENU_OBJ_PAK_DIALOG], 5, sMenuBlankStr, 320, 270, 1, 0, 1, 1, 127, 127, 127);
}


void PakDialog_RepairDamaged(void) {
    u8 i;

    for (i = 0; i < 4; i++) {
        if (Pak_GetStatus(i) == PAK_STATUS_DAMAGED) {
            if (sysPakRepair(i) != 0) {
                Fsm_Trigger(&gMenuFsm, 0x29);
            } else {
                Fsm_Trigger(&gMenuFsm, 0x2A);
            }
            return;
        }
    }
    Fsm_Trigger(&gMenuFsm, 0x11);
}


void PakRepairResult_Input(void) {
    void (**fp)(s32) = &sysInputUpdate;

    (*fp)(0);
    (*fp)(1);
    (*fp)(2);
    (*fp)(3);
    if (INPUT_PRESSED_ANY_PAD(KEY_A)) {
        sysAudioSetAmbientVolume(0xFF);
        sysSfxPlay(0x2F, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 2);
    }
}


/* TODO (Clean version): [evaluated 2026-11-18: statuses are now PAK_STATUS_* (include/pak.h).
 * A priority table would add .rodata and a nested loop, so the six scans stay for matching.]
 * Simplify 6 consecutive 4-iteration loops with a prioritized table lookup:
 *   static const struct { u8 status; u8 targetMenuState; } sStatusPriority[] = {
 *       { 4, 0x1F }, { 9, 0x20 }, { 3, 0x1E }, { 8, 0x25 }, { 2, 0x1D }, { 7, 0x24 }
 *   };
 * Also replace magic status integers with an enum (e.g., CONTROLLER_STATUS_REMOVED, MEMCARD_STATUS_CORRUPT).
 */
void Pak_DispatchStatus(void) {
    s32 st[4];
    s32 i;
    s32 found;
    s32 first;

    first = 0xFF;
    found = 0;
    for (i = 0; (u8) i < 4; i++) {
        st[(u8) i] = Pak_GetStatus(i);
        if (!(u8) found && st[(u8) i] != PAK_STATUS_NONE) {
            first = i;
            found = 1;
        }
    }
    if ((u8) first == 0xFF) {
        Fsm_Trigger(&gMenuFsm, 0x1C);
        return;
    }
    for (i = 0; (u8) i < 4; i++) {
        if (st[(u8) i] == PAK_STATUS_DAMAGED) {
            gPakErrorPort = i + 1;
            Fsm_Trigger(&gMenuFsm, 0x1f);
            return;
        }
    }
    for (i = 0; (u8) i < 4; i++) {
        if (st[(u8) i] == PAK_STATUS_RUMBLE) {
            gPakErrorPort = i + 1;
            Fsm_Trigger(&gMenuFsm, 0x20);
            return;
        }
    }
    for (i = 0; (u8) i < 4; i++) {
        if (st[(u8) i] == PAK_STATUS_NO_FILE) {
            gPakErrorPort = i + 1;
            Fsm_Trigger(&gMenuFsm, 0x1e);
            return;
        }
    }
    for (i = 0; (u8) i < 4; i++) {
        if (st[(u8) i] == PAK_STATUS_UNK8) {
            gPakErrorPort = i + 1;
            Fsm_Trigger(&gMenuFsm, 0x25);
            return;
        }
    }
    for (i = 0; (u8) i < 4; i++) {
        if (st[(u8) i] == PAK_STATUS_CHANGED) {
            gPakErrorPort = i + 1;
            Fsm_Trigger(&gMenuFsm, 0x1d);
            return;
        }
    }
    for (i = 0; (u8) i < 4; i++) {
        if (st[(u8) i] == PAK_STATUS_FULL) {
            gPakErrorPort = i + 1;
            Fsm_Trigger(&gMenuFsm, 0x24);
            return;
        }
    }
    Fsm_Trigger(&gMenuFsm, 0x21);
}

void PakCheck_Enter(void) {
    gPakDialogSel = 4;
    Menu_LoadBg(0);
    Menu_StartDim();
    Menu_StartEnter(gMenuObjs[MENU_OBJ_PAK_DIALOG]);
}

void PakDialog_SelectNone(void) {
    gPakDialogSel = 3;
}

void PakDialog_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_PAK_DIALOG]);
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_PAK_REPAIR]);
}

void PakDialog_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_PAK_DIALOG], gPakDialogSel, -1, -1, -1, -1, -1, 0);
    Menu_EndFrame();
}

void PakDialog_SelectTop(void) {
    gPakDialogSel = 4;
}

void PakDialog_SelectBottom(void) {
    gPakDialogSel = 5;
}

void Save_CreateNew(void) {
    Profile buf;
    u8 found;
    u8 slot;
    u8 i;
    void *p;

    found = 0;
    slot = 0;
    for (i = 0; i < 4; i++) {
        if (Pak_GetStatus(i) == 3) {
            found = Save_CreateOnPak(i);
            slot = i;
            break;
        }
    }
    if (!found) {
        Fsm_Trigger(&gMenuFsm, 0x2B);
        return;
    }
    Save_ReadAll();
    gActiveSave = Save_GetProfile(slot);
    Save_InitDefault(gActiveSave);
    Profile_InitDefault(&buf, 0);
    SaveSlot_Add(slot, &buf);
    Profile_InitDefault(&buf, 1);
    SaveSlot_Add(slot, &buf);
    gProfileP1 = SaveSlot_Get(slot, 0);
    p = SaveSlot_Get(slot, 1);
    gActiveSave->playerIds[0] = gProfileP1->id;
    gProfileP2 = p;
    gActiveSave->playerIds[1] = ((s32 *)p)[1];
    Save_Commit();
    gSaveLoaded = 1;
    Menu_Advance();
}

void Pak_DispatchCreateError(void) {
    u8 found = 0xFF;
    u8 i;

    for (i = 0; i < 4; i++) {
        if (Pak_GetStatus(i) != 0 && Pak_GetStatus(i) != 1) {
            found = i;
            break;
        }
    }
    gPakErrorPort = found + 1;
    if (found != 0xFF && Pak_GetStatus(i) == 7) {
        Fsm_Trigger(&gMenuFsm, 0x24);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x2C);
    }
}

void Save_NewGame(void) {
    gSaveLoaded = 0;
    gActiveSave = &gDefaultSave;
    Save_InitDefault(&gDefaultSave);
    gProfileP1 = &gDefaultProfileP1;
    Profile_InitDefault(&gDefaultProfileP1, 0);
    gProfileP2 = &gDefaultProfileP2;
    Profile_InitDefault(&gDefaultProfileP2, 1);
    sysAudioSetSfxVolume(0xFF);
}


void Save_CommitLoaded(void) {
    s32 x;

    gSaveLoaded = 0;
    gDefaultSave = *gActiveSave;
    gDefaultProfileP1 = *gProfileP1;
    gDefaultProfileP2 = *gProfileP2;
    x = sPasswordBlankStr;
    gActiveSave = &gDefaultSave;
    gProfileP1 = &gDefaultProfileP1;
    gProfileP2 = &gDefaultProfileP2;
    *(s32 *)&gPasswordP1 = x;
    if (gNumPlayers == 2) {
        *(s32 *)&gPasswordP2 = x;
    }
}

void PakDialog_Resolve(void) {
    if ((*(u8 *)&gPakDialogSel) == 4) {
        Fsm_Trigger(&gMenuFsm, 0x27);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x26);
    }
}


void Save_ApplyProfiles(void) {
    if (gProfileP1->carUnlocks[0] == 0) {
        Profile_InitDefault(gProfileP1, 0);
    }
    if (gProfileP2->carUnlocks[0] == 0) {
        Profile_InitDefault(gProfileP2, 1);
    }
    if ((u8)Save_Commit() != 0) {
    if (gProfileP1->id == 0) {
        Fsm_Trigger(&gMenuFsm, 0x31);
    } else {
        Password_Get((s32)gProfileP1, (s32 *)&gPasswordP1);
    }
    if (gNumPlayers == 2 && gProfileP2->id == 0) {
        Fsm_Trigger(&gMenuFsm, 0x31);
    } else {
        Password_Get((s32)gProfileP2, (s32 *)&gPasswordP2);
    }
    Fsm_Trigger(&gMenuFsm, 0x33);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x32);
    }
}

s32 Pak_AnyChanged(void) {
    u8 i;

    for (i = 0; i < 4; i++) {
        if (Pak_GetStatus(i) == 2) {
            return 1;
        }
    }
    return 0;
}


void PakCheck_Dispatch(void) {
    if (Pak_AnyChanged() & 0xFF) {
        Fsm_Trigger((s32) &gMenuFsm, 0x1D);
    }
    Fsm_Trigger((s32) &gMenuFsm, 0x21);
}

s32 Car_IsUnlocked(u8 i, Profile *p) {
    if (gCarModelNames[i] == NULL) {
        return 0;
    }
    if (i >= 32) {
        return (p->carUnlocks[1] >> (i - 32)) & 1;
    }
    return (p->carUnlocks[0] >> i) & 1;
}

u8 Track_IsUnlocked(u8 i) {
    u8 r;

    if (gTrackNames[(u8)(i / 3)][(u8)(i % 3)] == 0) {
        return 0;
    }
    r = 0;
    if (((gProfileP1->trackUnlocks >> i) & 1) || ((gProfileP2->trackUnlocks >> i) & 1)) {
        r = 1;
    }
    return r;
}


u8 Cup_IsUnlocked(u8 i) {
    u8 r;
    u32 w;

    switch (i) {
        case 0:
            return 1;
        case 1:
            w = gProfileP1->trackUnlocks;
            r = 0;
            if ((w >> 7) & 1) {
                r = (w >> 8) & 1;
            }
            return r;
        case 2:
            return Car_IsUnlocked(0x26, gProfileP1);
    }
    return 0;
}

/* TODO (Bug potential): Off-by-one bit shift. For id >= 32, this sets bit (id - 31) instead of (id - 32).
 * In Car_IsUnlocked, checking id >= 32 reads (bits18 >> (id - 32)) & 1.
 * As a result, when id == 32, bit 1 is set instead of bit 0, leaving entry 32 permanently locked
 * and shifting all upper unlocks by 1 bit. Furthermore, id == 62 shifts by 31, and id == 63 shifts by 32 (UB on 32-bit int).
 * Correct code:
 *   p->carUnlocks[1] |= 1 << (id - 32);
 */
void Car_Unlock(u8 id, Profile *p) {
    if (id >= 32) {
        p->carUnlocks[1] |= 1 << (id - 31);
        return;
    }
    p->carUnlocks[0] |= 1 << id;
}

void Track_Unlock(s32 id, Profile *p) {
    p->trackUnlocks |= 1 << id;
}

void Player_NextCar(u8 player) {
    Profile *p;

    if (!player) {
        p = gProfileP1;
    } else {
        p = gProfileP2;
    }
    do {
        if (p->car < 40) {
            p->car++;
        } else {
            p->car = 0;
        }
    } while (!(u8)Car_IsUnlocked(p->car, p));
}

void Player_PrevCar(u8 player) {
    Profile *p;

    if (!player) {
        p = gProfileP1;
    } else {
        p = gProfileP2;
    }
    do {
        if (p->car != 0) {
            p->car--;
        } else {
            p->car = 40;
        }
    } while (!(u8)Car_IsUnlocked(p->car, p));
}

/* TODO (Bug potential): Potential infinite loop if all tracks are locked or invalid.
 * If Track_IsUnlocked() returns 0 for all 12 indices (0..11), this loop will never terminate.
 * Propose adding a loop counter / max iterations guard:
 *   for (u8 count = 0; count < 12; count++) { ... }
 */
void Track_SelectNext(void) {
    u8 v;

    for (;;) {
        if (gProfileP1->track < 11) {
            gProfileP1->track++;
        } else {
            gProfileP1->track = 0;
        }
        if (Track_IsUnlocked(gProfileP1->track) == 0) {
            continue;
        }
        v = gProfileP1->track;
        if (gTrackNames[(u8)(v / 3)][(u8)(v % 3)] != 0) {
            break;
        }
    }
    gProfileP2->track = v;
}


void Track_SelectPrev(void) {
    u8 v;

    for (;;) {
        if (gProfileP1->track != 0) {
            gProfileP1->track--;
        } else {
            gProfileP1->track = 11;
        }
        if (Track_IsUnlocked(gProfileP1->track) == 0) {
            continue;
        }
        v = gProfileP1->track;
        if (gTrackNames[(u8)(v / 3)][(u8)(v % 3)] != 0) {
            break;
        }
    }
    gProfileP2->track = v;
}


void Song_PickRandom(void) {
    *(u8 *)&gMenuSong = sysRandRange(7);
}


void Song_PickForTrack(void) {
    gMenuSong = Music_GetSongTrack((u32) gProfileP1->track);
}

void Song_Next(void) {
    if ((u8)gMenuSong < 6) {
        gMenuSong = (u8)gMenuSong + 1;
    } else {
        gMenuSong = 0;
    }
}


void Song_Prev(void) {
    u8 v = gMenuSong;

    if (v == 0) {
        v = 6;
    } else {
        v--;
    }
    gMenuSong = v;
}


extern void (*audMusicPlayTrack)(u8);

void Music_PlaySong(void) {
    audMusicPlayTrack(*(u8 *)&gMenuSong);
}


void Music_StopTrack(void) {
    audMusicStop();
}

void Music_StartRaceTrack(void) {
    switch (gMusicMode) {
        case 0:
            Song_PickRandom();
            break;
        case 1:
            Song_PickForTrack();
            break;
        case 2:
            break;
    }
    Music_PlaySong();
}


void Music_PickMenuTrack(void) {
    u8 v;

    if (gMusicMode == 2) {
        gMenuMusicTrack = *(u8 *)&gMenuSong;
        return;
    }
    v = sysRandRange(7);
    gMenuMusicTrack = v;
    *(u8 *)&gMenuSong = v;
}

extern void (*audMusicPlayTrack)(u8);
void Music_StartMenuTrack(void) {
    u8 v = gMenuMusicStarted;

    if (v == 0) {
        gMenuMusicStarted = 1;
        audMusicPlayTrack(gMenuMusicTrack);
    }
}

void Music_StopMenuTrack(void) {
    gMenuMusicStarted = 0;
    audMusicStop();
}

extern u8 gMusicFadeVolume;
extern void (*sysAudioSetMusicVolume)(s32);
/* Steps the music volume by 8 per call: mode 0 fades out, 1 fades in, 2 moves toward half volume. */
void Music_UpdateVolumeFade(void) {
    switch ((u8)gMusicFadeMode) {
        case 0:
            if (gMusicFadeVolume > 8) {
                sysAudioSetMusicVolume((u8)(gMusicFadeVolume -= 8));
            }
            break;
        case 1:
            if (gMusicFadeVolume < 0xF7) {
                sysAudioSetMusicVolume((u8)(gMusicFadeVolume += 8));
            }
            break;
        case 2:
        default:
            if (gMusicFadeVolume >= 0x88) {
                sysAudioSetMusicVolume((u8)(gMusicFadeVolume -= 8));
            } else if (gMusicFadeVolume < 0x77) {
                sysAudioSetMusicVolume((u8)(gMusicFadeVolume += 8));
            }
            break;
    }
}

void Music_FadeOut(void) {
    gMusicFadeMode = 0;
}

void Music_FadeIn(void) {
    gMusicFadeMode = 1;
}

void Music_FadeToHalf(void) {
    gMusicFadeMode = 2;
}

void Menu_ResetAttractTimer(void) {
    gAttractStartTime = sysTimeGetMillis();
}

/* TODO (Clean version / Bug check): [evaluated 2026-11-18: the overflow-safe delta changes the
 * ROM; the original comparison is the game's behaviour and stays.] Idle timeout check (30,000 ms = 30 seconds).
 * Using (now > start + 30000) causes an early trigger or miss on 32-bit timer overflow (wraps around ~49.7 days).
 * Standard delta time check is overflow-safe:
 *   #define IDLE_TIMEOUT_MS 30000
 *   if ((u32)(sysTimeGetMillis() - gAttractStartTime) > IDLE_TIMEOUT_MS) {
 *       Fsm_Trigger(&gMenuFsm, 0x38);
 *   }
 */
void Menu_AttractTimeout(void) {
    if ((u32)sysTimeGetMillis() > (u32)(gAttractStartTime + 30000)) {
        Fsm_Trigger(&gMenuFsm, 0x38);
    }
}


void MenuObjs_Reset(void) {
    u8 i;

    Menu_FreeModels();
    for (i = 0; i < 33; i++) {
        Menu_LoadModels(gMenuObjs[i]);
    }
}


void Menu_UnloadWorlds(void) {
    Menu_FreeModels();
}

void Boot_AllocBg(void) {
    sysScreenAllocBg();
}

/* Copies language strings into the menu tables: gLangText[59..61] to gCupNames[3],
 * gLangText[62..65, 59] to gGameModeNames[5], and gLangText[70..82] to
 * gControlActionNames[13]. */
void Boot_LoadLanguage(void) {
    u8 i;

    if (!Lang_Load(sLangEnglishName)) {
        Fsm_Trigger(&gMenuFsm, 0x12);
    }
    if (!CarNames_Load(sCarNamesEnglishName)) {
        Fsm_Trigger(&gMenuFsm, 0x12);
    }
    gCupNames[0] = gLangText[LANG_CUP_HOT_WHEELS];
    gCupNames[1] = gLangText[LANG_CUP_SECRET_CAR];
    gCupNames[2] = gLangText[LANG_CUP_TWINMILL];
    gGameModeNames[0] = gLangText[LANG_MODE_PRACTICE];
    gGameModeNames[1] = gLangText[LANG_MODE_PRACTICE_AIRTIME];
    gGameModeNames[2] = gLangText[LANG_MODE_EXHIBITION];
    gGameModeNames[3] = gLangText[LANG_MODE_AIRTIME];
    gGameModeNames[4] = gLangText[LANG_CUP_HOT_WHEELS];
    for (i = 0; i < 13; i++) {
        gControlActionNames[i] = gLangText[i + LANG_CTRL_STEER_LEFT];
    }
}

void Boot_LoadTuning(void) {
    if (!(Tuning_Load() & 0xFF)) {
        Fsm_Trigger((s32) &gMenuFsm, 0x12);
    }
}

void Menu_ShutdownNop(void) {
    Lang_Free();
}

void Boot_Nop(void) {

}

void Menu_ExitToGame(void) {
    if (gSaveLoaded == 0) {
        *Save_GetProfile(0) = gDefaultSave;
    }
    Music_StopMenuTrack();
    sysAudioSetMusicVolume(gActiveSave->musicVolume);
    sysAudioSetSfxVolume(gActiveSave->sfxVolume);
    sysAudioSetVoiceVolume(gActiveSave->voiceVolume);
    sysAudioSetAmbientVolume(0xFF);
    MenuFont_FreeAll();
    Menu_FreeAll();
    sysMenuExitHook();
    sysScreenFreeBg();
    Menu_UnloadWorlds();
}

void Menu_ReturnFromGame(void) {
    MenuFont_LoadAll();
    MenuObjs_Alloc();
    MenuObjs_Reset();
    sysScreenAllocBg();
    sysAudioSetAmbientVolume(0);
    sysAudioSetSfxVolume(0xFF);
    Music_PickMenuTrack();
    Music_StartMenuTrack();
    if (gSaveLoaded == 0) {
        gDefaultSave = *Save_GetProfile(0);
    }
    Records_SaveRaceResult(&gRaceResult);
}


extern u8 (*sysBootCheck)(void);
void Boot_CheckSystem(void) {
    if (sysBootCheck() == 0) {
        Fsm_Trigger(&gMenuFsm, 0x12);
    }
}

void Menu_Exit(void) {
    sysMenuExit();
}

/* TODO (Clean version): [evaluated 2026-11-18: Time_Seconds/Time_Hundredths simplified. Hours and
 * minutes need the step-by-step divisions: a single ms / 3600000 or ms / 60000 changes codegen.]
 * Millisecond time formatting helpers. Propose unifying into inline helpers or a struct:
 *   typedef struct { u16 hours; u8 minutes; u8 seconds; u8 centiseconds; } FormattedTime;
 *   static inline u16 Time_GetHours(u32 ms)        { return (ms / 3600000); }
 *   static inline u16 Time_GetTotalMinutes(u32 ms) { return (ms / 60000); }
 *   static inline u32 Time_GetSeconds(u32 ms)      { return (ms / 1000) % 60; }
 *   static inline u32 Time_GetCentiseconds(u32 ms) { return (ms % 1000) / 10; }
 */
u16 Time_Hours(u32 ms) {
    u32 s = ms / 1000;
    u32 m = s / 60;
    return m / 60;
}


u16 Time_Minutes(u32 ms) {
    u32 s = ms / 1000;
    return s / 60;
}

u16 Time_Seconds(u32 ms) {
    return (u16)((ms / 1000) % 60);
}

u16 Time_Hundredths(u32 ms) {
    return (u16)((ms % 1000) / 10);
}

void Boot_CheckPAL(void) {
    if (sysIsPAL() != 0) {
        Fsm_Trigger(&gMenuFsm, 0x13);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x14);
    }
}


void PalError_Draw(void) {
    Menu_SetupCamera();
    Menu_Draw(gMenuObjs[1], -1, -1, -1, -1, -1, -1, 0);
    Menu_EndFrame();
}

void Boot_CheckController(void) {
    if (sysInputIsPad1Connected() != 0) {
        Fsm_Trigger(&gMenuFsm, 0x15);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x16);
    }
}


void NoController_Draw(void) {
    Menu_SetupCamera();
    Menu_Draw(gMenuObjs[2], -1, -1, -1, -1, -1, -1, 0);
    Menu_EndFrame();
}

void BootScreen_Enter(void) {
    Menu_StartEnter(gMenuObjs[0]);
}

void BootScreen_Draw(void) {
    Menu_SetupCamera();
    Menu_Draw(gMenuObjs[0], -1, 0, -1, -1, -1, -1, 0);
    Menu_EndFrame();
}

void BootScreen_Input(void) {
    Menu_HandlePad1(0x50);
}

void Legal_Enter(void) {
    Menu_LoadBg(sBgLegalName);
}

void Legal_Draw(void) {
    Menu_SetupCamera();
    Menu_EndFrame();
}

void Menu_ResetFade(void) {
    gMenuFadeMode = 0;
    gMenuFadeLevel = 0;
    gMenuHideText = 0;
}

void Menu_StartFadeIn(void) {
    gMenuFadeMode = 1;
    gMenuHideText = 0;
}

void Menu_StartFadeOut(void) {
    gMenuFadeMode = 2;
    gMenuHideText = 1;
}

void Menu_StartDim(void) {
    gMenuFadeMode = 3;
    gMenuHideText = 1;
}

void Menu_UpdateFade(void) {
    switch (gMenuFadeMode) {
        case 1:
            if (gMenuFadeLevel < 0xE6) {
                gMenuFadeLevel += 0x19;
            } else {
                gMenuFadeLevel = 0xFF;
                gMenuFadeMode = 0;
                Menu_Advance();
            }
            sysScreenSetBgAlpha(gMenuFadeLevel);
            sysAudioSetAmbientVolume(gMenuFadeLevel);
            if (gMenuFadeLevel <= gActiveSave->musicVolume) {
                sysAudioSetMusicVolume(gMenuFadeLevel);
            } else {
                sysAudioSetMusicVolume(gActiveSave->musicVolume);
            }
            break;

        case 2:
            if (gMenuFadeLevel >= 0x1A) {
                gMenuFadeLevel -= 0x19;
            } else {
                gMenuFadeLevel = 0;
                gMenuFadeMode = 0;
                Menu_Advance();
            }
            sysScreenSetBgAlpha(gMenuFadeLevel);
            sysAudioSetAmbientVolume(gMenuFadeLevel);
            if (gMenuFadeLevel <= gActiveSave->musicVolume) {
                sysAudioSetMusicVolume(gMenuFadeLevel);
            } else {
                sysAudioSetMusicVolume(gActiveSave->musicVolume);
            }
            break;

        case 3:
            if (gMenuFadeLevel < 0x66) {
                gMenuFadeLevel += 0x19;
            } else if (gMenuFadeLevel >= 0x99) {
                gMenuFadeLevel -= 0x19;
            } else {
                gMenuFadeLevel = 0x7F;
                gMenuFadeMode = 0;
                Menu_Advance();
            }
            sysAudioSetAmbientVolume(0xFF);
            sysScreenSetBgAlpha(gMenuFadeLevel);
            break;
    }
}

void Legal_EnterAgain(void) {
    Menu_StartFadeIn();
    Menu_LoadBg(sBgLegalName);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_LOGO]);
}

void LogoEA_Enter(void) {
    Menu_StartFadeIn();
    Menu_LoadBg(sBgEaLogoName);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_LOGO]);
}

void LogoSFS_Enter(void) {
    Menu_StartFadeIn();
    Menu_LoadBg(sBgSfsLogoName);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_LOGO]);
}

void Logo_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_LOGO], -1, 0, -1, -1, -1, -1, gMenuHideText);
    Menu_EndFrame();
}

void Logo_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_LOGO], MENU_OBJ_LOGO);
}

void Logo_Leave(void) {
    Menu_StartFadeOut();
}

void Splash_Enter(void) {
    Menu_LoadBg(sBgSplashName);
    Menu_StartFadeIn();
    Menu_StartEnter(gMenuObjs[MENU_OBJ_SPLASH]);
    gSplashSeen = 0;
    gSplashSfxPlayed = 0;
}

void Splash_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_SPLASH]);
}

void Splash_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    if (*(u8 *)&gSplashSfxPlayed == 0 && (u8)gMenuFadeLevel == 0xFF) {
        gSplashSfxPlayed = 1;
        sysSfxPlay(0x37, 1, 1.0f, 1.0f);
    }
    Menu_Draw(gMenuObjs[MENU_OBJ_SPLASH], -1, 0, -1, -1, -1, -1, gMenuHideText);
    Menu_EndFrame();
}

void Splash_Input(void) {
    Menu_HandlePads(0x50, 0);
}

void Splash_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_SPLASH], MENU_OBJ_SPLASH);
}

void Splash_Leave(void) {
    Menu_StartFadeOut();
}

void Splash_MarkSeen(void) {
    gSplashSeen = 1;
}

void Splash_SkipIfSeen(void) {
    if ((*(u8 *)&gSplashSeen) != 0) {
        Fsm_Trigger((s32) &gMenuFsm, 2);
    }
}

void Welcome_CheckNames(void) {
    s32 a[8];
    s32 b[8];

    gNameChangedP1 = 0;
    gNameChangedP2 = 0;
    Password_Get((s32)gProfileP1, a);
    Password_Get((s32)gProfileP2, b);
    if (strcmp((char *)&gPasswordP1, sMenuBlankStr) == 0) {
        strcpy((s32 *)&gPasswordP1, (s32)a);
    }
    if (strcmp((char *)&gPasswordP2, sMenuBlankStr) == 0) {
        strcpy((s32 *)&gPasswordP2, (s32)b);
    }
    if (strcmp((char *)&gPasswordP1, (char *)a) != 0) {
        strcpy((s32 *)&gPasswordP1, (s32)a);
        gNameChangedP1 = 1;
    }
    if (strcmp((char *)&gPasswordP2, (char *)b) != 0) {
        strcpy((s32 *)&gPasswordP2, (s32)b);
        gNameChangedP2 = 1;
    }
}

void Welcome_Dispatch(void) {
    if (gNameChangedP1 != 0 || gNameChangedP2 != 0) {
        gPasswordShowTime = sysTimeGetMillis();
        Fsm_Trigger(&gMenuFsm, 0x34);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x35);
    }
}

void Password_Enter(void) {
    s32 a[8];
    s32 b[8];
    s32 c[8];
    u8 *src;

    Menu_StartEnter(gMenuObjs[MENU_OBJ_PASSWORD]);
    Menu_LoadBg(NULL);
    Menu_StartFadeIn();
    if (gNameChangedP1 != 0) {
        sprintf((char *)a, sMenuFmtStrColon, gProfileP1->name);
        src = &gPasswordP1;
        gNameChangedP1 = 0;
        gPasswordShowP1 = 1;
        gPasswordShowP2 = 0;
    } else {
        sprintf((char *)a, sMenuFmtStrColon, gProfileP2->name);
        src = &gPasswordP2;
        gNameChangedP2 = 0;
        gPasswordShowP1 = 0;
        gPasswordShowP2 = 1;
    }
    strcpy(b, (s32)src);
    ((u8 *)b)[10] = 0;
    strcpy(c, (s32)(src + 10));
    ((u8 *)c)[10] = 0;
    Menu_SetText(gMenuObjs[MENU_OBJ_PASSWORD], 0, gLangText[LANG_PASSWORD_FOR], 320, 170, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PASSWORD], 1, a, 320, 195, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PASSWORD], 2, b, 320, 220, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_PASSWORD], 3, c, 320, 245, 0, 0, 1, 1, 255, 255, 255);
}

void Password_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_PASSWORD]);
}

void Password_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_PASSWORD], -1, -1, -1, -1, -1, -1, gMenuHideText);
    Menu_EndFrame();
}

void Password_Input(void) {
    if ((u32)sysTimeGetMillis() > (u32)(gPasswordShowTime + 5000)) {
        if (gPasswordShowP1 != 0) {
            Menu_HandlePad1(0x50);
        } else if (gPasswordShowP2 != 0) {
            Menu_HandlePad2(0x50);
        }
    }
}

void KeyRepeat_Stamp(s32 arg0) {
    gKeyRepeatTime[arg0 & 0xFF] = sysTimeGetMillis();
}

void KeyRepeat_ResetP1(void) {
    gKeyRepeatDelay[0] = 0;
}

void KeyRepeat_ResetP2(void) {
    gKeyRepeatDelay[1] = 0;
}

void KeyRepeat_Accelerate(u8 i) {
    if (gKeyRepeatDelay[i] == 0) {
        gKeyRepeatDelay[i] = 500;
    } else {
        gKeyRepeatDelay[i] >>= 1;
        if (gKeyRepeatDelay[i] < 250) {
            gKeyRepeatDelay[i] = 250;
        }
    }
}


s32 KeyRepeat_IsDue(u8 i) {
    u32 now = sysTimeGetMillis();

    return gKeyRepeatTime[i] + gKeyRepeatDelay[i] < now;
}


void Boot_SetOnePlayer(void) {
    (*(s8 *)&gNumPlayers) = 1;
}

void MainMenu_PlaceArrow(s32 i, s32 x, s32 y, s32 c) {
    MenuObj *t = gMenuObjs[MENU_OBJ_MAIN];
    u8 j;

    for (j = 0; j < t->nModels; j++) {
        if (strcmp(t->models[j].name, gMainMenuArrowNames[(u8)i]) == 0) {
            if ((x < 0) & (y < 0)) {
                t->modelStates[j].targetScale = (u8)c;
                return;
            }
            t->modelStates[j].targetScale = (u8)c;
            t->modelStates[j].pos.x = MenuPos_ToWorldX(x);
            t->modelStates[j].pos.y = MenuPos_ToWorldY(y);
            t->modelStates[j].targetX = t->modelStates[j].pos.x;
            t->modelStates[j].targetY = t->modelStates[j].pos.y;
            return;
        }
    }
}


void MainMenu_UpdateArrows(void) {
    switch (gMainMenuSel) {
        case 1:
            MainMenu_PlaceArrow(0, 90, 490, 100);
            MainMenu_PlaceArrow(1, 303, 490, 100);
            break;
        case 2:
            MainMenu_PlaceArrow(0, 90, 585, 100);
            MainMenu_PlaceArrow(1, 303, 585, 100);
            break;
        case 3:
            MainMenu_PlaceArrow(0, 90, 682, 100);
            MainMenu_PlaceArrow(1, 303, 682, 100);
            break;
        case 5:
            MainMenu_PlaceArrow(0, 90, 897, 100);
            MainMenu_PlaceArrow(1, 625, 899, 100);
            break;
        default:
            MainMenu_PlaceArrow(0, -1, -1, 0);
            MainMenu_PlaceArrow(1, -1, -1, 0);
            break;
    }
}

void MainMenu_Enter(void) {

    Menu_StartFadeIn();
    Menu_LoadBg(sBgMainMenuName);
    MenuList_Reset(gMenuObjs[MENU_OBJ_MAIN]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_MAIN]);
    gKeyRepeatCountP1 = 0;
    gKeyRepeatCountP2 = 0;
    MenuCar_Show(0);
    MenuCar_Show(1);
    MenuCar_SetPos(0, 500, 500, 0);
    MenuCar_SetPos(1, 500, 500, 0);
    if (gMainMenuSel == 1) {
        MenuCar_ScaleTo150(0);
        MenuCar_ScaleTo150(1);
        MenuCar_MoveTo(0, 460, 480, 0);
        MenuCar_MoveTo(1, 670, 480, 0);
    } else {
        MenuCar_MoveTo(0, 450, 450, 0);
        MenuCar_MoveTo(1, 760, 450, 0);
    }
    MenuGlobe_Reset();
    MenuGlobe_SetPos(500, 500, 0);
    if (gMainMenuSel == 2) {
        MenuGlobe_SpinLarge();
        MenuGlobe_MoveTo(625, 825, 0);
    } else {
        MenuGlobe_MoveTo(675, 900, 0);
    }
    MainMenu_UpdateArrows();
    if (gSaveLoaded == 0 && gProfileChoice == 1) {
        gProfileChoice = 0;
    }
    gLoadPlayer = 0;
    Menu_ResetTicker(&gMainMenuTicker);
}

void MainMenu_CheckPlayers(void) {
    if (gNumPlayers == 1) {
        Fsm_Trigger((s32) &gMenuFsm, 0x39);
        return;
    }
    if (gMainMenuSel == 3) {
        (*(s8 *)&gLoadPlayer) = 1;
        Fsm_Trigger((s32) &gMenuFsm, 0x3A);
        return;
    }
    Menu_Advance();
}

void MainMenu_SetTwoPlayers(void) {
    (*(s8 *)&gNumPlayers) = 2;
}

void MainMenu_SetOnePlayer(void) {
    (*(s8 *)&gNumPlayers) = 1;
}

void MenuModels_Alloc(void) {
    sysModelAllocBuffers();
}

void MenuModels_Free(void) {
    sysModelFreeBuffers();
}

void CarPreview_LoadP1(void) {
    u8 buf[0x40];
    u8 big[0x118];

    sysModelLoadAsync(0, gCarModelNames[gProfileP1->car], 0);
    sysCarInfoLoad(gCarModelNames[gProfileP1->car], big, buf);
    sysModelPostLoad();
    gCarPreviewOffsetP1 = *(Vec3f *)(big + 0x80);
    gCarModelReadyP1 = 0;
}

void CarPreview_LoadP2(void) {
    u8 buf[0x40];
    u8 big[0x118];

    sysModelLoadAsync(1, gCarModelNames[gProfileP2->car], 0);
    sysCarInfoLoad(gCarModelNames[gProfileP2->car], big, buf);
    sysModelPostLoad();
    gCarPreviewOffsetP2 = *(Vec3f *)(big + 0x80);
    gCarModelReadyP2 = 0;
}


void CarPreview_FreeP1(void) {
    sysModelPreFree();
    sysModelFree(0);
}

void CarPreview_FreeP2(void) {
    sysModelPreFree();
    sysModelFree(1);
}

void TrackPreview_Load(void) {
    s8 k = NameList_Add(sTrackPreviewWorldName);
    u8 v = gProfileP1->track;

    if (k > 0) {
        sysWorldLoad(k, gTrackNames[(u8)(v / 3)][(u8)(v % 3)]);
    }
}


void TrackPreview_Free(void) {
    sysWorldFree(NameList_Find(sTrackPreviewWorldName) & 0xFF);
    NameList_Remove(sTrackPreviewWorldName);
}

void MainMenu_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_MAIN]);
}

void MainMenu_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_MAIN]);
}

extern s32 *gCarDisplayNames[];
extern char *gTrackDisplayNames[][3];
extern u16 gProfileChoiceText[];

void MainMenu_SetupTexts(void) {
    MenuObj **p;
    u8 c;

    p = &gMenuObjs[MENU_OBJ_MAIN];
    Menu_SetText(*p, 0, gProfileP1->name, 286, 122, 0, 0, 1, 0, 255, 255, 255);
    Menu_SetText(*p, 2, gCarDisplayNames[gProfileP1->car], 289, 238, 0, 0, 1, 1, 255, 255, 255);
    c = gProfileP1->track;
    Menu_SetText(*p, 4, gTrackDisplayNames[(u8)(c / 3)][(u8)(c % 3)], 384, 270, 0, 0, 1, 0, 255, 255, 255);
    Menu_SetText(*p, 5, gGameModeNames[gActiveSave->gameMode], 76, 407, 0, 1, 0, 1, 127, 127, 127);
    Menu_SetText(*p, 6, gLangText[gProfileChoiceText[gProfileChoice]], 76, 305, 0, 1, 0, 1, 127, 127, 127);
    if (gActiveSave->gameMode == 4) {
        Menu_SetText(*p, 7, gLangText[LANG_ENTER_CUP], 76, 170, 0, 1, 0, 1, 127, 127, 127);
    } else {
        Menu_SetText(*p, 7, gLangText[LANG_RACE], 76, 170, 0, 1, 0, 1, 127, 127, 127);
    }
    if (gNumPlayers == 2) {
        Menu_SetText(gMenuObjs[MENU_OBJ_MAIN], 1, gProfileP2->name, 492, 122, 0, 0, 1, 0, 255, 255, 255);
        Menu_SetText(gMenuObjs[MENU_OBJ_MAIN], 3, gCarDisplayNames[gProfileP2->car], 490, 238, 0, 0, 1, 1, 255, 255, 255);
    } else {
        Menu_SetText(gMenuObjs[MENU_OBJ_MAIN], 1, gLangText[LANG_PRESS_START], 500, 185, 0, 0, 1, 1, 255, 255, 255);
        Menu_SetText(gMenuObjs[MENU_OBJ_MAIN], 3, sMenuBlankStr, 490, 238, 0, 0, 1, 1, 255, 255, 255);
    }
}

void MainMenu_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    if (gCarModelReadyP1 == 0) {
        gCarModelReadyP1 = sysModelPollLoad(0);
    }
    if (gCarModelReadyP2 == 0) {
        gCarModelReadyP2 = sysModelPollLoad(1);
    }
    switch (gMainMenuSel) {
        case 0:
            Menu_Draw(gMenuObjs[MENU_OBJ_MAIN], 7, -1, -1, -1, -1, -1, (u8) gMenuHideText);
            break;
        case 1:
            Menu_Draw(gMenuObjs[MENU_OBJ_MAIN], -1, 0, -1, -1, -1, -1, (u8) gMenuHideText);
            break;
        case 2:
            Menu_Draw(gMenuObjs[MENU_OBJ_MAIN], -1, 1, -1, -1, -1, -1, (u8) gMenuHideText);
            break;
        case 3:
            Menu_Draw(gMenuObjs[MENU_OBJ_MAIN], 6, -1, -1, -1, -1, -1, (u8) gMenuHideText);
            break;
        case 4:
            Menu_Draw(gMenuObjs[MENU_OBJ_MAIN], -1, 2, -1, -1, -1, -1, (u8) gMenuHideText);
            break;
        case 5:
            Menu_Draw(gMenuObjs[MENU_OBJ_MAIN], 5, -1, -1, -1, -1, -1, (u8) gMenuHideText);
            break;
        default:
            Menu_Draw(gMenuObjs[MENU_OBJ_MAIN], -1, -1, -1, -1, -1, -1, (u8) gMenuHideText);
            break;
    }
    if (gCarModelReadyP1 != 0) {
        MenuCar_Draw(0, gCarPreviewOffsetP1);
    }
    if (gNumPlayers == 2 && gCarModelReadyP2 != 0) {
        MenuCar_Draw(1, gCarPreviewOffsetP2);
    }
    ((s32 (*)(void)) MenuGlobe_Draw)();
    if (gMenuHideText == 0) {
        Menu_DrawTicker(&gMainMenuTicker);
    }
    Menu_EndFrame();
}

/* Checks the entered cheat code, then handles player 1's buttons 0x10/0x11 on this menu. */
void MainMenu_InputP1(s32 id) {
    if ((u8)Menu_HandlePad1((u16)id) && (u8)Config_CheckCheatCode((char *)Cheat_GetBufferP1(), gProfileP1)) {
        sysSfxPlay(0x34, 1, 1.0f, 1.0f);
        Cheat_ClearP1();
    }
    if (gCarModelReadyP1 && ((gMainMenuSel != 0 && gMainMenuSel < 4) || gMainMenuSel == 5)) {
        if ((u8)Menu_IsKeyHeld(0, 0x10)) {
            if ((u8)KeyRepeat_IsDue(0)) {
                Fsm_Trigger(&gMenuFsm, 10);
                KeyRepeat_Accelerate(0);
                KeyRepeat_Stamp(0);
                gMainMenuRepeatP1 = 1;
                gKeyRepeatCountP1++;
            }
        } else if ((u8)Menu_IsKeyHeld(0, 0x11)) {
            if ((u8)KeyRepeat_IsDue(0)) {
                Fsm_Trigger(&gMenuFsm, 12);
                KeyRepeat_Accelerate(0);
                KeyRepeat_Stamp(0);
                gMainMenuRepeatP1 = 1;
                gKeyRepeatCountP1++;
            }
        } else if (gMainMenuRepeatP1) {
            KeyRepeat_ResetP1();
            gMainMenuRepeatP1 = 0;
            gKeyRepeatCountP1 = 0;
        }
    }
}

/* Checks the entered cheat code, then handles player 2's buttons 0x10/0x11 on this menu. */
void MainMenu_InputP2(s32 id) {
    if ((u8)Menu_HandlePad2((u16)id) && (u8)Config_CheckCheatCode((char *)Cheat_GetBufferP2(), gProfileP2)) {
        sysSfxPlay(0x34, 1, 1.0f, 1.0f);
        Cheat_ClearP2();
    }
    if (gCarModelReadyP2 && gNumPlayers == 2 && gMainMenuSel == 1) {
        if ((u8)Menu_IsKeyHeld(1, 0x10)) {
            if ((u8)KeyRepeat_IsDue(1)) {
                Fsm_Trigger(&gMenuFsm, 11);
                KeyRepeat_Accelerate(1);
                KeyRepeat_Stamp(1);
                gMainMenuRepeatP2 = 1;
                gKeyRepeatCountP2++;
            }
        } else if ((u8)Menu_IsKeyHeld(1, 0x11)) {
            if ((u8)KeyRepeat_IsDue(1)) {
                Fsm_Trigger(&gMenuFsm, 13);
                KeyRepeat_Accelerate(1);
                KeyRepeat_Stamp(1);
                gMainMenuRepeatP2 = 1;
                gKeyRepeatCountP2++;
            }
        } else if (gMainMenuRepeatP2) {
            KeyRepeat_ResetP2();
            gMainMenuRepeatP2 = 0;
            gKeyRepeatCountP2 = 0;
        }
    }
}

void MainMenu_Input(void) {
    u16 a = 0x43;
    u16 b = 0x20;

    if (gNumPlayers == 1) {
        b = 0x50;
    }
    switch (gMainMenuSel) {
    case 2:
    case 5:
        break;
    case 3:
        a |= 0x10;
        b |= 0x10;
        break;
    case 0:
    case 1:
    case 4:
        a |= 0x10;
        break;
    }
    if (gMainMenuInputFlip == 0) {
        MainMenu_InputP1(a);
        MainMenu_InputP2(b);
        gMainMenuInputFlip = 1;
    } else {
        MainMenu_InputP2(b);
        MainMenu_InputP1(a);
        gMainMenuInputFlip = 0;
    }
}

void MainMenu_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_MAIN], MENU_OBJ_MAIN);
}

void MainMenu_MoveUp(void) {
    if (gMainMenuSel == 1) {
        MenuCar_ScaleTo100(0);
        MenuCar_ScaleTo100(1);
        MenuCar_MoveTo(0, 450, 450, 0);
        MenuCar_MoveTo(1, 760, 450, 0);
    }
    if (gMainMenuSel == 2) {
        MenuGlobe_SpinSmall();
        MenuGlobe_MoveTo(675, 900, 0);
    }
    if (gMainMenuSel == 0) {
        gMainMenuSel = 5;
    } else {
        gMainMenuSel -= 1;
    }
    if (gMainMenuSel == 1) {
        MenuCar_ScaleTo150(0);
        MenuCar_ScaleTo150(1);
        MenuCar_MoveTo(0, 460, 480, 0);
        MenuCar_MoveTo(1, 670, 480, 0);
    }
    if (gMainMenuSel == 2) {
        MenuGlobe_SpinLarge();
        MenuGlobe_MoveTo(625, 825, 0);
    }
    MainMenu_UpdateArrows();
}


void MainMenu_MoveDown(void) {
    if (gMainMenuSel == 1) {
        MenuCar_ScaleTo100(0);
        MenuCar_ScaleTo100(1);
        MenuCar_MoveTo(0, 0x1C2, 0x1C2, 0);
        MenuCar_MoveTo(1, 0x2F8, 0x1C2, 0);
    }
    if (gMainMenuSel == 2) {
        MenuGlobe_SpinSmall();
        MenuGlobe_MoveTo(0x2A3, 0x384, 0);
    }
    if ((u8)gMainMenuSel < 5) {
        gMainMenuSel++;
    } else {
        gMainMenuSel = 0;
    }
    if (gMainMenuSel == 1) {
        MenuCar_ScaleTo150(0);
        MenuCar_ScaleTo150(1);
        MenuCar_MoveTo(0, 0x1CC, 0x1E0, 0);
        MenuCar_MoveTo(1, 0x29E, 0x1E0, 0);
    }
    if (gMainMenuSel == 2) {
        MenuGlobe_SpinLarge();
        MenuGlobe_MoveTo(0x271, 0x339, 0);
    }
    MainMenu_UpdateArrows();
}

void CarSelectP2_Prev(void) {
    if (gKeyRepeatCountP1 < 0x7C) {
        sysSfxPlay(0x30, 1, 1.0f, 1.0f);
        if (gMainMenuSel == 1 && gNumPlayers == 2) {
            Player_PrevCar(1);
        }
    }
}


void CarSelectP2_Next(void) {
    if (gKeyRepeatCountP1 < 0x7C) {
        sysSfxPlay(0x31, 1, 1.0f, 1.0f);
        if (gMainMenuSel == 1 && gNumPlayers == 2) {
            Player_NextCar(1);
        }
    }
}


void MainMenu_Select(void) {
    switch (gMainMenuSel) {
        case 1:
            Fsm_Trigger(&gMenuFsm, 0x3B);
            break;
        case 2:
            Fsm_Trigger(&gMenuFsm, 0x3C);
            break;
        case 3:
            Fsm_Trigger(&gMenuFsm, 0x3E);
            break;
        case 5:
            Fsm_Trigger(&gMenuFsm, 0x3D);
            break;
        default:
            Fsm_Trigger(&gMenuFsm, 0x3F);
            break;
    }
}


void CarSelectP1_Prev(void) {
    if (gKeyRepeatCountP1 < 0x7C) {
        sysSfxPlay(0x30, 1, 1.0f, 1.0f);
        Player_PrevCar(0);
    }
}


void CarSelectP1_Next(void) {
    if (gKeyRepeatCountP1 < 0x7C) {
        sysSfxPlay(0x31, 1, 1.0f, 1.0f);
        Player_NextCar(0);
    }
}


void GameMode_Prev(void) {
    s32 *p;

    sysSfxPlay(0x30, 1, 1.0f, 1.0f);
    p = &gActiveSave->gameMode;
    if (*p == 0) {
        *p = 4;
    } else {
        *p -= 1;
    }
}


void GameMode_Next(void) {
    u32 *p;

    sysSfxPlay(0x31, 1, 1.0f, 1.0f);
    p = (u32 *)&gActiveSave->gameMode;
    *p += 1;
    if (*p >= 5) {
        *p = 0;
    }
}


void Profile_Prev(void) {
    sysSfxPlay(0x30, 1, 1.0f, 1.0f);
    if (gSaveLoaded != 0) {
        if (gProfileChoice != 0) {
            gProfileChoice -= 1;
        } else {
            gProfileChoice = 2;
        }
    } else {
        do {
            if (gProfileChoice != 0) {
                gProfileChoice -= 1;
            } else {
                gProfileChoice = 2;
            }
        } while (gProfileChoice == 1);
    }
}


void Profile_Next(void) {
    sysSfxPlay(0x31, 1, 1.0f, 1.0f);
    if (gSaveLoaded != 0) {
        if (++gProfileChoice >= 3) {
            gProfileChoice = 0;
        }
    } else {
        do {
            if (++gProfileChoice >= 3) {
                gProfileChoice = 0;
            }
        } while (gProfileChoice == 1);
    }
}


void TrackSelect_Prev(void) {
    sysSfxPlay(0x30, 1, 1.0f, 1.0f);
    Track_SelectPrev();
}

void TrackSelect_Next(void) {
    sysSfxPlay(0x31, 1, 1.0f, 1.0f);
    Track_SelectNext();
}


void MainMenu_DispatchMode(void) {
    switch (gActiveSave->gameMode) {
    case 0:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x40);
        break;
    case 1:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x41);
        break;
    case 2:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x42);
        break;
    case 3:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x43);
        break;
    case 4:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x44);
        break;
    default:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x3F);
        break;
    }
}

void MainMenu_Dispatch(void) {
    switch (gMainMenuSel) {
    case 0:
        switch (gActiveSave->gameMode) {
        case 0:
            Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x40);
            break;
        case 1:
            Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x41);
            break;
        case 2:
            Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x42);
            break;
        case 3:
            Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x43);
            break;
        case 4:
            Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x44);
            break;
        default:
            Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x3F);
            break;
        }
        break;
    case 1:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x46);
        break;
    case 3:
        (*(s8 *)&gLoadPlayer) = 0;
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x45);
        break;
    case 4:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x47);
        break;
    default:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x3F);
        break;
    }
}

void Profile_Select(void) {
    switch (gProfileChoice) {
        case 0:
            Fsm_Trigger(&gMenuFsm, 0x49);
            break;
        case 1:
            gSelectedProfileIdP1 = gProfileP1->id;
            gSelectedProfileIdP2 = gProfileP2->id;
            Fsm_Trigger(&gMenuFsm, 0x4A);
            break;
        case 2:
        default:
            Fsm_Trigger(&gMenuFsm, 0x4B);
            break;
    }
}


void MainMenu_Leave(void) {
    Menu_StartFadeOut();
    Menu_StartLeave(gMenuObjs[MENU_OBJ_MAIN]);
    MenuCar_Hide(0U);
    MenuCar_Hide(1U);
    MenuCar_MoveTo(0U, 0x190, 0x190, 0);
    MenuCar_MoveTo(1U, 0x2BC, 0x190, 0);
    MenuGlobe_Hide();
    MenuGlobe_MoveTo(0x1F4, 0x1F4, 0);
}

void MainMenu_LeaveFrame(void) {
    Menu_Nop(gMenuObjs[MENU_OBJ_MAIN]);
}

void Championship_PlaceArrow(s32 i, s32 x, s32 y, s32 c) {
    MenuObj *t = gMenuObjs[MENU_OBJ_CHAMPIONSHIP];
    u8 j;

    for (j = 0; j < t->nModels; j++) {
        if (strcmp(t->models[j].name, gChampArrowNames[(u8)i]) == 0) {
            if ((x < 0) & (y < 0)) {
                t->modelStates[j].targetScale = (u8)c;
                return;
            }
            t->modelStates[j].targetScale = (u8)c;
            t->modelStates[j].pos.x = MenuPos_ToWorldX(x);
            t->modelStates[j].pos.y = MenuPos_ToWorldY(y);
            t->modelStates[j].targetX = t->modelStates[j].pos.x;
            t->modelStates[j].targetY = t->modelStates[j].pos.y;
            return;
        }
    }
}


void Championship_UpdateArrows(void) {
    switch ((u8)gChampionshipSel) {
        case 2:
            Championship_PlaceArrow(0, 100, 590, 100);
            Championship_PlaceArrow(1, 303, 590, 100);
            break;
        case 3:
            Championship_PlaceArrow(0, 100, 690, 100);
            Championship_PlaceArrow(1, 303, 690, 100);
            break;
        case 5:
            Championship_PlaceArrow(0, 100, 897, 100);
            Championship_PlaceArrow(1, 620, 897, 100);
            break;
        default:
            Championship_PlaceArrow(0, -1, -1, 0);
            Championship_PlaceArrow(1, -1, -1, 0);
            break;
    }
}


/* Race position of a player (0 = first), by score with ties broken by index. */
u8 Cup_GetPosition(u8 player) {
    u8 rank = 0;
    u8 i;

    for (i = 0; i < 6; i++) {
        if (i != player && ((u32)gProfileP1->cupPoints[i] > (u32)gProfileP1->cupPoints[player] ||
                            (gProfileP1->cupPoints[i] == gProfileP1->cupPoints[player] && i < player))) {
            rank++;
        }
    }
    return rank;
}

u8 Cup_GetPositionNoTies(u8 n) {
    Profile *p = gProfileP1;
    u8 r = 0;
    u8 i;

    for (i = 0; i < 6; i++) {
        if (i != n && (u32)p->cupPoints[i] > (u32)p->cupPoints[n]) {
            r++;
        }
    }
    return r;
}


void Menu_EnterMainOrCup(void) {
    if ((*(u8 *)&gInChampionship) != 0) {
        Fsm_Trigger(&gMenuFsm, 0x36);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x37);
    }
}


void Championship_Enter(void) {
    gInChampionship = 1;
    Menu_LoadBg(sBgChampionshipName);
    Menu_StartFadeIn();
    gNumPlayers = 1;
    gKeyRepeatCountP1 = 0;
    MenuCar_Show(0);
    MenuCar_SetPos(0, 500, 500, 0);
    if ((u8)gChampionshipSel == 2) {
        MenuCar_ScaleTo150(0);
        MenuCar_MoveTo(0, 460, 480, 0);
    } else {
        MenuCar_MoveTo(0, 450, 450, 0);
    }
    MenuGlobe_Reset();
    MenuGlobe_SetPos(500, 500, 0);
    if ((u8)gChampionshipSel == 5) {
        MenuGlobe_SpinLarge();
        MenuGlobe_MoveTo(625, 825, 0);
    } else {
        MenuGlobe_MoveTo(675, 900, 0);
    }
    if (gSaveLoaded == 0 && (u8)gChampProfileChoice == 1) {
        gChampProfileChoice = 0;
    }
    Menu_StartEnter(gMenuObjs[MENU_OBJ_CHAMPIONSHIP]);
    Menu_ResetTicker(&gChampTicker);
    Championship_UpdateArrows();
}

void Cup_ResetProgress(void) {
    u8 i;

    gProfileP1->cupRace = 0;
    for (i = 0; i < 6; i++) {
        gProfileP1->cupPoints[i] = 0;
        gCupTotalTimes[i] = 0;
    }
}

void Cup_ValidateSelection(void) {
    if (((u8) gProfileP1->cup >= 3U) || ((u8) gProfileP1->cupRace >= 6U)) {
        gProfileP1->cup = 0U;
        Cup_ResetProgress();
    }
}

void CupTrackPreview_Load(void) {
    s8 k = NameList_Add(sTrackPreviewWorldName);
    u8 v = gCupTracks[gProfileP1->cup][gProfileP1->cupRace];

    if (k > 0) {
        sysWorldLoad(k, gTrackNames[(u8)(v / 3)][(u8)(v % 3)]);
    }
}


void Championship_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_CHAMPIONSHIP], MENU_OBJ_CHAMPIONSHIP);
}

void Championship_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    if (gCarModelReadyP1 == 0) {
        gCarModelReadyP1 = sysModelPollLoad(0);
    }
    switch ((u8)gChampionshipSel) {
    case 3:
        Menu_Draw(gMenuObjs[MENU_OBJ_CHAMPIONSHIP], 6, -1, -1, -1, -1, -1, gMenuHideText);
        break;
    case 4:
        Menu_Draw(gMenuObjs[MENU_OBJ_CHAMPIONSHIP], -1, 3, -1, -1, -1, -1, gMenuHideText);
        break;
    case 5:
        Menu_Draw(gMenuObjs[MENU_OBJ_CHAMPIONSHIP], 5, -1, -1, -1, -1, -1, gMenuHideText);
        break;
    default:
        Menu_Draw(gMenuObjs[MENU_OBJ_CHAMPIONSHIP], -1, gChampionshipSel, -1, -1, -1, -1, gMenuHideText);
        break;
    }
    if (gCarModelReadyP1 != 0) {
        MenuCar_Draw(0, gCarPreviewOffsetP1);
    }
    ((s32 (*)())MenuGlobe_Draw)();
    if (gMenuHideText == 0) {
        Menu_DrawTicker(&gChampTicker);
    }
    Menu_EndFrame();
}

void Championship_Input(void) {
    u16 mask;

    if (gCarModelReadyP1 != 0) {
        mask = 0x63;
        switch ((*(u8 *)&gChampionshipSel)) {
        case 0:
            mask |= 0x10;
            break;
        case 1:
            mask |= 0x10;
            break;
        case 2:
            mask |= 0x10;
            break;
        case 3:
            mask |= 0x10;
            break;
        case 4:
            mask |= 0x10;
            break;
        case 5:
            break;
        }
        Menu_HandlePad1(mask);
        if ((*(u8 *)&gChampionshipSel) == 2 || (*(u8 *)&gChampionshipSel) == 3
            || ((*(u8 *)&gChampionshipSel) == 5 && gProfileP1->cupRace == 0 && ((Cup_IsUnlocked(1) & 0xFF) || (Cup_IsUnlocked(2) & 0xFF)))) {
            if (Menu_IsKeyHeld(0, 0x10) & 0xFF) {
                if (KeyRepeat_IsDue(0) & 0xFF) {
                    Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0xA);
                    KeyRepeat_Accelerate(0);
                    KeyRepeat_Stamp(0);
                    gChampRepeatP1 = 1;
                    gKeyRepeatCountP1 += 1;
                }
            } else if (Menu_IsKeyHeld(0, 0x11) & 0xFF) {
                if (KeyRepeat_IsDue(0) & 0xFF) {
                    Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0xC);
                    KeyRepeat_Accelerate(0);
                    KeyRepeat_Stamp(0);
                    gChampRepeatP1 = 1;
                    gKeyRepeatCountP1 += 1;
                }
            } else if (gChampRepeatP1 != 0) {
                KeyRepeat_ResetP1();
                gChampRepeatP1 = 0;
                gKeyRepeatCountP1 = 0;
            }
        }
    }
}

void Cup_NextRace(void) {
    gProfileP1->cupRace = (u8) (gProfileP1->cupRace + 1);
}

void Championship_Nop(void) {

}

typedef struct { u8 b[5]; } Cup5_;
extern Cup5_ sCupAiPoints;
extern Cup5_ sCupAiUsedZero;

void Cup_SetupRace(void) {
    u8 pts[5];
    u8 used[5];
    u8 i;
    u8 r;

    *(Cup5_ *)pts = sCupAiPoints;
    *(Cup5_ *)used = sCupAiUsedZero;
    if (gProfileP1->cup == 2) {
        gRaceResult.r[0].points = 7;
        if (sysRandRange(5) != 0) {
            gRaceResult.r[1].points = 10;
            gRaceResult.r[1].lapTime[gRaceSetup.f19 - 1] = 0;
            gRaceResult.r[2].points = 8;
            gRaceResult.r[2].lapTime[gRaceSetup.f19 - 1] = 0;
        } else {
            gRaceResult.r[1].points = 8;
            gRaceResult.r[1].lapTime[gRaceSetup.f19 - 1] = 0;
            gRaceResult.r[2].points = 10;
            gRaceResult.r[2].lapTime[gRaceSetup.f19 - 1] = 0;
        }
        gRaceResult.r[3].points = 0;
        gRaceResult.r[4].points = 0;
        gRaceResult.r[5].points = 0;
    } else {
        gRaceResult.r[0].points = 4;
        for (i = 1; i < 6; i++) {
            do {
                r = sysRandRange(5);
                gRaceResult.r[i].points = pts[r];
            } while (used[r] != 0);
            used[r] = 1;
            gRaceResult.r[i].lapTime[gRaceSetup.f19 - 1] = 0;
        }
    }
}

extern char sCupRoundFmt[];
extern char *gTrackDifficultyNames[][3];
extern char *gTrackStyleNames[][3];
void Championship_SetupTexts(void) {
    s32 buf[8];
    MenuObj **p;
    MenuObj **q;
    s16 t;
    u8 i;
    u8 race;
    u8 pos;

    p = &gMenuObjs[MENU_OBJ_CHAMPIONSHIP];
    t = gCupTracks[gProfileP1->cup][gProfileP1->cupRace];
    Menu_SetText(*p, 0, gProfileP1->name, 286, 122, 0, 0, 1, 0, 255, 255, 255);
    Menu_SetText(*p, 2, gCarDisplayNames[gProfileP1->car], 282, 238, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(*p, 4, gTrackDisplayNames[t / 3][t % 3], 384, 270, 0, 0, 1, 0, 255, 255, 255);
    Menu_SetText(*p, 5, gCupNames[gProfileP1->cup], 76, 407, 0, 1, 0, 1, 127, 127, 127);
    Menu_SetText(*p, 6, gLangText[gProfileChoiceText[gChampProfileChoice]], 76, 305, 0, 1, 0, 1, 127, 127, 127);
    race = gProfileP1->cupRace + 1;
    for (i = 0; i < 6; i++) {
        if (gCupTracks[gProfileP1->cup][i] == -1) {
            break;
        }
    }
    sprintf((char *)buf, sCupRoundFmt, gLangText[LANG_CUP_ROUND], race, gLangText[LANG_CUP_OF], i);
    Menu_SetText(gMenuObjs[MENU_OBJ_CHAMPIONSHIP], 1, buf, 423, 135, 0, 0, 0, 1, 255, 255, 255);
    if (gProfileP1->cupRace == 0) {
        sprintf((char *)buf, gLangText[LANG_CUP_NOT_RANKED]);
    } else {
        pos = Cup_GetPosition(0) + 1;
        sprintf((char *)buf, sMenuFmtStrInt, gLangText[LANG_CUP_RANK], pos);
    }
    q = &gMenuObjs[MENU_OBJ_CHAMPIONSHIP];
    Menu_SetText(*q, 3, buf, 420, 165, 0, 0, 0, 1, 255, 255, 255);
    sprintf((char *)buf, sMenuFmtStrStr, gLangText[LANG_DIFFICULTY], gTrackDifficultyNames[t / 3][t % 3]);
    Menu_SetText(*q, 7, buf, 417, 195, 0, 0, 0, 1, 255, 255, 255);
    sprintf((char *)buf, sMenuFmtStrStr, gLangText[LANG_STRATEGY], gTrackStyleNames[t / 3][t % 3]);
    Menu_SetText(*q, 8, buf, 414, 225, 0, 0, 0, 1, 255, 255, 255);
}

void Championship_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_CHAMPIONSHIP]);
}

void Championship_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_CHAMPIONSHIP]);
}

void ChampProfile_Select(void) {
    switch ((u8)gChampProfileChoice) {
        case 0:
            Fsm_Trigger(&gMenuFsm, 0x49);
            break;
        case 1:
            gSelectedProfileIdP1 = gProfileP1->id;
            Fsm_Trigger(&gMenuFsm, 0x4A);
            break;
        case 2:
        default:
            Fsm_Trigger(&gMenuFsm, 0x4B);
            break;
    }
}


void Championship_ResetSel(void) {
    gChampionshipSel = 0;
    gInChampionship = 0;
}

void Championship_LeaveNop(void) {

}

void Championship_Leave(void) {
    Menu_StartLeave(gMenuObjs[MENU_OBJ_CHAMPIONSHIP]);
    MenuCar_Hide(0);
    MenuGlobe_Hide();
    Menu_StartFadeOut();
}

void Championship_LeaveFrame(void) {
    Menu_Nop(gMenuObjs[MENU_OBJ_CHAMPIONSHIP]);
}

void Championship_MoveUp(void) {
    if ((u8)gChampionshipSel == 2) {
        MenuCar_ScaleTo100(0);
        MenuCar_MoveTo(0, 450, 450, 0);
    }
    if ((u8)gChampionshipSel == 5) {
        MenuGlobe_SpinSmall();
        MenuGlobe_MoveTo(675, 900, 0);
    }
    {
        u8 t = gChampionshipSel;
        gChampionshipSel = t != 0 ? t - 1 : 5;
    }
    if ((u8)gChampionshipSel == 2) {
        MenuCar_ScaleTo150(0);
        MenuCar_MoveTo(0, 460, 480, 0);
    }
    if ((u8)gChampionshipSel == 5) {
        MenuGlobe_SpinLarge();
        MenuGlobe_MoveTo(625, 825, 0);
    }
    Championship_UpdateArrows();
}

void Championship_MoveDown(void) {
    if ((u8)gChampionshipSel == 2) {
        MenuCar_ScaleTo100(0);
        MenuCar_MoveTo(0, 450, 450, 0);
    }
    if ((u8)gChampionshipSel == 5) {
        MenuGlobe_SpinSmall();
        MenuGlobe_MoveTo(675, 900, 0);
    }
    {
        u8 t = gChampionshipSel;
        if (t < 5) {
            gChampionshipSel = t + 1;
        } else {
            gChampionshipSel = 0;
        }
    }
    if ((u8)gChampionshipSel == 2) {
        MenuCar_ScaleTo150(0);
        MenuCar_MoveTo(0, 460, 480, 0);
    }
    if ((u8)gChampionshipSel == 5) {
        MenuGlobe_SpinLarge();
        MenuGlobe_MoveTo(625, 825, 0);
    }
    Championship_UpdateArrows();
}

void Championship_Confirm(void) {
    switch ((*(u8 *)&gChampionshipSel)) {
    case 0:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x4C);
        break;
    case 1:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x4E);
        break;
    case 2:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x46);
        break;
    case 3:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x45);
        break;
    case 4:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x47);
        break;
    default:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x3F);
        break;
    }
}

void Championship_Select(void) {
    switch ((u8)gChampionshipSel) {
        case 2:
            Fsm_Trigger(&gMenuFsm, 0x3B);
            break;
        case 3:
            Fsm_Trigger(&gMenuFsm, 0x3E);
            break;
        case 5:
            Fsm_Trigger(&gMenuFsm, 0x50);
            break;
        default:
            Fsm_Trigger(&gMenuFsm, 0x3F);
            break;
    }
}


void Cup_Prev(void) {
    if (gProfileP1->cupRace == 0) {
        sysSfxPlay(0x30, 1, 1.0f, 1.0f);
        do {
            if (gProfileP1->cup != 0) {
                gProfileP1->cup--;
            } else {
                gProfileP1->cup = 2;
            }
        } while (Cup_IsUnlocked(gProfileP1->cup) == 0);
        Cup_ResetProgress();
    }
}

void Cup_Next(void) {
    if (gProfileP1->cupRace == 0) {
        sysSfxPlay(0x31, 1, 1.0f, 1.0f);
        do {
            if (gProfileP1->cup < 2) {
                gProfileP1->cup++;
            } else {
                gProfileP1->cup = 0;
            }
        } while (Cup_IsUnlocked(gProfileP1->cup) == 0);
        Cup_ResetProgress();
    }
}


void ChampCarSelect_Prev(void) {
    if (gKeyRepeatCountP1 < 0x7C) {
        sysSfxPlay(0x30, 1, 1.0f, 1.0f);
        Player_PrevCar(0);
    }
}


void ChampCarSelect_Next(void) {
    if (gKeyRepeatCountP1 < 0x7C) {
        sysSfxPlay(0x31, 1, 1.0f, 1.0f);
        Player_NextCar(0);
    }
}


void ChampProfile_Prev(void) {
    sysSfxPlay(0x30, 1, 1.0f, 1.0f);
    if (gSaveLoaded) {
        if (gChampProfileChoice) {
            gChampProfileChoice--;
        } else {
            gChampProfileChoice = 2;
        }
    } else {
        do {
            if (gChampProfileChoice) {
                gChampProfileChoice--;
            } else {
                gChampProfileChoice = 2;
            }
        } while (gChampProfileChoice == 1);
    }
}

void ChampProfile_Next(void) {
    sysSfxPlay(0x31, 1, 1.0f, 1.0f);
    if (gSaveLoaded) {
        if (++gChampProfileChoice >= 3) {
            gChampProfileChoice = 0;
        }
    } else {
        do {
            if (++gChampProfileChoice >= 3) {
                gChampProfileChoice = 0;
            }
        } while (gChampProfileChoice == 1);
    }
}

void CupResults_Input(void) {
    Menu_HandlePad1(0x50);
}

void Cup_CheckFinished(void) {
    u8 *p = (u8 *)gProfileP1;

    gCupWon = 0;
    if (p[0x23] >= 6 || gCupTracks[p[0x22]][p[0x23]] == -1) {
        if ((u8)Cup_GetPosition(0) == 0) {
            Fsm_Trigger(&gMenuFsm, 0x52);
            gCupWon = 1;
        } else {
            Fsm_Trigger(&gMenuFsm, 0x53);
        }
    } else {
        Fsm_Trigger(&gMenuFsm, 0x54);
    }
}


void CupResults_Enter(void) {
    Menu_LoadBg(sBgCupResultsName);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_CUP_RESULTS]);
    Menu_StartFadeIn();
}

extern char sCupRankNameFmt[];
extern char sCupPointsFmt[];
extern char sMenuTimeFmt[];

void CupResults_SetupTexts(void) {
    char buf1[0x20];
    char buf2[0x40];
    u8 i;
    u8 pos;

    for (i = 0; i < 6; i++) {
        gProfileP1->cupPoints[i] += gRaceResult.r[i].points;
        gCupTotalTimes[i] += gRaceResult.r[i].lapTime[gRaceSetup.f19 - 1];
    }
    if (gProfileP1->cup == 2) {
        s32 y;
        for (i = 0; i < 3; i++) {
            if (i == 0) {
                sprintf(buf1, sMenuFmtStr, gProfileP1->name);
            } else {
                sprintf(buf1, sMenuFmtStr, gCarDisplayNames[gRaceSetup.p[i].car]);
            }
            pos = Cup_GetPosition(i);
            sprintf(buf2, sCupRankNameFmt, Cup_GetPositionNoTies(i) + 1, buf1);
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], pos, buf2, 100, y = pos * 0x19 + 0xF0, 0, 0, 0, 1, 255, 255, 255);
            sprintf(buf2, sCupPointsFmt, gProfileP1->cupPoints[i]);
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], pos + 6, buf2, 0x113, y, 0, 0, 0, 1, 255, 255, 255);
            sprintf(buf2, sMenuTimeFmt, Time_Minutes(gCupTotalTimes[i]), Time_Seconds(gCupTotalTimes[i]), Time_Hundredths(gCupTotalTimes[i]));
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], pos + 0xC, buf2, 0x15E, y, 0, 0, 0, 1, 255, 255, 255);
        }
        for (i = 3; i < 6; i++) {
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], i, sMenuBlankStr, 100, pos * 0x19 + 0xF0, 0, 0, 0, 1, 255, 255, 255);
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], i + 6, sMenuBlankStr, 0x113, pos * 0x19 + 0xF0, 0, 0, 0, 1, 255, 255, 255);
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], i + 0xC, sMenuBlankStr, 0x15E, pos * 0x19 + 0xF0, 0, 0, 0, 1, 255, 255, 255);
        }
    } else {
        for (i = 0; i < 6; i++) {
            s32 y2;
            if (i == 0) {
                sprintf(buf1, sMenuFmtStr, gProfileP1->name);
            } else {
                sprintf(buf1, sMenuFmtStr, gCarDisplayNames[gRaceSetup.p[i].car]);
            }
            pos = Cup_GetPosition(i);
            sprintf(buf2, sCupRankNameFmt, Cup_GetPositionNoTies(i) + 1, buf1);
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], pos, buf2, 100, y2 = pos * 0x19 + 0xF0, 0, 0, 0, 1, 255, 255, 255);
            sprintf(buf2, sCupPointsFmt, gProfileP1->cupPoints[i]);
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], pos + 6, buf2, 0x113, y2, 0, 0, 0, 1, 255, 255, 255);
            sprintf(buf2, sMenuTimeFmt, Time_Minutes(gCupTotalTimes[i]), Time_Seconds(gCupTotalTimes[i]), Time_Hundredths(gCupTotalTimes[i]));
            Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], pos + 0xC, buf2, 0x15E, y2, 0, 0, 0, 1, 255, 255, 255);
        }
    }
    Menu_SetText(gMenuObjs[MENU_OBJ_CUP_RESULTS], 0x12, gLangText[LANG_CURRENT_STANDINGS], 200, 200, 0, 0, 1, 1, 255, 255, 255);
}

void CupResults_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_CUP_RESULTS]);
}

void CupResults_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_CUP_RESULTS], MENU_OBJ_CUP_RESULTS);
}

void CupResults_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_CUP_RESULTS], -1, -1, -1, -1, -1, -1, gMenuHideText);
    Menu_EndFrame();
}

void CupResults_Leave(void) {
    Menu_StartFadeOut();
}

void CupResults_LeaveFrame(void) {

}

void RaceWin_Input(void) {
    if ((u32)sysTimeGetMillis() > (u32)(gRaceEndShowTime + 5000)) {
        Menu_HandlePad1(0x50);
    }
}

void RaceWin_Enter(void) {
    Menu_LoadBg(sBgRaceWinName);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_RACE_WIN]);
    Menu_StartFadeIn();
    gRaceEndShowTime = sysTimeGetMillis();
}

void RaceWin_SetupTexts(void) {
    s32 buf[16];
    char *fmt = sMenuFmtStr;

    sprintf((char *)buf, fmt, gLangText[LANG_CUP_VICTORY]);
    Menu_SetText(gMenuObjs[MENU_OBJ_RACE_WIN], 0, buf, 320, 210, 0, 2, 1, 1, 255, 255, 255);
    sprintf((char *)buf, sMenuFmtStrStr, gProfileP1->name, gLangText[LANG_HAS]);
    Menu_SetText(gMenuObjs[MENU_OBJ_RACE_WIN], 1, buf, 320, 240, 0, 2, 1, 1, 255, 255, 255);
    sprintf((char *)buf, fmt, gLangText[LANG_MAD_SKILLS]);
    Menu_SetText(gMenuObjs[MENU_OBJ_RACE_WIN], 2, buf, 320, 270, 0, 2, 1, 1, 255, 255, 255);
}

void RaceWin_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_RACE_WIN]);
}

void RaceWin_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_RACE_WIN], MENU_OBJ_RACE_WIN);
}

void RaceWin_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_RACE_WIN], -1, -1, -1, -1, -1, -1, gMenuHideText);
    Menu_EndFrame();
}

void RaceWin_Leave(void) {
    Menu_StartFadeOut();
}

void RaceWin_LeaveFrame(void) {

}

void RaceLose_Input(void) {
    if ((u32)sysTimeGetMillis() > (u32)(gRaceEndShowTime + 5000)) {
        Menu_HandlePad1(0x50);
    }
}


void RaceLose_Enter(void) {
    Menu_LoadBg(sBgRaceLoseName);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_RACE_LOSE]);
    Menu_StartFadeIn();
    gRaceEndShowTime = sysTimeGetMillis();
}

void RaceLose_SetupTexts(void) {
    s32 buf[16];

    sprintf((char *)buf, sRaceLoseLine1);
    Menu_SetText(gMenuObjs[MENU_OBJ_RACE_LOSE], 0, buf, 320, 210, 0, 2, 1, 1, 255, 255, 255);
    sprintf((char *)buf, sRaceLoseLine2Fmt, gProfileP1->name);
    Menu_SetText(gMenuObjs[MENU_OBJ_RACE_LOSE], 1, buf, 320, 240, 0, 2, 1, 1, 255, 255, 255);
    sprintf((char *)buf, sRaceLoseLine3);
    Menu_SetText(gMenuObjs[MENU_OBJ_RACE_LOSE], 2, buf, 320, 270, 0, 2, 1, 1, 255, 255, 255);
}


void RaceLose_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_RACE_LOSE]);
}

void RaceLose_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_RACE_LOSE], MENU_OBJ_RACE_LOSE);
}

void RaceLose_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_RACE_LOSE], -1, -1, -1, -1, -1, -1, gMenuHideText);
    Menu_EndFrame();
}

void RaceLose_Leave(void) {
    Menu_StartFadeOut();
}

void RaceLose_LeaveFrame(void) {

}

void CupQuit_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_CUP_QUIT]);
}

void CupQuit_Enter(void) {
    MenuObj **p = &gMenuObjs[MENU_OBJ_CUP_QUIT];

    gCupQuitChoice = 3;
    Menu_SetText(*p, 0, sCupQuitLine1, 320, 160, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(*p, 1, sCupQuitLine2, 320, 190, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(*p, 2, gLangText[LANG_YES], 320, 235, 0, 0, 1, 1, 127, 127, 127);
    Menu_SetText(*p, 3, gLangText[LANG_NO], 320, 265, 0, 0, 1, 1, 127, 127, 127);
    Menu_StartEnter(*p);
}

void CupQuit_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_CUP_QUIT], gCupQuitChoice, -1, -1, -1, -1, -1, 0);
    Menu_EndFrame();
}

void CupQuit_Confirm(void) {
    if ((u8)gCupQuitChoice == 3) {
        Menu_StartFadeIn();
        Fsm_Trigger(&gMenuFsm, 0x11);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x4F);
    }
}


void CupQuit_MoveToYes(void) {
    gCupQuitChoice = 2;
}

void CupQuit_MoveToNo(void) {
    gCupQuitChoice = 3;
}

void CupQuit_Input(void) {
    if (*(u8 *)&gCupQuitChoice == 3) {
        Menu_HandlePad1(0x11);
    } else {
        Menu_HandlePad1(0x12);
    }
}


void Garage_DrawStatBars(GarageStats s, s32 x) {
    u16 i;
    u8 r;
    u8 g;
    u8 b;

    for (i = 0; i < (u8) (s.red / 5); i++) {
        Menu_DrawChar(0x9A, 0, x + i * 3, 0x9D, 1, 0xF0, 0, 0x14);
    }
    for (i = 0; i < (u8) (s.green / 5); i++) {
        Menu_DrawChar(0x9A, 0, x + i * 3, 0xB3, 1, 0, 0xF0, 0x14);
    }
    for (i = 0; i < (u8) (s.blue / 5); i++) {
        Menu_DrawChar(0x9A, 0, x + i * 3, 0xC8, 1, 0x14, 0, 0xF0);
    }
    if (s.level >= 0) {
        switch (s.level) {
            case 0:
                r = 0x4E;
                g = 0xB0;
                b = 0x53;
                break;
            case 1:
                r = 0xF6;
                g = 0xF6;
                b = 0x24;
                break;
            case 2:
                r = 0xF0;
                g = 0x28;
                b = 0x28;
                break;
            default:
                r = 0xF0;
                g = 0x46;
                b = 0xB4;
                break;
        }
        for (i = 0; i < (s.level + 1) * 12; i++) {
            Menu_DrawChar(0x9A, 0, x + i * 3, 0xDF, 1, r, g, b);
        }
    }
}

/* Draws the stat bars of each player's car: one set in single-player mode, two in two-player mode. */
void Garage_DrawStats(void) {
    if (gNumPlayers == 1) {
        Garage_DrawStatBars(gGarageStatsP1, 0x15C);
    } else {
        Garage_DrawStatBars(gGarageStatsP1, 0x8A);
        if (gNumPlayers == 2) {
            Garage_DrawStatBars(gGarageStatsP2, 0x15C);
        }
    }
}

void Garage_StartTimerP1(void) {
    gGarageInfoTimeP1 = sysTimeGetMillis();
}

void Garage_StartTimerP2(void) {
    gGarageInfoTimeP2 = sysTimeGetMillis();
}

void Garage_ToggleInfo(void) {
    s32 (**fp)() = &sysTimeGetMillis;

    if ((u32)(*fp)() > (u32)(gGarageInfoTimeP1 + 3000)) {
        Fsm_Trigger(&gMenuFsm, 0x5A);
        gGarageInfoPageP1 = gGarageInfoPageP1 == 0;
    }
    if (gNumPlayers == 2 && (u32)(*fp)() > (u32)(gGarageInfoTimeP2 + 3000)) {
        Fsm_Trigger(&gMenuFsm, 0x5B);
        gGarageInfoPageP2 = gGarageInfoPageP2 == 0;
    }
}


extern CarInfoText gCarNames[41];
/* Player 1's save slot panel: the slot's record lines, or the empty-slot text. */
void Garage_SetCarTextsP1(void) {
    if (gGarageReadyP1 == 0) {
        if ((u8)Car_IsUnlocked(gGarageCarP1, gProfileP1) != 0) {
            Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 0, (s32 *)gCarNames[gGarageCarP1].line[0], 204, 360, 0, 0, 1, 1, 255, 255, 255);
            if (gGarageInfoPageP1 == 0) {
                Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 1, (s32 *)gCarNames[gGarageCarP1].line[1], 204, 385, 0, 0, 1, 1, 255, 255, 255);
                Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 2, (s32 *)gCarNames[gGarageCarP1].line[2], 204, 410, 0, 0, 1, 1, 255, 255, 255);
            } else {
                Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 1, (s32 *)gCarNames[gGarageCarP1].line[3], 204, 385, 0, 0, 1, 1, 255, 255, 255);
                Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 2, (s32 *)gCarNames[gGarageCarP1].line[4], 204, 410, 0, 0, 1, 1, 255, 255, 255);
            }
        } else {
            Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 0, gLangText[LANG_MYSTERY_CAR], 204, 360, 0, 0, 1, 1, 255, 255, 255);
            Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 1, gLangText[LANG_CAR_LOCKED_1], 204, 385, 0, 0, 1, 1, 255, 255, 255);
            Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 2, gLangText[LANG_CAR_LOCKED_2], 204, 410, 0, 0, 1, 1, 255, 255, 255);
        }
    }
}

/* Player 2's save slot panel: the slot's record lines, or the empty-slot text. */
void Garage_SetCarTextsP2(void) {
    if (gGarageReadyP2 == 0) {
        if ((u8)Car_IsUnlocked(gGarageCarP2, gProfileP2) != 0) {
            Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 0, (s32 *)gCarNames[gGarageCarP2].line[0], 444, 360, 0, 0, 1, 1, 255, 255, 255);
            if (gGarageInfoPageP2) {
                Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 1, (s32 *)gCarNames[gGarageCarP2].line[1], 444, 385, 0, 0, 1, 1, 255, 255, 255);
                Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 2, (s32 *)gCarNames[gGarageCarP2].line[2], 444, 410, 0, 0, 1, 1, 255, 255, 255);
            } else {
                Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 1, (s32 *)gCarNames[gGarageCarP2].line[3], 444, 385, 0, 0, 1, 1, 255, 255, 255);
                Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 2, (s32 *)gCarNames[gGarageCarP2].line[4], 444, 410, 0, 0, 1, 1, 255, 255, 255);
            }
        } else {
            Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 0, gLangText[LANG_MYSTERY_CAR], 444, 360, 0, 0, 1, 1, 255, 255, 255);
            Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 1, gLangText[LANG_CAR_LOCKED_1], 444, 385, 0, 0, 1, 1, 255, 255, 255);
            Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 2, gLangText[LANG_CAR_LOCKED_2], 444, 410, 0, 0, 1, 1, 255, 255, 255);
        }
    }
}

void Garage_CheckReady(void) {
    if (((gNumPlayers == 1) && (gGarageReadyP1 != 0)) || ((gNumPlayers == 2) && (gGarageReadyP1 != 0) && (gGarageReadyP2 != 0))) {
        Fsm_Trigger((s32) &gMenuFsm, 0x59);
    }
}

void Garage_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_GARAGE_P1]);
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_GARAGE_P2]);
}

void Garage_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_GARAGE_P1]);
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_GARAGE_P2]);
}

void Garage_DispatchPlayers(void) {
    if (gNumPlayers == 1 || *(u8 *)&gInChampionship != 0) {
        Fsm_Trigger(&gMenuFsm, 0x57);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x58);
    }
}


void Garage1_Enter(void) {
    Menu_LoadBg(&sBgGarage1Name);
    Menu_StartFadeIn();
    MenuCar_Show(0);
    MenuCar_ScaleTo200(0);
    MenuCar_MoveTo(0, 0x1A9, 0x20D, 0);
    (*(s8 *)&gGarageReadyP1) = 0;
    gGarageDirtyP1 = 1;
    gKeyRepeatCountP1 = 0;
    Menu_StartEnter(gMenuObjs[MENU_OBJ_GARAGE_P1]);
    gGarageCarP1 = gProfileP1->car;
}

void Garage_Enter(void) {
    Menu_LoadBg(&sBgGarageName);
    Menu_StartFadeIn();
    gKeyRepeatCountP1 = 0;
    gKeyRepeatCountP2 = 0;
    MenuCar_Show(0);
    MenuCar_ScaleTo175(0);
    MenuCar_MoveTo(0, 0x186, 0x262, 0);
    MenuCar_Show(1);
    MenuCar_ScaleTo175(1);
    MenuCar_MoveTo(1, 0x262, 0x262, 0);
    (*(s8 *)&gGarageReadyP1) = 0;
    (*(s8 *)&gGarageReadyP2) = 0;
    gGarageDirtyP1 = 1;
    gGarageDirtyP2 = 1;
    Menu_StartEnter(gMenuObjs[MENU_OBJ_GARAGE_P1]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_GARAGE_P2]);
    gGarageCarP1 = gProfileP1->car;
    gGarageCarP2 = gProfileP2->car;
}

void Garage_InputP1(u16 id) {
    if (gCarModelReadyP1) {
        Menu_HandlePad1(id);
        if ((u8)Menu_IsKeyHeld(0, 14)) {
            if ((u8)KeyRepeat_IsDue(0)) {
                Fsm_Trigger(&gMenuFsm, 6);
            KeyRepeat_Accelerate(0);
            KeyRepeat_Stamp(0);
            gGarageKeyHeldP1 = 1;
            gKeyRepeatCountP1++;
            }
        } else if ((u8)Menu_IsKeyHeld(0, 15)) {
            if ((u8)KeyRepeat_IsDue(0)) {
                Fsm_Trigger(&gMenuFsm, 8);
            KeyRepeat_Accelerate(0);
            KeyRepeat_Stamp(0);
            gGarageKeyHeldP1 = 1;
            gKeyRepeatCountP1++;
            }
        } else {
            KeyRepeat_ResetP1();
            gGarageKeyHeldP1 = 0;
            gKeyRepeatCountP1 = 0;
        }
    }
}

void Garage_InputP2(u16 id) {
    if (gCarModelReadyP2) {
        Menu_HandlePad2(id);
        if ((u8)Menu_IsKeyHeld(1, 14)) {
            if ((u8)KeyRepeat_IsDue(1)) {
                Fsm_Trigger(&gMenuFsm, 7);
            KeyRepeat_Accelerate(1);
            KeyRepeat_Stamp(1);
            gGarageKeyHeldP2 = 1;
            gKeyRepeatCountP2++;
            }
        } else if ((u8)Menu_IsKeyHeld(1, 15)) {
            if ((u8)KeyRepeat_IsDue(1)) {
                Fsm_Trigger(&gMenuFsm, 9);
            KeyRepeat_Accelerate(1);
            KeyRepeat_Stamp(1);
            gGarageKeyHeldP2 = 1;
            gKeyRepeatCountP2++;
            }
        } else {
            if (gGarageKeyHeldP2) {
                KeyRepeat_ResetP2();
                gGarageKeyHeldP2 = 0;
                gKeyRepeatCountP2 = 0;
            }
        }
    }
}

void Garage_Input(void) {
    s16 a;
    s16 b;

    if (gNumPlayers == 2) {
        b = 0x10;
        /* TODO(match-debt): branchless form of (gGarageReadyP1 == 0 ? 0x50 : 0x20); the ternary does not match. */
        a = (-(gGarageReadyP1 == 0) & 0x30) | 0x20;
        if (gGarageReadyP2 != 0) {
            b = 0x20;
        }
        if (gGarageInputFlip == 0) {
            Garage_InputP1(a);
            Garage_InputP2(b);
            gGarageInputFlip = 1;
            return;
        }
        Garage_InputP2(b);
        Garage_InputP1(a);
        gGarageInputFlip = 0;
        return;
    }
    if (gGarageReadyP1 == 0) {
        Garage_InputP1(0x70);
    }
}

void Garage_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_GARAGE_P1], 0xEU);
    if (gNumPlayers == 2) {
        Menu_Animate(gMenuObjs[MENU_OBJ_GARAGE_P2], 0xFU);
    }
}


void Garage_SetupTexts(void) {
    u8 cur;
    u8 i;
    u8 prev;
    u8 next;
    u8 new_var;
    s32 *tPrev;
    s32 *tCur;
    s32 *tNext;
    u8 ok;
    u8 dim = 100;

    if (gGarageReadyP1 != 0) {
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 0, sMenuBlankStr, 0xCC, 0x168, 0, 0, 1, 1, dim, dim, dim);
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 1, (s32 *)gCarNames[gGarageCarP1].line[0], 0xCC, 0x181, 0, 0, 1, 1, 255, 255, 255);
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 2, sMenuBlankStr, 0xCC, 0x19A, 0, 0, 1, 1, dim, dim, dim);
    } else if (*(u8 *)&gGarageDirtyP1 != 0) {
        i = gGarageCarP1;
        gGarageDirtyP1 = 0;
        if ((i - 1) < 0) {
            prev = 0x28;
            cur = i;
            next = cur + 1;
        } else if ((i + 1) >= 0x29) {
            prev = i - 1;
            cur = i;
            next = 0;
        } else {
            prev = i - 1;
            cur = i;
            next = cur + 1;
        }
        ok = Car_IsUnlocked(prev, gProfileP1);
        if (ok == 0) {
            tPrev = gLangText[LANG_MYSTERY_CAR];
        } else {
            tPrev = gCarDisplayNames[prev];
        }
        ok = Car_IsUnlocked(cur, gProfileP1);
        if (ok == 0) {
            tCur = gLangText[LANG_MYSTERY_CAR];
        } else {
            tCur = gCarDisplayNames[cur];
        }
        ok = Car_IsUnlocked(next, gProfileP1);
        if (ok == 0) {
            tNext = gLangText[LANG_MYSTERY_CAR];
        } else {
            tNext = gCarDisplayNames[next];
        }
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 0, tPrev, 0xCC, 0x168, 0, 0, 1, 1, dim, dim, dim);
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 1, tCur, 0xCC, 0x181, 0, 0, 1, 1, 255, 255, 255);
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P1], 2, tNext, 0xCC, 0x19A, 0, 0, 1, 1, dim, dim, dim);
    }
    if (gNumPlayers != 2) {
        return;
    }
    if (gGarageReadyP2 != 0) {
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 0, sMenuBlankStr, 0x1BC, 0x168, 0, 0, 1, 1, dim, dim, dim);
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 1, (s32 *)gCarNames[gGarageCarP2].line[0], 0x1BC, 0x181, 0, 0, 1, 1, 255, 255, 255);
        Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 2, sMenuBlankStr, 0x1BC, 0x19A, 0, 0, 1, 1, dim, dim, dim);
        return;
    }
    if (*(u8 *)&gGarageDirtyP2 == 0) {
        return;
    }
    i = gGarageCarP2;
    new_var = i;
    gGarageDirtyP2 = 0;
    if ((i - 1) < 0) {
        prev = 0x28;
        cur = new_var;
        next = cur + 1;
    } else if ((new_var + 1) >= 0x29) {
        prev = new_var - 1;
        cur = new_var;
        next = 0;
    } else {
        prev = new_var - 1;
        cur = new_var;
        next = cur + 1;
    }
    ok = Car_IsUnlocked(prev, gProfileP2);
    if (ok == 0) {
        tPrev = gLangText[LANG_MYSTERY_CAR];
    } else {
        tPrev = gCarDisplayNames[prev];
    }
    ok = Car_IsUnlocked(cur, gProfileP2);
    if (ok == 0) {
        tCur = gLangText[LANG_MYSTERY_CAR];
    } else {
        tCur = gCarDisplayNames[cur];
    }
    ok = Car_IsUnlocked(next, gProfileP2);
    if (ok == 0) {
        tNext = gLangText[LANG_MYSTERY_CAR];
    } else {
        tNext = gCarDisplayNames[next];
    }
    Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 0, tPrev, 0x1BC, 0x168, 0, 0, 1, 1, dim, dim, dim);
    Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 1, tCur, 0x1BC, 0x181, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText(gMenuObjs[MENU_OBJ_GARAGE_P2], 2, tNext, 0x1BC, 0x19A, 0, 0, 1, 1, dim, dim, dim);
}

extern s32 sMysteryModelName;
extern f32 gGarageMysteryAngleP1;
extern f32 gGarageMysteryAngleP2;
void Garage_Draw(void) {
    u8 id;
    f32 twoPi;
    s32 *p;

    Menu_SetupCamera();
    if (gCarModelReadyP1 == 0) {
        gCarModelReadyP1 = sysModelPollLoad(0);
    }
    if (gCarModelReadyP2 == 0) {
        gCarModelReadyP2 = sysModelPollLoad(1);
    }
    Menu_UpdateFade();
    if (gMenuHideText == 0) {
        Garage_DrawStats();
    }
    p = (s32 *)&gMenuObjs[MENU_OBJ_GARAGE_P1];
    Menu_Draw(*p, -1, -1, -1, -1, -1, -1, gMenuHideText);
    if ((u8)Car_IsUnlocked(gGarageCarP1, gProfileP1)) {
        if (gCarModelReadyP1) {
            MenuCar_Draw(0, gCarPreviewOffsetP1);
        }
    } else if (gMenuHideText == 0) {
        id = NameList_Find(&sMysteryModelName);
        twoPi = 6.28318f;
        gGarageMysteryAngleP1 += Menu_DeltaSeconds(6) * 1.256636f;
        while (twoPi < gGarageMysteryAngleP1) {
            gGarageMysteryAngleP1 -= twoPi;
        }
        if (gNumPlayers == 1) {
            Menu_DrawModel(id, MenuPos_ToWorldX(330), MenuPos_ToWorldY(460), 0.0f, -1.3962624f, 0.0f, gGarageMysteryAngleP1, 2.0f);
        } else {
            Menu_DrawModel(id, MenuPos_ToWorldX(330), MenuPos_ToWorldY(640), 0.0f, -1.3962624f, 0.0f, gGarageMysteryAngleP1, 1.5f);
        }
    }
    if (gNumPlayers == 2) {
        p = (s32 *)&gMenuObjs[MENU_OBJ_GARAGE_P2];
        Menu_Draw(*p, -1, -1, -1, -1, -1, -1, gMenuHideText);
        if ((u8)Car_IsUnlocked(gGarageCarP2, gProfileP2)) {
            if (gCarModelReadyP2) {
                MenuCar_Draw(1, gCarPreviewOffsetP2);
            }
        } else if (gMenuHideText == 0) {
            id = NameList_Find(&sMysteryModelName);
            twoPi = 6.28318f;
            gGarageMysteryAngleP2 += Menu_DeltaSeconds(7) * 1.256636f;
            while (twoPi < gGarageMysteryAngleP2) {
                gGarageMysteryAngleP2 -= twoPi;
            }
            Menu_DrawModel(id, MenuPos_ToWorldX(700), MenuPos_ToWorldY(640), 0.0f, -1.3962624f, 0.0f, gGarageMysteryAngleP2, 1.5f);
        }
    }
    Menu_EndFrame();
}

void Garage_CancelP1(void) {
    if (gGarageReadyP1 != 0) {
        gGarageReadyP1 = 0;
        gGarageDirtyP1 = 1;
        MenuCar_ScaleTo175(0U);
        MenuCar_MoveTo(0U, 0x186, 0x262, 0);
        Menu_Advance();
        return;
    }
    Fsm_Trigger((s32) &gMenuFsm, 0x5C);
}

void Garage_CancelP2(void) {
    if (gGarageReadyP2 != 0) {
        gGarageReadyP2 = 0;
        gGarageDirtyP2 = 1;
        MenuCar_ScaleTo175(1U);
        MenuCar_MoveTo(1U, 0x262, 0x262, 0);
    }
    Menu_Advance();
}

void Garage_ConfirmP1(void) {
    if ((u8)Car_IsUnlocked(gGarageCarP1, gProfileP1) != 0) {
        gProfileP1->car = gGarageCarP1;
        gGarageReadyP1 = 1;
        if (gNumPlayers == 2) {
            MenuCar_MoveTo(0, 325, 650, 0);
            MenuCar_ScaleTo100(0);
        }
    } else {
        sysSfxPlay(0x35, 1, 1.0f, 1.0f);
        Garage_SetCarTextsP1();
    }
}

void Garage_ConfirmP2(void) {
    if (gNumPlayers != 1) {
        if ((u8)Car_IsUnlocked(gGarageCarP2, gProfileP2) != 0) {
            gProfileP2->car = gGarageCarP2;
            gGarageReadyP2 = 1;
            MenuCar_MoveTo(1, 675, 650, 0);
            MenuCar_ScaleTo100(1);
        } else {
            sysSfxPlay(0x35, 1, 1.0f, 1.0f);
            Garage_SetCarTextsP2();
        }
    }
}


void GarageCar_LoadP1(void) {
    u8 buf[0x40];
    u8 big[0x118];

    if ((u8)Car_IsUnlocked(gGarageCarP1, gProfileP1) != 0) {
        sysModelLoadAsync(0, gCarModelNames[gGarageCarP1], 1);
        sysCarInfoLoad(gCarModelNames[gGarageCarP1], big, buf);
        sysModelPostLoad();
        gCarPreviewOffsetP1 = *(Vec3f *)(big + 0x80);
        gCarModelReadyP1 = 0;
        gGarageStatsP1.red = big[0x110];
        gGarageStatsP1.green = big[0x112];
        gGarageStatsP1.blue = big[0x111];
        gGarageStatsP1.level = big[0x113];
    } else {
        gGarageStatsP1.level = -1;
        gGarageStatsP1.red = 0;
        gGarageStatsP1.green = 0;
        gGarageStatsP1.blue = 0;
        gCarModelReadyP1 = 1;
    }
}

void GarageCar_FreeP1(void) {
    if (Car_IsUnlocked(gGarageCarP1, gProfileP1) & 0xFF) {
        sysModelPreFree();
        sysModelFree(0);
    }
}

void GarageCar_LoadP2(void) {
    u8 buf[0x40];
    u8 big[0x118];

    if (gNumPlayers != 2) {
        return;
    }
    if ((u8)Car_IsUnlocked(gGarageCarP2, gProfileP2) != 0) {
        sysModelLoadAsync(1, gCarModelNames[gGarageCarP2], 1);
        sysCarInfoLoad(gCarModelNames[gGarageCarP2], big, buf);
        sysModelPostLoad();
        gCarPreviewOffsetP2 = *(Vec3f *)(big + 0x80);
        gCarModelReadyP2 = 0;
        gGarageStatsP2.red = big[0x110];
        gGarageStatsP2.green = big[0x112];
        gGarageStatsP2.blue = big[0x111];
        gGarageStatsP2.level = big[0x113];
    } else {
        gGarageStatsP2.level = -1;
        gGarageStatsP2.red = 0;
        gGarageStatsP2.green = 0;
        gGarageStatsP2.blue = 0;
        gCarModelReadyP2 = 1;
    }
}


void GarageCar_FreeP2(void) {
    if ((gNumPlayers == 2) && (Car_IsUnlocked(gGarageCarP2, gProfileP2) & 0xFF)) {
        sysModelPreFree();
        sysModelFree(1);
    }
}

void Garage_NextCarP1(void) {
    if (gGarageReadyP1 == 0 && gKeyRepeatCountP1 < 0x7C) {
        if (++gGarageCarP1 > 40) {
            gGarageCarP1 = 0;
        }
        gGarageDirtyP1 = 1;
        sysSfxPlay(0x2F, 1, 1.0f, 1.0f);
    }
}


void Garage_NextCarP2(void) {
    if (gGarageReadyP2 == 0 && *(u8 *)&gKeyRepeatCountP2 < 0x7C) {
        if (++gGarageCarP2 > 40) {
            gGarageCarP2 = 0;
        }
        gGarageDirtyP2 = 1;
        sysSfxPlay(0x2F, 1, 1.0f, 1.0f);
    }
}


void Garage_PrevCarP1(void) {
    if (gGarageReadyP1 == 0 && gKeyRepeatCountP1 < 0x7C) {
        if (gGarageCarP1 == 0) {
            gGarageCarP1 = 40;
        } else {
            gGarageCarP1 -= 1;
        }
        gGarageDirtyP1 = 1;
        sysSfxPlay(0x2E, 1, 1.0f, 1.0f);
    }
}


void Garage_PrevCarP2(void) {
    if (gGarageReadyP2 == 0 && *(u8 *)&gKeyRepeatCountP2 < 0x7C) {
        if (gGarageCarP2 == 0) {
            gGarageCarP2 = 40;
        } else {
            gGarageCarP2 -= 1;
        }
        gGarageDirtyP2 = 1;
        sysSfxPlay(0x2E, 1, 1.0f, 1.0f);
    }
}


void Garage_Leave(void) {
    MenuCar_MoveTo(0U, 0x1F4, 0x1F4, 0);
    MenuCar_Hide(0U);
    Menu_StartLeave(gMenuObjs[MENU_OBJ_GARAGE_P1]);
    if (gNumPlayers == 2) {
        MenuCar_Hide(1U);
        MenuCar_MoveTo(1U, 0x1F4, 0x1F4, 0);
        Menu_StartLeave(gMenuObjs[MENU_OBJ_GARAGE_P2]);
    }
    Menu_StartFadeOut();
}

void Garage_LeaveFrame(void) {
    Menu_Nop(gMenuObjs[MENU_OBJ_GARAGE_P1]);
    if (gNumPlayers == 2) {
        Menu_Nop(gMenuObjs[MENU_OBJ_GARAGE_P2]);
    }
}

void Options_UpdateSongTexts(void) {
    MenuObj *t = gMenuObjs[MENU_OBJ_OPTIONS];
    u8 j;

    for (j = 0; j < t->nModels; j++) {
        if (strcmp(t->models[j].name, sArrowDownName) == 0) {
            t->modelStates[j].pos.x = MenuPos_ToWorldX(gMusicMode * 185 + 460);
            t->modelStates[j].pos.y = MenuPos_ToWorldY(725);
            t->modelStates[j].targetX = t->modelStates[j].pos.x;
            t->modelStates[j].targetY = t->modelStates[j].pos.y;
        }
    }
    if (gMusicMode == 2) {
        Menu_SetText((s32)t, 0, gLangText[LANG_SONG], 73, 418, 0, 1, 0, 1, 127, 127, 127);
    } else {
        Menu_SetText((s32)t, 0, sMenuBlankStr, 73, 414, 0, 1, 0, 1, 127, 127, 127);
    }
    Menu_SetText((s32)t, 1, Jukebox_GetArtist((u8)gMenuSong), 426, 385, 0, 0, 1, 1, 255, 255, 255);
    Menu_SetText((s32)t, 2, Jukebox_GetTitle((u8)gMenuSong), 426, 410, 0, 0, 1, 1, 255, 255, 255);
}

void Options_Enter(void) {
    Menu_LoadBg(&sBgOptionsName);
    Menu_StartFadeIn();
    Menu_StartEnter(gMenuObjs[MENU_OBJ_OPTIONS]);
    Options_UpdateSongTexts();
    Menu_ResetTicker(&gOptionsTicker);
}

void Options_Input(void) {
    u16 a = 0x63;

    switch (gOptionsSel) {
        case 4:
        case 5:
        case 6:
            a = 0x73;
            break;
        case 7:
            if (gMusicMode != 0) {
                a = 0x67;
            }
            if (gMusicMode < 2) {
                a |= 8;
            }
            break;
        case 8:
            a = 0x6F;
            break;
    }
    Menu_HandlePad1(a);
}


void Options_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_OPTIONS], 0x10U);
}

void Options_Draw(void) {
    u8 t;
    Menu_SetupCamera();
    Menu_UpdateFade();
    t = gOptionsSel;
    Menu_Draw(gMenuObjs[MENU_OBJ_OPTIONS], -(t != 8), (s8)t, -1, -1, -1, -1, gMenuHideText);
    if (gMenuHideText == 0) {
        Menu_DrawTicker(&gOptionsTicker);
    }
    Menu_EndFrame();
}

void Options_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_OPTIONS]);
}

void Options_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_OPTIONS]);
}

void Options_CheckSlider(void) {
    if (gOptionsSel < 4) {
        sysInputUpdate(0);
        if ((u8)Menu_IsKeyHeld(0, 0x10) != 0) {
            Fsm_Trigger(&gMenuFsm, 0x5D);
        } else if ((u8)Menu_IsKeyHeld(0, 0x11) != 0) {
            Fsm_Trigger(&gMenuFsm, 0x5E);
        } else {
            Fsm_Trigger(&gMenuFsm, 0x11);
        }
    }
}

void Options_PreviewVolume(void) {
    switch (gOptionsSel) {
        case 2:
            sysSfxPlay(0x38, 1, gActiveSave->sfxVolume / 255.0f, 1.0f);
            break;
        case 3:
            sysSfxPlay(0x37, 1, gActiveSave->voiceVolume / 255.0f, 1.0f);
            break;
        case 1:
            break;
    }
}


void Options_Left(void) {
    switch (gOptionsSel) {
    case 7:
        if (gMusicMode != 0) {
            gMusicMode -= 1;
            Options_UpdateSongTexts();
            return;
        }
        return;
    case 8:
        Song_Prev();
        Options_UpdateSongTexts();
        Music_StopMenuTrack();
        gMenuMusicTrack = (*(u8 *)&gMenuSong);
        Music_StartMenuTrack();
        break;
    }
}

void Options_Right(void) {
    switch (gOptionsSel) {
    case 7:
        if ((u8) gMusicMode < 2U) {
            gMusicMode += 1;
            Options_UpdateSongTexts();
            return;
        }
        return;
    case 8:
        Song_Next();
        Options_UpdateSongTexts();
        Music_StopMenuTrack();
        gMenuMusicTrack = (*(u8 *)&gMenuSong);
        Music_StartMenuTrack();
        break;
    }
}

void Options_Decrease(void) {
    switch (gOptionsSel) {
    case 0:
        if (gActiveSave->option0 > 10) {
            gActiveSave->option0 -= 10;
            sysSfxPlay(0x30, 1, 1.0f, 1.0f);
        } else {
            gActiveSave->option0 = 0;
        }
        break;
    case 1:
        if (gActiveSave->musicVolume > 10) {
            gActiveSave->musicVolume -= 10;
        } else {
            gActiveSave->musicVolume = 0;
        }
        sysAudioSetMusicVolume(gActiveSave->musicVolume);
        break;
    case 2:
        if (gActiveSave->sfxVolume > 10) {
            gActiveSave->sfxVolume -= 10;
        } else {
            gActiveSave->sfxVolume = 0;
        }
        break;
    case 3:
        if (gActiveSave->voiceVolume > 10) {
            gActiveSave->voiceVolume -= 10;
        } else {
            gActiveSave->voiceVolume = 0;
        }
        break;
    }
}

void Options_Increase(void) {
    switch (gOptionsSel) {
    case 0:
        if (gActiveSave->option0 < 245) {
            gActiveSave->option0 += 10;
            sysSfxPlay(0x31, 1, 1.0f, 1.0f);
        } else {
            gActiveSave->option0 = 255;
        }
        break;
    case 1:
        if (gActiveSave->musicVolume < 245) {
            gActiveSave->musicVolume += 10;
        } else {
            gActiveSave->musicVolume = 255;
        }
        sysAudioSetMusicVolume(gActiveSave->musicVolume);
        break;
    case 2:
        if (gActiveSave->sfxVolume < 245) {
            gActiveSave->sfxVolume += 10;
        } else {
            gActiveSave->sfxVolume = 255;
        }
        break;
    case 3:
        if (gActiveSave->voiceVolume < 245) {
            gActiveSave->voiceVolume += 10;
        } else {
            gActiveSave->voiceVolume = 255;
        }
        break;
    }
}

/* Steps the menu cursor gOptionsSel down; from 0 it wraps to 8 when gMusicMode == 2, else to 7. */
void Options_MoveUp(void) {
    if (gOptionsSel != 0) {
        gOptionsSel--;
    } else if (gMusicMode == 2) {
        gOptionsSel = 8;
    } else {
        gOptionsSel = 7;
    }
}

void Options_MoveDown(void) {
    if (gMusicMode == 2) {
        if (gOptionsSel < 8) {
            gOptionsSel++;
        } else {
            gOptionsSel = 0;
        }
    } else {
        if (gOptionsSel < 7) {
            gOptionsSel++;
        } else {
            gOptionsSel = 0;
        }
    }
}


void Options_ResetSel(void) {
    gOptionsSel = 0;
}

void Options_LayoutColorBars(void) {
    u8 c[4];
    u8 i;

    c[0] = gActiveSave->option0;
    c[1] = gActiveSave->musicVolume;
    c[2] = gActiveSave->sfxVolume;
    c[3] = gActiveSave->voiceVolume;
    for (i = 0; i < 4; i++) {
        gMenuObjs[MENU_OBJ_OPTIONS]->modelStates[i].targetX = MenuPos_ToWorldX((s32)(c[i] * 2.1568627f) + 360);
        gMenuObjs[MENU_OBJ_OPTIONS]->modelStates[i].targetY = MenuPos_ToWorldY(i * 0x54 + 0x136);
    }
}

void Options_Select(void) {
    u8 v = gOptionsSel;

    if (v == 4) {
        Fsm_Trigger(&gMenuFsm, 0x5F);
    } else if (v == 5) {
        Fsm_Trigger(&gMenuFsm, 0x61);
    } else if (v == 6) {
        Fsm_Trigger(&gMenuFsm, 0x60);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x11);
    }
}


void Options_Leave(void) {
    Menu_StartLeave(gMenuObjs[MENU_OBJ_OPTIONS]);
    Menu_StartFadeOut();
}

void Options_LeaveFrame(void) {
    Menu_Nop(gMenuObjs[MENU_OBJ_OPTIONS]);
}

void Credits_Enter(void) {
    Menu_LoadBg(&sBgCreditsName);
    Menu_StartFadeIn();
    Menu_StartEnter(gMenuObjs[MENU_OBJ_CREDITS]);
    gCreditsPage = 0;
    Scroller_Reset(&gCreditsScroller1);
    Scroller_Reset(&gCreditsScroller2);
    Menu_ResetTicker(&gCreditsTicker);
}

void Credits_Input(void) {
    if (*(u8 *)&gCreditsPage == 0) {
        Menu_HandlePad1(0x62);
    } else {
        Menu_HandlePad1(0x61);
    }
}

void Credits_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_CREDITS], 0x16U);
}

void Scroller_Draw(MenuScroller *, u8);
void Credits_Draw(void) {
    u8 fast;

    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_CREDITS], -1, gCreditsPage, -1, -1, -1, -1, gMenuHideText);
    fast = 0;
    if ((u8)Menu_IsKeyHeld(0, 0x12) || (u8)Menu_IsKeyHeld(1, 0x12)) {
        fast = 1;
    }
    if (gMenuHideText == 0) {
        switch ((u8)gCreditsPage) {
        case 0:
            Scroller_Draw(&gCreditsScroller1, fast);
            break;
        case 1:
            Scroller_Draw(&gCreditsScroller2, fast);
            break;
        }
        Menu_DrawTicker((MenuTicker *)&gCreditsTicker);
    }
    Menu_EndFrame();
}

void Credits_ShowPage1(void) {
    if ((u8)gCreditsPage == 1) {
        gCreditsPage = 0;
        Menu_LoadBg(((u8 *)&sBgCreditsName));
    }
}


void Credits_ShowPage2(void) {
    u8 v = gCreditsPage;

    if (v == 0) {
        gCreditsPage = 1;
        Menu_LoadBg(sBgCredits2Name);
    }
}


void Credits_Leave(void) {
    Menu_StartLeave(gMenuObjs[MENU_OBJ_CREDITS]);
    Menu_StartFadeOut();
}

void Credits_LeaveFrame(void) {
    Menu_Nop(gMenuObjs[MENU_OBJ_CREDITS]);
}

void Controls_LoadFont(void) {
    sysFontLoad(2, &sButtonsFontName);
}


void Controls_FreeFont(void) {
    sysFontFree(2);
}

void Controls_PlaceArrow(u8 which, u8 name, s32 x, s32 y, u8 val) {
    MenuObj *m;
    u8 i;

    if (which == 0) {
        m = gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1];
    } else {
        m = gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2];
    }
    for (i = 0; i < m->nModels; i++) {
        if (strcmp(m->models[i].name, gControlsArrowNames[name]) == 0) {
            m->modelStates[i].targetScale = val;
            m->modelStates[i].scale = val;
            m->modelStates[i].pos.x = MenuPos_ToWorldX(x);
            m->modelStates[i].pos.y = MenuPos_ToWorldY(y);
            m->modelStates[i].targetX = m->modelStates[i].pos.x;
            m->modelStates[i].targetY = m->modelStates[i].pos.y;
            return;
        }
    }
}

void Controls_UpdateArrowsP1(void) {
    Controls_PlaceArrow(0, 0, 200, 310, gControlsTopP1 ? 120 : 0);
    Controls_PlaceArrow(0, 1, 250, 870, gControlsBottomP1 < 13 ? 100 : 0);
}


void Controls_UpdateArrowsP2(void) {
    if (gNumPlayers == 2) {
        Controls_PlaceArrow(1, 0, 775, 310, gControlsTopP2 ? 120 : 0);
        if (gControlsBottomP2 < 13) {
            Controls_PlaceArrow(1, 1, 825, 870, 100);
        } else {
            Controls_PlaceArrow(1, 1, 825, 870, 0);
        }
    } else {
        Controls_PlaceArrow(1, 0, 700, 310, 0);
        Controls_PlaceArrow(1, 1, 750, 870, 0);
    }
}


void Controls_Enter(void) {
    void (**fp)(s32, s32);

    Menu_LoadBg((s32 *)&sBgControlsName);
    Menu_StartFadeIn();
    fp = &sysInputLoadBindings;
    (*fp)((s32)gProfileP1->bindings, 0);
    (*fp)((s32)gProfileP2->bindings, 1);
    gControlsRemapP1 = 0;
    gControlsRemapP2 = 0;
    Menu_StartEnter(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2]);
    MenuList_Reset(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1]);
    MenuList_Reset(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1]);
    MenuList_Reset(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2]);
    MenuList_Reset(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2]);
    gControlsCursorP1 = 0;
    gControlsCursorP2 = 0;
    gControlsTopP1 = 0;
    gControlsTopP2 = 0;
    gControlsBottomP1 = 5;
    gControlsBottomP2 = 5;
    Controls_UpdateArrowsP1();
    Controls_UpdateArrowsP2();
    Menu_ResetTicker(&gControlsTicker);
}


extern char *(*sysInputGetKeyName)(s32 player, u8 action);
void Controls_SetupTexts(void) {
    u8 buf[32];
    u8 i;
    u8 j;
    s32 y;
    u8 g;
    void *m;
    void *t;

    j = 0;
    y = 173;
    for (i = gControlsTopP1; i <= gControlsBottomP1; j++, i++) {
        Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1], j, (void *)gControlActionNames[i], 138, y, 0, 0, 1, 1, 127, 127, 127);
        g = Text_ButtonGlyphs(((char *(*)(s32, s32))sysInputGetKeyName)(0, i), buf);
        if (g) {
            Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1], j, buf, 250, y - 15, 0, 0, 0, 2, 127, 127, 127);
        } else {
            Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1], j, buf, 270, y, 0, 0, 1, 1, 127, 127, 127);
        }
        y += 50;
    }
    if (gNumPlayers == 2) {
        j = 0;
        y = 173;
        for (i = gControlsTopP2; i <= gControlsBottomP2; j++, i++) {
            Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2], j, (void *)gControlActionNames[i], 510, y, 0, 0, 1, 1, 127, 127, 127);
            g = Text_ButtonGlyphs(((char *(*)(s32, s32))sysInputGetKeyName)(1, i), buf);
            if (g) {
                Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2], j, buf, 340, y - 15, 0, 0, 0, 2, 127, 127, 127);
            } else {
                Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2], j, buf, 375, y, 0, 0, 1, 1, 127, 127, 127);
            }
            y += 50;
        }
    }
    if (*(u8 *)&gControlsRemapP1) {
        Menu_SetText(m = gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1], gControlsCursorP1, t = (void *)gLangText[LANG_CHOOSE], 270, gControlsCursorP1 * 50 + 173, 0, 0, 1, 1, 127, 127, 127);
    }
    if (*(u8 *)&gControlsRemapP2) {
        Menu_SetText(m = gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2], gControlsCursorP2, t = (void *)gLangText[LANG_CHOOSE], 380, gControlsCursorP2 * 50 + 173, 0, 0, 1, 1, 127, 127, 127);
    }
}

void Controls_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1], 0x11U);
    Menu_Animate(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1], 0x13U);
    Menu_Animate(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2], 0x12U);
    Menu_Animate(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2], 0x14U);
}

/* Draws the four option rows of this menu page (values taken modulo 5). */
void Controls_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1], (s8)(gControlsCursorP1 % 5), -1, -1, -1, -1, -1, gMenuHideText);
    Menu_Draw(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1], (s8)(gControlsCursorP1 % 5), -1, -1, -1, -1, -1, gMenuHideText);
    Menu_Draw(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2], (s8)(gControlsCursorP2 % 5), -1, -1, -1, -1, -1, gMenuHideText);
    Menu_Draw(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2], (s8)(gControlsCursorP2 % 5), -1, -1, -1, -1, -1, gMenuHideText);
    if (gMenuHideText == 0) {
        Menu_DrawTicker(&gControlsTicker);
    }
    Menu_EndFrame();
}

void Controls_ScrollUp(void) {
    if (gControlsCursorP1 != 0) {
        gControlsCursorP1 -= 1;
    } else if (gControlsTopP1 != 0) {
        gControlsTopP1 -= 1;
        gControlsBottomP1 -= 1;
    }
    Controls_UpdateArrowsP1();
}

void Controls_ScrollDown(void) {
    if ((u8) gControlsCursorP1 < 4U) {
        gControlsCursorP1 += 1;
    } else if ((u8) gControlsBottomP1 < 0xDU) {
        gControlsBottomP1 += 1;
        gControlsTopP1 += 1;
    }
    Controls_UpdateArrowsP1();
}

void Controls_CursorUp(void) {
    if (gControlsCursorP2 != 0) {
        gControlsCursorP2 -= 1;
    } else if (gControlsTopP2 != 0) {
        gControlsTopP2 -= 1;
        gControlsBottomP2 -= 1;
    }
    Controls_UpdateArrowsP2();
}

void Controls_CursorDown(void) {
    if ((u8) gControlsCursorP2 < 4U) {
        gControlsCursorP2 += 1;
    } else if ((u8) gControlsBottomP2 < 0xDU) {
        gControlsBottomP2 += 1;
        gControlsTopP2 += 1;
    }
    Controls_UpdateArrowsP2();
}

void Controls_Leave(void) {
    void (**fp)(s32, s32);

    Menu_StartLeave(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1]);
    Menu_StartLeave(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2]);
    Menu_StartLeave(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1]);
    Menu_StartLeave(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2]);
    Menu_StartFadeOut();
    fp = &sysInputSaveBindings;
    (*fp)((s32)gProfileP1->bindings, 0);
    (*fp)((s32)gProfileP2->bindings, 1);
}


void Controls_LeaveFrame(void) {
    Menu_Nop(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1]);
    Menu_Nop(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2]);
    Menu_Nop(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1]);
    Menu_Nop(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2]);
}

void Controls_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1]);
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2]);
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1]);
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2]);
}

void Controls_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P1]);
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_CONTROLS_ACTIONS_P2]);
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P1]);
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_CONTROLS_KEYS_P2]);
}

extern char *(*sysInputGetKeyName)(s32 player, u8 action);
extern s8 gControlsSharedKeyPairs[];

/* Two control actions bound to the same key (for player 1, and player 2 in two-player mode), unless
 * gControlsSharedKeyPairs pairs them: copies both action names to gConflictActionA/B and returns 1. */
u8 Controls_HasConflict(void) {
    char a[0x20];
    char b[0x20];
    u8 i;
    u8 j;
    char *(**getName)(s32, u8);

    i = 0;
    getName = &sysInputGetKeyName;
    for (; i < 13; i++) {
        for (j = i + 1; j < 13; j++) {
            strcpy((s32 *)a, (s32)(*getName)(0, i));
            strcpy((s32 *)b, (s32)(*getName)(0, j));
            if (strcmp(a, b) == 0 && gControlsSharedKeyPairs[i] != j) {
                strcpy((s32 *)&gConflictActionA, gControlActionNames[i]);
                strcpy((s32 *)&gConflictActionB, gControlActionNames[j]);
                return 1;
            }
            if (gNumPlayers == 2) {
                strcpy((s32 *)a, (s32)(*getName)(1, i));
                strcpy((s32 *)b, (s32)(*getName)(1, j));
                if (strcmp(a, b) == 0 && gControlsSharedKeyPairs[i] != j) {
                    strcpy((s32 *)&gConflictActionA, gControlActionNames[i]);
                    strcpy((s32 *)&gConflictActionB, gControlActionNames[j]);
                    return 1;
                }
            }
        }
    }
    return 0;
}

void Controls_CheckExit(void) {
    if (Controls_HasConflict() != 0) {
        sysSfxPlay(0x35, 1, 1.0f, 1.0f);
        Menu_StartDim();
        Fsm_Trigger(&gMenuFsm, 0x65);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x66);
    }
}


void Controls_StartRemapP1(void) {
    gControlsRemapP1 = 1;
}

void Controls_StartRemapP2(void) {
    if (gNumPlayers == 1) {
        gNumPlayers = 2;
        Controls_UpdateArrowsP2();
        return;
    }
    gControlsRemapP2 = 1;
}

void Controls_ResetP1(void) {
    sysInputResetLayout(0);
}

void Controls_ResetP2(void) {
    sysInputResetLayout(1);
}

void Controls_RemapP1(void) {
    sysInputUpdate(0);
    if (sysInputBindKey(0, gControlsTopP1 + gControlsCursorP1) != 0) {
        gControlsRemapP1 = 0;
        Fsm_Trigger(&gMenuFsm, 0x64);
    }
}


void Controls_RemapP2(void) {
    sysInputUpdate(1);
    if (sysInputBindKey(1, gControlsTopP2 + gControlsCursorP2) != 0) {
        gControlsRemapP2 = 0;
        Fsm_Trigger(&gMenuFsm, 0x64);
    }
}


void Controls_InputP1(void) {
    s32 screen;

    if ((*(u8 *)&gControlsRemapP1) == 0) {
        screen = 0x70;
        if ((gControlsTopP1 != 0) || (gControlsCursorP1 != 0)) {
            screen = 0x71;
        }
        if (((u8) gControlsBottomP1 < 0xDU) || ((u8) gControlsCursorP1 < 4U)) {
            screen |= 2;
        }
        Menu_HandlePad1(screen & 0xFFFF);
        return;
    }
    Controls_RemapP1();
}

void Controls_InputP2(void) {
    s32 screen;

    if ((*(u8 *)&gControlsRemapP2) == 0) {
        if (gNumPlayers == 1) {
            screen = 0x50;
        } else {
            screen = 0x10;
            if ((gControlsTopP2 != 0) || (gControlsCursorP2 != 0)) {
                screen = 0x11;
            }
            if (((u8) gControlsBottomP2 < 0xDU) || ((u8) gControlsCursorP2 < 4U)) {
                screen |= 2;
            }
        }
        Menu_HandlePad2(screen & 0xFFFF);
        return;
    }
    Controls_RemapP2();
}

void Controls_Input(void) {
    if (gControlsInputFlip == 0) {
        gControlsInputFlip = 1;
        Controls_InputP1();
        Controls_InputP2();
        return;
    }
    gControlsInputFlip = 0;
    Controls_InputP2();
    Controls_InputP1();
}

void ControlsError_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, (char *)&sCtrlErrorLine1);
    Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_ERROR], 0, buf, 320, 165, 0, 0, 1, 1, 255, 255, 255);
    sprintf((char *)buf, (char *)&sCtrlErrorLine2Fmt, (s32)&gConflictActionA);
    Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_ERROR], 1, buf, 320, 195, 0, 0, 1, 1, 255, 255, 255);
    sprintf((char *)buf, (char *)&sCtrlErrorLine3Fmt, (s32)&gConflictActionB);
    Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_ERROR], 2, buf, 320, 225, 0, 0, 1, 1, 255, 255, 255);
    sprintf((char *)buf, (char *)&sCtrlErrorLine4);
    Menu_SetText(gMenuObjs[MENU_OBJ_CONTROLS_ERROR], 3, buf, 320, 255, 0, 0, 1, 1, 255, 255, 255);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_CONTROLS_ERROR]);
}

void ControlsError_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_CONTROLS_ERROR]);
}

void ControlsError_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_CONTROLS_ERROR], -1, -1, -1, -1, -1, -1, 0);
    Menu_EndFrame();
}

void ControlsConflict_Input(void) {
    Menu_HandlePad1(0x50);
    if (gNumPlayers == 2) {
        Menu_HandlePad2(0x50);
    }
}

void Controls_FadeIn(void) {
    Menu_StartFadeIn();
}

void Keyboard_ClearText(void) {
    u8 i;

    for (i = 0; i < 20; i++) {
        (&gKeyboardText)[i] = 0;
    }
}

extern s32 sBgLoadGameName;
extern s32 gSaveIds[];
/* First Controller Pak that is ready, or 0xFF. */
static inline s32 LoadGame_FirstReadyPak(void) {
    s32 i;
    s32 sel = 0xFF;

    for (i = 0; (u8)i < 4; i++) {
        if (Pak_GetStatus(i) == 0) {
            sel = i;
            break;
        }
    }
    return sel;
}

void LoadGame_Enter(void) {
    s32 i;
    s32 sel;

    Menu_LoadBg((s32 *)&sBgLoadGameName);
    Menu_StartFadeIn();
    Menu_StartEnter(gMenuObjs[MENU_OBJ_LOAD_P1]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_LOAD_P2]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_LOAD_CONFIRM]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_LOAD_OPTIONS]);
    Menu_StartEnter(gMenuObjs[MENU_OBJ_DELETE_CONFIRM]);
    gLoadConfirmOpen = 0;
    gLoadConfirmSel = 0;
    gLoadOptionsOpen = 0;
    gLoadOptionsSel = 0;
    gDeleteConfirmOpen = 0;
    gDeleteConfirmSel = 0;
    gRenamePending = 0;
    gLoadPakP1 = 0xFF;
    gLoadPakP2 = 0xFF;
    gLoadSlotP1 = 0;
    gLoadSlotP2 = 0;
    if (Save_ReadAll() == 0 || (u8)(sel = LoadGame_FirstReadyPak()) == 0xFF) {
        Fsm_Trigger(&gMenuFsm, 0x68);
        return;
    }
        gLoadPakP1 = sel;
        gLoadPakP2 = sel;
        if (gProfileP1->saveId != 0) {
            for (i = 0; (u8) i < 4; i++) {
                if (gSaveIds[(u8) i] == gProfileP1->saveId && Pak_GetStatus(i) == 0) {
                    gLoadPakP1 = i;
                    break;
                }
            }
        }
        if (gProfileP2->saveId != 0) {
            for (i = 0; (u8) i < 4; i++) {
                if (gSaveIds[(u8) i] == gProfileP2->saveId && Pak_GetStatus(i) == 0) {
                    gLoadPakP2 = i;
                    break;
                }
            }
        }
        gLoadPlayer = 0;
        Menu_ResetTicker(&gLoadGameTicker);
}

extern s32 *gLoadSlotNamesP1[];
extern s32 *gLoadSlotNamesP2[];
void LoadGame_SetupTexts(void) {
    s32 buf[6];
    u8 i;
    u8 n;

    if (Pak_GetStatus(gLoadPakP1) == 0) {
        n = SaveSlot_GetCount(gLoadPakP1);
        ((s32 (*)(s32 *, char *, char *, s32))sprintf)(buf, sMenuFmtStrInt, gLangText[LANG_CONTROLLER], gLoadPakP1 + 1);
        Menu_SetText(gMenuObjs[MENU_OBJ_LOAD_P1], 0, buf, 0xC0, 0xC4, 0, 0, 1, 1, 0x7F, 0x7F, 0x7F);
        for (i = 0; i < 4; i++) {
            if (i < n) {
                s32 *s = (s32 *)((u8 *)SaveSlot_Get(gLoadPakP1, i) + 8);
                Menu_SetText(gMenuObjs[MENU_OBJ_LOAD_P1], i + 1, s, 0xC0, i * 46 + 0xEE, 0, 0, 1, 1, 0x7F, 0x7F, 0x7F);
                gLoadSlotNamesP1[i] = s;
            } else {
                Menu_SetText(gMenuObjs[MENU_OBJ_LOAD_P1], i + 1, gLangText[LANG_EMPTY], 0xC0, i * 46 + 0xEE, 0, 0, 1, 1, 0x7F, 0x7F, 0x7F);
                gLoadSlotNamesP1[i] = gLangText[LANG_EMPTY];
            }
        }
    }
    if (gNumPlayers != 2) {
        for (i = 0; i < 6; i++) {
            Menu_SetText(gMenuObjs[MENU_OBJ_LOAD_P2], i, sMenuBlankStr, 0x1CC, i * 42 + 0xC4, 0, 0, 1, 1, 0x7F, 0x7F, 0x7F);
        }
        return;
    }
    if (Pak_GetStatus(gLoadPakP2) == 0) {
        n = SaveSlot_GetCount(gLoadPakP2);
        ((s32 (*)(s32 *, char *, char *, s32))sprintf)(buf, sMenuFmtStrInt, gLangText[LANG_CONTROLLER], gLoadPakP2 + 1);
        Menu_SetText(gMenuObjs[MENU_OBJ_LOAD_P2], 0, buf, 0x1CC, 0xC4, 0, 0, 1, 1, 0x7F, 0x7F, 0x7F);
        for (i = 0; i < 4; i++) {
            if (i < n) {
                s32 *s = (s32 *)((u8 *)SaveSlot_Get(gLoadPakP2, i) + 8);
                Menu_SetText(gMenuObjs[MENU_OBJ_LOAD_P2], i + 1, s, 0x1CC, i * 46 + 0xEE, 0, 0, 1, 1, 0x7F, 0x7F, 0x7F);
                gLoadSlotNamesP2[i] = s;
            } else {
                Menu_SetText(gMenuObjs[MENU_OBJ_LOAD_P2], i + 1, gLangText[LANG_EMPTY], 0x1CC, i * 46 + 0xEE, 0, 0, 1, 1, 0x7F, 0x7F, 0x7F);
                gLoadSlotNamesP2[i] = gLangText[LANG_EMPTY];
            }
        }
    }
}

void LoadGame_PrevPakP1(void) {
    if (gLoadSlotP1 == 0) {
        do {
            gLoadPakP1 = (gLoadPakP1 - 1) & 3;
        } while (Pak_GetStatus(gLoadPakP1) != 0);
    }
}

void LoadGame_NextPakP1(void) {
    if (gLoadSlotP1 == 0) {
        do {
            gLoadPakP1 = (gLoadPakP1 + 1) & 3;
        } while (Pak_GetStatus(gLoadPakP1) != 0);
    }
}

void LoadGame_PrevPakP2(void) {
    if (gLoadSlotP2 == 0 && gNumPlayers == 2) {
        do {
            gLoadPakP2 = (gLoadPakP2 - 1) & 3;
        } while (Pak_GetStatus(gLoadPakP2) != 0);
    }
}

void LoadGame_NextPakP2(void) {
    if (gLoadSlotP2 == 0 && gNumPlayers == 2) {
        do {
            gLoadPakP2 = (gLoadPakP2 + 1) & 3;
        } while (Pak_GetStatus(gLoadPakP2) != 0);
    }
}

void LoadGame_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_LOAD_P1]);
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_LOAD_P2]);
}

void LoadGame_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_LOAD_P1], 0x17U);
    if (gNumPlayers == 2) {
        Menu_Animate(gMenuObjs[MENU_OBJ_LOAD_P2], 0x18U);
    }
    if ((*(u8 *)&gLoadConfirmOpen) != 0) {
        Menu_Animate(gMenuObjs[MENU_OBJ_LOAD_CONFIRM], 0x19U);
    }
}

void LoadGame_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    if (*(u8 *)&gLoadConfirmOpen) {
        Menu_Draw((s32)gMenuObjs[MENU_OBJ_LOAD_CONFIRM], -1, gLoadConfirmSel, -1, -1, -1, -1, 0);
    } else if (*(u8 *)&gLoadOptionsOpen) {
        if (*(u8 *)&gDeleteConfirmOpen) {
            Menu_Draw(gMenuObjs[MENU_OBJ_DELETE_CONFIRM], -1, *(s8 *)&gDeleteConfirmSel, -1, -1, -1, -1, 0);
        } else {
            Menu_Draw(gMenuObjs[MENU_OBJ_LOAD_OPTIONS], -1, *(s8 *)&gLoadOptionsSel, -1, -1, -1, -1, 0);
        }
    } else {
        Menu_Draw(gMenuObjs[MENU_OBJ_LOAD_P1], *(s8 *)&gLoadSlotP1, -1, -1, -1, -1, -1, gMenuHideText);
        if (gNumPlayers == 2) {
            Menu_Draw(gMenuObjs[MENU_OBJ_LOAD_P2], *(s8 *)&gLoadSlotP2, -1, -1, -1, -1, -1, gMenuHideText);
        }
        if (gMenuHideText == 0) {
            Menu_DrawTicker(&gLoadGameTicker);
        }
    }
    Menu_EndFrame();
}

void LoadGame_MoveUpP1(void) {
    if (gLoadSlotP1 != 0) {
        gLoadSlotP1 -= 1;
    }
}

void LoadGame_MoveDownP1(void) {
    if ((u8) gLoadSlotP1 < 4U) {
        gLoadSlotP1 += 1;
    }
}

void LoadGame_MoveUpP2(void) {
    if (gLoadSlotP2 != 0) {
        gLoadSlotP2 -= 1;
    }
}

void LoadGame_MoveDownP2(void) {
    if ((u8) gLoadSlotP2 < 4U) {
        gLoadSlotP2 += 1;
    }
}

void LoadConfirm_Input(void) {
    u32 screen;

    screen = 0x31;
    if ((*(u8 *)&gLoadConfirmSel) == 0) {
        screen = 0x32;
    }
    if (gLoadPlayer == 0) {
        Menu_HandlePad1(screen);
        return;
    }
    Menu_HandlePad2(screen);
}

void LoadConfirm_MoveTop(void) {
    gLoadConfirmSel = 0;
}

void LoadConfirm_MoveBottom(void) {
    gLoadConfirmSel = 1;
}

void LoadConfirm_Select(void) {
    if ((*(u8 *)&gLoadConfirmSel) == 0) {
        Keyboard_ClearText();
        Fsm_Trigger(&gMenuFsm, 0x6E);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x6F);
    }
}


/* TODO(match-debt): the local pointer to gLoadSlotP2 is only needed to match (forces a reload on one path). */
void LoadGame_Input(void) {
    u8 *sel2;
    s32 a;
    s32 b;

    a = 0x2C;
    if (gLoadSlotP1 != 0) {
        a = 0x31;
    }
    if (gLoadSlotP1 < 4) {
        a |= 2;
    }
    Menu_HandlePad1(a & 0xFFFF);
    sel2 = &gLoadSlotP2;
    b = 0x50;
    if (gNumPlayers != 1) {
        b = 0x11;
        if (*sel2 == 0) {
            b = 0xC;
        }
        if (gLoadSlotP2 < 4) {
            b |= 2;
        }
    }
    Menu_HandlePad2(b & 0xFFFF);
}

void LoadGame_SelectP1(void) {
    u8 n = gLoadSlotP1;

    if (n == 0) {
        Fsm_Trigger(&gMenuFsm, 0x69);
    } else if (SaveSlot_GetCount(gLoadPakP1) < n) {
        gLoadPlayer = 0;
        Fsm_Trigger(&gMenuFsm, 0x6C);
    } else {
        gLoadPlayer = 0;
        Fsm_Trigger(&gMenuFsm, 0x6B);
    }
}


void LoadGame_SelectP2(void) {
    u8 n;

    if (gNumPlayers == 1) {
        gNumPlayers = 2;
        Fsm_Trigger(&gMenuFsm, 0x6D);
        return;
    }
    n = gLoadSlotP2;
    if (n == 5) {
        Fsm_Trigger(&gMenuFsm, 0x6A);
    } else if (n == 0) {
        Fsm_Trigger(&gMenuFsm, 0x69);
    } else if (SaveSlot_GetCount(gLoadPakP2) < n) {
        gLoadPlayer = 1;
        Fsm_Trigger(&gMenuFsm, 0x6C);
    } else {
        gLoadPlayer = 1;
        Fsm_Trigger(&gMenuFsm, 0x6B);
    }
}


void LoadOptions_Open(void) {
    Menu_StartDim();
    gLoadOptionsOpen = 1;
}

void DeleteConfirm_Open(void) {
    Menu_StartDim();
    gDeleteConfirmOpen = 1;
}

void LoadConfirm_Open(void) {
    Menu_StartDim();
    gLoadConfirmOpen = 1;
}

void LoadGame_ApplySlot(void) {
    if (gLoadPlayer == 0) {
        gSelectedProfileIdP1 = (*(s32 *)((u8 *)(SaveSlot_Get((u32) gLoadPakP1, gLoadSlotP1 - 1)) + 0x4));
    } else {
        gSelectedProfileIdP2 = (*(s32 *)((u8 *)(SaveSlot_Get((u32) gLoadPakP2, gLoadSlotP2 - 1)) + 0x4));
    }
    Menu_Advance();
}

void LoadGame_SyncProfiles(void) {
    Profile a;
    Profile b;
    s32 i;
    s32 j;
    Profile *p;

    a = *gProfileP1;
    b = *gProfileP2;
    gProfileP1 = NULL;
    gProfileP2 = NULL;
    for (i = 0; (u8) i < 4; i++) {
        for (j = 0; (u8) j < 4; j++) {
            p = SaveSlot_Get((u8) i, (u8) j);
            if (p != NULL) {
                if (p->id == gSelectedProfileIdP1) {
                    gProfileP1 = SaveSlot_Get((u8) i, (u8) j);
                    gActiveSave->playerIds[0] = gProfileP1->id;
                } else if (p->id == gSelectedProfileIdP2) {
                    gProfileP2 = SaveSlot_Get((u8) i, (u8) j);
                    gActiveSave->playerIds[1] = gProfileP2->id;
                }
            }
        }
    }
    if (gProfileP1 == NULL) {
        Profile_InitDefault(&gDefaultProfileP1, 0);
        if ((gDefaultProfileP1.carUnlocks[0] | a.carUnlocks[0]) != gDefaultProfileP1.carUnlocks[0]
            || (gDefaultProfileP1.carUnlocks[1] | a.carUnlocks[1]) != gDefaultProfileP1.carUnlocks[1]
            || (gDefaultProfileP1.trackUnlocks | a.trackUnlocks) != gDefaultProfileP1.trackUnlocks) {
            gDefaultProfileP1.carUnlocks[0] |= a.carUnlocks[0];
            gDefaultProfileP1.carUnlocks[1] |= a.carUnlocks[1];
            gDefaultProfileP1.trackUnlocks |= a.trackUnlocks;
            *(s32 *) &gPasswordP1 = sPasswordBlankStr;
        }
        gProfileP1 = &gDefaultProfileP1;
        gActiveSave->playerIds[0] = 0;
    }
    if (gProfileP2 == NULL) {
        Profile_InitDefault(&gDefaultProfileP2, 1);
        if ((gDefaultProfileP2.carUnlocks[0] | b.carUnlocks[0]) != gDefaultProfileP2.carUnlocks[0]
            || (gDefaultProfileP2.carUnlocks[1] | b.carUnlocks[1]) != gDefaultProfileP2.carUnlocks[1]
            || (gDefaultProfileP2.trackUnlocks | b.trackUnlocks) != gDefaultProfileP2.trackUnlocks) {
            gDefaultProfileP2.carUnlocks[0] |= b.carUnlocks[0];
            gDefaultProfileP2.carUnlocks[1] |= b.carUnlocks[1];
            gDefaultProfileP2.trackUnlocks |= b.trackUnlocks;
            *(s32 *) &gPasswordP2 = sPasswordBlankStr;
        }
        gProfileP2 = &gDefaultProfileP2;
        gActiveSave->playerIds[1] = 0;
    }
}

void LoadGame_Leave(void) {
    Menu_StartLeave(gMenuObjs[MENU_OBJ_LOAD_P1]);
    Menu_StartLeave(gMenuObjs[MENU_OBJ_LOAD_P2]);
    Menu_StartFadeOut();
}

void LoadGame_LeaveFrame(void) {
    Menu_Nop(gMenuObjs[MENU_OBJ_LOAD_P1]);
    Menu_Nop(gMenuObjs[MENU_OBJ_LOAD_P2]);
}

void LoadOptions_Input(void) {
    s32 base;
    s32 screen;

    base = -(gLoadOptionsSel != 0) & 0x31;
    screen = base | 0x30;
    if ((u8) gLoadOptionsSel < 2U) {
        screen = base | 0x32;
    }
    if (gLoadPlayer == 0) {
        Menu_HandlePad1(screen);
        return;
    }
    Menu_HandlePad2(screen);
}

void LoadOptions_MoveUp(void) {
    if (gLoadOptionsSel != 0) {
        gLoadOptionsSel -= 1;
    }
}

void LoadOptions_MoveDown(void) {
    if ((u8) gLoadOptionsSel < 2U) {
        gLoadOptionsSel += 1;
    }
}

void LoadOptions_Select(void) {
    sysScreenSetBgAlpha(0xFF);
    switch (gLoadOptionsSel) {
        case 0:
            Fsm_Trigger(&gMenuFsm, 0x70);
            break;
        case 1:
            Fsm_Trigger(&gMenuFsm, 0x72);
            break;
        case 2:
            Fsm_Trigger(&gMenuFsm, 0x71);
            break;
        default:
            Fsm_Trigger(&gMenuFsm, 0x69);
            break;
    }
}


void LoadGame_CopyEntryName(void) {
    u8 pak;
    u8 entry;
    void *rec;

    if (gLoadPlayer == 0) {
        entry = gLoadSlotP1;
        pak = gLoadPakP1;
    } else {
        entry = gLoadSlotP2;
        pak = gLoadPakP2;
    }
    rec = SaveSlot_Get((u32) pak, entry - 1);
    gRenameRecord = rec;
    strcpy(&gKeyboardText, rec + 8);
    gRenamePending = 1;
}

void LoadGame_CheckRename(void) {
    if ((*(u8 *)&gRenamePending) != 0) {
        Fsm_Trigger(&gMenuFsm, 0x67);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x11);
    }
}


void Keyboard_SaveName(void) {
    DEBUG_NOP();
    strcpy(*(s32 *)&gRenameRecord + 8, &gKeyboardText);
    if (Save_Commit() & 0xFF) {
        Menu_Advance();
        return;
    }
    Fsm_Trigger((s32)&gMenuFsm, 0x68);
}

void DeleteConfirm_MoveTop(void) {
    (*(s8 *)&gDeleteConfirmSel) = 0;
}

void DeleteConfirm_MoveBottom(void) {
    (*(s8 *)&gDeleteConfirmSel) = 1;
}

void DeleteConfirm_Input(void) {
    s32 screen;

    screen = 0x31;
    if (gDeleteConfirmSel == 0) {
        screen = 0x32;
    }
    if (gLoadPlayer == 0) {
        Menu_HandlePad1(screen);
        return;
    }
    Menu_HandlePad2(screen);
}

void DeleteConfirm_Apply(void) {
    if (gDeleteConfirmSel == 0) {
        Fsm_Trigger(&gMenuFsm, 0x73);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x74);
    }
}


void LoadGame_DeleteSelected(void) {
    u8 pak;
    u8 entry;

    if (gLoadPlayer == 0) {
        entry = gLoadSlotP1;
        pak = gLoadPakP1;
    } else {
        entry = gLoadSlotP2;
        pak = gLoadPakP2;
    }
    SaveSlot_Delete(pak, entry - 1);
    Save_Commit();
}

void Keyboard_OpenPlayerName(void) {
    s32 player;
    u8 n;

    n = Keyboard_LoadCharset((s32)&sNameCharsetName);
    gRegisterKeyCount = n;
    if (!n) {
        Fsm_Trigger((s32)&gMenuFsm, 0x12);
    }
    Keyboard_ClearText();
    if (gLoadPlayer == 0) {
        player = (s32)gProfileP1;
    } else {
        player = (s32)gProfileP2;
    }
    strcpy(&gKeyboardText, player + 8);
    gRegisterMaxLen = 10;
    gRegisterMode = 0;
    gRegisterSpaceKey = gRegisterKeyCount + 1;
    gRegisterBackKey = gRegisterKeyCount;
    gRegisterDoneKey = gRegisterKeyCount + 2;
    gRegisterKeyCount += 3;
}

void Keyboard_OpenKeepText(void) {
    u8 n;

    n = Keyboard_LoadCharset((s32)&sNameCharsetName);
    gRegisterKeyCount = n;
    if (!n) {
        Fsm_Trigger((s32)&gMenuFsm, 0x12);
    }
    gRegisterMaxLen = 10;
    gRegisterMode = 2;
    gRegisterSpaceKey = gRegisterKeyCount + 1;
    gRegisterBackKey = gRegisterKeyCount;
    gRegisterDoneKey = gRegisterKeyCount + 2;
    gRegisterKeyCount += 3;
}

void Keyboard_OpenPassword(void) {
    u8 n;

    n = Keyboard_LoadCharset((s32)&sPasswordCharsetName);
    gRegisterKeyCount = n;
    if (!n) {
        Fsm_Trigger((s32)&gMenuFsm, 0x12);
    }
    Keyboard_ClearText();
    gRegisterMaxLen = 20;
    gRegisterMode = 3;
    *(u8 *)&gRegisterSpaceKey = 0xFF;
    gRegisterBackKey = gRegisterKeyCount;
    gRegisterDoneKey = gRegisterKeyCount + 1;
    gRegisterKeyCount += 2;
}

void Keyboard_OpenNewName(void) {
    u8 n;

    n = Keyboard_LoadCharset((s32)&sNameCharsetName);
    gRegisterKeyCount = n;
    if (!n) {
        Fsm_Trigger((s32)&gMenuFsm, 0x12);
    }
    Keyboard_ClearText();
    gRegisterMaxLen = 10;
    gRegisterMode = 1;
    gRegisterSpaceKey = gRegisterKeyCount + 1;
    gRegisterBackKey = gRegisterKeyCount;
    gRegisterDoneKey = gRegisterKeyCount + 2;
    gRegisterKeyCount += 3;
}

void Keyboard_TrimText(void) {
    u8 r = 10;
    u8 i;

    for (i = 0; i < 10; i++) {
        if ((&gKeyboardText)[i] != 0x20) {
            r = i;
        }
    }
    if (r < 8) {
        (&gKeyboardText)[r + 1] = 0;
    }
}


void Register_PlaceCursor(s32 x, s32 y) {
    MenuObj *m;
    u8 i;

    m = gMenuObjs[MENU_OBJ_REGISTER];
    for (i = 0; i < m->nModels; i++) {
        if (strcmp(m->models[i].name, sRegisterCursorName) == 0) {
            m->modelStates[i].targetX = MenuPos_ToWorldX((x + 5) / 640.0f * 1000.0f);
            m->modelStates[i].targetY = MenuPos_ToWorldY((y + 10) / 480.0f * 1000.0f);
            m->modelStates[i].pos.x = m->modelStates[i].targetX;
            m->modelStates[i].pos.y = m->modelStates[i].targetY;
            return;
        }
    }
}

void Register_LayoutTexts(void) {
    Menu_LayoutTexts(gMenuObjs[MENU_OBJ_REGISTER]);
}

extern s32 sBgRegisterName;
/* Opens the name entry screen: clears the name buffer after its terminator and draws the prompt. */
void Register_Enter(void) {
    u8 i;
    u8 end;

    end = 0;
    for (i = 0; i < 20; i++) {
        if ((&gKeyboardText)[i] == 0) {
            end = 1;
        }
        if (end) {
            (&gKeyboardText)[i] = 0;
        }
    }
    Menu_LoadBg((s32 *)&sBgRegisterName);
    Menu_StartFadeIn();
    Menu_StartEnter(gMenuObjs[MENU_OBJ_REGISTER]);
    gRegisterTextLen = 0;
    gRegisterKey = 0;
    Register_PlaceCursor(gRegisterKeyX[0], gRegisterKeyY[0]);
    if (gRegisterMode != 3) {
        if (gLoadPlayer == 0) {
            Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 0, gLangText[LANG_PLAYER_1], 80, 190, 0, 0, 0, 1, 255, 255, 255);
        } else {
            Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 0, gLangText[LANG_PLAYER_2], 80, 190, 0, 0, 0, 1, 255, 255, 255);
        }
        Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 1, (s32 *)&gKeyboardText, 180, 400, 0, 0, 0, 1, 255, 255, 255);
        Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 2, sMenuBlankStr, 180, 400, 0, 0, 0, 1, 255, 255, 255);
    } else {
        Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 0, gLangText[LANG_PASSWORD], 73, 190, 0, 0, 0, 1, 255, 255, 255);
        Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 1, (s32 *)&gKeyboardText, 180, 400, 0, 0, 0, 1, 255, 255, 255);
        Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 2, sMenuBlankStr, 180, 400, 0, 0, 0, 1, 255, 255, 255);
    }
    Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 3, gLangText[LANG_DONE], gRegisterKeyX[48], gRegisterKeyY[48], 0, 0, 1, 1, 255, 255, 255);
    Menu_ResetTicker(&gRegisterTicker);
}

void Register_ApplyChoice(void) {
    Profile l;
    s32 p;

    switch ((u32)gRegisterMode) {
        case 0:
            if (gLoadPlayer == 0) {
                p = gProfileP1;
            } else {
                p = gProfileP2;
            }
            strcpy((s32 *)(p + 8), (s32)&gKeyboardText);
            Fsm_Trigger(&gMenuFsm, 0x75);
            break;
        case 1:
            if (gLoadPlayer == 0) {
                Profile_InitDefault(&l, 0);
                l.carUnlocks[0] |= gProfileP1->carUnlocks[0];
                l.carUnlocks[1] |= gProfileP1->carUnlocks[1];
                l.trackUnlocks |= gProfileP1->trackUnlocks;
                strcpy((s32 *)l.name, (s32)&gKeyboardText);
                SaveSlot_Add(gLoadPakP1, &l);
            } else {
                Profile_InitDefault(&l, 0);
                l.carUnlocks[0] |= gProfileP2->carUnlocks[0];
                l.carUnlocks[1] |= gProfileP2->carUnlocks[1];
                l.trackUnlocks |= gProfileP2->trackUnlocks;
                strcpy((s32 *)l.name, (s32)&gKeyboardText);
                SaveSlot_Add(gLoadPakP2, &l);
            }
            if ((u8)Save_Commit() != 0) {
                Fsm_Trigger(&gMenuFsm, 0x76);
            } else {
                Menu_StartDim();
                Fsm_Trigger(&gMenuFsm, 0x68);
            }
            break;
        case 2:
            Fsm_Trigger(&gMenuFsm, 0x76);
            break;
        default:
            Fsm_Trigger(&gMenuFsm, 0x77);
            break;
    }
}

void Register_Cancel(void) {
    switch ((u32)gRegisterMode) {
        case 1:
            Fsm_Trigger(&gMenuFsm, 0x76);
            break;
        case 2:
            gRenamePending = 0;
            Fsm_Trigger(&gMenuFsm, 0x76);
            break;
        case 0:
        default:
            Fsm_Trigger(&gMenuFsm, 0x75);
            break;
    }
}

void Register_Input(void) {
    u16 f = 0x60;
    u8 n;

    if (gRegisterTextLen < *(u8 *)&gRegisterMaxLen || gRegisterKey == gRegisterBackKey || gRegisterKey == gRegisterKeyCount - 1) {
        f |= 0x10;
    }
    if (gRegisterKey != 0) {
        f |= 4;
    }
    if (gRegisterKey < gRegisterKeyCount - 1) {
        f |= 8;
    }
    if (gRegisterKey != gRegisterKeyCount - 1) {
        f |= 2;
    }
    if (gRegisterKey >= 8) {
        f |= 1;
    }
    if (gLoadPlayer == 0) {
        Menu_HandlePad1(f);
    } else {
        Menu_HandlePad2(f);
    }
}


void Register_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_REGISTER], 0x1DU);
}

void Register_Draw(void) {
    u8 i;

    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_REGISTER], -1, -1, -1, -1, -1, -1, gMenuHideText);
    if (gMenuHideText == 0) {
        for (i = 0; i < gRegisterKeyCount - 1; i++) {
            if (i == gRegisterBackKey) {
                sysFontDrawChar(1, 0x9B, gRegisterKeyX[i], gRegisterKeyY[i], i == gRegisterKey);
            } else if (i == *(u8 *)&gRegisterSpaceKey) {
                sysFontDrawChar(1, 0x9A, gRegisterKeyX[i], gRegisterKeyY[i], i == gRegisterKey);
            } else {
                sysFontDrawChar(1, gKeyboardCharset[i], gRegisterKeyX[i], gRegisterKeyY[i], i == gRegisterKey);
            }
        }
        Menu_DrawTicker(&gRegisterTicker);
    }
    Menu_EndFrame();
}

void Register_MoveLeft(void) {
    if (gRegisterKey != 0) {
        gRegisterKey--;
        Register_PlaceCursor(gRegisterKeyX[gRegisterKey], gRegisterKeyY[gRegisterKey]);
    }
}

void Register_MoveRight(void) {
    u8 i = gRegisterKey;
    u8 n = gRegisterKeyCount;

    if (i == n - 2) {
        gRegisterKey = i + 1;
        Register_PlaceCursor(gRegisterKeyX[48], gRegisterKeyY[48]);
    } else if (i < n - 1) {
        i++;
        gRegisterKey = i;
        Register_PlaceCursor(gRegisterKeyX[i], gRegisterKeyY[i]);
    }
}


void Register_MoveUp(void) {
    if (gRegisterKey == gRegisterKeyCount - 1) {
        gRegisterKey = gRegisterKeyAboveDone;
    } else if (gRegisterKey - 8 >= 0) {
        gRegisterKey -= 8;
    }
    Register_PlaceCursor(gRegisterKeyX[gRegisterKey], gRegisterKeyY[gRegisterKey]);
}

void Register_MoveDown(void) {
    u8 i = gRegisterKey;
    u8 n = gRegisterKeyCount;

    if (i + 8 >= n - 1) {
        gRegisterKeyAboveDone = i;
        gRegisterKey = n - 1;
        Register_PlaceCursor(gRegisterKeyX[48], gRegisterKeyY[48]);
    } else if (i + 8 < n) {
        i += 8;
        gRegisterKey = i;
        Register_PlaceCursor(gRegisterKeyX[i], gRegisterKeyY[i]);
    }
}


void Register_PressKey(void) {
    u8 buf[0x10];
    u8 i;
    s32 *p;

    if (gRegisterKey == gRegisterBackKey) {
        if (gRegisterTextLen == 0) {
            gRegisterTextLen = strlen((char *)&gKeyboardText);
        }
        if (gRegisterTextLen != 0) {
            gRegisterTextLen--;
            (&gKeyboardText)[gRegisterTextLen] = 0;
        }
    } else if (gRegisterKey == *(u8 *)&gRegisterSpaceKey) {
        if (strcmp((char *)&gKeyboardText, gLangText[LANG_PLAYER_1]) == 0 || strcmp((char *)&gKeyboardText, gLangText[LANG_PLAYER_2]) == 0) {
            if (gRegisterTextLen == 0) {
                memset(&gKeyboardText, 0, 10);
            }
        } else {
            gRegisterTextLen = strlen((char *)&gKeyboardText);
        }
        if (gRegisterTextLen < *(u8 *)&gRegisterMaxLen) {
            (&gKeyboardText)[gRegisterTextLen] = ' ';
            gRegisterTextLen++;
        }
    } else if (gRegisterKey == *(u8 *)&gRegisterDoneKey) {
        Fsm_Trigger(&gMenuFsm, 0x78);
        return;
    } else {
        if (strcmp((char *)&gKeyboardText, gLangText[LANG_PLAYER_1]) == 0 || strcmp((char *)&gKeyboardText, gLangText[LANG_PLAYER_2]) == 0) {
            if (gRegisterTextLen == 0) {
                memset(&gKeyboardText, 0, 10);
            }
        } else {
            gRegisterTextLen = strlen((char *)&gKeyboardText);
        }
        if (gRegisterTextLen < *(u8 *)&gRegisterMaxLen) {
            (&gKeyboardText)[gRegisterTextLen] = gKeyboardCharset[gRegisterKey];
            gRegisterTextLen++;
        }
    }
    if (*(u8 *)&gRegisterMaxLen >= 11) {
        for (i = 0; i < 10; i++) {
            if (i < gRegisterTextLen) {
                buf[i] = (&gKeyboardText)[i];
            } else {
                buf[i] = 0;
            }
        }
        buf[10] = 0;
        Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 1, (s32 *)buf, 180, 390, 0, 0, 0, 1, 255, 255, 255);
        for (i = 10; i < 20; i++) {
            if (i < gRegisterTextLen) {
                buf[i - 10] = (&gKeyboardText)[i];
            } else {
                buf[i - 10] = 0;
            }
        }
        buf[10] = 0;
        Menu_SetText(gMenuObjs[MENU_OBJ_REGISTER], 2, (s32 *)buf, 180, 410, 0, 0, 0, 1, 255, 255, 255);
    } else {
        p = (s32 *)&gMenuObjs[MENU_OBJ_REGISTER];
        Menu_SetText(*p, 1, (s32 *)&gKeyboardText, 180, 400, 0, 0, 0, 1, 255, 255, 255);
        Menu_SetText(*p, 2, sMenuBlankStr, 180, 400, 0, 0, 0, 1, 255, 255, 255);
    }
    Fsm_Trigger(&gMenuFsm, 0x79);
}

void Register_Leave(void) {
    Menu_StartFadeOut();
    Menu_Nop(gMenuObjs[MENU_OBJ_REGISTER]);
}

void Register_Confirm(void) {
    s32 buf[6];

    if (Password_Apply(&gKeyboardText, gLoadPlayer == 0 ? gProfileP1 : gProfileP2) == 0) {
        if (gLoadPlayer == 0) {
            Password_Get((s32)gProfileP1, buf);
            strcpy((s32 *)&gPasswordP1, (s32)buf);
        } else {
            Password_Get((s32)gProfileP2, buf);
            strcpy((s32 *)&gPasswordP2, (s32)buf);
        }
        Fsm_Trigger(&gMenuFsm, 0x7A);
    } else {
        sysSfxPlay(0x35, 1, 1.0f, 1.0f);
        Fsm_Trigger(&gMenuFsm, 0x7B);
    }
}

void RegisterError_Enter(void) {
    Menu_StartDim();
    Menu_StartEnter(gMenuObjs[MENU_OBJ_REGISTER_ERROR]);
}

void RegisterError_Draw(void) {
    s32 m;
    s32 *q;
    q = (s32 *)&gMenuObjs[MENU_OBJ_REGISTER_ERROR];
    Menu_SetupCamera();
    m = -1;
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_REGISTER], -1, -1, -1, m, m, m, 1);
    Menu_Draw(*q, -1, -1, -1, m, m, m, 0);
    Menu_EndFrame();
}

void RegisterError_Input(void) {
    if (gLoadPlayer == 0) {
        Menu_HandlePad1(0x30);
        return;
    }
    Menu_HandlePad2(0x30);
}

void HighScores_PlaceArrow(s32 i, s32 x, s32 y, s32 c) {
    MenuObj *t = gMenuObjs[MENU_OBJ_HIGH_SCORES];
    u8 j;

    for (j = 0; j < t->nModels; j++) {
        if (strcmp(t->models[j].name, gHighScoresArrowNames[(u8)i]) == 0) {
            if ((x < 0) & (y < 0)) {
                t->modelStates[j].targetScale = (u8)c;
                return;
            }
            t->modelStates[j].targetScale = (u8)c;
            t->modelStates[j].pos.x = MenuPos_ToWorldX(x);
            t->modelStates[j].pos.y = MenuPos_ToWorldY(y);
            t->modelStates[j].targetX = t->modelStates[j].pos.x;
            t->modelStates[j].targetY = t->modelStates[j].pos.y;
            return;
        }
    }
}


void HighScores_UpdateArrows(void) {
    switch (gHighScoresPage) {
        case 0:
            HighScores_PlaceArrow(0, 80, 390, 100);
            HighScores_PlaceArrow(1, 425, 387, 100);
            break;
        case 1:
            HighScores_PlaceArrow(0, 80, 480, 100);
            HighScores_PlaceArrow(1, 425, 477, 100);
            break;
        default:
            HighScores_PlaceArrow(0, -1, -1, 0);
            HighScores_PlaceArrow(1, -1, -1, 0);
            break;
    }
}

extern u8 sBgHighScoresName;
extern u8 gHighScoresCategory;
extern u8 gHighScoresTrack;
extern u8 gHighScoresCup;
extern MenuTicker gHighScoresTicker;
void HighScores_Enter(void) {

    Menu_LoadBg((s32 *)&sBgHighScoresName);
    Menu_StartFadeIn();
    Menu_StartEnter(gMenuObjs[MENU_OBJ_HIGH_SCORES]);
    MenuList_Reset(gMenuObjs[MENU_OBJ_HIGH_SCORES]);
    gHighScoresAutoCycle = 0;
    gHighScoresCycleTicks = 0;
    gHighScoresPage = 0;
    gHighScoresCategory = 0;
    gHighScoresTrack = 0;
    gHighScoresCup = 0;
    HighScores_UpdateArrows();
    Menu_ResetTicker(&gHighScoresTicker);
}

void HighScores_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_HIGH_SCORES]);
}

void HighScores_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_HIGH_SCORES], 0x1EU);
}

void HighScores_AutoCycleTick(void) {
    if (gHighScoresAutoCycle != 0) {
        Menu_TickEverySecond();
    }
}

void HighScores_Input(void) {
    if (gHighScoresPage == 0) {
        Menu_HandlePad1(0x6E);
    } else {
        Menu_HandlePad1(0x6D);
    }
}

void HighScores_PickRandom(void) {
    s32 t;

    gHighScoresCategory = sysRandRange(3);
    t = gHighScoresCategory;
    if (t >= 0) {
        if (t < 2) {
            do {
            } while (!Track_IsUnlocked(gHighScoresTrack = sysRandRange(12)));
            return;
        }
    }
    do {
    } while (!Cup_IsUnlocked(gHighScoresCup = sysRandRange(3)));
}

void HighScores_StartAutoCycle(void) {
    if (gHighScoresAutoCycle == 0) {
        HighScores_PickRandom();
        gHighScoresAutoCycle = 1;
        (*(s8 *)&gHighScoresCycleTicks) = 0;
    }
}

void HighScores_StopAutoCycle(void) {
    (*(s8 *)&gHighScoresAutoCycle) = 0;
}

void HighScores_AutoCycle(void) {
    if (gHighScoresAutoCycle != 0) {
        if (++gHighScoresCycleTicks >= 20) {
            HighScores_PickRandom();
            gHighScoresCycleTicks = 0;
        }
    }
}

void HighScores_PageLeft(void) {
    if (gHighScoresPage != 0) {
        gHighScoresPage -= 1;
    }
    HighScores_UpdateArrows();
}

void HighScores_PageRight(void) {
    if (gHighScoresPage == 0) {
        gHighScoresPage += 1;
    }
    HighScores_UpdateArrows();
}

u8 Track_IsUnlocked(u8 i);
u8 Cup_IsUnlocked(u8 i);
void HighScores_PrevCategory(void) {
    s32 m;

    switch (gHighScoresPage) {
        case 0:
            if (gHighScoresCategory != 0) {
                gHighScoresCategory--;
            } else {
                gHighScoresCategory = 2;
            }
            break;
        case 1:
            /* TODO(match-debt): the redundant m >= 0 test on a u8 is needed for the bltz/slti pair. */
            m = gHighScoresCategory;
            if (m >= 0) {
                if (m < 2) {
                    do {
                        if (gHighScoresTrack != 0) {
                            gHighScoresTrack--;
                        } else {
                            gHighScoresTrack = 11;
                        }
                    } while (!Track_IsUnlocked(gHighScoresTrack) || gTrackNames[(u8)(gHighScoresTrack / 3)][(u8)(gHighScoresTrack % 3)] == 0);
                    return;
                }
            }
            do {
                if (gHighScoresCup != 0) {
                    gHighScoresCup--;
                } else {
                    gHighScoresCup = 2;
                }
            } while (!Cup_IsUnlocked(gHighScoresCup));
            break;
    }
}

/* Moves the cursor of menu page gHighScoresPage to the next selectable entry, wrapping around. */
void HighScores_NextCategory(void) {
    s32 m;

    switch (gHighScoresPage) {
        case 0:
            if (gHighScoresCategory < 2) {
                gHighScoresCategory++;
            } else {
                gHighScoresCategory = 0;
            }
            break;
        case 1:
            /* TODO(match-debt): the redundant m >= 0 test on a u8 is needed for the bltz/slti pair. */
            m = gHighScoresCategory;
            if (m >= 0) {
                if (m < 2) {
                    do {
                        do {
                            if (gHighScoresTrack < 11) {
                                gHighScoresTrack++;
                            } else {
                                gHighScoresTrack = 0;
                            }
                        } while (!Track_IsUnlocked(gHighScoresTrack));
                    } while (gTrackNames[(u8)(gHighScoresTrack / 3)][(u8)(gHighScoresTrack % 3)] == 0);
                    return;
                }
            }
            do {
                if (gHighScoresCup < 2) {
                    gHighScoresCup++;
                } else {
                    gHighScoresCup = 0;
                }
            } while (!Cup_IsUnlocked(gHighScoresCup));
            break;
    }
}

extern u16 gHighScoresCategoryLang[];
extern u8 sHighScoresRankFmt, sMenuFmtInt;
void HighScores_SetupTexts(void) {
    s32 a[8];
    s32 b[8];
    u32 sel;
    u8 i;
    s32 y;
    u32 v;
    s32 m;
    s32 s;

    switch (gHighScoresCategory) {
    case 0:
    case 1:
        sel = gHighScoresTrack;
        break;
    case 2:
    default:
        sel = gHighScoresCup;
        break;
    }
    sprintf((char *)a, sMenuFmtStr, gLangText[gHighScoresCategoryLang[gHighScoresCategory]]);
    if (gHighScoresCategory == 2) {
        sprintf((char *)b, sMenuFmtStr, gCupNames[sel]);
    } else {
        sprintf((char *)b, sMenuFmtStr, gTrackDisplayNames[sel / 3][sel % 3]);
    }
    Menu_SetText(gMenuObjs[MENU_OBJ_HIGH_SCORES], 0, a, 0x44, 0xA0, 0, 0, 0, 1, 0x7F, 0x7F, 0x7F);
    Menu_SetText(gMenuObjs[MENU_OBJ_HIGH_SCORES], 1, b, 0x44, 0xCD, 0, 0, 0, 1, 0x7F, 0x7F, 0x7F);
    y = 0xA0;
    for (i = 0; i < 5; i++) {
        switch (gHighScoresCategory) {
        case 0:
            sprintf((char *)a, (char *)&sHighScoresRankFmt, i + 1, gActiveSave->raceRecords[sel].e[i].name);
            sprintf((char *)b, (char *)&sMenuFmtInt, gActiveSave->raceRecords[sel].e[i].value);
            break;
        case 1:
            sprintf((char *)a, (char *)&sHighScoresRankFmt, i + 1, gActiveSave->lapRecords[sel].e[i].name);
            m = (u16)Time_Minutes(gActiveSave->lapRecords[sel].e[i].value);
            s = (u16)Time_Seconds(gActiveSave->lapRecords[sel].e[i].value);
            sprintf((char *)b, sMenuTimeFmt, m, s, (u16)Time_Hundredths(gActiveSave->lapRecords[sel].e[i].value));
            break;
        case 2:
            sprintf((char *)a, (char *)&sHighScoresRankFmt, i + 1, gActiveSave->cupRecords[sel].e[i].name);
            sprintf((char *)b, (char *)&sMenuFmtInt, gActiveSave->cupRecords[sel].e[i].value);
            break;
        }
        if (gHighScoresAutoCycle == 0 || i < gHighScoresCycleTicks) {
            Menu_SetText(gMenuObjs[MENU_OBJ_HIGH_SCORES], (u8)(i + 2), a, 0x177, y, 0, 0, 1, 1, 0xFF, 0xFF, 0xFF);
            Menu_SetText(gMenuObjs[MENU_OBJ_HIGH_SCORES], (u8)(i + 7), b, 0x217, y, 0, 0, 1, 1, 0xFF, 0xFF, 0xFF);
        } else {
            Menu_SetText(gMenuObjs[MENU_OBJ_HIGH_SCORES], (u8)(i + 2), sMenuBlankStr, 0x177, y, 0, 0, 1, 1, 0xFF, 0xFF, 0xFF);
            Menu_SetText(gMenuObjs[MENU_OBJ_HIGH_SCORES], (u8)(i + 7), sMenuBlankStr, 0x217, y, 0, 0, 1, 1, 0xFF, 0xFF, 0xFF);
        }
        y += 0x2E;
    }
}

void HighScores_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_HIGH_SCORES], gHighScoresPage, -1, -1, -1, -1, -1, gMenuHideText);
    if (!gMenuHideText) {
        Menu_DrawTicker(&gHighScoresTicker);
    }
    Menu_EndFrame();
}

void HighScores_Leave(void) {
    Menu_StartLeave(gMenuObjs[MENU_OBJ_HIGH_SCORES]);
    Menu_StartFadeOut();
}

void HighScores_LeaveFrame(void) {
    Menu_Nop(gMenuObjs[MENU_OBJ_HIGH_SCORES]);
}

/* Adds car and track unlock bits to profile p. */
static inline void Profile_AddUnlocks(Profile *p, u32 car0, u32 car1, u32 track) {
    p->trackUnlocks |= track;
    p->carUnlocks[0] |= car0;
    p->carUnlocks[1] |= car1;
}

/* After winning a cup: records the score and unlocks the next cup's cars and tracks, noting the new
 * ones in gNewCarsP1/gNewCars2P1/gNewTracksP1 (and the next cup in gNewCup). */
void Cup_AwardWin(void) {
    if (gCupWon) {
        gCupWon = 0;
        Records_InsertHighB(gProfileP1->name, gProfileP1->cup, gProfileP1->cupPoints[0]);
        switch (gProfileP1->cup) {
            case 0:
                if (!Cup_IsUnlocked(1)) {
                    gNewCup = 1;
                }
                gNewTracksP1 |= ~gProfileP1->trackUnlocks & 0x180;
                gNewCarsP1 |= ~gProfileP1->carUnlocks[0] & 0x200081;
                Profile_AddUnlocks(gProfileP1, 0x200081, 0, 0x180);
                break;
            case 1:
                if (!Cup_IsUnlocked(2)) {
                    gNewCup = 2;
                }
                gNewCars2P1 |= ~gProfileP1->carUnlocks[1] & 0xC0;
                Profile_AddUnlocks(gProfileP1, 0, 0xC0, 0);
                break;
            case 2:
                gNewCarsP1 |= ~gProfileP1->carUnlocks[0];
                gNewCars2P1 |= ~gProfileP1->carUnlocks[1] & 0x1FF;
                Profile_AddUnlocks(gProfileP1, 0xFFFFFFFF, 0x1FF, 0);
                break;
        }
    }
}

void Unlocks_CheckNew(void) {
    if (gNewCarsP1 != 0 || gNewCarsP2 != 0 || gNewCars2P1 != 0 || gNewCars2P2 != 0 || gNewTracksP1 != 0 ||
        gNewTracksP2 != 0 || gNewCup != 0) {
        Fsm_Trigger(&gMenuFsm, 0x55);
    } else {
        Fsm_Trigger(&gMenuFsm, 0x56);
    }
}


s32 Bits_PopLowest(u32 *m) {
    u32 v = *m;
    u8 i = 0;

    while (!(v & 1) && i < 32) {
        v >>= 1;
        i++;
    }
    if (i < 32) {
        *m &= ~(1 << i);
        return (s8)i;
    }
    return -1;
}


void Unlocks_Enter(void) {
    Menu_StartEnter(gMenuObjs[MENU_OBJ_UNLOCKS]);
    Menu_LoadBg(&sBgUnlocksName);
    Menu_StartFadeIn();
}

void Unlocks_FreeModel(void) {
    if ((gUnlockCarP1 != -1) || (gUnlockCarP2 != gUnlockCarP1)) {
        sysModelFree(0);
        return;
    }
    if ((gUnlockTrackP1 != gUnlockCarP2) || (gUnlockTrackP2 != gUnlockTrackP1)) {
        sysWorldFree(NameList_Find(sTrackPreviewWorldName) & 0xFF);
        NameList_Remove(sTrackPreviewWorldName);
    }
}

void Unlocks_ShowCar(u8 i) {
    u8 buf[0x40];
    u8 big[0x118];

    sysModelLoadAsync(0, gCarModelNames[i], 1);
    sysCarInfoLoad(gCarModelNames[i], big, buf);
    sysModelPostLoad();
    gCarPreviewOffsetP1 = *(Vec3f *)(big + 0x80);
    gCarModelReadyP1 = 0;
    MenuCar_Show(0);
    MenuCar_ScaleTo200(0);
    MenuCar_SetPos(0, 500, 500, 0);
    MenuCar_MoveTo(0, 510, 525, 0);
}

void Unlocks_ShowTrack(u8 i) {
    sysWorldLoad(NameList_Add(sTrackPreviewWorldName), gTrackNames[(u8)(i / 3)][(u8)(i % 3)]);
    MenuGlobe_Reset();
    MenuGlobe_SpinLarge();
    MenuGlobe_SetPos(500, 500, 0);
    MenuGlobe_MoveTo(525, 425, 0);
}


void Unlocks_ShowNext(void) {

    gUnlockCarP1 = -1;
    gUnlockCarP2 = -1;
    gUnlockTrackP1 = -1;
    gUnlockTrackP2 = -1;
    gUnlockCup = -1;
    if (gNewCarsP1 != 0 || gNewCars2P1 != 0) {
        if (gNewCarsP1 != 0) {
            gUnlockCarP1 = Bits_PopLowest((u32 *)&gNewCarsP1);
        } else {
            gUnlockCarP1 = Bits_PopLowest((u32 *)&gNewCars2P1) + 0x20;
        }
        Unlocks_ShowCar(gUnlockCarP1);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 0, (s32 *)gProfileP1->name, 0x140, 0x12C, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 1, (s32 *)gLangText[LANG_HAS_UNLOCKED], 0x140, 0x154, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 2, (s32 *)gCarDisplayNames[gUnlockCarP1], 0x140, 0x17C, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Fsm_Trigger(&gMenuFsm, 0x86);
    } else if (gNewTracksP1 != 0) {
        gUnlockTrackP1 = Bits_PopLowest((u32 *)&gNewTracksP1);
        Unlocks_ShowTrack(gUnlockTrackP1);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 0, (s32 *)gProfileP1->name, 0x140, 0x12C, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 1, (s32 *)gLangText[LANG_HAS_UNLOCKED], 0x140, 0x154, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 2, (s32 *)gTrackDisplayNames[gUnlockTrackP1 / 3][gUnlockTrackP1 % 3], 0x140, 0x17C, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Fsm_Trigger(&gMenuFsm, 0x86);
    } else if (gNewCarsP2 != 0 || gNewCars2P2 != 0) {
        if (gNewCarsP2 != 0) {
            gUnlockCarP2 = Bits_PopLowest((u32 *)&gNewCarsP2);
        } else {
            gUnlockCarP2 = Bits_PopLowest((u32 *)&gNewCars2P2) + 0x20;
        }
        Unlocks_ShowCar(gUnlockCarP2);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 0, (s32 *)gProfileP2->name, 0x140, 0x12C, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 1, (s32 *)gLangText[LANG_HAS_UNLOCKED], 0x140, 0x154, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 2, (s32 *)gCarDisplayNames[gUnlockCarP2], 0x140, 0x17C, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Fsm_Trigger(&gMenuFsm, 0x86);
    } else if (gNewTracksP2 != 0) {
        gUnlockTrackP2 = Bits_PopLowest((u32 *)&gNewTracksP2);
        Unlocks_ShowTrack(gUnlockTrackP2);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 0, (s32 *)gProfileP2->name, 0x140, 0x12C, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 1, (s32 *)gLangText[LANG_HAS_UNLOCKED], 0x140, 0x154, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 2, (s32 *)gTrackDisplayNames[gUnlockTrackP2 / 3][gUnlockTrackP2 % 3], 0x140, 0x17C, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Fsm_Trigger(&gMenuFsm, 0x86);
    } else if (gNewCup != 0) {
        gUnlockCup = gNewCup;
        gNewCup = 0;
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 0, (s32 *)gProfileP1->name, 0x140, 0xD2, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 1, (s32 *)gLangText[LANG_HAS_UNLOCKED], 0x140, 0xF0, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Menu_SetText(gMenuObjs[MENU_OBJ_UNLOCKS], 2, gCupNames[gUnlockCup], 0x140, 0x10E, 0, 2, 1, 1, 0xFF, 0xFF, 0xFF);
        Fsm_Trigger(&gMenuFsm, 0x86);
    }
    Fsm_Trigger(&gMenuFsm, 0x11);
}

void Unlocks_ResetTexts(void) {
    Menu_ResetTexts(gMenuObjs[MENU_OBJ_UNLOCKS]);
}

void Unlocks_Animate(void) {
    Menu_Animate(gMenuObjs[MENU_OBJ_UNLOCKS], 0x20U);
}

void Unlocks_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    Menu_Draw(gMenuObjs[MENU_OBJ_UNLOCKS], -1, -1, -1, -1, -1, -1, gMenuHideText);
    if (gUnlockCarP1 != -1 || gUnlockCarP2 != gUnlockCarP1) {
        if (gCarModelReadyP1 == 0) {
            gCarModelReadyP1 = sysModelPollLoad(0);
        } else {
            MenuCar_Draw(0, gCarPreviewOffsetP1);
        }
    } else if (gUnlockTrackP1 != gUnlockCarP2 || gUnlockTrackP2 != gUnlockTrackP1) {
        MenuGlobe_Draw(gUnlockTrackP1);
    }
    Menu_EndFrame();
}

void Unlocks_Input(void) {
    if ((gUnlockCarP1 != -1) || (gUnlockTrackP1 != gUnlockCarP1) || (gUnlockCup != gUnlockTrackP1)) {
        Menu_HandlePad1(0x50);
        return;
    }
    if ((gUnlockCarP2 != gUnlockCup) || (gUnlockTrackP2 != gUnlockCarP2)) {
        Menu_HandlePad2(0x50);
    }
}

void Unlocks_Leave(void) {
    Menu_StartLeave(gMenuObjs[MENU_OBJ_UNLOCKS]);
    Menu_StartFadeOut();
}

void Unlocks_LeaveNop(void) {

}

/* Inserts (name, value) into track's high-value record table (highA); an entry with the placeholder name is overwritten. */
void Records_InsertHighA(char *name, u32 value, u8 track) {
    SaveRecTable tmp;
    u8 i;

    for (i = 0; i < 5; i++) {
        if (strcmp(gActiveSave->raceRecords[track].e[i].name, gLangText[LANG_EMPTY]) == 0) {
            strcpy((s32 *)gActiveSave->raceRecords[track].e[i].name, (s32)name);
            gActiveSave->raceRecords[track].e[i].value = value;
            return;
        }
        if (gActiveSave->raceRecords[track].e[i].value < value) {
            tmp = gActiveSave->raceRecords[track];
            memcpy(&gActiveSave->raceRecords[track].e[i + 1], &tmp.e[i], (4 - i) * sizeof(SaveRecord));
            strcpy((s32 *)gActiveSave->raceRecords[track].e[i].name, (s32)name);
            gActiveSave->raceRecords[track].e[i].value = value;
            return;
        }
    }
}

/* Inserts (name, value) into track's best-time table (times, lower is better); an entry with the placeholder name is overwritten. */
void Records_InsertTime(char *name, u32 value, u8 track) {
    SaveRecTable tmp;
    u8 i;

    for (i = 0; i < 5; i++) {
        if (strcmp(gActiveSave->lapRecords[track].e[i].name, gLangText[LANG_EMPTY]) == 0) {
            strcpy((s32 *)gActiveSave->lapRecords[track].e[i].name, (s32)name);
            gActiveSave->lapRecords[track].e[i].value = value;
            return;
        }
        if (value < gActiveSave->lapRecords[track].e[i].value) {
            tmp = gActiveSave->lapRecords[track];
            memcpy(&gActiveSave->lapRecords[track].e[i + 1], &tmp.e[i], (4 - i) * sizeof(SaveRecord));
            strcpy((s32 *)gActiveSave->lapRecords[track].e[i].name, (s32)name);
            gActiveSave->lapRecords[track].e[i].value = value;
            return;
        }
    }
}

/* Inserts (name, value) into track's second high-value record table (highB); an entry with the placeholder name is overwritten. */
void Records_InsertHighB(char *name, u8 track, u32 value) {
    SaveRecTable tmp;
    u8 i;

    for (i = 0; i < 5; i++) {
        if (strcmp(gActiveSave->cupRecords[track].e[i].name, gLangText[LANG_EMPTY]) == 0) {
            strcpy((s32 *)gActiveSave->cupRecords[track].e[i].name, (s32)name);
            gActiveSave->cupRecords[track].e[i].value = value;
            return;
        }
        if (gActiveSave->cupRecords[track].e[i].value < value) {
            tmp = gActiveSave->cupRecords[track];
            memcpy(&gActiveSave->cupRecords[track].e[i + 1], &tmp.e[i], (4 - i) * sizeof(SaveRecord));
            strcpy((s32 *)gActiveSave->cupRecords[track].e[i].name, (s32)name);
            gActiveSave->cupRecords[track].e[i].value = value;
            return;
        }
    }
}

void Records_AddRaceTimes(RaceResult *rs) {
    u8 slot;

    slot = gRaceSetup.track + gRaceSetup.cup * 3 - 1;
    Records_InsertHighA(gProfileP1->name, rs->r[0].score, slot);
    if (gNumPlayers == 2) {
        Records_InsertHighA(gProfileP2->name, rs->r[1].score, slot);
    }
}

void Records_AddLapTimes(RaceResult *rs) {
    u8 slot;

    slot = gRaceSetup.track + gRaceSetup.cup * 3 - 1;
    if (rs->r[0].laps == gRaceSetup.f19) {
        Records_InsertTime(gProfileP1->name, rs->r[0].bestLap, slot);
    }
    if (gNumPlayers == 2 && rs->r[1].laps == gRaceSetup.f19) {
        Records_InsertTime(gProfileP2->name, rs->r[1].bestLap, slot);
    }
}

/* Records the race times and stores which cars/tracks this race unlocked for each player
 * (gNewCarsP1..gNewTracksP2, shown by Unlocks_ShowNext) before adding them to the profiles. */
void Records_SaveRaceResult(void *arg) {
    RaceResult *rs = arg;
    Profile *p1;
    Profile *p2;
    u32 p1Cars1;

    if (rs->outcome == 1) {
        if (gRaceSetup.flags & 2) {
            Records_AddRaceTimes(rs);
        }
        Records_AddLapTimes(rs);
    }

    p1 = gProfileP1;
    p1Cars1 = p1->carUnlocks[1];
    p2 = gProfileP2;
    gNewCarsP1 = rs->unlockedCars[0][0] & ~p1->carUnlocks[0];
    gNewCars2P1 = rs->unlockedCars[0][1] & ~p1Cars1;
    gNewTracksP1 = rs->unlockedTracks[0] & ~p1->trackUnlocks;
    gNewCarsP2 = rs->unlockedCars[1][0] & ~p2->carUnlocks[0];
    gNewCars2P2 = rs->unlockedCars[1][1] & ~p2->carUnlocks[1];
    gNewTracksP2 = rs->unlockedTracks[1] & ~p2->trackUnlocks;
    p1->carUnlocks[0] |= rs->unlockedCars[0][0];
    p1->carUnlocks[1] |= rs->unlockedCars[0][1];
    p1->trackUnlocks |= rs->unlockedTracks[0];
    p2->carUnlocks[0] |= rs->unlockedCars[1][0];
    p2->carUnlocks[1] |= rs->unlockedCars[1][1];
    p2->trackUnlocks |= rs->unlockedTracks[1];
}

void Help_Enter(void) {
    s32 buf[8];

    sprintf((char *)buf, (char *)&sBgHelpFmt, sysRandRange(10));
    Menu_LoadBg(buf);
    Menu_StartFadeIn();
    gHelpStartTime = sysTimeGetMillis();
    gHelpSfxPlayed = 0;
    gHelpLeaving = 0;
}


void Help_Draw(void) {
    Menu_SetupCamera();
    Menu_UpdateFade();
    if ((u8)gMenuFadeLevel == 0xFF && *(u8 *)&gHelpSfxPlayed == 0) {
        gHelpSfxPlayed = 1;
        sysSfxPlay(0x36, 1, 1.0f, 1.0f);
    }
    Menu_EndFrame();
}


void Help_Leave(void) {
    Menu_StartFadeOut();
    gHelpLeaving = 1;
}

void Help_Timeout10s(void) {
    if ((u32)sysTimeGetMillis() > (u32)(gHelpStartTime + 10000)) {
        Fsm_Trigger(&gMenuFsm, 0x7D);
    }
}


void Help_Input(void) {
    if (*(u8 *)&gHelpLeaving == 0 && (u32)sysTimeGetMillis() > (u32)(gHelpStartTime + 3000)) {
        Menu_HandlePad1(0x50);
        if (gNumPlayers == 2) {
            Menu_HandlePad2(0x50);
        }
    }
}


void Race_StartForMode(void) {
    switch (gActiveSave->gameMode) {
    case 0:
    case 1:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x7E);
        break;
    case 2:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x7F);
        break;
    case 3:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x80);
        break;
    case 4:
    default:
        Fsm_Trigger(&(*(s32 *)&gMenuFsm), 0x81);
        break;
    }
}

void Demo_Input(void) {
    Menu_HandlePad1(0x50);
}

void Race_StartDemo(void) {
    u8 i;
    u8 r;
    s32 (**rnd)(s32);

    Menu_FreeBg();
    rnd = &sysRandRange;
    do {
        do {
            gRaceSetup.cup = (*rnd)(4);
            gRaceSetup.track = (*rnd)(3) + 1;
        } while ((u8)Track_IsUnlocked(gRaceSetup.cup * 3 + (gRaceSetup.track - 1)) == 0);
    } while (gTrackNames[gRaceSetup.cup][gRaceSetup.track - 1] == 0);
    strcpy((s32 *)gRaceSetup.name, gWorldNames[gRaceSetup.cup]);
    gRaceSetup.count = 6;
    gRaceSetup.f19 = 1;
    gRaceSetup.f9C = gTuning[0x20];
    gRaceSetup.f1A = ((u8 *)gTrackLaps)[gRaceSetup.track - 1];
    memset(gCarFree, 1, 0x29);
    for (i = 0; i < gRaceSetup.count; i++) {
        r = sysRandRange(0x29);
        do {
            r++;
            if (r >= 0x29) {
                r = 0;
            }
        } while ((u8)Car_IsUnlocked(r, gProfileP1) == 0 || gCarFree[r] == 0);
        gCarFree[r] = 0;
        gRaceSetup.p[i].grid = i;
        strcpy((s32 *)gRaceSetup.p[i].name, (s32 *)gCarModelNames[r]);
        gRaceSetup.p[i].kind = 0;
        gRaceSetup.p[i].player = 0;
    }
    gRaceSetup.timeLimit = 60000;
    gRaceSetup.flags = 5;
    if ((u8)sysGameStartRace(&gRaceSetup) == 0) {
        Fsm_Trigger(&gMenuFsm, 0x82);
    }
    Music_StartRaceTrack();
}

void Race_ReturnDemo(void) {
    if (sysGameEndRace(&gRaceResult) == 0) {
        Fsm_Trigger(&gMenuFsm, 0x82);
    }
    Music_StopTrack();
}


void Demo_RunRace(void) {
    if (sysGameUpdate() != 0) {
        Fsm_Trigger(&gMenuFsm, 0x11);
    }
}


void Race_CopyPlayerNames(void) {
    strcpy(&gPlayer1Name, gProfileP1->name);
    strcpy(&gPlayer2Name, gProfileP2->name);
}

s32 Cheat_GetColorShiftFlag(u32 arg0) {
    return (arg0 >> 3) & 0x10;
}

s32 Cheat_GetMirrorFlag(u32 arg0) {
    return (arg0 >> 2) & 0x40;
}

void Race_StartPractice(void) {
    s32 one;
    s32 f;
    RaceSetup *g;

    Menu_FreeBg();
    Race_CopyPlayerNames();
    one = 1;
    gRaceSetup.count = gNumPlayers;
    strcpy((s32 *)gRaceSetup.name, gWorldNames[gProfileP1->track / 3]);
    gRaceSetup.cup = gProfileP1->track / 3;
    gRaceSetup.track = gProfileP1->track % 3 + 1;
    gRaceSetup.f19 = 2;
    gRaceSetup.f1A = gTrackLaps[(u8)(gProfileP1->track / 3)][(u8)gRaceSetup.track - 1];
    strcpy((s32 *)gRaceSetup.p[0].name, (s32 *)gCarModelNames[gProfileP1->car]);
    gRaceSetup.p[0].car = gProfileP1->car;
    gRaceSetup.p[0].grid = 0;
    gRaceSetup.p[0].kind = one;
    gRaceSetup.p[0].player = 0;
    if (gRaceSetup.count == 2) {
        strcpy((s32 *)gRaceSetup.p[1].name, (s32 *)gCarModelNames[gProfileP2->car]);
        gRaceSetup.p[1].car = gProfileP2->car;
        gRaceSetup.p[1].grid = 1;
        gRaceSetup.p[1].kind = one;
        gRaceSetup.p[1].player = 1;
    }
    gRaceSetup.f9C = gActiveSave->option0;
    if (gProfileP1->cheats != 0) {
        gRaceSetup.cheats = gProfileP1->cheats;
    } else if (gProfileP2->cheats != 0) {
        gRaceSetup.cheats = gProfileP2->cheats;
    } else {
        gRaceSetup.cheats = 0;
    }
    gRaceSetup.timeLimit = 1800000;
    if (gActiveSave->gameMode == 0) {
        gRaceSetup.flags = 12;
    } else {
        gRaceSetup.flags = 6;
    }
    f = Cheat_GetColorShiftFlag(gProfileP1->cheats) | Cheat_GetColorShiftFlag(gProfileP2->cheats) |
        Cheat_GetMirrorFlag(gProfileP1->cheats) | Cheat_GetMirrorFlag(gProfileP2->cheats);
    g = &gRaceSetup;
    g->flags |= f;
    if ((u8)sysGameStartRace(g) == 0) {
        Fsm_Trigger(&gMenuFsm, 0x82);
    }
    Music_StartRaceTrack();
}

void Race_ReturnPractice(void) {
    u32 *p = (u32 *)&gRaceResult;

    sysGameEndRace(p);
    switch (*p) {
        case 1:
            Fsm_Trigger(&gMenuFsm, 0x83);
            break;
        case 2:
            Fsm_Trigger(&gMenuFsm, 0x84);
            break;
        case 3:
            Fsm_Trigger(&gMenuFsm, 0x85);
            break;
        default:
            Fsm_Trigger(&gMenuFsm, 0x82);
            break;
    }
    Music_StopTrack();
    gProfileP1->cheats = 0;
    gProfileP2->cheats = 0;
}


void Practice_RunRace(void) {
    if (sysGameUpdate() != 0) {
        Fsm_Trigger(&gMenuFsm, 0x11);
    }
}


extern u8 gGridSlotFree[];
void Race_StartExhibition(void) {
    u8 i;
    u8 r;
    u8 k;
    s32 a;
    s32 b;
    s32 c;
    RaceSetup *g;

    Menu_FreeBg();
    Race_CopyPlayerNames();
    strcpy((s32 *)gRaceSetup.name, gWorldNames[(u8)(gProfileP1->track / 3)]);
    gRaceSetup.cup = gProfileP1->track / 3;
    gRaceSetup.track = gProfileP1->track % 3 + 1;
    gRaceSetup.f19 = 4;
    gRaceSetup.f1A = gTrackLaps[(u8)(gProfileP1->track / 3)][gRaceSetup.track - 1];
    memset(gCarFree, 1, 0x29);
    memset(gGridSlotFree, 1, 6);
    strcpy((s32 *)gRaceSetup.p[0].name, (s32 *)gCarModelNames[gProfileP1->car]);
    gRaceSetup.p[0].car = gProfileP1->car;
    gRaceSetup.p[0].kind = 1;
    gRaceSetup.p[0].player = 0;
    gCarFree[gProfileP1->car] = 0;
    do {
        k = sysRandRange(6);
    } while (gGridSlotFree[k] == 0);
    gRaceSetup.p[0].grid = k;
    gGridSlotFree[k] = 0;
    if (gNumPlayers == 2) {
        strcpy((s32 *)gRaceSetup.p[1].name, (s32 *)gCarModelNames[gProfileP2->car]);
        gRaceSetup.p[1].car = gProfileP2->car;
        gRaceSetup.p[1].kind = 1;
        gRaceSetup.p[1].player = 1;
        gCarFree[gProfileP2->car] = 0;
        gRaceSetup.p[0].grid = 0;
        gRaceSetup.p[1].grid = 1;
        gRaceSetup.count = 2;
    } else {
        gRaceSetup.count = 6;
    }
    for (i = gNumPlayers; i < gRaceSetup.count; i++) {
        r = sysRandRange(0x29);
        do {
            r++;
            if (r >= 0x29) {
                r = 0;
            }
        } while ((u8)Car_IsUnlocked(r, gProfileP1) == 0 || gCarFree[r] == 0);
        gCarFree[r] = 0;
        do {
            k = sysRandRange(6);
        } while (gGridSlotFree[k] == 0);
        gRaceSetup.p[i].grid = k;
        gGridSlotFree[k] = 0;
        strcpy((s32 *)gRaceSetup.p[i].name, (s32 *)gCarModelNames[r]);
        gRaceSetup.p[i].car = r;
        gRaceSetup.p[i].kind = 0;
        gRaceSetup.p[i].player = 0;
    }
    gRaceSetup.timeLimit = 0;
    gRaceSetup.f9C = gActiveSave->option0;
    if (gProfileP1->cheats != 0) {
        gRaceSetup.cheats = gProfileP1->cheats;
    } else if (gProfileP2->cheats != 0) {
        gRaceSetup.cheats = gProfileP2->cheats;
    } else {
        gRaceSetup.cheats = 0;
    }
    g = &gRaceSetup;
    g->flags = 0x20;
    a = Cheat_GetColorShiftFlag(gProfileP1->cheats);
    b = Cheat_GetColorShiftFlag(gProfileP2->cheats);
    c = Cheat_GetMirrorFlag(gProfileP1->cheats);
    g->flags |= a | b | c | Cheat_GetMirrorFlag(gProfileP2->cheats);
    if ((u8)sysGameStartRace(&gRaceSetup) == 0) {
        Fsm_Trigger(&gMenuFsm, 0x82);
    }
    Music_StartRaceTrack();
}

void Race_ReturnExhibition(void) {
    u32 *p = (u32 *)&gRaceResult;

    sysGameEndRace(p);
    switch (*p) {
        case 1:
            Fsm_Trigger(&gMenuFsm, 0x83);
            break;
        case 2:
            Fsm_Trigger(&gMenuFsm, 0x84);
            break;
        case 3:
            Fsm_Trigger(&gMenuFsm, 0x85);
            break;
        default:
            Fsm_Trigger(&gMenuFsm, 0x82);
            break;
    }
    Music_StopTrack();
    gProfileP1->cheats = 0;
    gProfileP2->cheats = 0;
}


void Exhibition_RunRace(void) {
    if (sysGameUpdate() != 0) {
        Fsm_Trigger(&gMenuFsm, 0x11);
    }
}


void Race_StartAirtime(void) {
    s32 a;
    s32 b;
    s32 c;
    RaceSetup *g;

    Menu_FreeBg();
    Race_CopyPlayerNames();
    strcpy((s32 *)gRaceSetup.name, gWorldNames[gProfileP1->track / 3]);
    gRaceSetup.cup = gProfileP1->track / 3;
    gRaceSetup.track = gProfileP1->track % 3 + 1;
    gRaceSetup.f19 = 2;
    gRaceSetup.f1A = gTrackLaps[(u8)(gProfileP1->track / 3)][(u8)gRaceSetup.track - 1];
    gRaceSetup.count = gNumPlayers;
    strcpy((s32 *)gRaceSetup.p[0].name, (s32 *)gCarModelNames[gProfileP1->car]);
    gRaceSetup.p[0].car = gProfileP1->car;
    gRaceSetup.p[0].kind = 1;
    gRaceSetup.p[0].player = 0;
    gRaceSetup.p[0].grid = 0;
    if (gRaceSetup.count == 2) {
        strcpy((s32 *)gRaceSetup.p[1].name, (s32 *)gCarModelNames[gProfileP2->car]);
        gRaceSetup.p[1].car = gProfileP2->car;
        gRaceSetup.p[1].kind = 1;
        gRaceSetup.p[1].player = 1;
        gRaceSetup.p[1].grid = 1;
    }
    gRaceSetup.timeLimit = 180000;
    gRaceSetup.f9C = gActiveSave->option0;
    if (gProfileP1->cheats != 0) {
        gRaceSetup.cheats = gProfileP1->cheats;
    } else if (gProfileP2->cheats != 0) {
        gRaceSetup.cheats = gProfileP2->cheats;
    } else {
        gRaceSetup.cheats = 0;
    }
    g = &gRaceSetup;
    g->flags = 6;
    a = Cheat_GetColorShiftFlag(gProfileP1->cheats);
    b = Cheat_GetColorShiftFlag(gProfileP2->cheats);
    c = Cheat_GetMirrorFlag(gProfileP1->cheats);
    g->flags |= a | b | c | Cheat_GetMirrorFlag(gProfileP2->cheats);
    if ((u8)sysGameStartRace(&gRaceSetup) == 0) {
        Fsm_Trigger(&gMenuFsm, 0x82);
    }
    Music_StartRaceTrack();
}

void Race_ReturnAirtime(void) {
    u32 *p = (u32 *)&gRaceResult;

    sysGameEndRace(p);
    switch (*p) {
        case 1:
            Fsm_Trigger(&gMenuFsm, 0x83);
            break;
        case 2:
            Fsm_Trigger(&gMenuFsm, 0x84);
            break;
        case 3:
            Fsm_Trigger(&gMenuFsm, 0x85);
            break;
        default:
            Fsm_Trigger(&gMenuFsm, 0x82);
            break;
    }
    Music_StopTrack();
    gProfileP1->cheats = 0;
    gProfileP2->cheats = 0;
}


void Airtime_RunRace(void) {
    if (sysGameUpdate() != 0) {
        Fsm_Trigger(&gMenuFsm, 0x11);
    }
}


u32 Car_WrapIndex(u32 arg0) {
    return ((arg0 & 0xFF) % 41) & 0xFF;
}

void Race_StartCup(void) {
    s32 buf[4];
    u8 i;
    u8 r;
    u8 c;
    s32 a;
    s32 b;
    s32 d;
    RaceSetup *g;

    Menu_FreeBg();
    Race_CopyPlayerNames();
    memset(gCarFree, 1, 0x29);
    strcpy((s32 *)gRaceSetup.p[0].name, (s32 *)gCarModelNames[gProfileP1->car]);
    gRaceSetup.p[0].car = gProfileP1->car;
    gRaceSetup.p[0].kind = 1;
    gRaceSetup.p[0].player = 0;
    gRaceSetup.p[0].grid = Cup_GetPosition(0);
    gCarFree[gProfileP1->car] = 0;
    if (gProfileP1->cup == 2) {
        gRaceSetup.count = 3;
        gRaceSetup.f9C = 0xFF;
        gRaceSetup.p[0].grid = 2;
        memcpy(&gRaceSetup.p[1], sTwinmillCarName, 9);
        gRaceSetup.p[1].car = 0x26;
        gRaceSetup.p[1].kind = 0;
        gRaceSetup.p[1].player = 0;
        gRaceSetup.p[1].grid = 0;
        memcpy(&gRaceSetup.p[2], sTwinmill2CarName, 9);
        gRaceSetup.p[2].car = 0x27;
        gRaceSetup.p[2].kind = 0;
        gRaceSetup.p[2].player = 0;
        gRaceSetup.p[2].grid = 1;
    } else {
        gRaceSetup.count = 6;
        gRaceSetup.f9C = gActiveSave->option0;
        for (i = 1; i < 6; i++) {
            r = (u8)Car_WrapIndex(((u8 *)gProfileP1 + i)[7]);
            do {
                r++;
                if (r >= 0x29) {
                    r = 0;
                }
            } while ((u8)Car_IsUnlocked(r, gProfileP1) == 0 || gCarFree[r] == 0);
            gCarFree[r] = 0;
            strcpy((s32 *)gRaceSetup.p[i].name, (s32 *)gCarModelNames[r]);
            gRaceSetup.p[i].car = r;
            gRaceSetup.p[i].kind = 0;
            gRaceSetup.p[i].player = 0;
            gRaceSetup.p[i].grid = Cup_GetPosition(i);
        }
    }
    c = gCupTracks[gProfileP1->cup][gProfileP1->cupRace];
    gRaceSetup.cup = c / 3;
    gRaceSetup.track = c % 3 + 1;
    strcpy((s32 *)gRaceSetup.name, gWorldNames[gRaceSetup.cup]);
    gRaceSetup.f19 = 6;
    gRaceSetup.f1A = gTrackLaps[gRaceSetup.cup][gRaceSetup.track - 1];
    gRaceSetup.timeLimit = 0;
    if (gProfileP1->cheats != 0) {
        gRaceSetup.cheats = gProfileP1->cheats;
    } else if (gProfileP2->cheats != 0) {
        gRaceSetup.cheats = gProfileP2->cheats;
    } else {
        gRaceSetup.cheats = 0;
    }
    g = &gRaceSetup;
    g->flags = 0x20;
    a = Cheat_GetColorShiftFlag(gProfileP1->cheats);
    b = Cheat_GetColorShiftFlag(gProfileP2->cheats);
    d = Cheat_GetMirrorFlag(gProfileP1->cheats);
    g->flags |= a | b | d | Cheat_GetMirrorFlag(gProfileP2->cheats);
    if (gProfileP1->cup == 1) {
        g->flags |= 0x100;
        sprintf((char *)buf, (char *)&sSecretCupWorldFmt, gProfileP1->cupRace + 1);
        strcpy((s32 *)g->sub, (s32)buf);
    } else if (gProfileP1->cup == 2) {
        g->flags |= 0x100;
        sprintf((char *)buf, (char *)&sTwinmillCupWorldName);
        strcpy((s32 *)g->sub, (s32)buf);
    }
    if ((u8)sysGameStartRace(&gRaceSetup) == 0) {
        Fsm_Trigger(&gMenuFsm, 0x82);
    }
    Music_StartRaceTrack();
}


void Race_ReturnCup(void) {
    u8 *lap;
    s32 ofs;
    s32 *recs;
    u8 i;
    s32 *res;

    for (i = 0, lap = &gRaceSetup.f19, recs = &gRaceResult.r[0].lapTime[-1]; i < 6; i++) {
        /* TODO(match-debt): recs[i].lap[*lap] adds the terms in another order; the row offset has to be
           computed first and added to &recs[*lap] as bytes. */
        ofs = i * sizeof(RacerResult);
        gRaceResult.r[i].bestLap = 0;
        *(s32 *)((s32)&recs[*lap] + ofs) = 0;
        gRaceResult.r[i].points = 0;
    }
    res = (s32 *)&gRaceResult;
    sysGameEndRace(res);
    switch ((u32)*res) {
    case 1:
        Fsm_Trigger(&gMenuFsm, 0x83);
        break;
    case 2:
        Fsm_Trigger(&gMenuFsm, 0x84);
        break;
    case 3:
        Fsm_Trigger(&gMenuFsm, 0x85);
        break;
    default:
        Fsm_Trigger(&gMenuFsm, 0x82);
        break;
    }
    Music_StopTrack();
    gProfileP1->cheats = 0;
    gProfileP2->cheats = 0;
}

void Cup_RunRace(void) {
    if (sysGameUpdate() != 0) {
        Fsm_Trigger(&gMenuFsm, 0x11);
    }
}

