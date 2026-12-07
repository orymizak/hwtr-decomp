#include "common.h"
#include "ultra64.h"
#include "include_asm.h"
#include "car.h"
#include "physics.h"
#include "race.h"
#include "ai.h"
extern void (*svcModelWreck)(u8, u8, Vec3f);
extern void (*sysInputRumble)(u8, u8);
extern void (*audCarSndSetLoopCVolume)(u8, f32);
extern void (*audCarSndPlayLoopC)(u8, s32, s32);
void Debris_SpawnFromCar(u8 *);
void RaceCam_Shake(u8);
extern s32 gCarCheats;
extern s32 (*svcRandRange)(s32);
extern void (*audSfxPlay)(s32, s32, f32, f32);
u8 Car_UseTurbo(u8 *);
void Car_Simulate(Car *);
void Car_AirControl(Car *);
u32 RaceClock_Get(void);
void Replay_Record(void);
void Car_UpdateWheelSpin(Car *);
void Car_UpdateAirTricks(Car *, f32);
void Car_Unstick(u8 *);
void Car_Respawn();
void RigidBody_Integrate(void *, f32);
void Mtx3_Orthonormalize(void *);
extern void (*sysInputUpdate)(s32);
extern s32 (*sysInputGetControl)(s32, s32);
extern void (*sysInputHasRumble)(s32, s32, s32);
s32 Race_GetPhase(void);
void Car_GetSpeedAndGrip(u8, u8 *, u8 *);
extern s32 gImpactCooldown[];
extern s32 (*svcTimeGetMillis)();
s32 Coll_AddCar(void *);
s32 Coll_RemoveById(void *);

extern s32 gCarCount;

typedef struct {
    u8 (*loadDefault)(u8, char *);
    void *pad4;
    void *pad8;
    u8 (*loadCarInfo)(u8, char *, void *, void *);
} SvcModel_;

extern SvcModel_ svcModelLoadDefault;
extern void (*svcModelSetTransform)(u8, Vec3f *, void *);
extern void (*svcModelSetAlpha)(u8, u8);
extern u8 gStuntScoring;
extern u8 gBestLapMode;
extern u8 gCarOrder[];

void Coll_GetStartPos(u8 grid, Vec3f *pos, Quat *q);
void Car_ComputeMass(Car *car);
void RigidBody_Init(void *rb, f32 mass, f32 ex, f32 ey, f32 ez, Vec3f zero);
void Quat_ToMtx3(Quat q, Mtx3f *m);
u8 Bld_GetStartPos(u8 grid, Vec3f *pos);
void Race_LoadProgressStep(void);

u8 Cars_Init(RaceSetup *cfg) {
    Vec3f startPos;
    Vec3f offset;
    Vec3f tmp;
    Quat q;
    Mtx3f m;
    u8 i;
    f32 h;

    memset(gCars, 0, sizeof(Car) * 6);
    gCarCount = cfg->count;
    gCarCheats = cfg->cheats;
    for (i = 0; i < cfg->count; i++) {
        Coll_GetStartPos(cfg->p[i].grid, &startPos, &q);
        gCars[i].id = i;
        if (!svcModelLoadDefault.loadDefault(i, cfg->p[i].name)) {
            return 0;
        }
        if (!svcModelLoadDefault.loadCarInfo(i, cfg->p[i].name, &gCars[i].col, &gCars[i].engine.maxRpm)) {
            return 0;
        }
        Car_ComputeMass(&gCars[i]);
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        RigidBody_Init(&gCars[i].inertia, gCars[i].k[0], gCars[i].extent.x, gCars[i].extent.y, gCars[i].extent.z, offset);
        Quat_ToMtx3(q, &m);
        gCars[i].rot.m[0][0] = m.m[0][0];
        gCars[i].rot.m[0][1] = m.m[1][0];
        gCars[i].rot.m[0][2] = m.m[2][0];
        gCars[i].rot.m[1][0] = m.m[0][1];
        gCars[i].rot.m[1][1] = m.m[1][1];
        gCars[i].rot.m[1][2] = m.m[2][1];
        gCars[i].rot.m[2][0] = m.m[0][2];
        gCars[i].rot.m[2][1] = m.m[1][2];
        gCars[i].rot.m[2][2] = m.m[2][2];

        if (cfg->p[i].kind == 0 && Bld_GetStartPos(cfg->p[i].grid, &offset)) {
            startPos = offset;
            offset.x = gCars[i].rot.m[0][2];
            offset.y = gCars[i].rot.m[1][2];
            offset.z = gCars[i].rot.m[2][2];
            h = MAX(gCars[i].k[15], gCars[i].k[21]);
            offset.x *= (gCars[i].center.z + h) - 36.0f;
            offset.y *= (gCars[i].center.z + h) - 36.0f;
            offset.z *= (gCars[i].center.z + h) - 36.0f;
            startPos.x += offset.x;
            startPos.y += offset.y;
            startPos.z += offset.z;
            gCars[i].pos.x = startPos.x - gCars[i].centerOffset.x;
            gCars[i].pos.y = startPos.y - gCars[i].centerOffset.y;
            gCars[i].pos.z = startPos.z - gCars[i].centerOffset.z;
        } else {
            h = MAX(gCars[i].k[15], gCars[i].k[21]);
            offset = gCars[i].center;
            {
                f32 ox = offset.x;
                offset.z += h;
                {
                    Vec3f _r;
                    f32 _vy = offset.y;
                    f32 _vz = offset.z;
                    _r.x = gCars[i].rot.m[0][0] * ox + gCars[i].rot.m[0][1] * _vy + gCars[i].rot.m[0][2] * _vz;
                    _r.y = gCars[i].rot.m[1][0] * ox + gCars[i].rot.m[1][1] * _vy + gCars[i].rot.m[1][2] * _vz;
                    _r.z = gCars[i].rot.m[2][0] * ox + gCars[i].rot.m[2][1] * _vy + gCars[i].rot.m[2][2] * _vz;
                    tmp = _r;
                }
            }
            offset.x = startPos.x + tmp.x;
            offset.y = startPos.y + tmp.y;
            offset.z = startPos.z + tmp.z;
            gCars[i].pos.x = offset.x - gCars[i].centerOffset.x;
            gCars[i].pos.y = offset.y - gCars[i].centerOffset.y;
            gCars[i].pos.z = offset.z - gCars[i].centerOffset.z;
        }

        svcModelSetTransform(i, &startPos, (Mtx3f *)((u8 *)&gCars[i].inertia + 0x94));
        gCars[i].turbos = 3;
        gCars[i].airborne = 0;
        gCars[i].totalAirTime = 0;
        gCars[i].score = 0;
        switch (cfg->p[i].kind) {
            case 1:
                gCars[i].flags |= 1;
                break;
            case 2:
                gCars[i].flags |= 2;
                break;
        }
        gCars[i].playerIdx = cfg->p[i].player;
        if ((gCars[i].flags & 1) || (gCars[i].flags & 2)) {
            gCars[i].state = 2;
            gCars[i].k53C *= (((f32)cfg->f9C / 255.0f) * ((f32)gTuning[TUNING_PLAYER_CRASH_MAX] - (f32)gTuning[TUNING_PLAYER_CRASH_MIN]) + (f32)gTuning[TUNING_PLAYER_CRASH_MIN]) / 100.0f;
            gCars[i].k53C = MIN(gCars[i].k53C, 4.0f);
        } else {
            gCars[i].state = 1;
            Ai_InitRacer(&gCars[i], cfg->p[i].grid, cfg);
            gCars[i].k53C *= (((f32)cfg->f9C / 255.0f) * ((f32)gTuning[TUNING_AI_CRASH_MAX] - (f32)gTuning[TUNING_AI_CRASH_MIN]) + (f32)gTuning[TUNING_AI_CRASH_MIN]) / 100.0f;
            gCars[i].k53C = MIN(gCars[i].k53C, 4.0f);
        }
        Coll_AddCar(&gCars[i]);
        gCars[i].savedRoom = -1;
        if (((gCars[i].flags & 1) || (gCars[i].flags & 2)) && (cfg->cheats & 0x200)) {
            svcModelSetAlpha(i, 0x7F);
        }
        Race_LoadProgressStep();
    }
    if (cfg->flags & 2) {
        gStuntScoring = 1;
    } else {
        gStuntScoring = 0;
    }
    if (cfg->flags & 8) {
        gBestLapMode = 1;
    } else {
        gBestLapMode = 0;
    }
    for (i = 0; i < cfg->count; i++) {
        gCarOrder[i] = i;
    }
    return 1;
}

void RaceAudio_QueueAnnouncer(s32);

/* Adds to the car's counter at 0x6CC, capped at 10; returns how much was added. */
u8 Car_AddTurbos(Car *c, s32 add) {
    u8 added = add;
    s32 total = c->turbos + add;

    c->turbos = total;
    if ((u8)total > 10) {
        added = add + 10 - total;
        c->turbos = 10;
    }
    if (c->turbos == 10 && c->turboAnnounced == 0) {
        RaceAudio_QueueAnnouncer(3);
        c->turboAnnounced = 1;
    }
    return added;
}

/* Per-car result block filled by Cars_Shutdown (0x2C bytes from RaceResult + 0x1C). */
typedef struct { s32 lap[8]; s32 best; u8 laps; u8 p25; u8 points; u8 p27; s32 score; } CarResult_;
/* Race result as written by Cars_Shutdown: the per-car blocks start at 0x1C. */
typedef struct { u8 pad0[0x1C]; CarResult_ car[1]; } CarsResult_;
extern u8 gStuntScoring;
extern u8 gBestLapMode;
extern u8 (*svcModelUnload)(u8);

/* Copies each car's lap times (or only its best lap) and score into the race result, then removes the
 * cars from the collision lists and unloads their models; returns 0 if a model fails to unload. */
u8 Cars_Shutdown(CarsResult_ *res) {
    u8 i;
    u8 j;

    for (i = 0; i < (u32)gCarCount; i++) {
        if (gBestLapMode == 1) {
            res->car[i].lap[0] = gCars[i].bestLap;
            if (gCars[i].lapStart[0] != 0) {
                res->car[i].laps = 1;
            } else {
                res->car[i].laps = 0;
            }
        } else {
            for (j = 0; j < 8; j++) {
                res->car[i].lap[j] = gCars[i].lapStart[j] - gCars[i].raceStartTime;
            }
            res->car[i].laps = gCars[i].lap;
        }
        res->car[i].best = gCars[i].bestLap;
        if (gStuntScoring == 1) {
            res->car[i].score = gCars[i].score;
        }
        Coll_RemoveById(&gCars[i]);
        if (!svcModelUnload(i)) {
            return 0;
        }
    }
    return 1;
}

void Car_NoteGroundContact(Car *car) {
    s32 now;
    u32 dt;

    now = svcTimeGetMillis();
    dt = now - car->contactLast;
    if (dt <= 100) {
        car->contactTime += dt;
    } else {
        car->contactTime = 0;
    }
    car->contactLast = now;
    if (car->airborne != 0 && car->contactTime > 500) {
        car->airborne = 0;
    }
}

