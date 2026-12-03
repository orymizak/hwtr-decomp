#include "common.h"
#include "race.h"
#include "input.h"
#include "physics.h"
#include "include_asm.h"
#include "car.h"
#include "lang.h"

extern void (*svcGamePauseBegin)(void);
extern void (*audSfxPlay)(s32, s32, f32, f32);
extern u8 (*audSndSrcCreate)(void);

typedef struct {
    /* 0x0 */ u8 id;
    /* 0x1 */ u8 looping;
    /* 0x2 */ u8 pad[2];
    /* 0x4 */ s32 lastTime;
} RaceSfxSlot; /* size = 0x8 */

typedef struct {
    /* 0x0 */ u8 srcId;
    /* 0x1 */ u8 pad1[3];
    /* 0x4 */ s32 flags;
    /* 0x8 */ s32 animObj;
    /* 0xC */ s32 sndType;
} TrackSndMarker; /* size = 0x10 */

typedef struct {
    /* 0x0 */ u8 carId;
    /* 0x1 */ u8 slipLoop;
    /* 0x2 */ u8 pad2[2];
    /* 0x4 */ f32 rpm;
    /* 0x8 */ u8 hitLoop;
    /* 0x9 */ u8 pad9[3];
    /* 0xC */ u32 hitHold;
} RaceCarAudio; /* size = 0x10 */

typedef struct {
    /* 0x0 */ u32 time;
    /* 0x4 */ u32 best;
    /* 0x8 */ u8 id;
} RacerFinishEntry;

extern RaceCarAudio gRaceAudioCars[];
extern u8 gRaceAudioHumanCount;
extern s32 gRaceAudioSilenced;
extern void (*audCarSndInit)(u8, u8, RaceSetup *);
extern void (*audCarSndStopEngine[])(u8);
extern void (*audMusicStop)(void);
void RaceAudio_Pause(void);
extern void (*svcHudCountdown)(s32);
extern void (*svcWorldUpdate)(u32);
extern u8 (*sysInputIsKeyHeldAny)(s32);
extern void (*sysInputRumbleStopAll)(void);
u8 Race_PollPauseButton(void);
void Race_ReadPlayerControls(u8);
void Cars_Update(s32);
void TrackObj_Update(void);
void Debris_Update(s32);
void RaceCam_Update(s32);
void Pickup_Update(void);
void RaceClock_Advance(s32);
void RaceAudio_Update(u32);
void AnimTrack_Update(void);
void Hud_SetPlayer(u8, s32, u8);
void RaceView_Draw(u32);
void RaceClock_Start(void);
u32 Replay_GetCount(void);
void Replay_Show(u32);
void Pause_SetPlayer(u8);
extern s32 gTrackSongTable[];
extern s32 gRaceEndTime;
extern u8 gRaceSkipArmed;
void Replay_Record(void);
void Lap_GetTimes(u8, u32 *, u32 *);
void Hud_SetResultRacer(u8, u8);
void Hud_SetBestLapRacer(u8);
void RaceAudio_Silence(void);
extern u8 gHumanRacer[];
extern u8 gRaceCountdown3Done;
extern u8 gRaceCountdown2Done;
extern u8 gRaceCountdown1Done;
extern u8 gRaceIsDemo;
extern u8 gRacePausePlayer;
extern s32 gRaceStartDelay;
extern s32 gRaceAudioTick;
extern u8 (*svcRacePreLoad)(RaceSetup *);
extern u8 (*svcTrackLoad)(RaceSetup *);
extern u8 (*svcRacePostLoad)(RaceSetup *);
extern void (*sysInputRumbleResume)(void);
u8 RaceAudio_Load(void);
void RaceClock_Reset(void);
void RaceCam_StartIntro(void);
s32 RaceCam_GetIntroDuration(void);
void RaceCam_EndIntro(void);
void Coll_Update(void);
void Ai_StartRace(void);
u8 Hud_Init(RaceSetup *);
u8 RaceView_Init(RaceSetup *);
u8 AnimTrack_Init(RaceSetup *);
u8 Bld_Load(RaceSetup *);
u8 Rumble_Init(RaceSetup *);
u8 Coll_Init(RaceSetup *);
u8 Ai_Init(RaceSetup *);
u8 Cars_Init(RaceSetup *);
u8 RaceCam_Init(RaceSetup *);
u8 TrackObj_Init(RaceSetup *);
u8 Pickup_Init(RaceSetup *);
u8 Lap_Init(RaceSetup *);
u8 Debris_Init(RaceSetup *);
u8 Replay_Init(RaceSetup *);
extern void (*audCarSndPlayOneShot)(u8, s32, f32);
extern u32 (*svcGamePauseUpdate)(void);
extern void (*svcGamePauseEnd)(s32);
extern s32 (*svcTimeGetMillis)(void);
extern void (*svcRacePhaseChanged)(s32);
extern u8 gRacePauseRequested;
extern u8 gRacePauseReleased;
extern u8 gRaceShowResults;
extern s32 gRaceSimTime;
extern s32 gRaceLastTime;
extern u8 (*svcRacePreUnload)(RaceResult *);
extern u8 (*svcRacePostUnload)(RaceResult *);
extern u8 (*svcTrackUnload)();
extern u32 gRacerCount;
extern u8 gRacePoints[];
extern s32 gRaceOutcome;
u8 Replay_Shutdown(RaceResult *);
u8 Debris_Shutdown(RaceResult *);
u8 Lap_Shutdown(RaceResult *);
u8 Pickup_Shutdown(RaceResult *);
u8 TrackObj_Shutdown(RaceResult *);
u8 RaceCam_Shutdown(RaceResult *);
u8 RaceAudio_Unload(RaceResult *);
u8 Cars_Shutdown(RaceResult *);
u8 Ai_Shutdown(RaceResult *);
u8 RaceView_Shutdown(RaceResult *);
u8 Coll_Shutdown(RaceResult *);
u8 Rumble_Shutdown(RaceResult *);
u8 Bld_Free();
u8 AnimTrack_Shutdown(RaceResult *);
u8 Hud_Shutdown(RaceResult *);
extern u8 gRaceAudioCarCount;
extern u8 gTrackSndMarkerCount;
extern TrackSndMarker *gTrackSndMarkers;
extern void (*audCarSndStartEngine)(u8, s32);
extern void (*audSndSrcPlay)(u8, s32, s32, s32);
extern s32 (*audMusicGetTrack)();
extern void (*audMusicPlayTrack)(s32);
extern u8 gRaceHasTimeLimit;
extern u32 gRaceTimeLimit;
extern u32 gHumanCount;
extern u8 gHumanFinished[];
u32 RaceClock_Get(void);
u8 Car_CheckFinished(u8);
extern RaceSfxSlot gRaceSfx[];
extern void (*audSndSrcStop)(s32);
extern s32 gJukeboxTitles[];
extern s32 gJukeboxArtists[];
extern s32 gGameStateFuncs[];
extern s32 gGameState;

