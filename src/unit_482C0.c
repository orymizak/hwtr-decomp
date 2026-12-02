#include "common.h"
#include "include_asm.h"
#include "car.h"
#include "race.h"
extern void (*svcHudCountdown)(s32);
s32 Bld_GetLapLength(void);
extern u32 gLapLength;
s32 Car_IsPlayer(s32);
extern void (*audSfxPlay)(s32, s32, f32, f32);
void Hud_ShowLapTime(u8, u32, u8);
extern s32 gLapTrackId;
extern u32 gLapCount;
extern s32 gCheckpointCount;
extern u8 gLapBestLapMode;
extern u8 gLapNoFinish;
extern u8 gLapDisableTiming;

extern s32 gRaceClock;
extern s32 gRacePreStartClock;

void RaceClock_Advance(s32 arg0) {
    gRaceClock += arg0;
}

s32 RaceClock_Get(void) {
    return gRaceClock;
}

s32 RaceClock_GetPreStart(void) {
    return gRacePreStartClock;
}

void RaceClock_Reset(void) {
    gRaceClock = 0;
}

void RaceClock_Start(void) {
    u8 i;
    u8 j;
    s32 z;
    Car *c;

    gLapLength = Bld_GetLapLength();
    audSfxPlay(9, 1, 1.0f, 1.0f);
    svcHudCountdown(0);
    z = 0;
    gRacePreStartClock = gRaceClock;
    gRaceClock = 0;
    for (i = 0; i < 6; i++) {
        c = Car_Get(i);
        c->raceStartTime = z;
        c->lap = 0;
        c->bestLap = 0;
        c->checkpoint = 0;
        for (j = 0; j < 10; j++) {
            c->checkpoints[j] = 0;
        }
        for (j = 0; j < 8; j++) {
            c->lapStart[j] = 0;
        }
        if (gLapBestLapMode) {
            c->lapStart[0] = z;
        }
    }
}

s32 Lap_PassCheckpoint(u8 ch, u8 cp) {
    Car *c;
    u8 ok;
    u8 k;
    u8 i;
    u8 best;
    u32 t;

    c = Car_Get(ch);
    best = 0;
    if (c->finished != 0) {
        return 1;
    }
    k = cp - 1;
    ok = 1;
    for (i = 0; i < k; i++) {
        if (c->checkpoints[i] == 0) {
            ok = 0;
            break;
        }
    }
    if ((gLapDisableTiming == 0) & (ok == 0)) {
        if ((u8)Car_IsPlayer(ch) != 0) {
            if (c->checkpoint != 0 || k != gCheckpointCount - 1) {
                if (k != c->checkpoint - 1) {
                    audSfxPlay(11, 0, 1.0f, 1.0f);
                }
            }
        }
    }
    if (!ok || c->checkpoints[k] != 0) {
        return 0;
    }
    if (k < (u32)(gCheckpointCount - 1)) {
        if (gLapDisableTiming == 0) {
            if ((u8)Car_IsPlayer(ch) != 0) {
                audSfxPlay(10, 0, 1.0f, 1.0f);
            }
        }
        c->checkpoints[k] = 1;
        c->checkpoint++;
        goto done;
    }
    if (k != gCheckpointCount - 1) {
        return 1;
    }
    if (gLapDisableTiming == 0) {
        if ((u8)Car_IsPlayer(ch) != 0) {
            audSfxPlay(12, 0, 1.0f, 1.0f);
        }
        t = gRaceClock;
        if (gLapBestLapMode == 1) {
            if (c->bestLap == 0 || t - c->lapStart[0] < c->bestLap) {
                c->bestLap = t - c->lapStart[0];
                best = 1;
            }
            if ((u8)Car_IsPlayer(ch) != 0) {
                Hud_ShowLapTime(c->playerIdx, t - c->lapStart[0], best);
            }
            c->lapStart[0] = t;
            c->lap = 1;
        } else {
            if (c->bestLap == 0 || t - c->lapStart[c->lap - 1] < c->bestLap) {
                c->bestLap = t - c->lapStart[c->lap - 1];
                best = 1;
            }
            if ((u8)Car_IsPlayer(ch) != 0) {
                Hud_ShowLapTime(c->playerIdx, t - c->lapStart[c->lap - 1], best);
            }
            c->lapStart[c->lap] = t;
            c->lap++;
            if (gLapNoFinish == 0 && c->lap == gLapCount) {
                c->finished = 1;
            }
        }
    }
    c->checkpoint = 0;
    for (i = 0; i < 10; i++) {
        c->checkpoints[i] = 0;
    }
done:
    return 1;
}

s32 Lap_Init(RaceSetup *cfg) {
    gRacePreStartClock = 0;
    gLapTrackId = cfg->track;
    gLapCount = cfg->f19;
    gCheckpointCount = cfg->f1A;
    if (cfg->flags & 2) {
        gLapDisableTiming = 1;
    } else {
        gLapDisableTiming = 0;
    }
    if (cfg->flags & 4) {
        gLapNoFinish = 1;
    } else {
        gLapNoFinish = 0;
    }
    if (cfg->flags & 8) {
        gLapBestLapMode = 1;
    } else {
        gLapBestLapMode = 0;
    }
    return 1;
}

s32 Lap_Shutdown(void) {
    return 1;
}

s32 Car_CheckFinished(u8 i) {
    Car *p = Car_Get(i);

    if (p->finished != 0) {
        p->throttle = 0.0f;
        p->brake = 0.0f;
        p->handbrake = 1;
        p->respawnBtn = 0;
        p->turboBtn = 0;
        p->yaw = 1.0f;
        return 1;
    }
    return 0;
}

extern s32 (*svcRandRange)(u32);
f32 Ai_GetRaceDistance(u8);
/* Returns the total race time and best lap of car id; a car still racing gets its remaining laps
 * estimated from its distance to the finish and the reference lap time. */
void Lap_GetTimes(u8 id, u32 *total, u32 *best) {
    Car *car;
    u8 lap;
    f32 d;
    u32 now;
    u32 t;
    u32 lapTime;
    u32 n;

    car = Car_Get(id);
    if (!(car->flags & 1) && !car->finished) {
        lap = car->lap;
        d = Ai_GetRaceDistance(id);
        if (d < 0.0f) {
            d = -d;
        }
        t = (s32)(d * 1000.0f);
        n = (gLapCount - 1 - lap) * gLapLength;
        if (t < n) {
            t = 0;
        } else {
            t -= n;
        }
        t = (s32)((f32)t / car->k534);
        now = gRaceClock;
        car->lapStart[lap] = now + t;
        if (lap != 0) {
            lapTime = car->lapStart[lap] - car->lapStart[lap - 1];
        } else {
            lapTime = car->lapStart[0];
        }
        if (car->bestLap == 0 || lapTime < car->bestLap) {
            car->bestLap = lapTime;
        }
        for (lap++; lap < gLapCount; lap++) {
            lapTime = (s32)((f32)gLapLength / car->k534) + svcRandRange(gLapLength / 20);
            car->lapStart[lap] = lapTime + car->lapStart[lap - 1];
            if (car->bestLap == 0 || lapTime < car->bestLap) {
                car->bestLap = lapTime;
            }
        }
        car->finished = 1;
        car->lap = gLapCount;
    }
    *total = car->lapStart[gLapCount - 1];
    *best = car->bestLap;
}