extern u8 gStuntScoring;
void Trick_Evaluate(s32, s32, s32, s32, s32, s32, s32, u8 *, u16 *, u32 *);
void Hud_ShowTrick(u8, u32, u16, u8);
static inline Vec3f mul_E30(Mtx3f *m, Vec3f *v) {
    Vec3f r;

    r.x = m->m[0][0] * v->x + m->m[0][1] * v->y + m->m[0][2] * v->z;
    r.y = m->m[1][0] * v->x + m->m[1][1] * v->y + m->m[1][2] * v->z;
    r.z = m->m[2][0] * v->x + m->m[2][1] * v->y + m->m[2][2] * v->z;
    return r;
}
void Car_UpdateAirTricks(Car *p, f32 dt) {
    s32 a[3];
    s32 b[3];
    Vec3f v;
    Vec3f w;
    Mtx3f t;
    s32 ms;
    u8 n;
    u16 x;
    u32 pts;
    u8 c;
    s32 z;
    s32 k;
    s32 q;
    s32 el;

    ms = dt * 1000.0f;
    pts = 0;
    x = 0;
    n = 0;
    if (p->airborne == 0) {
        if (p->wheelsOnGround == 0) {
            p->airborne = 1;
            p->airTime = 0;
            t.m[0][0] = p->rot.m[0][0];
            t.m[0][1] = p->rot.m[1][0];
            t.m[0][2] = p->rot.m[2][0];
            t.m[1][0] = p->rot.m[0][1];
            t.m[1][1] = p->rot.m[1][1];
            t.m[1][2] = p->rot.m[2][1];
            t.m[2][0] = p->rot.m[0][2];
            t.m[2][1] = p->rot.m[1][2];
            t.m[2][2] = p->rot.m[2][2];
            v = p->angVel;
            w = mul_E30(&t, &v);
            p->airPrevAngVel = w;
            p->airRotTotal.x = 0.0f;
            p->airRotTotal.y = 0.0f;
            p->airRotTotal.z = 0.0f;
            p->airRotPeak.x = 0.0f;
            p->airRotPeak.y = 0.0f;
            p->airRotPeak.z = 0.0f;
        }
    } else {
        if (p->wheelsUpright == 0) {
            if (p->wheelsOnGround != 0) {
                p->airborne = 0;
            }
            p->airTime += ms;
            t.m[0][0] = p->rot.m[0][0];
            t.m[0][1] = p->rot.m[1][0];
            t.m[0][2] = p->rot.m[2][0];
            t.m[1][0] = p->rot.m[0][1];
            t.m[1][1] = p->rot.m[1][1];
            t.m[1][2] = p->rot.m[2][1];
            t.m[2][0] = p->rot.m[0][2];
            t.m[2][1] = p->rot.m[1][2];
            t.m[2][2] = p->rot.m[2][2];
            v = p->angVel;
            v = mul_E30(&t, &v);
            if (!(v.x * p->airPrevAngVel.x >= 0.0f)) {
                if (((p->airRotPeak.x) < 0.0f ? -(p->airRotPeak.x) : (p->airRotPeak.x)) < ((p->airRotTotal.x) < 0.0f ? -(p->airRotTotal.x) : (p->airRotTotal.x))) {
                    p->airRotPeak.x = p->airRotTotal.x;
                }
            }
            if (!(v.y * p->airPrevAngVel.y >= 0.0f)) {
                if (((p->airRotPeak.y) < 0.0f ? -(p->airRotPeak.y) : (p->airRotPeak.y)) < ((p->airRotTotal.y) < 0.0f ? -(p->airRotTotal.y) : (p->airRotTotal.y))) {
                    p->airRotPeak.y = p->airRotTotal.y;
                }
            }
            if (!(v.z * p->airPrevAngVel.z >= 0.0f)) {
                if (((p->airRotPeak.z) < 0.0f ? -(p->airRotPeak.z) : (p->airRotPeak.z)) < ((p->airRotTotal.z) < 0.0f ? -(p->airRotTotal.z) : (p->airRotTotal.z))) {
                    p->airRotPeak.z = p->airRotTotal.z;
                }
            }
            w.x = v.x * dt;
            w.y = v.y * dt;
            w.z = v.z * dt;
            p->airRotTotal.x = w.x + p->airRotTotal.x;
            p->airRotTotal.y = w.y + p->airRotTotal.y;
            p->airRotTotal.z = w.z + p->airRotTotal.z;
            p->airPrevAngVel = v;
        } else {
            p->airTime += ms;
            p->airborne = 0;
            el = p->airTime;
            a[0] = (s32)(p->airRotPeak.x * 180.0f / 3.14159f);
            b[0] = (s32)(p->airRotTotal.x * 180.0f / 3.14159f) - a[0];
            a[1] = (s32)(p->airRotPeak.y * 180.0f / 3.14159f);
            b[1] = (s32)(p->airRotTotal.y * 180.0f / 3.14159f) - a[1];
            a[2] = (s32)(p->airRotPeak.z * 180.0f / 3.14159f);
            b[2] = (s32)(p->airRotTotal.z * 180.0f / 3.14159f) - a[2];
            Trick_Evaluate(a[0], b[0], a[1], b[1], a[2], b[2], el, &n, &x, &pts);
            if (pts != 0) {
                if ((p->flags & 1) && (pts > 1000 || svcRandRange(8) == 0)) {
                    if (svcRandRange(2) != 0) {
                        RaceAudio_QueueAnnouncer(1);
                    } else {
                        RaceAudio_QueueAnnouncer(2);
                    }
                }
                if (gStuntScoring == 0) {
                    pts = 0;
                }
                Hud_ShowTrick(p->playerIdx, pts, x, n);
                q = p->score;
                k = n;
                p->score = q + pts;
                c = k;
                p->turbos += k;
                if (p->turbos > 10) {
                    c = k + 10 - p->turbos;
                    p->turbos = 10;
                }
                if (p->turbos == 10 && p->turboAnnounced == 0) {
                    RaceAudio_QueueAnnouncer(3);
                    p->turboAnnounced = 1;
                }
                z = c;
                n = z;
                if (n) {
                    audSfxPlay(0x3A, 1, 1.0f, 1.0f);
                } else {
                    audSfxPlay(0x3B, 1, 1.0f, 1.0f);
                }
            }
        }
        p->totalAirTime += ms;
    }
}

void RigidBody_ConstrainSpin(void *, s32);

#define ABSF_AC_(x) ((x) < 0.0f ? -(x) : (x))

static inline void Vec3_Scale_AC_(Vec3f *dst, Vec3f *src, f32 s) {
    dst->x = src->x * s;
    dst->y = src->y * s;
    dst->z = src->z * s;
}

static inline void Vec3_Add_AC_(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->x + b->x;
    dst->y = a->y + b->y;
    dst->z = a->z + b->z;
}

static inline void Vec3_Sub_AC_(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->x - b->x;
    dst->y = a->y - b->y;
    dst->z = a->z - b->z;
}

static inline void Vec3_Neg_AC_(Vec3f *v) {
    v->x = -v->x;
    v->y = -v->y;
    v->z = -v->z;
}

static inline void push_AC_(Car *c, Vec3f *at, Vec3f *f, Vec3f *a, Vec3f *tq) {
    a->x = at->x - c->pos.x;
    a->y = at->y - c->pos.y;
    a->z = at->z - c->pos.z;
    tq->x = a->y * f->z - f->y * a->z;
    tq->y = f->x * a->z - a->x * f->z;
    tq->z = a->x * f->y - f->x * a->y;
    c->torque.x = tq->x + c->torque.x;
    c->torque.y = tq->y + c->torque.y;
    c->torque.z = tq->z + c->torque.z;
    c->force.x = c->force.x + f->x;
    c->force.y = c->force.y + f->y;
    c->force.z = c->force.z + f->z;
}

void Car_AirControl(Car *car) {
    u8 b1;
    u8 b2;
    u8 flags;
    f32 sPitch;
    f32 sYaw;
    f32 sRoll;
    f32 yaw;
    f32 roll;
    f32 pitch;
    Vec3f f1;
    Vec3f f3;
    Vec3f f2;
    f32 m[3][4];
    Vec3f fwd;
    Vec3f right;
    Vec3f up;
    Vec3f center;
    Vec3f pt1;
    Vec3f pt3;
    Vec3f pt2;
    Vec3f r;
    Vec3f tq1;
    Vec3f tq2;
    f32 iPitch;
    f32 iYaw;
    f32 iRoll;

    b1 = 0;
    car->airCtrlActive = 0;
    if (car->airSteer < 0.2f && -0.2f < car->airSteer) {
        b1 = 1;
    }
    b2 = 0;
    if (car->airPitch < 0.2f && -0.2f < car->airPitch) {
        b2 = 1;
    }
    if (b1) {
        car->airCtrlReady |= 2;
    }
    if (b2) {
        car->airCtrlReady |= 1;
    }
    if (car->speed < 264.0f) {
        car->airCtrlReady = 0;
    }
    flags = car->airCtrlReady;
    if (flags == 0) {
        return;
    }
    if ((b1 || !(flags & 2)) && (b2 || !(flags & 1))) {
        return;
    }

    car->airCtrlActive = 1;
    Vec3_Scale_AC_(&car->angMom, &car->angMom, 0.98f);
    sPitch = car->scale;
    sYaw = sPitch;
    sRoll = sPitch;

    yaw = 0.0f;
    if (car->handbrake != 0) {
        yaw = car->airSteer;
    }
    roll = 0.0f;
    if (car->handbrake == 0) {
        roll = car->airSteer;
    }
    pitch = car->airPitch;
    if (!(car->airCtrlReady & 2)) {
        roll = 0.0f;
        yaw = 0.0f;
    }
    if (!(car->airCtrlReady & 1)) {
        pitch = 0.0f;
    }
    sPitch *= pitch;
    sYaw *= yaw;
    sRoll *= roll;
    sYaw *= car->k[23];
    sRoll *= car->k530;
    sPitch *= car->k[22];
    sYaw *= 0.5f;
    sRoll *= 0.5f;
    sPitch *= 0.5f;
    iPitch = car->extent.y * car->extent.y + car->extent.z * car->extent.z;
    iYaw = car->extent.x * car->extent.x + car->extent.z * car->extent.z;
    iRoll = car->extent.x * car->extent.x + car->extent.y * car->extent.y;
    Vec3_Add_AC_(&center, &car->pos, &car->centerOffset);
    m[0][0] = car->rot.m[0][0];
    m[0][1] = car->rot.m[0][1];
    m[0][2] = car->rot.m[0][2];
    m[0][3] = car->pos.x;
    m[1][0] = car->rot.m[1][0];
    m[1][1] = car->rot.m[1][1];
    m[1][2] = car->rot.m[1][2];
    m[1][3] = car->pos.y;
    m[2][0] = car->rot.m[2][0];
    m[2][1] = car->rot.m[2][1];
    m[2][2] = car->rot.m[2][2];
    m[2][3] = car->pos.z;

    fwd.x = car->rot.m[0][2];
    fwd.y = car->rot.m[1][2];
    fwd.z = car->rot.m[2][2];

    up.x = car->rot.m[0][1];
    up.y = car->rot.m[1][1];
    up.z = car->rot.m[2][1];

    right.x = car->rot.m[0][0];
    right.y = car->rot.m[1][0];
    right.z = car->rot.m[2][0];

    if (ABSF_AC_(yaw) > ABSF_AC_(roll) && ABSF_AC_(yaw) > ABSF_AC_(pitch)) {
        Vec3_Scale_AC_(&f1, &right, iYaw);
        Vec3_Scale_AC_(&pt1, &fwd, sYaw);
        Vec3_Add_AC_(&pt1, &center, &pt1);
        push_AC_(car, &pt1, &f1, &r, &tq1);

        Vec3_Scale_AC_(&pt1, &fwd, sYaw);
        Vec3_Sub_AC_(&pt1, &center, &pt1);
        Vec3_Neg_AC_(&f1);
        push_AC_(car, &pt1, &f1, &r, &tq2);

        RigidBody_ConstrainSpin(&car->inertia, 1);
    } else if (ABSF_AC_(roll) > ABSF_AC_(yaw) && ABSF_AC_(roll) > ABSF_AC_(pitch)) {
        Vec3_Scale_AC_(&f2, &right, iRoll);
        Vec3_Scale_AC_(&pt2, &up, sRoll);
        Vec3_Add_AC_(&pt2, &center, &pt2);
        push_AC_(car, &pt2, &f2, &r, &tq1);

        Vec3_Scale_AC_(&pt2, &up, sRoll);
        Vec3_Sub_AC_(&pt2, &center, &pt2);
        Vec3_Neg_AC_(&f2);
        push_AC_(car, &pt2, &f2, &r, &tq1);

        RigidBody_ConstrainSpin(&car->inertia, 2);
    } else if (ABSF_AC_(pitch) > ABSF_AC_(yaw) && ABSF_AC_(pitch) > ABSF_AC_(roll)) {
        Vec3_Scale_AC_(&f3, &fwd, iPitch);
        Vec3_Scale_AC_(&pt3, &up, sPitch);
        Vec3_Add_AC_(&pt3, &center, &pt3);
        push_AC_(car, &pt3, &f3, &r, &tq1);

        Vec3_Scale_AC_(&pt3, &up, sPitch);
        Vec3_Sub_AC_(&pt3, &center, &pt3);
        Vec3_Neg_AC_(&f3);
        push_AC_(car, &pt3, &f3, &r, &tq1);

        RigidBody_ConstrainSpin(&car->inertia, 0);
    }
}