extern s32 gRacePhase;
extern s32 gRaceLoadSteps;
extern s32 gRaceLoadStep;
extern s32 (*svcLoadingProgress)(s32);
extern s32 gRaceAnnouncerKind;
extern u8 gRaceAnnouncerIdle;
extern u32 gRaceAnnouncerTimer;

void Race_LoadProgressInit(RaceSetup *cfg);
void Race_LoadProgressStep(void);
u8 RaceAudio_Init(RaceSetup *t);
s32 Race_Init(RaceSetup *cfg) {
    u8 i;

    gRaceOutcome = 0;
    gRacerCount = cfg->count;
    gHumanCount = 0;
    for (i = 0; i < gRacerCount; i++) {
        gRacePoints[i] = 0;
        if (cfg->p[i].kind == 1) {
            gHumanRacer[cfg->p[i].player] = i;
            gHumanCount++;
        }
    }
    for (i = 0; i < 2; i++) {
        gHumanFinished[i] = 0;
    }
    if (cfg->flags & 4) {
        gRaceTimeLimit = cfg->timeLimit;
        gRaceHasTimeLimit = 1;
    } else {
        gRaceHasTimeLimit = 0;
    }
    gRaceIsDemo = cfg->flags & 1;
    gRaceCountdown1Done = 0;
    gRaceCountdown2Done = 0;
    gRaceCountdown3Done = 0;
    gRaceShowResults = 0;
    gRacePauseReleased = 1;
    gRacePausePlayer = 0;
    gRacePauseRequested = 0;
    if (!svcRacePreLoad(cfg)) {
        return 0;
    }
    Race_LoadProgressInit(cfg);
    Race_LoadProgressStep();
    if (!Hud_Init(cfg)) {
        return 0;
    }
    Race_LoadProgressStep();
    Race_LoadProgressStep();
    if (!svcTrackLoad(cfg)) {
        return 0;
    }
    Race_LoadProgressStep();
    if (!AnimTrack_Init(cfg)) {
        return 0;
    }
    if (!Bld_Load(cfg)) {
        return 0;
    }
    if (!Rumble_Init(cfg)) {
        return 0;
    }
    if (!Coll_Init(cfg)) {
        return 0;
    }
    Race_LoadProgressStep();
    if (!RaceView_Init(cfg)) {
        return 0;
    }
    if (!Ai_Init(cfg)) {
        return 0;
    }
    if (!Cars_Init(cfg)) {
        return 0;
    }
    if (!RaceAudio_Init(cfg)) {
        return 0;
    }
    if (!RaceCam_Init(cfg)) {
        return 0;
    }
    if (!TrackObj_Init(cfg)) {
        return 0;
    }
    if (!Pickup_Init(cfg)) {
        return 0;
    }
    if (!Lap_Init(cfg)) {
        return 0;
    }
    if (!Debris_Init(cfg)) {
        return 0;
    }
    if (!Replay_Init(cfg)) {
        return 0;
    }
    if (!RaceAudio_Load()) {
        return 0;
    }
    Race_LoadProgressStep();
    if (!svcRacePostLoad(cfg)) {
        return 0;
    }
    gGameState = 0;
    gRacePhase = 0;
    svcRacePhaseChanged(0);
    RaceClock_Reset();
    RaceCam_StartIntro();
    if (gHumanCount == 1 && gRacerCount == 6) {
        gRaceStartDelay = RaceCam_GetIntroDuration();
    } else {
        gRaceStartDelay = 0;
        RaceCam_EndIntro();
    }
    gRaceSimTime = 0;
    gRaceLastTime = 0;
    gRaceAudioTick = svcTimeGetMillis();
    Coll_Update();
    Ai_StartRace();
    sysInputRumbleResume();
    return 1;
}

    /* TODO (Clean version / Bug check): [evaluated 2026-11-18: done with RaceResult (race.h); the
    `err += f() == 0` chain stays: && short-circuits and changes behaviour and the ROM] */
