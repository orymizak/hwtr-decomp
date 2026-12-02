#ifndef AI_H
#define AI_H

#include "math.h"
#include "car.h"
#include "race.h"

/* Track-path follower state (.BLD spline/waypoint cursor, 0x88 bytes).
 * Embedded in each AiSlot and snapshotted into Car.savedState on checkpoint/respawn. */
typedef struct {
    /* 0x00 */ Vec3f pos;               /* current interpolated centerline position */
    /* 0x0C */ f32 rightWidth;          /* interpolated right track half-width */
    /* 0x10 */ f32 leftWidth;           /* interpolated left track half-width */
    /* 0x14 */ f32 turnRate;            /* signed yaw rate across current bend (rad/s) */
    /* 0x18 */ u32 flags;               /* track segment flags (bit 1 = airborne/jump) */
    /* 0x1C */ f32 lapRemDist;          /* remaining distance/time on current lap */
    /* 0x20 */ f32 jumpRemTime;         /* remaining time on current jump segment */
    /* 0x24 */ s32 branchCount;         /* number of outgoing branches at a fork node */
    /* 0x28 */ u32 branchFlags[2];      /* low 16 bits: car mask; 0x20000000 right, 0x40000000 left */
    /* 0x30 */ u8 branchWeights[2][16]; /* per-capability preference weights at a fork */
    /* 0x50 */ s32 branchSel;           /* chosen branch index (0/1), or -1 while pending */
    /* 0x54 */ Vec3f segStart;          /* start point of current segment */
    /* 0x60 */ Vec3f segEnd;            /* end point of current segment */
    /* 0x6C */ f32 rightWidth0;         /* right half-width at segStart */
    /* 0x70 */ f32 leftWidth0;          /* left half-width at segStart */
    /* 0x74 */ f32 rightWidth1;         /* right half-width at segEnd */
    /* 0x78 */ f32 leftWidth1;          /* left half-width at segEnd */
    /* 0x7C */ u16 nodeOff;             /* byte offset of next node in .BLD stream */
    /* 0x7E */ u8 pad7E[2];
    /* 0x80 */ f32 segDur;              /* segment duration in ms (100.0f) */
    /* 0x84 */ f32 segTime;             /* elapsed time along current segment */
} AiPath; /* size = 0x88 */

/* Respawn record returned by Bld_FindRecord: room, track distance key, position and forward vector. */
typedef struct {
    /* 0x00 */ u16 room;
    /* 0x02 */ u16 key;
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ Vec3f dir;
} BldRespawn; /* size = 0x1C */

s32 Ai_Init(RaceSetup *cfg);
void Ai_StartRace(void);
s32 Ai_Shutdown(void);
void Ai_InitRacer(Car *car, u8 grid, RaceSetup *cfg);
void Ai_Step(u32 dtMs);
void Ai_Update(u32 dtMs);
void Ai_ApplyImpulse(Car *car);
void Ai_SyncCars(void);
f32 Ai_GetRaceDistance(u8 i);
AiPath *Ai_GetSlot(Car *car);
void Ai_RestoreSlot(Car *car, AiPath *path);

#endif