void Car_UpdatePhysics(Car *p, f32 dt) {
    Vec3f col;
    u8 f;
    f32 v;

    if (p->respawnPending != 0) {
        Car_Respawn();
        p->respawnPending = 0;
    } else if (p->crashed != 0) {
        if (p->respawnBtn != 0 && p->crashTime >= 1000) {
            ((void (*)(u8 *))Car_Respawn)(p);
        }
    } else if (p->respawnBtn != 0 && p->respawnTimer == 0 && (p->wheelsOnGround != p->nPoints || p->speed < 176.0f)) {
        ((void (*)(u8 *))Car_Respawn)(p);
    }
    if (p->crashed == 0) {
        if (p->turboBtn != 0 && p->prevTurboBtn == 0) {
            if (gCarCheats & 0x40) {
                Car_UseTurbo(p);
            } else if (p->turbos != 0) {
                if (Car_UseTurbo(p)) {
                    p->turbos--;
                }
            } else {
                audSfxPlay(0x2C, 0, 1.0f, 1.0f);
            }
            p->turboAnnounced = 1;
        }
        p->prevActionBtn = p->actionBtn;
        p->prevTurboBtn = p->turboBtn;
        f = 0;
        if (p->wheelsOnGround == p->nPoints && p->rot.m[2][2] > 0.9848f && p->roomObj->list->next == NULL && p->crashed == 0 && (p->flags & 0x20) && p->speed > 88.0f) {
            f = 1;
        }
        f = f || p->savedRoom == -1;
        if (f) {
            p->savedPos = p->pos;
            p->savedRot.m[0][0] = p->rot.m[0][0];
            p->savedRot.m[0][1] = p->rot.m[0][1];
            p->savedRot.m[0][2] = p->rot.m[0][2];
            p->savedRot.m[1][0] = p->rot.m[1][0];
            p->savedRot.m[1][1] = p->rot.m[1][1];
            p->savedRot.m[1][2] = p->rot.m[1][2];
            p->savedRot.m[2][0] = p->rot.m[2][0];
            p->savedRot.m[2][1] = p->rot.m[2][1];
            p->savedRot.m[2][2] = p->rot.m[2][2];
            p->savedRoom = p->roomObj->list->key;
        }
        if (p->pickupFx[0] != 0 && (p->handbrake != 0 || p->brake > 0.2f) && p->wheelsOnGround == p->nPoints) {
            col.x = p->rot.m[0][1];
            col.y = p->rot.m[1][1];
            col.z = p->rot.m[2][1];
            if (p->vel.x * col.x + p->vel.y * col.y + p->vel.z * col.z > 0.0f) {
                p->impulse.x *= 0.9f;
                p->impulse.y *= 0.9f;
                p->impulse.z *= 0.9f;
            }
        }
        if (p->frozen == 0) {
            Car_Simulate(p);
        }
        if (p->wheelsOnGround == 0) {
            Car_AirControl(p);
        } else {
            p->airCtrlReady = 0;
        }
    }
    f = 0;
    if ((p->flags & 1) && p->airborne != 0 && p->airTime > 500 && p->vel.z > 0.0f) {
        f = RaceClock_Get() - p->lastHitTime > 500;
    }
    RigidBody_Integrate((u8 *)&p->inertia, dt);
    if (f && p->vel.z < 0.0f && svcRandRange(2) == 0) {
        Replay_Record();
    }
    if ((p->flags & 1) && p->crashed != 0 && p->crashTime == 500 && svcRandRange(2) == 0) {
        Replay_Record();
    }
    if (p->frozen == 0) {
        Mtx3_Orthonormalize((u8 *)&p->rot);
        Car_UpdateWheelSpin(p);
    }
    if (p->crashed == 0) {
        if (p->flags & 1) {
            Car_UpdateAirTricks(p, dt);
        }
        if (p->throttle < 0.0f || p->throttle > 0.0f || p->brake < 0.0f || p->brake > 0.0f) {
            p->frozen = 0;
        }
    }
    if (p->engine.reverse != 0) {
        v = p->throttle;
    } else {
        v = p->brake;
    }
    if (v > 0.0f && p->crashed == 0) {
        p->flags2 |= 4;
    } else {
        p->flags2 &= ~4;
    }
    if (p->throttle > 0.5f && (p->yaw < 0.0f ? -p->yaw : p->yaw) > 0.5f && p->wheelsOnGround == p->nPoints && p->speed < 88.0f && RaceClock_Get() - p->lastHitTime < 100) {
        p->wallStuckTime += 10;
    } else {
        p->wallStuckTime = 0;
    }
    if (p->wallStuckTime > 500) {
        Car_Unstick(p);
    }
}

void Car_UpdateOnPath(Car *p, f32 dt) {
    u8 f;

    if (p->respawnPending != 0) {
        Car_Respawn();
        Ai_RestoreSlot(p, (AiPath *)p->savedState);
        p->respawnPending = 0;
    }
    f = 0;
    if (p->wheelsOnGround == p->nPoints && p->rot.m[2][2] > 0.9848f && p->crashed == 0) {
        f = (p->flags >> 5) & 1;
    }
    f = f | (p->savedRoom == -1);
    if (f != 0) {
        p->savedPos = p->pos;
        p->savedRot.m[0][0] = p->rot.m[0][0];
        p->savedRot.m[0][1] = p->rot.m[0][1];
        p->savedRot.m[0][2] = p->rot.m[0][2];
        p->savedRot.m[1][0] = p->rot.m[1][0];
        p->savedRot.m[1][1] = p->rot.m[1][1];
        p->savedRot.m[1][2] = p->rot.m[1][2];
        p->savedRot.m[2][0] = p->rot.m[2][0];
        p->savedRot.m[2][1] = p->rot.m[2][1];
        p->savedRot.m[2][2] = p->rot.m[2][2];
        p->savedRoom = p->roomObj->list->key;
        *(AiPath *)p->savedState = *Ai_GetSlot(p);
    }
    if (p->crashed != 0 || p->finished != 0) {
        RigidBody_Integrate((u8 *)&p->inertia, dt);
        Mtx3_Orthonormalize((u8 *)&p->rot);
    }
}

/* Unreferenced empty stub between Car_UpdateOnPath and Cars_Update (likely state 0 / debug). */
void Car_UpdateUnused(void) {
}

extern void (*svcModelFlashOff)(u8);
void Cars_UpdatePositions(u32);

void Cars_Update(u32 dt) {
    f32 sec = dt / 1000.0f;
    u8 i;
    Car *c;

    for (c = gCars, i = 0; i < (u32)gCarCount; c++, i++) {
        if (c->crashed != 0) {
            c->crashTime += dt;
            if (c->crashTime >= 500 && c->crashAnnounce != 0) {
                RaceAudio_QueueAnnouncer(0);
                c->crashAnnounce = 0;
            }
            if (c->crashTime >= 3000) {
                c->respawnPending = 1;
            }
        }
        if (c->respawnTimer != 0) {
            if (dt < c->respawnTimer) {
                c->respawnTimer -= dt;
            } else {
                c->respawnTimer = 0;
                c->roomObj->flags &= ~1;
            }
        }
        if (c->boosted != 0 && c->speed + 528.0f < c->boostSpeed) {
            svcModelFlashOff(c->id);
            c->boosted = 0;
        }
        switch ((u32)c->state) {
            case 2:
                Car_UpdatePhysics(c, sec);
                break;
            case 1:
                Car_UpdateOnPath(c, sec);
                break;
            case 0:
                break;
        }
    }
    Ai_Update(10);
    Ai_SyncCars();
    Cars_UpdatePositions(dt);
}

extern u8 gCarOrder[];
void Car_CheckWrongWay(Car *c, u32 dt);

/* Race positions: sorts gCarOrder by lap (more first) then distance key, stores each car's position
 * and checks wrong-way driving. */
void Cars_UpdatePositions(u32 dt) {
    u32 key[6];
    u32 i;
    u32 j;
    Car *c;
    u8 a;
    u8 b;

    for (c = gCars, i = 0; i < (u32)gCarCount; c++, i++) {
        key[i] = c->trackDist + ((0x7F - c->lap) << 24);
    }
    for (i = 0; i < (u32)gCarCount - 1; i++) {
        for (j = i + 1; j < (u32)gCarCount; j++) {
            a = gCarOrder[i];
            b = gCarOrder[j];
            if (key[a] > key[b]) {
                gCarOrder[i] = b;
                gCarOrder[j] = a;
            }
        }
    }
    for (i = 0; i < (u32)gCarCount; i++) {
        gCars[gCarOrder[i]].position = i;
    }
    for (c = gCars, i = 0; i < (u32)gCarCount; c++, i++) {
        if (c->flags & 1) {
            Car_CheckWrongWay(c, dt);
        }
    }
}