u8 Race_Shutdown(RaceResult *o) {
    s32 err;
    u8 i;

    memset(o, 0, RACE_RESULT_SIZE);
    if (svcRacePreUnload(o) == 0) {
        return 0;
    }
    err = Replay_Shutdown(o) == 0;
    err += Debris_Shutdown(o) == 0;
    err += Lap_Shutdown(o) == 0;
    err += Pickup_Shutdown(o) == 0;
    err += TrackObj_Shutdown(o) == 0;
    err += RaceCam_Shutdown(o) == 0;
    err += RaceAudio_Unload(o) == 0;
    err += Cars_Shutdown(o) == 0;
    err += Ai_Shutdown(o) == 0;
    err += RaceView_Shutdown(o) == 0;
    err += Coll_Shutdown(o) == 0;
    err += Rumble_Shutdown(o) == 0;
    err += Bld_Free() == 0;
    err += AnimTrack_Shutdown(o) == 0;
    err += svcTrackUnload() == 0;
    err += Hud_Shutdown(o) == 0;
    if (svcRacePostUnload(o) == 0) {
        return 0;
    }
    for (i = 0; i < gRacerCount; i++) {
        o->r[i].points = gRacePoints[i];
    }
    o->outcome = gRaceOutcome;
    return err == 0;
}

    /* TODO (Clean version / Bug check): [evaluated 2026-11-18: the single `return 1` changes the
    ROM; the dead if/else is in the original] Eliminate dead branch and clean up state dispatch:
    if (gGameState != 2) {
        gGameStateFuncs[gGameState]();
        return 0;
    }
    return 1; // Both if (gGameState) and else branches redundantly return 1
    */
s32 Game_RunState(void) {
  if (gGameState != 2) {
    ((s32 (*)()) gGameStateFuncs[gGameState])();
    return 0;
  }
  if (gGameState) {
    return 1;
  }
  else
  {
    return 1;
  }
}

    /* TODO (Clean version / Bug check): [evaluated 2026-11-18: the struct assignment and a points
    table both change the ROM] Use struct assignment and static lookup table for points:
    static const u8 sPointsTable[] = { 10, 8, 7, 6, 5, 4 };
    ...
    if (b != i) {
        tmp = r[i];
        r[i] = r[b];
        r[b] = tmp;
    }
    gRacePoints[p->id] = (p->time != 0 && (u32)i < 6) ? sPointsTable[i] : 0;
    */
void Race_ComputeResults(void) {
    RacerFinishEntry r[6];
    RacerFinishEntry tmp;
    s8 i;
    s8 j;
    s8 b;
    RacerFinishEntry *p;

    Replay_Record();
    gRaceEndTime = gRaceLastTime;
    for (i = 0; i < (s8)gRacerCount; i++) {
        Lap_GetTimes(i, &r[i].time, &r[i].best);
        r[i].id = i;
    }
    for (i = 0; i < (s8)gRacerCount; i++) {
        b = i;
        for (j = i + 1; j < (s8)gRacerCount; j++) {
            if (r[j].time != 0 && (r[j].time < r[b].time || r[b].time == 0)) {
                b = j;
            }
        }
        if (b != i) {
            tmp.time = r[i].time;
            tmp.id = r[i].id;
            tmp.best = r[i].best;
            r[i].time = r[b].time;
            r[i].id = r[b].id;
            r[i].best = r[b].best;
            r[b].time = tmp.time;
            r[b].id = tmp.id;
            r[b].best = tmp.best;
        }
        p = &r[i];
        Hud_SetResultRacer(p->id, i + 1);
        if (p->time != 0) {
            switch (i) {
            case 0:
                gRacePoints[r[i].id] = 10;
                break;
            case 1:
                gRacePoints[r[i].id] = 8;
                break;
            case 2:
                gRacePoints[r[i].id] = 7;
                break;
            case 3:
                gRacePoints[r[i].id] = 6;
                break;
            case 4:
                gRacePoints[r[i].id] = 5;
                break;
            case 5:
                gRacePoints[r[i].id] = 4;
                break;
            default:
                gRacePoints[p->id] = 0;
                break;
            }
        } else {
            gRacePoints[p->id] = 0;
        }
    }
    b = -1;
    for (j = 0; j < (s8)gRacerCount; j++) {
        if (r[j].best != 0 && (b == -1 || r[j].best < r[b].best || r[b].best == 0)) {
            b = j;
        }
    }
    if (b != -1) {
        Hud_SetBestLapRacer(r[b].id);
    }
    RaceAudio_Silence();
    gRaceSkipArmed = 0;
}

void Race_PauseBegin(void);
u8 Race_IsFinished(void);
/* Stops a car that is still driving (flags & 3) when the race ends. */
static inline void Car_StopAtFinish(Car *c) {
    if (c->flags & 3) {
        c->yaw = 1.0f;
        c->throttle = 0.0f;
        c->brake = 0.0f;
        c->handbrake = 1;
        c->respawnBtn = 0;
        c->turboBtn = 0;
    }
}

/* Countdown after the intro (gRaceStartDelay): "3", "2", "1", then the race starts. */
#define COUNTDOWN_3_MS 1200
#define COUNTDOWN_2_MS 2550
#define COUNTDOWN_1_MS 3800
#define COUNTDOWN_GO_MS 5000

