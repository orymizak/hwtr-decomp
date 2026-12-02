#ifndef HUD_H
#define HUD_H

#include "race.h"

/* Per-player HUD element visibility flags (gHudFlags). */
#define HUD_FLAG_SPEED       0x0001
#define HUD_FLAG_TIMER       0x0002
#define HUD_FLAG_LAPS        0x0004
#define HUD_FLAG_POSITION    0x0008
#define HUD_FLAG_PICKUP      0x0010
#define HUD_FLAG_TURBOS      0x0020
#define HUD_FLAG_STUNT       0x0200
#define HUD_FLAG_TRICK_POPUP 0x0400

u8 Hud_Init(RaceSetup *cfg);
s32 Hud_Shutdown(void);
void Hud_SetPlayer(u8 idx, s32 mode, s8 racerId);
void Hud_Draw(void);
void Hud_SetResultRacer(s8 racerId, u8 place);
void Hud_SetBestLapRacer(s8 racerId);
void Hud_ShowLapTime(u8 idx, s32 lapTimeMs, s8 isBest);
void Hud_ShowTrick(u8 idx, s32 pts, u16 trickId, u8 turbos);
void Hud_ShowTurbosGained(u8 idx, s32 count);
void Hud_SetVisible(u8 idx, u8 pressed);

#endif