void Car_UpdatePoints(Car *car) {
    Vec3f col1;
    Vec3f col0;
    Vec3f r1;
    Vec3f r2;
    Mtx34f m;
    Vec3f rel;
    Vec3f t;
    Vec3f a;
    Vec3f b;
    Vec3f d;
    Vec3f cr;
    f32 c, s, inv;
    u32 i;
    f32 rx, ry, rz;

    m.m[0][0] = car->rot.m[0][0];
    m.m[0][1] = car->rot.m[0][1];
    m.m[0][2] = car->rot.m[0][2];
    m.m[0][3] = car->pos.x;
    m.m[1][0] = car->rot.m[1][0];
    m.m[1][1] = car->rot.m[1][1];
    m.m[1][2] = car->rot.m[1][2];
    m.m[1][3] = car->pos.y;
    m.m[2][0] = car->rot.m[2][0];
    m.m[2][1] = car->rot.m[2][1];
    m.m[2][2] = car->rot.m[2][2];
    m.m[2][3] = car->pos.z;
    col0.x = car->rot.m[0][0];
    col0.y = car->rot.m[1][0];
    col0.z = car->rot.m[2][0];
    col1.x = car->rot.m[0][1];
    col1.y = car->rot.m[1][1];
    col1.z = car->rot.m[2][1];
    c = cosf(-car->yaw);
    s = sinf(-car->yaw);
    a.x = col0.x * s;
    a.y = col0.y * s;
    a.z = col0.z * s;
    b.x = col1.x * c;
    b.y = col1.y * c;
    b.z = col1.z * c;
    r1.x = b.x - a.x;
    r1.y = b.y - a.y;
    r1.z = b.z - a.z;
    r2.x = b.x + a.x;
    r2.y = b.y + a.y;
    r2.z = b.z + a.z;
    car->wheelsOnGround = 0;
    car->wheelsUpright = 0;
    for (i = 0; i < car->nPoints; i++) {
        if (car->points[i].flags & 2) {
            if (i < 2) {
                car->points[i].dir = r1;
            } else {
                car->points[i].dir = r2;
            }
        } else {
            car->points[i].dir = col1;
        }
        if (car->points[i].contact) {
            t.x = car->points[i].n.x * (car->points[i].dir.x * car->points[i].n.x + car->points[i].dir.y * car->points[i].n.y + car->points[i].dir.z * car->points[i].n.z);
            t.y = car->points[i].n.y * (car->points[i].dir.x * car->points[i].n.x + car->points[i].dir.y * car->points[i].n.y + car->points[i].dir.z * car->points[i].n.z);
            t.z = car->points[i].n.z * (car->points[i].dir.x * car->points[i].n.x + car->points[i].dir.y * car->points[i].n.y + car->points[i].dir.z * car->points[i].n.z);
            t.x = car->points[i].dir.x - t.x;
            t.y = car->points[i].dir.y - t.y;
            t.z = car->points[i].dir.z - t.z;
            inv = 1.0f / sqrtf(t.x * t.x + t.y * t.y + t.z * t.z);
            t.x *= inv;
            t.y *= inv;
            t.z *= inv;
            car->points[i].dir = t;
        }
        rel.x = rx = car->points[i].pos.x - car->center.x;
        rel.y = ry = car->points[i].pos.y - car->center.y;
        rel.z = rz = car->points[i].pos.z - car->center.z;
        car->points[i].world.x = m.m[0][0] * rx + m.m[0][1] * ry + m.m[0][2] * rz + m.m[0][3];
        car->points[i].world.y = m.m[1][0] * rx + m.m[1][1] * ry + m.m[1][2] * rz + m.m[1][3];
        car->points[i].world.z = m.m[2][0] * rx + m.m[2][1] * ry + m.m[2][2] * rz + m.m[2][3];
        if (car->points[i].contact) {
            d.x = car->points[i].pt.x - car->pos.x;
            d.y = car->points[i].pt.y - car->pos.y;
            d.z = car->points[i].pt.z - car->pos.z;
            cr.x = car->angVel.y * d.z - d.y * car->angVel.z;
            cr.y = d.x * car->angVel.z - car->angVel.x * d.z;
            cr.z = car->angVel.x * d.y - d.x * car->angVel.y;
            car->points[i].vel.x = car->vel.x + cr.x;
            car->points[i].vel.y = car->vel.y + cr.y;
            car->points[i].vel.z = car->vel.z + cr.z;
            if (car->points[i].contact) {
                car->wheelsOnGround++;
                if (-(car->points[i].n.x * car->up.x + car->points[i].n.y * car->up.y + car->points[i].n.z * car->up.z) > 0.5f) {
                    car->wheelsUpright++;
                }
            }
        }
    }
}

u8 Bld_FindRecord(u32 time, u32 n, Vec3f *pts, BldRespawn *out);
void Debris_RemoveForCar(void *c);
extern void (*svcModelRepair)(u8);
void Coll_SetCarRoom(u8 *obj, s32 room);
void RaceCam_Reset(s32 id);
void Pickup_ClearCar(u8 *o);

/* Puts car c back on the track: a racing car takes the recorded respawn point that is farthest
 * from the other cars, as position and orientation (right, forward, up); then the car is reset. */
void Car_Respawn(Car *c) {
    BldRespawn rec;
    Vec3f r;
    Vec3f f;
    Vec3f u;
    Vec3f pts[6];
    u32 i;
    u32 n;
    f32 len;

    if (c->flags & 1) {
        n = 0;
        for (i = 0; i < (u32)gCarCount; i++) {
            if (&gCars[i] != c) {
                pts[n].x = gCars[i].pos.x + gCars[i].centerOffset.x;
                pts[n].y = gCars[i].pos.y + gCars[i].centerOffset.y;
                pts[n].z = gCars[i].pos.z + gCars[i].centerOffset.z;
                n++;
            }
        }
        if (Bld_FindRecord(c->trackDist, n, pts, &rec)) {
            f = rec.dir;
            u.x = 0.0f;
            u.y = 0.0f;
            u.z = 1.0f;
            r.x = f.y * u.z - u.y * f.z;
            r.y = f.z * u.x - u.z * f.x;
            r.z = f.x * u.y - u.x * f.y;
            if (sqrtf(r.x * r.x + r.y * r.y + r.z * r.z) > 0.1f) {
                len = 1.0f / sqrtf(r.x * r.x + r.y * r.y + r.z * r.z);
                r.x *= len;
                r.y *= len;
                r.z *= len;
                u.x = r.y * f.z - f.y * r.z;
                u.y = f.x * r.z - r.x * f.z;
                u.z = r.x * f.y - f.x * r.y;
                c->savedPos = rec.pos;
                c->savedRoom = rec.room;
                c->savedRot.m[0][0] = r.x;
                c->savedRot.m[1][0] = r.y;
                c->savedRot.m[2][0] = r.z;
                c->savedRot.m[0][1] = f.x;
                c->savedRot.m[1][1] = f.y;
                c->savedRot.m[2][1] = f.z;
                c->savedRot.m[0][2] = u.x;
                c->savedRot.m[1][2] = u.y;
                c->savedRot.m[2][2] = u.z;
            }
        }
    }
    c->pos = c->savedPos;
    c->rot.m[0][0] = c->savedRot.m[0][0];
    c->rot.m[0][1] = c->savedRot.m[0][1];
    c->rot.m[0][2] = c->savedRot.m[0][2];
    c->rot.m[1][0] = c->savedRot.m[1][0];
    c->rot.m[1][1] = c->savedRot.m[1][1];
    c->rot.m[1][2] = c->savedRot.m[1][2];
    c->rot.m[2][0] = c->savedRot.m[2][0];
    c->rot.m[2][1] = c->savedRot.m[2][1];
    c->rot.m[2][2] = c->savedRot.m[2][2];
    c->frozen = 0;
    c->sleepFrames = 0;
    c->crashed = 0;
    c->crashTime = 0;
    c->flags &= ~0x3800;
    Debris_RemoveForCar(c);
    svcModelRepair(c->id);
    svcModelFlashOff(c->id);
    c->impulse.x = 0.0f;
    c->impulse.y = 0.0f;
    c->impulse.z = 0.0f;
    c->vel.x = 0.0f;
    c->vel.y = 0.0f;
    c->vel.z = 0.0f;
    c->angMom.x = 0.0f;
    c->angMom.y = 0.0f;
    c->angMom.z = 0.0f;
    c->angVel.x = 0.0f;
    c->angVel.y = 0.0f;
    c->angVel.z = 0.0f;
    c->force.x = 0.0f;
    c->force.y = 0.0f;
    c->force.z = 0.0f;
    c->torque.x = 0.0f;
    c->torque.y = 0.0f;
    c->torque.z = 0.0f;
    Coll_SetCarRoom((u8 *)c, c->savedRoom);
    c->airborne = 0;
    if (c->flags & 1) {
        audSfxPlay(0xD, 0, 1.0f, 1.0f);
        RaceCam_Reset(c->id);
    }
    c->sideStuckTime = 0;
    c->pitchStuckTime = 0;
    c->upsideDownTime = 0;
    if (c->turbos == 0) {
        /* one free turbo, as in Car_AddTurbos */
        if (++c->turbos > 10) {
            c->turbos = 10;
        }
        if (c->turbos == 10 && c->turboAnnounced == 0) {
            RaceAudio_QueueAnnouncer(3);
            c->turboAnnounced = 1;
        }
    }
    Pickup_ClearCar((u8 *)c);
    c->respawnTimer = 2000;
    c->roomObj->flags |= 1;
    for (i = 0; i < c->nPoints; i++) {
        c->points[i].contact = 0;
    }
    c->justRespawned = 1;
}


/* Aerodynamics: drag against the velocity (applied at the center offset, so it also adds torque)
 * and the two lift/downforce values returned in outA/outB, scaled by the surface tuning. */
void Car_ApplyAero(Car *c, f32 *outA, f32 *outB) {
    Vec3f dir;
    Vec3f f;
    Vec3f pos;
    Vec3f r;
    Vec3f t;
    f32 speed;
    f32 q;
    f32 drag;
    f32 force;
    f32 a;
    f32 b;
    s32 flags;
    s32 i;
    s32 j;

    speed = c->speed;
    if (1.0f < speed) {
        dir = c->vel;
        dir.x /= speed;
        dir.y /= speed;
        dir.z /= speed;
        speed *= 0.083333336f;
        q = speed * speed * 2.377f * 0.5f;
        q /= 1000.0f;
        drag = c->extent.x * 0.083333336f * (c->extent.z * 0.083333336f) * c->k[5];
        force = q * drag;
        if (c->wheelsOnGround != 0) {
            speed += gTuning[TUNING_AERO_SPEED_BONUS] * 17.6f * 0.083333336f;
            q = speed * speed * 2.377f * 0.5f;
            q /= 1000.0f;
        }
        a = q * (c->k[8] * c->k[6]);
        b = q * (c->k[9] * c->k[7]);
        flags = c->flags;
        if (flags & 0x380) {
            if (flags & 0x80) {
                i = 0x21;
                j = 0x22;
            } else if (flags & 0x100) {
                i = 0x24;
                j = 0x25;
            } else {
                i = 0x27;
                j = 0x28;
            }
            a *= gTuning[i] / 100.0f;
            b *= gTuning[j] / 100.0f;
        }
        f.x = dir.x * -force;
        f.y = dir.y * -force;
        f.z = dir.z * -force;
        pos.x = c->pos.x + c->centerOffset.x;
        pos.y = c->pos.y + c->centerOffset.y;
        pos.z = c->pos.z + c->centerOffset.z;
        r.x = pos.x - c->pos.x;
        r.y = pos.y - c->pos.y;
        r.z = pos.z - c->pos.z;
        t.x = r.y * f.z - f.y * r.z;
        t.y = f.x * r.z - r.x * f.z;
        t.z = r.x * f.y - f.x * r.y;
        c->torque.x = t.x + c->torque.x;
        c->torque.y = t.y + c->torque.y;
        c->torque.z = t.z + c->torque.z;
        c->force.x += f.x;
        c->force.y += f.y;
        c->force.z += f.z;
        *outA = a;
        *outB = b;
    } else {
        *outA = 0.0f;
        *outB = 0.0f;
    }
}

void Car_UpdatePoints(Car *);
void Car_AverageGroundContacts(Car *);
void Car_ApplyAero(Car *, f32 *, f32 *);

static inline void Car_ApplyForce_(Car *car, Vec3f *at, Vec3f *f, Vec3f *r, Vec3f *tq) {
    r->x = at->x - car->pos.x;
    r->y = at->y - car->pos.y;
    r->z = at->z - car->pos.z;
    VEC3_CROSS(*tq, *r, *f);
    car->torque.x = tq->x + car->torque.x;
    car->torque.y = tq->y + car->torque.y;
    car->torque.z = tq->z + car->torque.z;
    car->force.x = car->force.x + f->x;
    car->force.y = car->force.y + f->y;
    car->force.z = car->force.z + f->z;
}