void Race_Update(void) {
    u32 now;
    u32 delta;
    s32 prev;
    u32 i;
    u32 n;
    Car *c;
    s32 unused[2];

    now = svcTimeGetMillis();
    prev = gRaceLastTime;
    delta = now - prev;
    if (prev + 100 < now) {
        gRaceLastTime = now - 100;
        gRaceSimTime += gRaceLastTime - prev;
    }
    while (gRaceSimTime < now) {
        gRacePausePlayer = Race_PollPauseButton();
        if ((u32)gRacePhase < 2) {
            for (i = 0; i < gHumanCount; i++) {
                Race_ReadPlayerControls(i);
            }
        }
        if (gRaceShowResults == 0) {
            if (gRacePhase != 0) {
                Cars_Update(10);
                Coll_Update();
                TrackObj_Update();
                Debris_Update(10);
            }
            RaceCam_Update(10);
            Pickup_Update();
        }
        RaceClock_Advance(10);
        gRaceSimTime += 10;
    }
    if (gRaceAudioTick < now) {
        if (gRacePhase != 3) {
            RaceAudio_Update(100);
        }
        while (gRaceAudioTick < now) {
            gRaceAudioTick += 100;
        }
    }
    if (gRaceShowResults == 0) {
        AnimTrack_Update();
    }
    if (gRacePhase == 1) {
        for (i = 0; i < gHumanCount; i++) {
            if (gHumanFinished[i] == 0) {
                Hud_SetPlayer(i, 1, gHumanRacer[i]);
            } else {
                Hud_SetPlayer(i, 3, gHumanRacer[i]);
            }
        }
    } else if (gRacePhase == 2 || gRacePhase == 3) {
        for (i = 0; i < gHumanCount; i++) {
            Hud_SetPlayer(i, 3, gHumanRacer[i]);
        }
    }
    svcWorldUpdate(gRaceShowResults == 0 ? delta : 0);
    RaceView_Draw(delta);
    gRaceLastTime = now;
    switch ((u32)gRacePhase) {
    case 0:
        if (RaceClock_Get() >= gRaceStartDelay) {
            RaceCam_EndIntro();
        } else if (sysInputIsKeyHeldAny(KEY_A)) {
            gRaceStartDelay = RaceClock_Get();
        }
        if (RaceClock_Get() >= gRaceStartDelay + COUNTDOWN_3_MS && gRaceCountdown3Done == 0) {
            audSfxPlay(6, 1, 1.0f, 1.0f);
            svcHudCountdown(3);
            gRaceCountdown3Done = 1;
        } else if (RaceClock_Get() >= gRaceStartDelay + COUNTDOWN_2_MS && gRaceCountdown2Done == 0) {
            audSfxPlay(7, 1, 1.0f, 1.0f);
            svcHudCountdown(2);
            gRaceCountdown2Done = 1;
        } else if (RaceClock_Get() >= gRaceStartDelay + COUNTDOWN_1_MS && gRaceCountdown1Done == 0) {
            audSfxPlay(8, 1, 1.0f, 1.0f);
            svcHudCountdown(1);
            gRaceCountdown1Done = 1;
        } else if (RaceClock_Get() >= gRaceStartDelay + COUNTDOWN_GO_MS) {
            Replay_Record();
            RaceClock_Start();
            gRacePhase = 1;
            svcRacePhaseChanged(1);
            gRaceCountdown3Done = 0;
            gRaceCountdown2Done = 0;
            gRaceCountdown1Done = 0;
        }
        break;
    case 1:
        if (Race_IsFinished()) {
            if (gRaceIsDemo == 0) {
                sysInputRumbleStopAll();
                Race_ComputeResults();
                gRacePhase = 3;
                svcRacePhaseChanged(2);
                gRaceOutcome = 1;
                for (i = 0; i < gRacerCount; i++) {
                    Car_StopAtFinish(Car_Get(i));
                }
            } else {
                gGameState = 2;
            }
        }
        break;
    case 2:
        sysInputRumbleStopAll();
        Race_ComputeResults();
        gRacePhase = 3;
        for (i = 0; i < gRacerCount; i++) {
            Car_StopAtFinish(Car_Get(i));
        }
        gRaceEndTime = gRaceLastTime - 4000;
        break;
    case 3:
        if (gRaceSkipArmed == 0) {
            gRaceSkipArmed = sysInputIsKeyHeldAny(KEY_A) == 0;
        }
        if (now - gRaceEndTime > 4000) {
            if (gRaceShowResults == 0) {
                svcRacePhaseChanged(3);
            }
            gRaceShowResults = 1;
            n = Replay_GetCount();
            if (n != 0) {
                i = (now - gRaceEndTime - 4000) / 2000;
                Replay_Show(i % n);
            }
            if (now - gRaceEndTime > 30000 || (gRaceSkipArmed != 0 && sysInputIsKeyHeldAny(KEY_A)) || sysInputIsKeyHeldAny(0x1A)) {
                gGameState = 2;
            }
        }
        break;
    }
    if (gRacePauseReleased != 0 && gRacePausePlayer != 0) {
        gRacePauseRequested = 1;
    }
    if (gRacePausePlayer == 0 && gRacePauseReleased == 0) {
        gRacePauseReleased = 1;
    }
    if (gGameState == 0 && gRaceIsDemo == 0 && gRacePauseRequested != 0 && (u32)gRacePhase < 2) {
        Pause_SetPlayer(gRacePausePlayer);
        Race_PauseBegin();
        gGameState = 1;
    }
}

void Race_PauseBegin(void) {
    RaceAudio_Pause();
    svcGamePauseBegin();
    audSfxPlay(0xE, 0, 1.0f, 1.0f);
}


void RaceAudio_Resume(void);
    /* TODO (Clean version / Bug check): [evaluated 2026-11-18: not equivalent: case 1 calls
    RaceAudio_Resume between the steps and other results must do nothing; hoisting also changes the
    ROM] Hoist shared pause-exit state updates out of the switch cases:
    svcGamePauseEnd(choice);
    gRacePauseRequested = 0;
    gRacePauseReleased = 0;
    v = svcTimeGetMillis();
    gRaceSimTime = v;
    gRaceLastTime = v;
    switch (choice) { ... }
    */