void Car_Simulate(Car *car) {
    Vec3f F;
    Vec3f cgOff;
    Vec3f tmp1;
    Vec3f pt;
    f32 downFront;
    f32 downRear;
    u32 i;
    u32 nDriven;
    CarPoint *w;

    nDriven = 0;
    for (i = 0, w = car->points; i < car->nPoints; w++, i++) {
        if (w->flags & 4) {
            nDriven += (w->contact != 0);
        }
    }

    Car_UpdatePoints(car);
    Car_AverageGroundContacts(car);
    Car_ApplyAero(car, &downFront, &downRear);

    {
    Vec3f tmp2;
    Vec3f tmp3;
    Vec3f tmp4;

    downFront /= (f32)car->nFront;
    downRear /= (f32)car->nRear;

    tmp1.x = 0.0f;
    tmp1.y = car->k[1] * (car->extent.y * 0.5f);
    tmp1.z = car->k[2] * (car->extent.z * 0.5f);

    tmp2.x = car->rot.m[0][0] * tmp1.x + car->rot.m[0][1] * tmp1.y + car->rot.m[0][2] * tmp1.z;
    tmp2.y = car->rot.m[1][0] * tmp1.x + car->rot.m[1][1] * tmp1.y + car->rot.m[1][2] * tmp1.z;
    tmp2.z = car->rot.m[2][0] * tmp1.x + car->rot.m[2][1] * tmp1.y + car->rot.m[2][2] * tmp1.z;
    cgOff = tmp2;

    for (i = 0, w = car->points; i < car->nPoints; w++, i++) {
        F.x = 0.0f;
        F.y = 0.0f;
        F.z = 0.0f;

        VEC3_SUB(pt, w->pt, cgOff);

        if (w->contact != 0) {
            f32 brake;
            f32 vn;
            f32 dampK;
            f32 fn;
            f32 downVal;
            f32 len;
            f32 grip;
            f32 maxTan;
            f32 drag;

            tmp3 = w->vel;
            VEC3_SCALE(tmp1, w->n, VEC3_DOT(tmp3, w->n));
            VEC3_SUB(tmp3, tmp3, tmp1);

            if ((w->flags & 1) && car->handbrake != 0) {
                tmp2 = tmp3;
            } else {
                VEC3_SCALE(tmp2, w->dir, VEC3_DOT(tmp3, w->dir));
                VEC3_SUB(tmp2, tmp3, tmp2);
            }

            tmp2.x = -tmp2.x;
            tmp2.y = -tmp2.y;
            tmp2.z = -tmp2.z;
            VEC3_SCALE(tmp2, tmp2, (car->k[0] / (f32)car->nPoints) * 8.0f);
            VEC3_ADD(F, F, tmp2);

            brake = car->k[0] * 386.0f;
            brake *= car->k[3];
            brake *= (car->engine.reverse != 0) ? car->throttle : car->brake;
            if (w->flags & 1) {
                brake *= (1.0f - car->k[4]);
                if (car->nPoints == 6) {
                    brake *= 0.5f;
                }
            } else {
                brake *= car->k[4];
            }
            brake *= 0.5f;
            if (car->engine.reverse == 0) {
                brake = -brake;
            }
            VEC3_SCALE(tmp1, w->dir, brake);
            VEC3_ADD(F, F, tmp1);

            if (w->flags & 4) {
                brake = car->engine.driveForce;
                brake /= (f32)nDriven;
                VEC3_SCALE(tmp1, w->dir, brake);
                VEC3_ADD(F, F, tmp1);
            }

            tmp2 = w->vel;
            tmp1 = w->n;
            vn = VEC3_DOT(tmp2, tmp1);
            VEC3_SCALE(tmp2, tmp1, vn);
            if (vn < 0.0f) {
                dampK = (w->flags & 1) ? car->k[19] : car->k[13];
                VEC3_SCALE(tmp4, tmp2, -dampK);
            } else {
                dampK = (w->flags & 1) ? car->k[20] : car->k[14];
                VEC3_SCALE(tmp4, tmp2, -dampK);
                {
                    f32 dlen = sqrtf(VEC3_DOT(tmp4, tmp4));
                    if (w->springForce < dlen) {
                        VEC3_SCALE(tmp4, tmp4, w->springForce / dlen);
                    }
                }
            }
            VEC3_ADD(F, F, tmp4);

            VEC3_SCALE(tmp1, w->n, w->springForce);
            VEC3_ADD(F, F, tmp1);

            fn = VEC3_DOT(F, w->n);
            VEC3_SCALE(tmp2, w->n, fn);
            VEC3_SUB(tmp3, F, tmp2);
            len = sqrtf(VEC3_DOT(tmp3, tmp3));

            downVal = -((w->flags & 1) ? downRear : downFront);
            if (w->flags & 1) {
                grip = car->k[17];
            } else {
                s32 idx;
                u32 flags = car->flags;
                if (flags & 0x380) {
                    if (flags & 0x80) {
                        idx = 0x23;
                    } else if (flags & 0x100) {
                        idx = 0x26;
                    } else {
                        idx = 0x29;
                    }
                    grip = car->k[17] + (f32)gTuning[idx] / 10.0f;
                } else {
                    grip = car->k[11];
                }
            }
            maxTan = (fn + downVal) * (grip * w->gripScale);
            if (maxTan < len) {
                f32 ratio = maxTan / len;
                VEC3_SCALE(tmp3, tmp3, ratio);
                w->skidding = 1;
            } else {
                w->skidding = 0;
            }
            VEC3_ADD(F, tmp2, tmp3);

            if (w->surface == 6 && car->pickupFx[1] == 0 && !(car->w540 & 1)) {
                VEC3_SCALE(tmp1, w->vel, -car->k[0]);
                drag = (f32)gTuning[TUNING_OFFROAD_DRAG] / 100.0f;
                VEC3_SCALE(tmp1, tmp1, drag);
                VEC3_SCALE(tmp2, w->n, VEC3_DOT(w->n, tmp1));
                VEC3_SUB(tmp1, tmp1, tmp2);
                VEC3_ADD(F, F, tmp1);
            }

            Car_ApplyForce_(car, &pt, &F, &tmp2, &tmp3);
        } else {
            if (car->wheelsOnGround == 0) {
                VEC3_SCALE(F, car->up, -((w->flags & 1) ? downRear : downFront));
                if (car->airCtrlReady != 0 && car->airCtrlActive != 0) {
                    tmp1.x = car->rot.m[0][1];
                    tmp1.y = car->rot.m[1][1];
                    tmp1.z = car->rot.m[2][1];
                    VEC3_SCALE(tmp1, tmp1, w->pos.y - car->center.y);
                    VEC3_ADD(tmp1, tmp1, car->pos);
                } else {
                    tmp1.x = car->rot.m[0][0];
                    tmp1.y = car->rot.m[1][0];
                    tmp1.z = car->rot.m[2][0];
                    VEC3_SCALE(tmp1, tmp1, car->center.x);
                    VEC3_ADD(tmp1, tmp1, w->world);
                }
                Car_ApplyForce_(car, &tmp1, &F, &tmp2, &tmp3);
            } else {
                F.x = car->rot.m[0][2];
                F.y = car->rot.m[1][2];
                F.z = car->rot.m[2][2];
                VEC3_SCALE(F, F, (w->flags & 1) ? downRear : downFront);
                Car_ApplyForce_(car, &w->world, &F, &tmp2, &tmp3);
            }
        }
    }
    }
}

/* Sets each wheel's spin rate: from the ground speed when it touches the ground, else from the
 * engine rpm (driven wheels) or zero. */
void Car_UpdateWheelSpin(Car *c) {
    Vec3f vel = c->vel;
    f32 speed = c->speed;
    u8 i;
    CarPoint *w;
    f32 a;
    f32 b;
    f32 r;

    for (i = 0, w = c->points; i < c->nPoints; w++, i++) {
        if (w->contact != 0 && w->skidding == 0) {
            r = speed / w->h * 2.0f;
            w->rate = r;
            if (vel.x * w->dir.x + vel.y * w->dir.y + vel.z * w->dir.z < 0.0f) {
                w->rate = -r;
            }
        } else if (i >= 2 && c->handbrake != 0) {
            w->rate = 0.0f;
        } else {
            if (c->engine.reverse != 0) {
                a = c->brake;
                b = c->throttle;
            } else {
                a = c->throttle;
                b = c->brake;
            }
            if (w->flags & 4) {
                if (!(a < b)) {
                    w->rate = c->engine.wheelRpm * 6.28318f / 60.0f;
                    continue;
                }
            } else if (!(0.5f < b)) {
                continue;
            }
            w->rate = 0.0f;
        }
    }
}

void Car_ComputeMass(Car *c) {
    u32 n;
    u8 i;
    CarPoint *w;
    u8 f;
    f32 d;
    f32 y;

    n = c->wheelCount;
    c->f5F4 = c->k[0] * 386.0f / (u8)n;
    c->f5F8 = c->f5F4 / c->k[10];
    c->f5FC = c->f5F4 / c->k[16];
    c->nPoints = n;
    c->center = c->centerRaw;
    c->extent = c->extentRaw;
    if (gCarCheats & 4) {
        c->center.x *= 0.33333334f;
        c->center.y *= 0.33333334f;
        c->center.z *= 0.33333334f;
        c->extent.x *= 0.33333334f;
        c->extent.y *= 0.33333334f;
        c->extent.z *= 0.33333334f;
    }
    c->nFront = 0;
    c->nRear = 0;
    w = c->points;
    for (i = 0; i < c->nPoints; w++, i++) {
        w->pos = c->wheelPosRaw[i];
        w->w = c->wheelWRaw[i];
        w->h = c->wheelHRaw[i];
        if (gCarCheats & 4) {
            w->pos.x *= 0.33333334f;
            w->pos.y *= 0.33333334f;
            w->pos.z *= 0.33333334f;
            w->w *= 0.33333334f;
            w->h *= 0.33333334f;
        }
        if (gCarCheats & 0x20) {
            w->w += w->w;
            w->h += w->h;
        }
        if (i < 2) {
            f = ((c->col[0] != 0) << 2);
            if (c->col[1] != 0) {
                f |= 2;
            }
            c->nFront++;
        } else {
            f = (-(c->col[2] != 0) & 5) | 1;
            if (c->col[3] != 0) {
                f |= 3;
            }
            c->nRear++;
        }
        w->flags = f;
        w->pos.z -= (f & 1) ? c->k[21] : c->k[15];
    }
    w = c->points;
    for (i = 0; i < c->nPoints; w++, i++) {
        d = w->pos.x - c->center.x;
        y = d;
        if (d < 0.0f) {
            y = -d;
        }
        d = y + y;
        if (d < c->extent.x) {
            d = c->extent.x;
        }
        c->extent.x = d;
    }
}

/* Returns the car state: position (with offset), rotation, velocity, flags and frozen flag. */
void Car_GetState(u8 id, Vec3f *pos, f32 (*rot)[3], Vec3f *vel, u32 *flags, u8 *out) {
    Car *c = &gCars[id];

    pos->x = c->pos.x + c->centerOffset.x;
    pos->y = c->pos.y + c->centerOffset.y;
    pos->z = c->pos.z + c->centerOffset.z;
    rot[0][0] = c->rot.m[0][0];
    rot[0][1] = c->rot.m[0][1];
    rot[0][2] = c->rot.m[0][2];
    rot[1][0] = c->rot.m[1][0];
    rot[1][1] = c->rot.m[1][1];
    rot[1][2] = c->rot.m[1][2];
    rot[2][0] = c->rot.m[2][0];
    rot[2][1] = c->rot.m[2][1];
    rot[2][2] = c->rot.m[2][2];
    *vel = c->vel;
    *flags = c->flags;
    *out = Race_GetPhase() ? c->frozen : 1;
}

extern u8 gSurfaceAudioPrio[];
/* Sound parameters of car id: contact point position and velocity, engine rpm and load, the
 * loudest surface under its wheels, ground contact and skid ratios, and whether it boosts. */