void Race_PauseUpdate(void) {
    s32 v;

    switch (svcGamePauseUpdate()) {
        case 1:
            svcGamePauseEnd(1);
            RaceAudio_Resume();
            gRacePauseRequested = 0;
            gRacePauseReleased = 0;
            v = svcTimeGetMillis();
            gRaceSimTime = v;
            gRaceLastTime = v;
            gGameState = 0;
            break;
        case 2:
            svcGamePauseEnd(2);
            gRacePauseRequested = 0;
            gRacePauseReleased = 0;
            v = svcTimeGetMillis();
            gRaceSimTime = v;
            gRaceLastTime = v;
            gGameState = 2;
            gRaceOutcome = 2;
            break;
        case 3:
            svcGamePauseEnd(3);
            gRacePauseRequested = 0;
            gRacePauseReleased = 0;
            v = svcTimeGetMillis();
            gRaceSimTime = v;
            gRaceLastTime = v;
            if (gRacePhase == 0) {
                gGameState = 2;
            } else {
                gGameState = 0;
                gRacePhase = 2;
                svcRacePhaseChanged(3);
                gRaceShowResults = 1;
            }
            gRaceOutcome = 3;
            break;
    }
}

#define RACE_MAX_TIME_MS 1799999 /* a race ends after 30 minutes */

u8 Race_IsFinished(void) {
    u8 ok = 1;
    u8 i;

    if (RaceClock_Get() > RACE_MAX_TIME_MS) {
        return 1;
    }
    if (gRaceHasTimeLimit != 0) {
        ok = RaceClock_Get() >= gRaceTimeLimit;
    } else {
        for (i = 0; i < gHumanCount; i++) {
            u8 v = Car_CheckFinished(i);

            if (v == 0) {
                ok = 0;
            }
            gHumanFinished[i] = v;
        }
    }
    return ok;
}

extern u8 gHumanRacer[];
extern s32 (*sysInputGetControl[])(s32, s32);
void RaceCam_SetFlag4A(u8, u8);
void Hud_SetVisible(u8, u8);

void Race_ReadPlayerControls(u8 pl) {
    Car *c = Car_Get(gHumanRacer[pl]);
    f32 s;
    f32 lim;
    f32 t;

    if (c->finished != 0) {
        c->throttle = 0;
        c->brake = 0;
        c->handbrake = 1;
        c->respawnBtn = 0;
        c->turboBtn = 0;
        c->yaw = 1.0f;
        return;
    }
    s = (f32)((u8)sysInputGetControl[0](pl, 1) - (u8)sysInputGetControl[0](pl, 0)) / 255.0f;
    c->yaw = s;
    c->yaw = s * c->k4CC;
    lim = gTuning[TUNING_STEER_SPEED_MIN] * 17.6f;
    if (lim < c->speed) {
        f32 a = gTuning[TUNING_STEER_SCALE_MAX];
        f32 b = gTuning[TUNING_STEER_SCALE_MIN];

        t = 1.0f - (c->speed - lim) / (2304.0f - lim);
        t = ((t < 0.0f ? 0.0f : t) > 1.0f) ? 1.0f : (t < 0.0f ? 0.0f : t);
        t = (t * (b - a) + a) / 100.0f;
        c->yaw = t * c->yaw;
    }
    c->throttle = (f32)(u8)sysInputGetControl[0](pl, 2) / 255.0f;
    c->brake = (f32)(u8)sysInputGetControl[0](pl, 3) / 255.0f;
    c->airSteer = (f32)((u8)sysInputGetControl[0](pl, 4) - (u8)sysInputGetControl[0](pl, 5)) / 255.0f;
    c->airPitch = (f32)((u8)sysInputGetControl[0](pl, 6) - (u8)sysInputGetControl[0](pl, 7)) / 255.0f;
    c->handbrake = sysInputGetControl[0](pl, 8);
    c->respawnBtn = sysInputGetControl[0](pl, 9);
    c->actionBtn = sysInputGetControl[0](pl, 10);
    c->turboBtn = sysInputGetControl[0](pl, 10);
    RaceCam_SetFlag4A(pl, sysInputGetControl[0](pl, 11));
    Hud_SetVisible(pl, sysInputGetControl[0](pl, 12));
}

s32 Race_GetPhase(void) {
    return gRacePhase;
}

void Race_LoadProgressInit(RaceSetup *cfg) {
    gRaceLoadSteps = cfg->count + 6; /* one step per racer plus the fixed loads */
    gRaceLoadStep = 0;
}

void Race_LoadProgressStep(void) {
    svcLoadingProgress((s32) (gRaceLoadStep * 100) / (s32) (gRaceLoadSteps - 1)); /* percent */
    gRaceLoadStep += 1;
}

s32 Jukebox_GetArtist(u32 i) {
    if (i <= 6) {
        return gJukeboxArtists[i];
    }
    return (s32)gLangText[LANG_UNKNOWN];
}

s32 Jukebox_GetTitle(u32 i) {
    if (i <= 6) {
        return gJukeboxTitles[i];
    }
    return (s32)gLangText[LANG_UNKNOWN];
}

s32 Music_GetSongTrack(u32 i) {
    i &= 0xFF;
    if (i < 12) {
        return gTrackSongTable[i];
    }
    return 0;
}

    /* TODO (Bug potential): In the loop populating D_801184C8, index 'D_801184C1' (total racer count) is used instead of 'D_801184C2' (player index):
    D_801184C8[D_801184C1].b0 = i; // Overwrites the same slot at index 'n', potentially out of bounds when n == 6!
    Likely intended:
    D_801184C8[D_801184C2].b0 = i;
    D_801184C2++;
    */
u8 RaceAudio_Init(RaceSetup *t) {
    u8 n;
    u8 i;

    memset(gRaceAudioCars, 0, 0x60);
    memset(&gRaceAnnouncerKind, 0, 0xC);
    gRaceAnnouncerIdle = 1;
    n = t->count;
    gRaceAudioHumanCount = 0;
    gRaceAudioCarCount = n;
    for (i = 0; i < gRaceAudioCarCount; i++) {
        if (t->p[i].kind == 1) {
            gRaceAudioCars[gRaceAudioCarCount].carId = i;
            gRaceAudioHumanCount++;
        }
    }
    audCarSndInit(gRaceAudioHumanCount, gRaceAudioCarCount, t);
    gRaceAudioSilenced = 0;
    return 1;
}

extern u8 gRaceAudioUse3D;
extern u8 (*svcTrackGetMarkerCount)(void);
extern void (*svcTrackGetMarker)(u8, s32 *, s32 *, s32 *, u32 *);
s32 AnimTrack_FindById(u8);
void RaceSfx_Init(void);
void *Memory_Alloc(u32 size);
/* Starts the car engine sounds and creates one positioned sound source per track sound marker. */
u8 RaceAudio_Load(void) {
    s32 pos[3];
    u32 vol;
    u8 i;
    void (**fp)();

    gRaceAudioUse3D = gRaceAudioHumanCount < 2;
    for (i = 0; i < gRaceAudioCarCount; i++) {
        gRaceAudioCars[i].carId = i;
    }
    for (i = 0; i < gRaceAudioCarCount; i++) {
        audCarSndStartEngine(i, 0);
    }
    gTrackSndMarkerCount = svcTrackGetMarkerCount();
    if (gTrackSndMarkerCount != 0) {
        gTrackSndMarkers = Memory_Alloc(gTrackSndMarkerCount * sizeof(TrackSndMarker));
        i = 0;
        if (i < gTrackSndMarkerCount) {
            fp = (void (**)())&audSndSrcCreate;
            do {
                gTrackSndMarkers[i].srcId = ((u8 (*)(void))fp[0])();
                svcTrackGetMarker(i, pos, &gTrackSndMarkers[i].flags, &gTrackSndMarkers[i].sndType, &vol);
                if (gTrackSndMarkers[i].flags & 1) {
                    gTrackSndMarkers[i].animObj = AnimTrack_FindById(i);
                }
                ((void (*)(u8, f32))fp[5])(gTrackSndMarkers[i].srcId, vol / 255.0f);
                ((void (*)(u8, s32, s32, s32))fp[1])(gTrackSndMarkers[i].srcId, pos[0], pos[1], pos[2]);
                ((void (*)(u8, s32, s32, s32))fp[3])(gTrackSndMarkers[i].srcId, gTrackSndMarkers[i].sndType, 0, 1);
                i++;
            } while (i < gTrackSndMarkerCount);
        }
    }
    RaceSfx_Init();
    return 1;
}

extern u8 (*audCarSndShutdown)(void);
void Memory_Free(void *);

u8 RaceAudio_Unload(RaceResult *unused) {
    u8 i;
    void (**fp)(s32);
    void (**cfp)(u8);

    RaceSfx_Shutdown();
    if (gTrackSndMarkerCount != 0) {
        i = 0;
        if (i < gTrackSndMarkerCount) {
            fp = &audSndSrcStop;
            do {
                fp[0](gTrackSndMarkers[i].srcId);
                fp[-2](gTrackSndMarkers[i].srcId); /* audSndSrcDestroy */
                i++;
            } while (i < gTrackSndMarkerCount);
        }
        Memory_Free(gTrackSndMarkers);
        gTrackSndMarkers = NULL;
        gTrackSndMarkerCount = 0;
    }
    i = 0;
    if (gRaceAudioCarCount != 0) {
        cfp = audCarSndStopEngine;
        do {
            cfp[0](i);
            cfp[14](i);
            cfp[4](i);
            cfp[7](i);
            cfp[12](i);
            cfp[10](i);
            i++;
        } while (i < gRaceAudioCarCount);
    }
    return audCarSndShutdown();
}

typedef struct {
    void (*setPos)(u8, Vec3f);
    void (*setVel)(u8, Vec3f);
    void (*setReverb)(u8, f32);
    void (*startEng)(u8, s32);
    void (*stopEng)(u8);
    void (*setRpm)(u8, f32);
    void (*setThrottle)(u8, f32);
    void (*startLoopA)(u8, u8);
    void (*stopLoopA)(u8);
    void (*setLoopAVol)(u8, f32);
} CarSndApi;

extern void (*audUpdate)(void);
extern void (*audVoicePlayRandom)(s32);
extern void (*audCarSndStopLoopB)(u8);
extern void (*audListenerSetPosition)(Vec3f);
extern void (*audListenerSetOrientation)(Vec3f, Vec3f);
extern void (*audListenerSetVelocity)(Vec3f);
extern void (*audCarSndUpdate)(void);
extern void (*audCarSndUpdateSplit)(void);
extern void (*audSndSrcSetPosition)(u8, Vec3f);
extern CarSndApi audCarSndSetPosition;
extern u8 gSurfaceSlipSnd[][2];
void Car_GetAudioInfo(u8 id, Vec3f *pos, Vec3f *vel, f32 *rpm, f32 *load, u8 *surface, f32 *contact, f32 *slip, f32 *reverb);
void RaceCam_GetListener(Vec3f *pos, Vec3f *vel, Vec3f *fwd, Vec3f *up);
void AnimTrack_GetPos(s32 obj, Vec3f *pos);