void Car_GetAudioInfo(u8 id, Vec3f *pos, Vec3f *vel, f32 *rpm, f32 *load, u8 *surface, f32 *contact,
                      f32 *skid, f32 *boost) {
    Car *c = &gCars[id];
    u32 i;
    CarPoint *p;
    Vec3f r;
    Vec3f w;

    pos->x = c->pos.x + c->centerOffset.x;
    pos->y = c->pos.y + c->centerOffset.y;
    pos->z = c->pos.z + c->centerOffset.z;
    r.x = pos->x - c->pos.x;
    r.y = pos->y - c->pos.y;
    r.z = pos->z - c->pos.z;
    w.x = c->angVel.y * r.z - r.y * c->angVel.z;
    w.y = r.x * c->angVel.z - c->angVel.x * r.z;
    w.z = c->angVel.x * r.y - r.x * c->angVel.y;
    vel->x = c->vel.x + w.x;
    vel->y = c->vel.y + w.y;
    vel->z = c->vel.z + w.z;
    if (c->crashed != 0) {
        *rpm = 0.0f;
        *load = 0.0f;
    } else {
        *rpm = c->engine.rpm;
        if (c->engine.reverse != 0) {
            *load = c->brake;
        } else {
            *load = c->throttle;
        }
    }
    *contact = 0.0f;
    *skid = 0.0f;
    *surface = 0;
    if (c->crashed == 0) {
        for (i = 0, p = c->points; i < c->nPoints; i++, p++) {
            if (p->contact) {
                *contact += 1.0f;
                if (p->skidding) {
                    *skid += 1.0f;
                }
                if (gSurfaceAudioPrio[p->surface] > gSurfaceAudioPrio[*surface]) {
                    *surface = p->surface;
                }
            }
        }
    }
    *contact = *contact / c->nPoints;
    *contact = *contact * (c->speed / 1760.0f);
    *contact = MIN(*contact, 1.0f);
    *skid = *skid / c->nPoints;
    *boost = (c->flags & 0x40) ? 1.0f : 0.0f;
}

extern u8 gSurfaceRumble[];
/* Returns the speed scaled to 0..255 and the average surface value of the wheels in contact. */
void Car_GetSpeedAndGrip(u8 id, u8 *grip, u8 *speed) {
    Car *c = &gCars[id];
    s32 v;
    s32 i;
    s32 sum;
    CarPoint *p;

    v = c->speed / 2304.0f * 255.0f;
    if (v < 0) {
        v = 0;
    }
    if (v > 255) {
        v = 255;
    }
    *speed = v;
    sum = 0;
    for (i = 0, p = c->points; i < c->nPoints; i++, p++) {
        if (p->contact) {
            sum += gSurfaceRumble[p->surface];
        }
    }
    *grip = sum / c->nPoints;
}

Car *Car_Get(u8 i) {
    return &gCars[i];
}

s32 Cars_GetCount(void) {
    return gCarCount;
}

s32 Car_IsPlayer(u8 i) {
    return gCars[i].flags & 1;
}

void Car_SetState(u8 i, s32 state) {
    Car *car = &gCars[i];

    if (car->state == 2) {
        Coll_RemoveById(car);
    }
    car->state = state;
    if (state == 2) {
        Coll_AddCar(car);
    }
}

void Car_StartCrash(Car *p, u8 id, u8 flip) {
    Vec3f v;
    Mtx3f t;
    Mtx3f a;
    Mtx3f b;
    Vec3f w;
    Mtx3f *r;
    Mtx3f *in;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 one;
    s32 (**rnd)(s32);

    if (p->crashed == 0) {
        one = 1;
        p->crashed = one;
        if (flip) {
            p->vel.x = 0.0f;
            p->vel.y = 0.0f;
            p->vel.z = 0.0f;
            p->angVel.x = -p->angVel.x;
            p->angVel.y = -p->angVel.y;
            p->angVel.z = -p->angVel.z;
        }
        p->vel.x *= 0.5f;
        p->vel.y *= 0.5f;
        p->vel.z *= 0.5f;
        v = p->vel;
        if (p->flags & 1) {
            Debris_SpawnFromCar(p);
        }
        rnd = &svcRandRange;
        p->vel.z += ((*rnd)(10) + 10) * 17.6f;
        p->impulse.x = p->vel.x * p->scale;
        p->impulse.y = p->vel.y * p->scale;
        p->impulse.z = p->vel.z * p->scale;
        dx = (*rnd)(24) - 12;
        dy = (*rnd)(24) - 12;
        dz = (*rnd)(24) - 12;
        p->angVel.x += dx;
        p->angVel.y += dy;
        p->angVel.z += dz;
        r = &p->rot;
        in = &p->inertia;
        t.m[0][0] = r->m[0][0];
        t.m[0][1] = r->m[1][0];
        t.m[0][2] = r->m[2][0];
        t.m[1][0] = r->m[0][1];
        t.m[1][1] = r->m[1][1];
        t.m[1][2] = r->m[2][1];
        t.m[2][0] = r->m[0][2];
        t.m[2][1] = r->m[1][2];
        t.m[2][2] = r->m[2][2];
        a.m[0][0] = r->m[0][0] * in->m[0][0] + r->m[0][1] * in->m[1][0] + r->m[0][2] * in->m[2][0];
        a.m[0][1] = r->m[0][0] * in->m[0][1] + r->m[0][1] * in->m[1][1] + r->m[0][2] * in->m[2][1];
        a.m[0][2] = r->m[0][0] * in->m[0][2] + r->m[0][1] * in->m[1][2] + r->m[0][2] * in->m[2][2];
        a.m[1][0] = r->m[1][0] * in->m[0][0] + r->m[1][1] * in->m[1][0] + r->m[1][2] * in->m[2][0];
        a.m[1][1] = r->m[1][0] * in->m[0][1] + r->m[1][1] * in->m[1][1] + r->m[1][2] * in->m[2][1];
        a.m[1][2] = r->m[1][0] * in->m[0][2] + r->m[1][1] * in->m[1][2] + r->m[1][2] * in->m[2][2];
        a.m[2][0] = r->m[2][0] * in->m[0][0] + r->m[2][1] * in->m[1][0] + r->m[2][2] * in->m[2][0];
        a.m[2][1] = r->m[2][0] * in->m[0][1] + r->m[2][1] * in->m[1][1] + r->m[2][2] * in->m[2][1];
        a.m[2][2] = r->m[2][0] * in->m[0][2] + r->m[2][1] * in->m[1][2] + r->m[2][2] * in->m[2][2];
        b.m[0][0] = a.m[0][0] * t.m[0][0] + a.m[0][1] * t.m[1][0] + a.m[0][2] * t.m[2][0];
        b.m[0][1] = a.m[0][0] * t.m[0][1] + a.m[0][1] * t.m[1][1] + a.m[0][2] * t.m[2][1];
        b.m[0][2] = a.m[0][0] * t.m[0][2] + a.m[0][1] * t.m[1][2] + a.m[0][2] * t.m[2][2];
        b.m[1][0] = a.m[1][0] * t.m[0][0] + a.m[1][1] * t.m[1][0] + a.m[1][2] * t.m[2][0];
        b.m[1][1] = a.m[1][0] * t.m[0][1] + a.m[1][1] * t.m[1][1] + a.m[1][2] * t.m[2][1];
        b.m[1][2] = a.m[1][0] * t.m[0][2] + a.m[1][1] * t.m[1][2] + a.m[1][2] * t.m[2][2];
        b.m[2][0] = a.m[2][0] * t.m[0][0] + a.m[2][1] * t.m[1][0] + a.m[2][2] * t.m[2][0];
        b.m[2][1] = a.m[2][0] * t.m[0][1] + a.m[2][1] * t.m[1][1] + a.m[2][2] * t.m[2][1];
        b.m[2][2] = a.m[2][0] * t.m[0][2] + a.m[2][1] * t.m[1][2] + a.m[2][2] * t.m[2][2];
        w.x = b.m[0][0] * p->angVel.x + b.m[0][1] * p->angVel.y + b.m[0][2] * p->angVel.z;
        w.y = b.m[1][0] * p->angVel.x + b.m[1][1] * p->angVel.y + b.m[1][2] * p->angVel.z;
        w.z = b.m[2][0] * p->angVel.x + b.m[2][1] * p->angVel.y + b.m[2][2] * p->angVel.z;
        p->angMom = w;
        p->flags2 &= ~2;
        svcModelWreck(p->id, id, v);
        if (p->flags & 1) {
            if ((*rnd)(2) != 0) {
                p->crashAnnounce = one;
            }
            RaceCam_Shake(p->id);
            sysInputRumble(p->id, gTuning[TUNING_RUMBLE_CRASH]);
            audSfxPlay(0x1D, 1, 1.0f, 1.0f);
        }
        audCarSndSetLoopCVolume(p->id, 1.0f);
        audCarSndPlayLoopC(p->id, 0x1D, 1);
    }
}

static inline void push_954(Car *c, Vec3f *at, Vec3f *f, Vec3f *a) {
    Vec3f tq;

    a->x = at->x - c->pos.x;
    a->y = at->y - c->pos.y;
    a->z = at->z - c->pos.z;
    tq.x = a->y * f->z - f->y * a->z;
    tq.y = f->x * a->z - a->x * f->z;
    tq.z = a->x * f->y - f->x * a->y;
    c->torque.x = tq.x + c->torque.x;
    c->torque.y = tq.y + c->torque.y;
    c->torque.z = tq.z + c->torque.z;
    c->force.x = c->force.x + f->x;
    c->force.y = c->force.y + f->y;
    c->force.z = c->force.z + f->z;
}