void RaceAudio_Update(u32 dt) {
    Vec3f pos;
    Vec3f vel;
    Vec3f fwd;
    Vec3f up;
    f32 rpm;
    f32 throttle;
    u8 surface;
    f32 slipA;
    f32 slipB;
    f32 reverb;
    u8 loop;
    u8 i;
    TrackSndMarker *p;
    u32 *tp;

    audUpdate();
    if (gRaceAudioSilenced == 1) {
        return;
    }
    tp = &gRaceAnnouncerTimer;
    *tp += dt;
    if (gRaceAnnouncerIdle == 0 && *tp > 300) {
        gRaceAnnouncerIdle = 1;
        *tp = 0;
        if (gRaceAnnouncerKind == 3) {
            audSfxPlay(0x39, 1, 1.0f, 1.0f);
        } else {
            audVoicePlayRandom(gRaceAnnouncerKind);
        }
    }
    for (i = 0; i < gRaceAudioCarCount; i++) {
        Car_GetAudioInfo(gRaceAudioCars[i].carId, &pos, &vel, &rpm, &throttle, &surface, &slipA, &slipB, &reverb);
        rpm = MIN(MAX(rpm, 1000.0f), 12000.0f);
        if (gRaceAudioCars[i].rpm < rpm) {
            gRaceAudioCars[i].rpm += MIN(rpm - gRaceAudioCars[i].rpm, 1000.0f);
        } else {
            gRaceAudioCars[i].rpm -= MIN(gRaceAudioCars[i].rpm - rpm, 1000.0f);
        }
        audCarSndSetPosition.setRpm(i, gRaceAudioCars[i].rpm);
        audCarSndSetPosition.setThrottle(i, throttle);
        if (gRaceAudioHumanCount == 1) {
            audCarSndSetPosition.setReverb(i, reverb);
        }
        if (gRaceAudioUse3D != 0) {
            audCarSndSetPosition.setPos(i, pos);
            audCarSndSetPosition.setVel(i, vel);
        }
        if (i <= gRaceAudioHumanCount) {
            loop = 0;
            if (surface != 0) {
                loop = gSurfaceSlipSnd[surface][slipB < slipA ? 0 : 1];
            }
            if (loop != 0) {
                if (gRaceAudioCars[i].slipLoop != loop) {
                    audCarSndSetPosition.stopLoopA(gRaceAudioCars[i].carId);
                    audCarSndSetPosition.startLoopA(gRaceAudioCars[i].carId, loop);
                }
                audCarSndSetPosition.setLoopAVol(gRaceAudioCars[i].carId, MAX(slipA, slipB));
            } else if (gRaceAudioCars[i].slipLoop != 0) {
                audCarSndSetPosition.stopLoopA(gRaceAudioCars[i].carId);
            }
            gRaceAudioCars[i].slipLoop = loop;
        }
        if (gRaceAudioCars[i].hitHold <= dt) {
            audCarSndStopLoopB(i);
            gRaceAudioCars[i].hitHold = 0;
        } else {
            gRaceAudioCars[i].hitHold -= dt;
        }
    }
    if (gRaceAudioUse3D != 0) {
        RaceCam_GetListener(&pos, &vel, &fwd, &up);
        audListenerSetPosition(pos);
        audListenerSetVelocity(vel);
        audListenerSetOrientation(fwd, up);
        audCarSndUpdate();
    } else {
        audCarSndUpdateSplit();
    }
    for (i = 0, p = gTrackSndMarkers; i < gTrackSndMarkerCount; p++, i++) {
        if (p->flags & 1) {
            AnimTrack_GetPos(p->animObj, &pos);
            audSndSrcSetPosition(p->srcId, pos);
        }
    }
}

extern u8 gSurfaceContactSnd[][2];
extern void (*audCarSndStopLoopC)(u8);
extern void (*audCarSndStartLoopB)(u8, u8);
extern void (*audCarSndPlayOneShot2)(u8, u8, f32);
extern void (*audCarSndSetLoopBVolume)(u8, f32);

/* Ground contact: plays the surface hit sound and keeps its rolling loop, scaled by speed. */
void RaceAudio_OnContact(Contact *c) {
    Car *car;
    RaceCarAudio *st;
    f32 vol;
    u8 hit;
    u8 loop;

    if (gRaceAudioSilenced != 1) {
        car = (Car *)c->o->owner;
        if (car != NULL) {
            vol = car->speed * 0.056818184f;
            st = &gRaceAudioCars[car->id];
            hit = gSurfaceContactSnd[c->surface][0];
            loop = gSurfaceContactSnd[c->surface][1];
            vol = MIN(MAX(vol, 20.0f), 100.0f);
            vol /= 100.0f;
            if (st->hitHold != 0) {
                if (loop != st->hitLoop) {
                    audCarSndStopLoopC(car->id);
                    if (loop != 0) {
                        audCarSndStartLoopB(car->id, loop);
                    }
                    st->hitLoop = loop;
                }
            } else {
                if (hit != 0) {
                    audCarSndPlayOneShot2(car->id, hit, vol);
                }
                if (loop != 0) {
                    audCarSndStartLoopB(car->id, loop);
                }
                st->hitLoop = loop;
            }
            audCarSndSetLoopBVolume(car->id, vol);
            st->hitHold = 200;
        }
    }
}