void Car_SelfRight(Car *c) {
    Vec3f axis;
    Vec3f pos;
    Vec3f pt;
    Vec3f fl;
    Vec3f F;
    Vec3f tmp;
    f32 d;
    f32 f;
    s32 (**rnd)(s32);

    c->airCtrlReady = 0;
    pos.x = c->pos.x + c->centerOffset.x;
    pos.y = c->pos.y + c->centerOffset.y;
    pos.z = c->pos.z + c->centerOffset.z;
    axis.x = c->rot.m[0][0];
    axis.y = c->rot.m[1][0];
    axis.z = c->rot.m[2][0];
    d = axis.x * c->planeN.x + axis.y * c->planeN.y + axis.z * c->planeN.z;
    if ((d < 0.0f ? -d : d) > 0.7071f) {
        c->sideStuckTime += 10;
        if (c->sideStuckTime > gTuning[TUNING_SIDE_RIGHT_TIME]) {
            Vec3f tq;
            f = c->extent.x * c->extent.x + c->extent.z * c->extent.z;
            if (d > 0.0f) {
                f = -f;
            }
            fl.x = 0.0f;
            fl.y = 0.0f;
            fl.z = f;
            tmp.x = c->rot.m[0][0] * fl.x + c->rot.m[0][1] * fl.y + c->rot.m[0][2] * fl.z; tmp.y = c->rot.m[1][0] * fl.x + c->rot.m[1][1] * fl.y + c->rot.m[1][2] * fl.z; tmp.z = c->rot.m[2][0] * fl.x + c->rot.m[2][1] * fl.y + c->rot.m[2][2] * fl.z; F = tmp; axis.x *= c->scale; axis.y *= c->scale; axis.z *= c->scale; pt.x = pos.x + axis.x; pt.y = pos.y + axis.y; pt.z = pos.z + axis.z; tmp.x = pt.x - c->pos.x; tmp.y = pt.y - c->pos.y; tmp.z = pt.z - c->pos.z; tq.x = tmp.y * F.z - F.y * tmp.z; tq.y = F.x * tmp.z - tmp.x * F.z; tq.z = tmp.x * F.y - F.x * tmp.y; c->torque.x = tq.x + c->torque.x; c->torque.y = tq.y + c->torque.y; c->torque.z = tq.z + c->torque.z; c->force.x = c->force.x + F.x; c->force.y = c->force.y + F.y; c->force.z = c->force.z + F.z; axis.x = -axis.x; axis.y = -axis.y; axis.z = -axis.z; pt.x = pos.x + axis.x; pt.y = pos.y + axis.y; pt.z = pos.z + axis.z; F.x = -F.x; F.y = -F.y; F.z = -F.z; push_954(c, &pt, &F, &tmp);
        }
    } else {
        c->sideStuckTime = 0;
    }
    axis.x = c->rot.m[0][1];
    axis.y = c->rot.m[1][1];
    axis.z = c->rot.m[2][1];
    d = axis.x * c->planeN.x + axis.y * c->planeN.y + axis.z * c->planeN.z;
    if ((d < 0.0f ? -d : d) > 0.7071f) {
        c->pitchStuckTime += 10;
        if (c->pitchStuckTime > gTuning[TUNING_PITCH_RIGHT_TIME]) {
            f = c->extent.y * c->extent.y + c->extent.z * c->extent.z;
            if (d > 0.0f) {
                f = -f;
            }
            fl.x = 0.0f;
            fl.y = 0.0f;
            fl.z = f;
            tmp.x = c->rot.m[0][0] * fl.x + c->rot.m[0][1] * fl.y + c->rot.m[0][2] * fl.z; tmp.y = c->rot.m[1][0] * fl.x + c->rot.m[1][1] * fl.y + c->rot.m[1][2] * fl.z; tmp.z = c->rot.m[2][0] * fl.x + c->rot.m[2][1] * fl.y + c->rot.m[2][2] * fl.z; F = tmp; axis.x *= c->scale; axis.y *= c->scale; axis.z *= c->scale; pt.x = pos.x + axis.x; pt.y = pos.y + axis.y; pt.z = pos.z + axis.z; push_954(c, &pt, &F, &tmp); axis.x = -axis.x; axis.y = -axis.y; axis.z = -axis.z; pt.x = pos.x + axis.x; pt.y = pos.y + axis.y; pt.z = pos.z + axis.z; F.x = -F.x; F.y = -F.y; F.z = -F.z; push_954(c, &pt, &F, &tmp);
        }
    } else {
        c->pitchStuckTime = 0;
    }
    axis.x = c->rot.m[0][2];
    axis.y = c->rot.m[1][2];
    axis.z = c->rot.m[2][2];
    d = axis.x * c->planeN.x + axis.y * c->planeN.y + axis.z * c->planeN.z;
    if (-d > 0.7071f) {
        if (c->upsideDownTime == 0) {
            rnd = &svcRandRange;
            c->flipSelfRight = (u32)(*rnd)(100) > gTuning[TUNING_FLIP_CRASH_CHANCE];
            if (c->flipSelfRight) {
                c->flipRightDir = (*rnd)(2);
            }
        }
        c->upsideDownTime += 10;
        if (c->flipSelfRight) {
            if (c->upsideDownTime > gTuning[TUNING_FLIP_RIGHT_TIME]) {
                f = c->extent.x * c->extent.x + c->extent.z * c->extent.z;
                if (c->flipRightDir) {
                    f = -f;
                }
                fl.x = f;
                fl.y = 0.0f;
                fl.z = 0.0f;
                tmp.x = c->rot.m[0][0] * fl.x + c->rot.m[0][1] * fl.y + c->rot.m[0][2] * fl.z; tmp.y = c->rot.m[1][0] * fl.x + c->rot.m[1][1] * fl.y + c->rot.m[1][2] * fl.z; tmp.z = c->rot.m[2][0] * fl.x + c->rot.m[2][1] * fl.y + c->rot.m[2][2] * fl.z; F = tmp; axis.x *= c->scale; axis.y *= c->scale; axis.z *= c->scale; pt.x = pos.x + axis.x; pt.y = pos.y + axis.y; pt.z = pos.z + axis.z; push_954(c, &pt, &F, &tmp); axis.x = -axis.x; axis.y = -axis.y; axis.z = -axis.z; pt.x = pos.x + axis.x; pt.y = pos.y + axis.y; pt.z = pos.z + axis.z; F.x = -F.x; F.y = -F.y; F.z = -F.z; push_954(c, &pt, &F, &tmp);
            }
        } else if (c->upsideDownTime > gTuning[TUNING_FLIP_CRASH_DELAY] * 10) {
            Car_StartCrash(c, 0, 0);
        }
    } else {
        c->upsideDownTime = 0;
    }
}

extern void (*svcModelFlashOn)(u8);
/* Boost pad: launches the car toward compass direction dir (0-255) at speed mph (0 = 130 mph),
 * turning it to face that way when it is grounded and roughly facing it already. */
void Car_DirectionalBoost(Car *c, u32 mph, u32 dir) {
    f32 m[3][4];
    Vec3f fwd;
    f32 speed;
    f32 a;
    f32 s;
    f32 co;

    if (mph != 0) {
        speed = mph * 17.6f;
    } else {
        speed = 2288.0f;
    }
    if (c->speed < 35.2f) {
        return;
    }
    dir = dir * 360 / 256; /* to degrees */
    a = dir * 3.14159f / 180.0f;
    s = sinf(a);
    co = cosf(a);
    m[0][0] = s;
    m[0][1] = -co;
    m[0][2] = 0.0f;
    m[1][0] = co;
    m[1][1] = s;
    m[1][2] = 0.0f;
    m[2][0] = 0.0f;
    m[2][1] = 0.0f;
    m[2][2] = 1.0f;
    if (c->vel.x * m[1][0] + c->vel.y * m[1][1] + c->vel.z * m[1][2] < 0.0f) {
        return;
    }
    fwd.x = c->rot.m[0][1];
    fwd.y = c->rot.m[1][1];
    fwd.z = c->rot.m[2][1];
    if (c->wheelsOnGround == c->nPoints && fwd.x * m[1][0] + fwd.y * m[1][1] + fwd.z * m[1][2] > 0.0f) {
        c->rot.m[0][0] = m[0][0];
        c->rot.m[1][0] = m[0][1];
        c->rot.m[2][0] = m[0][2];
        c->rot.m[0][1] = m[1][0];
        c->rot.m[1][1] = m[1][1];
        c->rot.m[2][1] = m[1][2];
        c->rot.m[0][2] = m[2][0];
        c->rot.m[1][2] = m[2][1];
        c->rot.m[2][2] = m[2][2];
    }
    c->impulse.x = m[1][0] * (speed * c->scale);
    c->impulse.y = m[1][1] * (speed * c->scale);
    c->impulse.z = m[1][2] * (speed * c->scale);
    if (c->flags & 1) {
        audSfxPlay(0x2D, 1, 1.0f, 1.0f);
    }
    svcModelFlashOn(c->id);
    c->boosted = 1;
    c->boostSpeed = speed;
    c->speed = speed;
}

extern void (*svcModelFlashOn)(u8);
/* Fires a turbo: needs two wheels on the ground and some speed; sets the impulse to 2288 along the velocity. */
u8 Car_UseTurbo(u8 *arg) {
    Car *c = (Car *)arg;
    Vec3f v;

    if (c->wheelsOnGround < 2) {
        return 0;
    }
    if (c->crashed != 0) {
        return 0;
    }
    if (c->speed < 35.2f) {
        return 0;
    }
    if (c->respawnTimer != 0 && c->speed < 176.0f) {
        return 0;
    }
    v = c->vel;
    if ((v.x > 0.0f || v.x < 0.0f) && (v.y > 0.0f || v.y < 0.0f) && (v.z > 0.0f || v.z < 0.0f)) {
        VEC3_NORMALIZE(v);
        VEC3_SCALE(v, v, 2288.0f);
        c->impulse.x = v.x * c->scale;
        c->impulse.y = v.y * c->scale;
        c->impulse.z = v.z * c->scale;
        if (c->flags & 1) {
            audSfxPlay(1, 1, 1.0f, 1.0f);
        }
        svcModelFlashOn(c->id);
        c->boosted = 1;
        c->boostSpeed = 2288.0f;
        c->speed = 2288.0f;
        return 1;
    }
    return 0;
}

extern void (*svcModelFlashOn)(u8);
/* Scales the impulse so that the speed becomes 2288 and marks the car (once) as boosted. */
void Car_Boost(Car *c) {
    if (2288.0f - c->speed < 88.0f || c->speed < 35.2f) {
        return;
    }
    c->impulse.x *= 2288.0f / c->speed;
    c->impulse.y *= 2288.0f / c->speed;
    c->impulse.z *= 2288.0f / c->speed;
    if (c->boosted == 0) {
        if (c->flags & 1) {
            audSfxPlay(1, 1, 1.0f, 1.0f);
        }
        svcModelFlashOn(c->id);
        c->boosted = 1;
        c->boostSpeed = 2288.0f;
        c->speed = 2288.0f;
    }
}

typedef struct { Vec3f n; f32 d; } ShadowPlane;
typedef struct { void (*a)(u8, f32); void (*b)(u8, u8, ShadowPlane *); void (*c)(u8, s32); } T_B00;
extern void (*svcModelSetTransform)(u8, Vec3f *, void *);
extern void (*svcModelSetWheel)(u8, u8, f32, f32, f32, s32, s32, s32, Vec3f *, Vec3f *);
extern T_B00 svcModelSetEngineShake;
u32 RaceView_GetPlayerCount(void);
void RaceCam_Get(u8, Vec3f *, Vec3f *, Vec3f *, Vec3f *, s32 *, u8 *, u8 *);
static inline f32 maxf_B00(f32 a, f32 b) { return a > b ? a : b; }
void Cars_CollideObstacles(u32 dt) {
    Vec3f d;
    Vec3f o;
    Vec3f v1;
    Vec3f v2;
    Vec3f v3;
    u8 near[8];
    ShadowPlane pl;
    s32 s90;
    u8 s94;
    u8 j;
    u8 cnt;
    u8 i;
    Car *c;
    CarPoint *wh;
    s32 hit;
    f32 h;
    f32 r;
    f32 f;
    CarEngine *rr;

    cnt = gCarCount;
    for (i = 0; i < cnt; i++) {
        near[i] = 0;
    }
    for (i = 0; i < RaceView_GetPlayerCount(); i++) {
        RaceCam_Get(i, &o, &v1, &v2, &v3, &s90, &s94, &j);
        for (j = 0; j < cnt; j++) {
            if (near[j] == 0) {
                c = &gCars[j];
                d.x = c->pos.x + c->centerOffset.x;
                d.y = c->pos.y + c->centerOffset.y;
                d.z = c->pos.z + c->centerOffset.z;
                d.x -= o.x;
                d.y -= o.y;
                d.z -= o.z;
                f = ((((((d.x) < 0.0f ? -(d.x) : (d.x))) > ( ((d.y) < 0.0f ? -(d.y) : (d.y))) ? (((d.x) < 0.0f ? -(d.x) : (d.x))) : ( ((d.y) < 0.0f ? -(d.y) : (d.y))))) > ( ((d.z) < 0.0f ? -(d.z) : (d.z))) ? (((((d.x) < 0.0f ? -(d.x) : (d.x))) > ( ((d.y) < 0.0f ? -(d.y) : (d.y))) ? (((d.x) < 0.0f ? -(d.x) : (d.x))) : ( ((d.y) < 0.0f ? -(d.y) : (d.y))))) : ( ((d.z) < 0.0f ? -(d.z) : (d.z))));
                near[j] = f < 2400.0f;
            }
        }
    }
    for (i = 0; i < cnt; i++) {
        Vec3f w;

        c = &gCars[i];
        o.x = c->pos.x + c->centerOffset.x;
        o.y = c->pos.y + c->centerOffset.y;
        o.z = c->pos.z + c->centerOffset.z;
        w.x = c->rot.m[0][0] * c->center.x + c->rot.m[0][1] * c->center.y + c->rot.m[0][2] * c->center.z;
        w.y = c->rot.m[1][0] * c->center.x + c->rot.m[1][1] * c->center.y + c->rot.m[1][2] * c->center.z;
        w.z = c->rot.m[2][0] * c->center.x + c->rot.m[2][1] * c->center.y + c->rot.m[2][2] * c->center.z;
        d = w;
        d.x = o.x - d.x;
        d.y = o.y - d.y;
        d.z = o.z - d.z;
        svcModelSetTransform(i, &d, (u8 *)&c->rot.m[0][0]);
        rr = &c->engine;
        if (near[i]) {
            for (j = 0, wh = c->points; j < c->nPoints; j++, wh++) {
                d.x = wh->dir.y * wh->n.z - wh->n.y * wh->dir.z;
                d.y = wh->n.x * wh->dir.z - wh->dir.x * wh->n.z;
                d.z = wh->dir.x * wh->n.y - wh->n.x * wh->dir.y;
                hit = 0;
                if (wh->skidding && wh->contact && c->justRespawned == 0) {
                    d.x *= wh->w;
                    d.y *= wh->w;
                    d.z *= wh->w;
                    if (j == 0 || j == 2 || j == 4) {
                        d.x = wh->pt.x + d.x;
                        d.y = wh->pt.y + d.y;
                        d.z = wh->pt.z + d.z;
                    } else {
                        d.x = wh->pt.x - d.x;
                        d.y = wh->pt.y - d.y;
                        d.z = wh->pt.z - d.z;
                    }
                    hit = 1;
                }
                h = 0.0f;
                if (wh->flags & 2) {
                    h = c->yaw;
                }
                if (j >= 2) {
                    h = -h;
                }
                r = wh->suspLen - ((wh->flags & 1) ? c->k[21] : c->k[15]);
                if (c->frozen == 0) {
                    wh->ang += wh->rate * ((f32) dt / 1000.0f);
                }
                while (wh->ang < -314.159f) {
                    wh->ang += 314.159f;
                }
                while (wh->ang > 314.159f) {
                    wh->ang -= 314.159f;
                }
                svcModelSetWheel(i, j, h, r, wh->ang, wh->contact, wh->surface, hit, &wh->pt, &d);
            }
        }
        f = 2.0f * ((rr->rpm - rr->minRpm) / (rr->maxRpm - rr->minRpm)) - 1.0f;
        f = maxf_B00(f, 0.0f);
        if (c->crashed != 0) {
            f = 0.0f;
        }
        svcModelSetEngineShake.a(i, f);
        if (c->hasGroundPlane != 0) {
            pl.n = c->planeN;
            pl.d = c->planeDist - (pl.n.x * c->planePt.x + pl.n.y * c->planePt.y + pl.n.z * c->planePt.z);
        }
        svcModelSetEngineShake.b(i, c->hasGroundPlane, &pl);
        svcModelSetEngineShake.c(i, c->flags2);
        c->justRespawned = 0;
    }
}