void RaceAudio_OnCollision(Collider **pair) {
    u8 *s;
    u8 *t;
    f32 d;
    Vec3f v;

    if (gRaceAudioSilenced != 1) {
        s = pair[0]->owner;
        t = pair[1]->owner;
        if ((u32) s < (u32) t) {
            s = t;
        }
        if (s != NULL) {
            v.x = 0.0f;
            v.y = 0.0f;
            v.z = 0.0f;
            if (pair[0]->body != NULL) {
                v.x += pair[0]->body->vel.x;
                v.y += pair[0]->body->vel.y;
                v.z += pair[0]->body->vel.z;
            }
            if (pair[1]->body != NULL) {
                v.x -= pair[1]->body->vel.x;
                v.y -= pair[1]->body->vel.y;
                v.z -= pair[1]->body->vel.z;
            }
            d = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
            if (d > 176.0f) {
                if (d < 352.0f) {
                    audCarSndPlayOneShot(*s, 2, d / 352.0f);
                } else if (d < 880.0f) {
                    audCarSndPlayOneShot(*s, 3, d / 880.0f);
                } else {
                    audCarSndPlayOneShot(*s, 4, d / 2304.0f);
                }
            }
        }
    }
}

void RaceSfx_Init(void) {
    u32 i;

    memset(gRaceSfx, 0, 16);
    for (i = 0; i < 2; i++) {
        gRaceSfx[i].id = audSndSrcCreate();
    }
}

    /* TODO (Clean version / Bug check): [evaluated 2026-11-18: fp[-2] is audSndSrcDestroy (the
    pointer two slots before audSndSrcStop). Calling both by name, or through a struct based
    at audSndSrcCreate, changes the base register and the offsets, so the ROM changes.] */
void RaceSfx_Shutdown(void) {
    u32 i;
    RaceSfxSlot *e;
    void (**fp)(s32);

    for (i = 0, fp = &audSndSrcStop, e = gRaceSfx; i < 2; i++, e++) {
        fp[0](e->id);
        fp[-2](e->id); /* audSndSrcDestroy */
    }
    memset(gRaceSfx, 0, 16);
}

extern void (*audSndSrcSetPosition)(u8, Vec3f);
extern void (*audSndSrcSetVolume)(u8, f32);
/* Plays a sound on the free channel used least recently; returns the channel or 0xFF. */
u8 RaceSfx_Play(Vec3f pos, u8 bank, u8 vol, u8 loop) {
    u32 now;
    u32 best;
    u32 i;
    u32 slot;
    RaceSfxSlot *e;

    if (gRaceAudioSilenced == 1) {
        return 0xFF;
    }
    slot = 10000;
    now = RaceClock_Get();
    best = now;
    for (i = 0, e = gRaceSfx; i < 2; i++, e++) {
        if (e->looping == 0 && (u32)e->lastTime < best) {
            best = e->lastTime;
            slot = i;
        }
    }
    if (best == now || slot == 1000) {
        return 0xFF;
    }
    e = &gRaceSfx[slot];
    audSndSrcStop(e->id);
    audSndSrcSetPosition(e->id, pos);
    audSndSrcSetVolume(e->id, vol / 255.0f);
    audSndSrcPlay(e->id, bank, 1, loop);
    e->lastTime = now;
    if (loop) {
        e->looping = 1;
    }
    return slot;
}

void RaceSfx_Stop(u8 i) {
    RaceSfxSlot *e = &gRaceSfx[i];

    audSndSrcStop(e->id);
    e->looping = 0;
    e->lastTime = 0;
}

void RaceSfx_SetPosition(s32 a, Vec3f b) {
}

void RaceAudio_QueueAnnouncer(s32 arg0) {
    if ((arg0 == 3) || ((gRaceAnnouncerIdle != 0) && ((u32) gRaceAnnouncerTimer >= 0x3E9U))) {
        gRaceAnnouncerIdle = 0;
        gRaceAnnouncerKind = arg0;
        gRaceAnnouncerTimer = 0;
    }
}

void RaceAudio_Silence(void) {
    u8 i;
    void (**fp)(u8);

    for (i = 0; i < 2; i++) {
        audSndSrcStop(gRaceSfx[i].id);
    }
    if (gTrackSndMarkerCount != 0) {
        for (i = 0; i < gTrackSndMarkerCount; i++) {
            audSndSrcStop(gTrackSndMarkers[i].srcId);
        }
    }
    i = 0;
    if (gRaceAudioCarCount != 0) {
        fp = audCarSndStopEngine;
        do {
            fp[0](i);
            fp[14](i);
            fp[4](i);
            fp[7](i);
            fp[12](i);
            fp[10](i);
            i++;
        } while (i < gRaceAudioCarCount);
    }
    gRaceAudioSilenced = 1;
}

void RaceAudio_Pause(void) {
    u8 i;
    void (**fp)(u8);

    i = 0;
    if (gRaceAudioCarCount != 0) {
        fp = audCarSndStopEngine;
        do {
            fp[0](i);
            fp[14](i);
            fp[4](i);
            fp[7](i);
            fp[12](i);
            fp[10](i);
            i++;
        } while (i < gRaceAudioCarCount);
    }
    for (i = 0; i < gTrackSndMarkerCount; i++) {
        audSndSrcStop(gTrackSndMarkers[i].srcId);
    }
    audMusicStop();
}

void RaceAudio_Resume(void) {
    u8 i;

    for (i = 0; i < gRaceAudioCarCount; i++) {
        audCarSndStartEngine(i, 0);
    }
    for (i = 0; i < gTrackSndMarkerCount; i++) {
        audSndSrcPlay(gTrackSndMarkers[i].srcId, gTrackSndMarkers[i].sndType, 0, 1);
    }
    audMusicPlayTrack(audMusicGetTrack());
}