/* Replay record of a car: flags, ground state and contact plane (normal x4096 and distance), first two
 * rotation rows (s8, x127) and position. */
typedef struct { u16 flags; u8 crashed; u8 onPlane; s16 n[3]; s16 d; s8 rot[6]; s16 pos[3]; } CarReplayRec;

/* Packs the cars into 24-byte records; returns the bytes written, 0 if out (size bytes) is too small. */
u32 Cars_SaveReplay(u8 *buf, u32 size) {
    CarReplayRec *out;
    u32 n;
    u32 i;
    Car *c;
    s32 v;
    f32 d;

    n = gCarCount * sizeof(CarReplayRec);
    if (size < n) {
        return 0;
    }
    out = (CarReplayRec *)buf;
    for (c = gCars, i = 0; i < (u32)gCarCount; out++, c++, i++) {
        out->flags = c->flags2;
        out->crashed = c->crashed;
        if ((out->onPlane = c->hasGroundPlane) != 0) {
            d = c->planeDist - (c->planeN.x * c->planePt.x + c->planeN.y * c->planePt.y + c->planeN.z * c->planePt.z);
            out->n[0] = c->planeN.x * 4096.0f;
            out->n[1] = c->planeN.y * 4096.0f;
            out->n[2] = c->planeN.z * 4096.0f;
            out->d = d;
        }
        v = c->rot.m[0][0] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        out->rot[0] = v;
        v = c->rot.m[0][1] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        out->rot[1] = v;
        v = c->rot.m[0][2] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        out->rot[2] = v;
        v = c->rot.m[1][0] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        out->rot[3] = v;
        v = c->rot.m[1][1] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        out->rot[4] = v;
        v = c->rot.m[1][2] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        out->rot[5] = v;
        out->pos[0] = c->pos.x;
        out->pos[1] = c->pos.y;
        out->pos[2] = c->pos.z;
    }
    return n;
}

extern void (*svcModelRepair)(u8);

/* Restores the cars from Cars_SaveReplay records: flags, wreck state, contact plane, rotation (third
 * row rebuilt as a cross product) and position; clears the motion state. */
void Cars_LoadReplay(u8 *buf) {
    Vec3f zero = { 0.0f, 0.0f, 0.0f };
    CarReplayRec *in;
    Car *c;
    u32 i;
    u32 j;

    in = (CarReplayRec *)buf;
    for (c = gCars, i = 0; i < (u32)gCarCount; in++, c++, i++) {
        c->flags2 = in->flags | 8;
        c->respawnTimer = 0;
        if (in->crashed != 0) {
            svcModelWreck(i, 2, zero);
        } else {
            svcModelRepair(i);
        }
        if ((c->hasGroundPlane = in->onPlane) != 0) {
            c->planeN.x = in->n[0] / 4096.0f;
            c->planeN.y = in->n[1] / 4096.0f;
            c->planeN.z = in->n[2] / 4096.0f;
            c->planeDist = in->d;
            c->planePt.x = 0.0f;
            c->planePt.y = 0.0f;
            c->planePt.z = 0.0f;
        }
        c->rot.m[0][0] = in->rot[0] / 127.0f;
        c->rot.m[0][1] = in->rot[1] / 127.0f;
        c->rot.m[0][2] = in->rot[2] / 127.0f;
        c->rot.m[1][0] = in->rot[3] / 127.0f;
        c->rot.m[1][1] = in->rot[4] / 127.0f;
        c->rot.m[1][2] = in->rot[5] / 127.0f;
        VEC3_CROSS(*(Vec3f *)c->rot.m[2], *(Vec3f *)c->rot.m[0], *(Vec3f *)c->rot.m[1]);
        c->pos.x = in->pos[0];
        c->pos.y = in->pos[1];
        c->pos.z = in->pos[2];
        c->yaw = 0.0f;
        c->frozen = 0;
        for (j = 0; j < c->nPoints; j++) {
            c->points[j].rate = 0.0f;
            c->points[j].suspLen = 0.0f;
        }
        svcModelFlashOff(i);
    }
}

/* Twists a stuck car around its vertical axis with a force couple. */
void Car_Unstick(u8 *arg) {
    Car *c = (Car *)arg;
    Vec3f axis;
    Vec3f pos;
    Vec3f pt;
    Vec3f fl;
    Vec3f F;
    Vec3f tmp;
    Vec3f tq;
    f32 f;

    pos.x = c->pos.x + c->centerOffset.x;
    pos.y = c->pos.y + c->centerOffset.y;
    pos.z = c->pos.z + c->centerOffset.z;
    axis.x = c->rot.m[0][1];
    axis.y = c->rot.m[1][1];
    axis.z = c->rot.m[2][1];
    f = (c->extent.x * c->extent.x + c->extent.y * c->extent.y) * c->yaw;
    fl.x = f;
    fl.y = 0.0f;
    fl.z = 0.0f;
    tmp.x = c->rot.m[0][0] * fl.x + c->rot.m[0][1] * fl.y + c->rot.m[0][2] * fl.z; tmp.y = c->rot.m[1][0] * fl.x + c->rot.m[1][1] * fl.y + c->rot.m[1][2] * fl.z; tmp.z = c->rot.m[2][0] * fl.x + c->rot.m[2][1] * fl.y + c->rot.m[2][2] * fl.z; F = tmp;
    axis.x *= c->scale; axis.y *= c->scale; axis.z *= c->scale; pt.x = pos.x + axis.x; pt.y = pos.y + axis.y; pt.z = pos.z + axis.z; tmp.x = pt.x - c->pos.x; tmp.y = pt.y - c->pos.y; tmp.z = pt.z - c->pos.z; tq.x = tmp.y * F.z - F.y * tmp.z; tq.y = F.x * tmp.z - tmp.x * F.z; tq.z = tmp.x * F.y - F.x * tmp.y; c->torque.x = tq.x + c->torque.x; c->torque.y = tq.y + c->torque.y; c->torque.z = tq.z + c->torque.z; c->force.x = c->force.x + F.x; c->force.y = c->force.y + F.y; c->force.z = c->force.z + F.z; axis.x = -axis.x; axis.y = -axis.y; axis.z = -axis.z; pt.x = pos.x + axis.x; pt.y = pos.y + axis.y; pt.z = pos.z + axis.z; F.x = -F.x; F.y = -F.y; F.z = -F.z; push_954(c, &pt, &F, &tmp);
}

s32 Rumble_Init(void) {
    memset(gImpactCooldown, 0, 8);
    return 1;
}


s32 Rumble_Shutdown(void) {
    return 1;
}

s32 Race_PollPauseButton(void) {
    u8 a;
    u8 b;
    u8 i;
    s32 n;
    Car *e;
    void (**p)(s32);

    n = 0;
    for (i = 0; i < 2; i++) {
        if (gImpactCooldown[i] != 0) {
            gImpactCooldown[i]--;
        }
    }
    for (i = 0; i < 2; i++) {
        e = Car_Get(i);
        if (e != NULL && (e->flags & 1)) {
            if (Race_GetPhase() == 1) {
                Car_GetSpeedAndGrip(i, &a, &b);
                sysInputHasRumble(i, a, b);
            }
            n++;
        }
    }
    p = &sysInputUpdate;
    (*p)(0);
    (*p)(1);
    if (n == 2) {
        if ((u8) sysInputGetControl(0, 0xD)) {
            return 1;
        }
        if ((u8) sysInputGetControl(1, 0xD)) {
            return 2;
        }
    } else if (n == 1) {
        if ((u8) sysInputGetControl(0, 0xD)) {
            return 1;
        }
    }
    return 0;
}

/* On a hard hit against n, sends the impact strength (0..255) once every 20 frames. */
void Car_ReportImpact(Contact *e) {
    Car *c = e->o->owner;
    f32 d;
    s32 v;

    if (gImpactCooldown[c->id] == 0) {
        d = -(c->vel.x * e->n.x + c->vel.y * e->n.y + c->vel.z * e->n.z);
        if (d > 352.0f) {
            v = d / 2304.0f * 255.0f;
            if (v < 0) {
                v = 0;
            }
            if (v > 255) {
                v = 255;
            }
            sysInputRumble(c->id, v);
            gImpactCooldown[c->id] = 20;
        }
    }
}

f32 sqrtf(f32);
/* Rumble for a car-vs-object contact: fixed strengths against flagged objects (2/4), otherwise
   scaled by the relative speed, at most once every 20 frames. */
void Car_ReportPairImpact(Collider **pair, u8 side) {
    Collider *a;
    Collider *b;
    Car *car;
    Vec3f d;
    f32 dist;
    f32 f;
    s32 v;

    a = side == 0 ? pair[0] : pair[1];
    b = side == 0 ? pair[1] : pair[0];
    car = a->owner;
    if (b->flags & 6) {
        if (b->flags & 2) {
            v = gTuning[TUNING_RUMBLE_SMASH];
        } else {
            v = gTuning[TUNING_RUMBLE_HAZARD];
        }
        sysInputRumble(car->id, v);
        return;
    }
    if (gImpactCooldown[car->id] == 0) {
        if (b->body != NULL) {
            d.x = car->vel.x - b->body->vel.x;
            d.y = car->vel.y - b->body->vel.y;
            d.z = car->vel.z - b->body->vel.z;
        } else {
            d = car->vel;
        }
        dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        if (dist > 352.0f) {
            f = dist / 2304.0f;
            f = (f < 1.0f) ? f : 1.0f;
            f *= 255.0f;
            v = f;
            if (v < 0) {
                v = 0;
            }
            if (v > 255) {
                v = 255;
            }
            sysInputRumble(car->id, v);
            gImpactCooldown[car->id] = 20;
        }
    }
}
