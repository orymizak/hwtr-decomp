#include "common.h"
#include "car.h"
#include "physics.h"
#include "race.h"
#include "ai.h"

u8 Bld_InitRacer(AiPath *path, u8 grid);
u8 Bld_StepRacer(AiPath *path, f32 dt, u8 hasGround, Vec4f groundPlane);
u32 Bld_GetLapLength(void);
u32 RaceClock_Get(void);
u32 Cars_GetCount(void);
void Mtx3_Orthonormalize(void *);
void Car_StartCrash(Car *car, u8 id, u8 flip);
f32 cosf(f32);
f32 sinf(f32);
s32 strcmp(const char *, const char *);
extern s32 (*svcRandRange)(s32);

extern const char sAiTurboCupName[]; /* "tcup" */

/* Per-car AI driver state (0x2A8 bytes, 6 slots in gAi). */
typedef struct {
    /* 0x000 */ u8 id;
    /* 0x001 */ u8 pad001[3];
    /* 0x004 */ Car *car;
    /* 0x008 */ AiPath path;
    /* 0x090 */ u8 active;
    /* 0x091 */ u8 pad091[3];
    /* 0x094 */ Vec3f pos;
    /* 0x0A0 */ Vec3f prevPos;
    /* 0x0AC */ Vec3f centerPos;
    /* 0x0B8 */ Vec3f prevCenterPos;
    /* 0x0C4 */ f32 rot[3][3];
    /* 0x0E8 */ Vec3f upHist[10];
    /* 0x160 */ u32 upHistIdx;
    /* 0x164 */ Vec3f fwdHist[10];
    /* 0x1DC */ u32 fwdHistIdx;
    /* 0x1E0 */ Vec3f upSmooth;
    /* 0x1EC */ Vec3f fwdSmooth;
    /* 0x1F8 */ f32 latPos;
    /* 0x1FC */ f32 latTarget;
    /* 0x200 */ f32 latVel;
    /* 0x204 */ f32 latAcc;
    /* 0x208 */ u8 hitBraking;
    /* 0x209 */ u8 pad209[3];
    /* 0x20C */ f32 baseSpeedPct;
    /* 0x210 */ f32 stepDist;
    /* 0x214 */ f32 rampScale;
    /* 0x218 */ f32 raceDist;
    /* 0x21C */ Vec3f impVel;
    /* 0x228 */ Vec3f impForce;
    /* 0x234 */ Vec3f angVel;
    /* 0x240 */ Vec3f angTorque;
    /* 0x24C */ s32 hitState;
    /* 0x250 */ f32 throttle;
    /* 0x254 */ f32 steer;
    /* 0x258 */ f32 minRubber;
    /* 0x25C */ f32 maxRubber;
    /* 0x260 */ f32 curRubber;
    /* 0x264 */ u32 rubberTime;
    /* 0x268 */ f32 rollTarget;
    /* 0x26C */ f32 rollCur;
    /* 0x270 */ s32 rollDir;
    /* 0x274 */ u16 stuntFlags;
    /* 0x276 */ u8 pad276[2];
    /* 0x278 */ f32 stuntDur;
    /* 0x27C */ f32 stuntRot[3][3];
    /* 0x2A0 */ u32 crashChance;
    /* 0x2A4 */ u8 hasJumped;
    /* 0x2A5 */ u8 finishSpinPending;
    /* 0x2A6 */ u8 pad2A6[2];
} AiSlot; /* size = 0x2A8 */

extern AiSlot gAi[];
extern f32 gAiLapLength;
extern s32 gAiLapCount;
extern f32 gAiBaseSpeedScale;
extern f32 gAiRubberMin;
extern f32 gAiRubberMax;
extern f32 gAiRubberLead;
extern f32 gAiDifficulty;
extern f32 gAiRubberMargin;
extern f32 gAiLastLapBias;
extern u8 gAiRaceLaps;
extern u8 gAiPhysicsCarCount;
extern Car *gAiPhysicsCar0;
extern Car *gAiPhysicsCar1;
extern u8 gAiIsTurboCup;
extern u32 gAiRandSeed;

#define FABS_(x) ((x) < 0.0f ? -(x) : (x))

static inline u32 Ai_Rand(u32 n) {
    gAiRandSeed = gAiRandSeed * 0x19660D + 0x3C6EF35F;
    return gAiRandSeed % n;
}

static inline f32 Ai_Lerp(f32 t, f32 lo, f32 hi) {
    return t * (hi - lo) + lo;
}

void Ai_Step(u32 dtMs) {
    Vec3f vtmp;
    Vec3f angAcc[6];
    f32 tmpM[6][3][3];
    f32 invM[6][3][3];
    f32 skewRes[3][3];
    f32 skewM[3][3];
    Vec3f t1, t2, t3, t4, t5;
    f32 res4[3][4];
    s32 cand[2];
    s32 weight[2];
    f32 rollM[3][4];
    Vec3f diff, proj;
    s32 i, j, k;
    f32 s;
    Car *car;
    AiSlot *ai;
    s32 numFree = 0;
    s32 totalWeight = 0;
    f32 dt = (f32)dtMs / 1000.0f;

    /* Hand finished AI cars off to physics with a random finish-line spin. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (ai->finishSpinPending != 0 && car->finished != 0) {
            f32 spin = (f32)(Ai_Rand(5) - 4);
            ai->finishSpinPending = 0;
            car->impulse.x = ai->pos.x - ai->prevPos.x;
            car->impulse.y = ai->pos.y - ai->prevPos.y;
            car->impulse.z = ai->pos.z - ai->prevPos.z;
            car->impulse.x *= car->scale / dt;
            car->impulse.y *= car->scale / dt;
            car->impulse.z *= car->scale / dt;
            car->angMom.x = car->groundNormal.x * (spin * car->scale);
            car->angMom.y = car->groundNormal.y * (spin * car->scale);
            car->angMom.z = car->groundNormal.z * (spin * car->scale);
        }
    }

    /* Advance speed/step distance along the .BLD path. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            ai->prevPos = ai->pos;
            ai->prevCenterPos = ai->centerPos;
            ai->throttle *= 0.99f;
            ai->steer *= 0.99f;
            ai->stepDist = (f32)dtMs * ((ai->baseSpeedPct + 100.0f) / 100.0f);
            ai->stepDist *= ai->curRubber;
            ai->stepDist *= ((ai->throttle + 100.0f) / 100.0f);
            if (ai->rampScale < 1.0f) {
                ai->rampScale += 0.05f;
                ai->stepDist *= ai->rampScale;
            }
            if (ai->stepDist < 5.0f) {
                ai->stepDist = 5.0f;
            }
        }
    }

    /* Step along the .BLD spline, picking a weighted branch at track forks. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            f32 h;
            while (!Bld_StepRacer(&ai->path, ai->stepDist, car->hasGroundNormal, *(Vec4f *)&car->groundNormal)) {
                for (j = 0; j < 2; j++) {
                    weight[j] = 0;
                    cand[j] = 0;
                }
                for (j = 0; j < ai->path.branchCount; j++) {
                    if ((u16)ai->path.branchFlags[j] != 0) {
                        cand[j] = 2;
                    } else {
                        cand[j] = 1;
                        numFree++;
                    }
                }
                if (numFree != 0) {
                    for (j = 0; j < 2; j++) {
                        if (cand[j] == 2 && (car->w540 & (u16)ai->path.branchFlags[j]) == 0) {
                            cand[j] = 0;
                        }
                    }
                    for (j = 0; j < 2; j++) {
                        if (cand[j] != 0) {
                            if (ai->latPos > 0.0f && (ai->path.branchFlags[j] & 0x20000000) != 0) {
                                weight[j] += 20;
                            } else if (ai->latPos < 0.0f && (ai->path.branchFlags[j] & 0x40000000) != 0) {
                                weight[j] += 20;
                            }
                        }
                        if (cand[j] == 2) {
                            s32 best = 0;
                            for (k = 0; k < 16; k++) {
                                if ((car->w540 & (1 << k) & ai->path.branchFlags[j]) != 0) {
                                    if (ai->path.branchWeights[j][k] > best) {
                                        best = ai->path.branchWeights[j][k];
                                    }
                                }
                            }
                            weight[j] += best;
                        }
                    }
                    for (j = 0; j < 2; j++) {
                        totalWeight += weight[j];
                    }
                    {
                        s32 cap = 255;
                        s32 rem;
                        if (totalWeight <= 255) {
                            cap = totalWeight;
                        }
                        totalWeight = cap;
                        rem = 255 - totalWeight;
                        for (j = 0; j < 2; j++) {
                            if (cand[j] == 1) {
                                weight[j] += rem / numFree;
                            }
                        }
                    }
                    ai->path.branchSel = 0;
                    {
                        s32 r = Ai_Rand(255);
                        for (j = 0; j < 2; j++) {
                            if (r < weight[j]) {
                                ai->path.branchSel = j;
                                break;
                            }
                            r -= weight[j];
                        }
                    }
                }
            }
            vtmp.x = ai->rot[0][2];
            vtmp.y = ai->rot[1][2];
            vtmp.z = ai->rot[2][2];
            h = (car->k[15] > car->k[21]) ? car->k[15] : car->k[21];
            vtmp.x = vtmp.x * (car->center.z + h - 36.0f);
            vtmp.y = vtmp.y * (car->center.z + h - 36.0f);
            vtmp.z = vtmp.z * (car->center.z + h - 36.0f);
            ai->centerPos.x = ai->path.pos.x + vtmp.x;
            ai->centerPos.y = ai->path.pos.y + vtmp.y;
            ai->centerPos.z = ai->path.pos.z + vtmp.z;
        }
    }

    /* Lateral lane-wandering and collision-steer recovery. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0 && (ai->path.flags & 2) == 0) {
            f32 tgt;
            switch (ai->hitState) {
            case 2:
                if (FABS_(ai->steer) < 1.0f) {
                    ai->steer = 0.0f;
                    ai->hitState = 0;
                }
                if (ai->hitBraking != 0) {
                    ai->hitBraking = 0;
                    ai->latTarget = -ai->latTarget;
                }
                break;
            case 0:
                if (FABS_(ai->latPos - ai->latTarget) < 1.0f) {
                    ai->latTarget = (s32)Ai_Rand(201) - 100;
                    if (FABS_(ai->latPos) < (f32)gTuning[TUNING_AI_CENTER_DEADZONE]) {
                        if (ai->latPos < 0.0f) {
                            ai->latPos = -(f32)gTuning[TUNING_AI_CENTER_DEADZONE];
                        } else {
                            ai->latPos = (f32)gTuning[TUNING_AI_CENTER_DEADZONE];
                        }
                    }
                }
                break;
            }
            tgt = ai->latTarget + ai->steer;
            tgt = (tgt < ai->path.rightWidth - (f32)gTuning[TUNING_AI_WALL_MARGIN]) ? tgt : (ai->path.rightWidth - (f32)gTuning[TUNING_AI_WALL_MARGIN]);
            tgt = (tgt > -ai->path.leftWidth + (f32)gTuning[TUNING_AI_WALL_MARGIN]) ? tgt : (-ai->path.leftWidth + (f32)gTuning[TUNING_AI_WALL_MARGIN]);
            ai->latAcc = tgt - (ai->latPos + ai->latVel);
            ai->latAcc = (ai->latAcc < 200.0f) ? ai->latAcc : 200.0f;
            ai->latAcc = (ai->latAcc > -200.0f) ? ai->latAcc : -200.0f;
            ai->latVel += dt * ai->latAcc;
            ai->latVel = (ai->latVel < 40.0f) ? ai->latVel : 40.0f;
            ai->latVel = (ai->latVel > -40.0f) ? ai->latVel : -40.0f;
            ai->latPos += dt * ai->latVel;
        }
    }

    /* Offset world position laterally and integrate collision knockback. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            t4.x = ai->rot[0][0];
            t4.y = ai->rot[1][0];
            t4.z = ai->rot[2][0];
            ai->latPos = (ai->path.rightWidth < ai->latPos) ? ai->path.rightWidth : ai->latPos;
            ai->latPos = (ai->latPos < -ai->path.leftWidth) ? -ai->path.leftWidth : ai->latPos;
            t4.x = t4.x * ai->latPos;
            t4.y = t4.y * ai->latPos;
            t4.z = t4.z * ai->latPos;
            ai->pos.x = ai->centerPos.x + t4.x;
            ai->pos.y = ai->centerPos.y + t4.y;
            ai->pos.z = ai->centerPos.z + t4.z;

            t5.x = ai->impForce.x * (dt / car->k[0]);
            t5.y = ai->impForce.y * (dt / car->k[0]);
            t5.z = ai->impForce.z * (dt / car->k[0]);
            ai->impVel.x += t5.x;
            ai->impVel.y += t5.y;
            ai->impVel.z += t5.z;
            ai->impVel.x *= 0.95f;
            ai->impVel.y *= 0.95f;
            ai->impVel.z *= 0.95f;
            ai->impForce.x *= 0.95f;
            ai->impForce.y *= 0.95f;
            ai->impForce.z *= 0.95f;
            ai->pos.x += ai->impVel.x;
            ai->pos.y += ai->impVel.y;
            ai->pos.z += ai->impVel.z;
        }
    }

    /* Project position onto the ground plane and clamp inside the track widths. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0 &&
            (ai->stuntFlags & 2) == 0 && (ai->path.flags & 2) == 0) {
            f32 inv, d;
            diff.x = ai->pos.x - ai->centerPos.x;
            diff.y = ai->pos.y - ai->centerPos.y;
            diff.z = ai->pos.z - ai->centerPos.z;
            proj.x = car->groundNormal.x * (car->groundNormal.x * diff.x + car->groundNormal.y * diff.y + car->groundNormal.z * diff.z);
            proj.y = car->groundNormal.y * (car->groundNormal.x * diff.x + car->groundNormal.y * diff.y + car->groundNormal.z * diff.z);
            proj.z = car->groundNormal.z * (car->groundNormal.x * diff.x + car->groundNormal.y * diff.y + car->groundNormal.z * diff.z);
            proj.x = diff.x - proj.x;
            proj.y = diff.y - proj.y;
            proj.z = diff.z - proj.z;
            t2.x = ai->prevCenterPos.x - ai->centerPos.x;
            t2.y = ai->prevCenterPos.y - ai->centerPos.y;
            t2.z = ai->prevCenterPos.z - ai->centerPos.z;
            t4.x = t2.y * car->groundNormal.z - car->groundNormal.y * t2.z;
            t4.y = car->groundNormal.x * t2.z - t2.x * car->groundNormal.z;
            t4.z = t2.x * car->groundNormal.y - car->groundNormal.x * t2.y;
            inv = 1.0f / sqrtf(t4.x * t4.x + t4.y * t4.y + t4.z * t4.z);
            t4.x *= inv;
            t4.y *= inv;
            t4.z *= inv;
            d = t4.x * proj.x + t4.y * proj.y + t4.z * proj.z;
            if (d < -ai->path.leftWidth) {
                proj.x *= -ai->path.leftWidth / d;
                proj.y *= -ai->path.leftWidth / d;
                proj.z *= -ai->path.leftWidth / d;
            } else if (d > ai->path.rightWidth) {
                proj.x *= ai->path.rightWidth / d;
                proj.y *= ai->path.rightWidth / d;
                proj.z *= ai->path.rightWidth / d;
            }
            ai->pos.x = ai->centerPos.x + proj.x;
            ai->pos.y = ai->centerPos.y + proj.y;
            ai->pos.z = ai->centerPos.z + proj.z;
        }
    }

    /* Update world-space inverse inertia tensor (R * I_body^-1 * R^T) and angular knockback. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            f32 (*ib)[3] = (f32 (*)[3])car->pad050;
            invM[i][0][0] = car->rot.m[0][0]; invM[i][0][1] = car->rot.m[1][0]; invM[i][0][2] = car->rot.m[2][0];
            invM[i][1][0] = car->rot.m[0][1]; invM[i][1][1] = car->rot.m[1][1]; invM[i][1][2] = car->rot.m[2][1];
            invM[i][2][0] = car->rot.m[0][2]; invM[i][2][1] = car->rot.m[1][2]; invM[i][2][2] = car->rot.m[2][2];
            tmpM[i][0][0] = car->rot.m[0][0] * ib[0][0] + car->rot.m[0][1] * ib[1][0] + car->rot.m[0][2] * ib[2][0];
            tmpM[i][0][1] = car->rot.m[0][0] * ib[0][1] + car->rot.m[0][1] * ib[1][1] + car->rot.m[0][2] * ib[2][1];
            tmpM[i][0][2] = car->rot.m[0][0] * ib[0][2] + car->rot.m[0][1] * ib[1][2] + car->rot.m[0][2] * ib[2][2];
            tmpM[i][1][0] = car->rot.m[1][0] * ib[0][0] + car->rot.m[1][1] * ib[1][0] + car->rot.m[1][2] * ib[2][0];
            tmpM[i][1][1] = car->rot.m[1][0] * ib[0][1] + car->rot.m[1][1] * ib[1][1] + car->rot.m[1][2] * ib[2][1];
            tmpM[i][1][2] = car->rot.m[1][0] * ib[0][2] + car->rot.m[1][1] * ib[1][2] + car->rot.m[1][2] * ib[2][2];
            tmpM[i][2][0] = car->rot.m[2][0] * ib[0][0] + car->rot.m[2][1] * ib[1][0] + car->rot.m[2][2] * ib[2][0];
            tmpM[i][2][1] = car->rot.m[2][0] * ib[0][1] + car->rot.m[2][1] * ib[1][1] + car->rot.m[2][2] * ib[2][1];
            tmpM[i][2][2] = car->rot.m[2][0] * ib[0][2] + car->rot.m[2][1] * ib[1][2] + car->rot.m[2][2] * ib[2][2];
        }
    }

    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            f32 (*iw)[3] = (f32 (*)[3])car->pad0F0;
            iw[0][0] = tmpM[i][0][0] * invM[i][0][0] + tmpM[i][0][1] * invM[i][1][0] + tmpM[i][0][2] * invM[i][2][0];
            iw[0][1] = tmpM[i][0][0] * invM[i][0][1] + tmpM[i][0][1] * invM[i][1][1] + tmpM[i][0][2] * invM[i][2][1];
            iw[0][2] = tmpM[i][0][0] * invM[i][0][2] + tmpM[i][0][1] * invM[i][1][2] + tmpM[i][0][2] * invM[i][2][2];
            iw[1][0] = tmpM[i][1][0] * invM[i][0][0] + tmpM[i][1][1] * invM[i][1][0] + tmpM[i][1][2] * invM[i][2][0];
            iw[1][1] = tmpM[i][1][0] * invM[i][0][1] + tmpM[i][1][1] * invM[i][1][1] + tmpM[i][1][2] * invM[i][2][1];
            iw[1][2] = tmpM[i][1][0] * invM[i][0][2] + tmpM[i][1][1] * invM[i][1][2] + tmpM[i][1][2] * invM[i][2][2];
            iw[2][0] = tmpM[i][2][0] * invM[i][0][0] + tmpM[i][2][1] * invM[i][1][0] + tmpM[i][2][2] * invM[i][2][0];
            iw[2][1] = tmpM[i][2][0] * invM[i][0][1] + tmpM[i][2][1] * invM[i][1][1] + tmpM[i][2][2] * invM[i][2][1];
            iw[2][2] = tmpM[i][2][0] * invM[i][0][2] + tmpM[i][2][1] * invM[i][1][2] + tmpM[i][2][2] * invM[i][2][2];
        }
    }

    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            f32 (*iw)[3] = (f32 (*)[3])car->pad0F0;
            diff.x = iw[0][0] * ai->angTorque.x + iw[0][1] * ai->angTorque.y + iw[0][2] * ai->angTorque.z;
            diff.y = iw[1][0] * ai->angTorque.x + iw[1][1] * ai->angTorque.y + iw[1][2] * ai->angTorque.z;
            diff.z = iw[2][0] * ai->angTorque.x + iw[2][1] * ai->angTorque.y + iw[2][2] * ai->angTorque.z;
            angAcc[car->id] = diff;
        }
    }

    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            t1.x = angAcc[car->id].x * dt;
            t1.y = angAcc[car->id].y * dt;
            t1.z = angAcc[car->id].z * dt;
            ai->angVel.x = t1.x + ai->angVel.x;
            ai->angVel.y = t1.y + ai->angVel.y;
            ai->angVel.z = t1.z + ai->angVel.z;
            ai->angTorque.x *= 0.95f;
            ai->angTorque.y *= 0.95f;
            ai->angTorque.z *= 0.95f;
            ai->angVel.x *= 0.95f;
            ai->angVel.y *= 0.95f;
            ai->angVel.z *= 0.95f;
        }
    }

    /* Copy position, velocity, speed, RPM and grounded wheel count to Car. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->finished != 0) {
            car->throttle = 0.0f;
            car->engine.rpm = car->engine.minRpm;
        }
        if (car->crashed == 0 && car->finished == 0 && ai->car->state == 1 && ai->active != 0) {
            f32 invDt = 1.0f / dt;
            car->pos = gAi[car->id].pos;
            t5.x = gAi[car->id].centerPos.x - gAi[car->id].prevCenterPos.x;
            t5.y = gAi[car->id].centerPos.y - gAi[car->id].prevCenterPos.y;
            t5.z = gAi[car->id].centerPos.z - gAi[car->id].prevCenterPos.z;
            car->vel.x = t5.x * invDt;
            car->vel.y = t5.y * invDt;
            car->vel.z = t5.z * invDt;
            car->speed = sqrtf(car->vel.x * car->vel.x + car->vel.y * car->vel.y + car->vel.z * car->vel.z);
            if (car->speed > 2304.0f) {
                car->vel.x *= 2304.0f / car->speed;
                car->vel.y *= 2304.0f / car->speed;
                car->vel.z *= 2304.0f / car->speed;
                car->speed = 2304.0f;
            }
            car->engine.rpm = car->engine.minRpm + (car->speed / 2288.0f) * (car->engine.maxRpm - car->engine.minRpm);
            car->throttle = (car->engine.rpm - car->engine.minRpm) / (car->engine.maxRpm - car->engine.minRpm);
            car->wheelsOnGround = ((gAi[car->id].path.flags & 2) == 0) ? car->nPoints : 0;
        }
    }

    /* Update cornering body-roll angle toward rollTarget. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            ai->rollTarget = (ai->path.turnRate * dt) * ((car->speed / 2304.0f) * (car->scale / 10.0f)) * 50.0f;
            ai->rollTarget = (ai->rollTarget < 0.349f) ? ai->rollTarget : 0.349f;
            ai->rollTarget = (ai->rollTarget > -0.349f) ? ai->rollTarget : -0.349f;
            if (ai->rollCur < 0.0f) {
                if (ai->rollTarget > ai->rollCur) {
                    if (ai->rollDir > 0) {
                        ai->rollCur += dt * 0.65f;
                    }
                    ai->rollDir = 1;
                    if (ai->rollCur > ai->rollTarget) {
                        ai->rollCur = ai->rollTarget;
                    }
                } else if (ai->rollTarget < ai->rollCur) {
                    if (ai->rollDir < 0) {
                        ai->rollCur -= dt * 0.15f;
                    }
                    ai->rollDir = -1;
                    if (ai->rollCur < ai->rollTarget) {
                        ai->rollCur = ai->rollTarget;
                    }
                }
            } else if (ai->rollTarget > ai->rollCur) {
                if (ai->rollDir > 0) {
                    ai->rollCur += dt * 0.15f;
                }
                ai->rollDir = 1;
                if (ai->rollCur > ai->rollTarget) {
                    ai->rollCur = ai->rollTarget;
                }
            } else if (ai->rollTarget < ai->rollCur) {
                if (ai->rollDir < 0) {
                    ai->rollCur -= dt * 0.65f;
                }
                ai->rollDir = -1;
                if (ai->rollCur < ai->rollTarget) {
                    ai->rollCur = ai->rollTarget;
                }
            }
        }
    }

    /* Smooth forward and up vectors over a 10-frame moving average. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            if ((ai->stuntFlags & 2) != 0) {
                ai->fwdSmooth.x = car->rot.m[0][1];
                ai->fwdSmooth.y = car->rot.m[1][1];
                ai->fwdSmooth.z = car->rot.m[2][1];
            } else {
                if (FABS_(car->vel.x) < 1.0f && FABS_(car->vel.y) < 1.0f && FABS_(car->vel.z) < 1.0f) {
                    ai->fwdSmooth.x = ai->rot[0][1];
                    ai->fwdSmooth.y = ai->rot[1][1];
                    ai->fwdSmooth.z = ai->rot[2][1];
                } else {
                    ai->fwdSmooth = car->vel;
                }
            }
            if ((ai->stuntFlags & 2) != 0 || (ai->path.flags & 2) != 0) {
                ai->upSmooth.x = car->rot.m[0][2];
                ai->upSmooth.y = car->rot.m[1][2];
                ai->upSmooth.z = car->rot.m[2][2];
            } else if (car->hasGroundNormal != 0) {
                ai->upSmooth = car->groundNormal;
            } else {
                ai->upSmooth.x = 0.0f;
                ai->upSmooth.y = 0.0f;
                ai->upSmooth.z = 1.0f;
            }
            ai->fwdHist[ai->fwdHistIdx] = ai->fwdSmooth;
            ai->fwdHistIdx++;
            if (ai->fwdHistIdx > 9) {
                ai->fwdHistIdx = 0;
            }
            ai->upHist[ai->upHistIdx] = ai->upSmooth;
            ai->upHistIdx++;
            if (ai->upHistIdx > 9) {
                ai->upHistIdx = 0;
            }
            if ((ai->stuntFlags & 2) == 0 && (ai->path.flags & 2) == 0) {
                ai->fwdSmooth.x = 0.0f;
                ai->fwdSmooth.y = 0.0f;
                ai->fwdSmooth.z = 0.0f;
                for (j = 0; j < 10; j++) {
                    t1.x = ai->fwdHist[j].x * 0.1f;
                    t1.y = ai->fwdHist[j].y * 0.1f;
                    t1.z = ai->fwdHist[j].z * 0.1f;
                    ai->fwdSmooth.x += t1.x;
                    ai->fwdSmooth.y += t1.y;
                    ai->fwdSmooth.z += t1.z;
                }
                ai->upSmooth.x = 0.0f;
                ai->upSmooth.y = 0.0f;
                ai->upSmooth.z = 0.0f;
                for (j = 0; j < 10; j++) {
                    t1.x = ai->upHist[j].x * 0.1f;
                    t1.y = ai->upHist[j].y * 0.1f;
                    t1.z = ai->upHist[j].z * 0.1f;
                    ai->upSmooth.x += t1.x;
                    ai->upSmooth.y += t1.y;
                    ai->upSmooth.z += t1.z;
                }
            }
        }
    }

    /* Rebuild orientation basis from smoothed forward and up vectors. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0 &&
            (ai->stuntFlags & 2) == 0 && (ai->path.flags & 2) == 0) {
            t2 = ai->fwdSmooth;
            t3 = ai->upSmooth;
            if ((t3.x < 0.0f || t3.x > 0.0f || t3.y < 0.0f || t3.y > 0.0f || t3.z < 0.0f || t3.z > 0.0f) &&
                (t2.x < 0.0f || t2.x > 0.0f || t2.y < 0.0f || t2.y > 0.0f || t2.z < 0.0f || t2.z > 0.0f)) {
                {
                    f32 inv = 1.0f / sqrtf(t3.x * t3.x + t3.y * t3.y + t3.z * t3.z);
                    t3.x *= inv; t3.y *= inv; t3.z *= inv;
                }
                {
                    f32 inv = 1.0f / sqrtf(t2.x * t2.x + t2.y * t2.y + t2.z * t2.z);
                    t2.x *= inv; t2.y *= inv; t2.z *= inv;
                }
                t4.x = t2.y * t3.z - t3.y * t2.z;
                t4.y = t3.x * t2.z - t2.x * t3.z;
                t4.z = t2.x * t3.y - t3.x * t2.y;
                t2.x = t3.y * t4.z - t4.y * t3.z;
                t2.y = t4.x * t3.z - t3.x * t4.z;
                t2.z = t3.x * t4.y - t4.x * t3.y;
                ai->rot[0][0] = t4.x; ai->rot[1][0] = t4.y; ai->rot[2][0] = t4.z;
                ai->rot[0][1] = t2.x; ai->rot[1][1] = t2.y; ai->rot[2][1] = t2.z;
                ai->rot[0][2] = t3.x; ai->rot[1][2] = t3.y; ai->rot[2][2] = t3.z;
            }
        }
    }

    /* Apply knockback angular velocity via skew-symmetric matrix, then orthonormalize. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0 &&
            (ai->stuntFlags & 2) == 0 && (ai->path.flags & 2) == 0) {
            skewM[0][0] = 0.0f;          skewM[0][1] = -ai->angVel.z; skewM[0][2] = ai->angVel.y;
            skewM[1][0] = ai->angVel.z;  skewM[1][1] = 0.0f;          skewM[1][2] = -ai->angVel.x;
            skewM[2][0] = -ai->angVel.y; skewM[2][1] = ai->angVel.x;  skewM[2][2] = 0.0f;
            skewRes[0][0] = skewM[0][0] * ai->rot[0][0] + skewM[0][1] * ai->rot[1][0] + skewM[0][2] * ai->rot[2][0];
            skewRes[0][1] = skewM[0][0] * ai->rot[0][1] + skewM[0][1] * ai->rot[1][1] + skewM[0][2] * ai->rot[2][1];
            skewRes[0][2] = skewM[0][0] * ai->rot[0][2] + skewM[0][1] * ai->rot[1][2] + skewM[0][2] * ai->rot[2][2];
            skewRes[1][0] = skewM[1][0] * ai->rot[0][0] + skewM[1][1] * ai->rot[1][0] + skewM[1][2] * ai->rot[2][0];
            skewRes[1][1] = skewM[1][0] * ai->rot[0][1] + skewM[1][1] * ai->rot[1][1] + skewM[1][2] * ai->rot[2][1];
            skewRes[1][2] = skewM[1][0] * ai->rot[0][2] + skewM[1][1] * ai->rot[1][2] + skewM[1][2] * ai->rot[2][2];
            skewRes[2][0] = skewM[2][0] * ai->rot[0][0] + skewM[2][1] * ai->rot[1][0] + skewM[2][2] * ai->rot[2][0];
            skewRes[2][1] = skewM[2][0] * ai->rot[0][1] + skewM[2][1] * ai->rot[1][1] + skewM[2][2] * ai->rot[2][1];
            skewRes[2][2] = skewM[2][0] * ai->rot[0][2] + skewM[2][1] * ai->rot[1][2] + skewM[2][2] * ai->rot[2][2];
            ai->rot[0][0] = skewRes[0][0] + ai->rot[0][0]; ai->rot[0][1] = skewRes[0][1] + ai->rot[0][1]; ai->rot[0][2] = skewRes[0][2] + ai->rot[0][2];
            ai->rot[1][0] = skewRes[1][0] + ai->rot[1][0]; ai->rot[1][1] = skewRes[1][1] + ai->rot[1][1]; ai->rot[1][2] = skewRes[1][2] + ai->rot[1][2];
            ai->rot[2][0] = skewRes[2][0] + ai->rot[2][0]; ai->rot[2][1] = skewRes[2][1] + ai->rot[2][1]; ai->rot[2][2] = skewRes[2][2] + ai->rot[2][2];
        }
    }

    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0 &&
            (ai->stuntFlags & 2) == 0 && (ai->path.flags & 2) == 0) {
            Mtx3_Orthonormalize(ai->rot);
        }
    }

    /* Apply cornering roll to orientation and write out Car.rot. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0 &&
            (ai->stuntFlags & 2) == 0 && (ai->path.flags & 2) == 0) {
            f32 c, s;
            rollM[0][0] = rollM[0][1] = rollM[0][2] = rollM[0][3] =
            rollM[1][0] = rollM[1][1] = rollM[1][2] = rollM[1][3] =
            rollM[2][0] = rollM[2][1] = rollM[2][2] = rollM[2][3] = 0.0f;
            rollM[2][2] = 1.0f;
            rollM[1][1] = 1.0f;
            rollM[0][0] = 1.0f;
            c = cosf(ai->rollCur);
            s = sinf(ai->rollCur);
            {
                f32 r0, r1;
                r0 = rollM[0][0] * c + rollM[0][1] * s;
                r1 = rollM[0][1] * c - rollM[0][0] * s;
                rollM[0][0] = r0; rollM[0][1] = r1;
                r0 = rollM[1][0] * c + rollM[1][1] * s;
                r1 = rollM[1][1] * c - rollM[1][0] * s;
                rollM[1][0] = r0; rollM[1][1] = r1;
                r0 = rollM[2][0] * c + rollM[2][1] * s;
                r1 = rollM[2][1] * c - rollM[2][0] * s;
                rollM[2][0] = r0; rollM[2][1] = r1;
            }

            res4[0][0] = ai->rot[0][0] * rollM[0][0] + ai->rot[0][1] * rollM[1][0] + ai->rot[0][2] * rollM[2][0];
            res4[0][1] = ai->rot[0][0] * rollM[0][1] + ai->rot[0][1] * rollM[1][1] + ai->rot[0][2] * rollM[2][1];
            res4[0][2] = ai->rot[0][0] * rollM[0][2] + ai->rot[0][1] * rollM[1][2] + ai->rot[0][2] * rollM[2][2];
            res4[0][3] = ai->rot[0][0] * rollM[0][3] + ai->rot[0][1] * rollM[1][3] + ai->rot[0][2] * rollM[2][3];
            res4[1][0] = ai->rot[1][0] * rollM[0][0] + ai->rot[1][1] * rollM[1][0] + ai->rot[1][2] * rollM[2][0];
            res4[1][1] = ai->rot[1][0] * rollM[0][1] + ai->rot[1][1] * rollM[1][1] + ai->rot[1][2] * rollM[2][1];
            res4[1][2] = ai->rot[1][0] * rollM[0][2] + ai->rot[1][1] * rollM[1][2] + ai->rot[1][2] * rollM[2][2];
            res4[1][3] = ai->rot[1][0] * rollM[0][3] + ai->rot[1][1] * rollM[1][3] + ai->rot[1][2] * rollM[2][3];
            res4[2][0] = ai->rot[2][0] * rollM[0][0] + ai->rot[2][1] * rollM[1][0] + ai->rot[2][2] * rollM[2][0];
            res4[2][1] = ai->rot[2][0] * rollM[0][1] + ai->rot[2][1] * rollM[1][1] + ai->rot[2][2] * rollM[2][1];
            res4[2][2] = ai->rot[2][0] * rollM[0][2] + ai->rot[2][1] * rollM[1][2] + ai->rot[2][2] * rollM[2][2];
            res4[2][3] = ai->rot[2][0] * rollM[0][3] + ai->rot[2][1] * rollM[1][3] + ai->rot[2][2] * rollM[2][3];

            ai->rot[0][0] = res4[0][0]; ai->rot[0][1] = res4[0][1]; ai->rot[0][2] = res4[0][2];
            ai->rot[1][0] = res4[1][0]; ai->rot[1][1] = res4[1][1]; ai->rot[1][2] = res4[1][2];
            ai->rot[2][0] = res4[2][0]; ai->rot[2][1] = res4[2][1]; ai->rot[2][2] = res4[2][2];
            t1.x = res4[0][3]; t1.y = res4[1][3]; t1.z = res4[2][3];
            car->rot.m[0][0] = ai->rot[0][0]; car->rot.m[0][1] = ai->rot[0][1]; car->rot.m[0][2] = ai->rot[0][2];
            car->rot.m[1][0] = ai->rot[1][0]; car->rot.m[1][1] = ai->rot[1][1]; car->rot.m[1][2] = ai->rot[1][2];
            car->rot.m[2][0] = ai->rot[2][0]; car->rot.m[2][1] = ai->rot[2][1]; car->rot.m[2][2] = ai->rot[2][2];
        }
    }

    /* Decide whether to perform (or crash) a jump stunt when entering/leaving airborne segments. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            if ((ai->path.flags & 2) != 0) {
                ai->hasJumped = 1;
                if (ai->stuntFlags == 0) {
                    u8 willCrash;
                    u32 axis;
                    f32 t1s, t2s, t3s;
                    ai->stuntDur = ai->path.jumpRemTime;
                    willCrash = Ai_Rand(100) < ai->crashChance;
                    axis = Ai_Rand(3);
                    if (willCrash && axis == 1) {
                        u32 two = 2;
                        axis = Ai_Rand(two) * 2;
                    }
                    t1s = 0.0f; t2s = 0.0f; t3s = 0.0f;
                    if (axis == 0) {
                        axis = 4;
                        if (car->k[22] != 0.0f) {
                            t1s = 1.5f / car->k[22];
                            t2s = 2.5f / car->k[22];
                            t3s = 3.5f / car->k[22];
                        }
                    } else if (axis == 1) {
                        axis = 8;
                        if (car->k530 != 0.0f) {
                            t1s = 1.5f / car->k530;
                            t2s = 2.5f / car->k530;
                            t3s = 3.5f / car->k530;
                        }
                    } else {
                        axis = 0x10;
                        if (car->k[23] != 0.0f) {
                            t1s = 1.5f / car->k[23];
                            t2s = 2.5f / car->k[23];
                            t3s = 3.5f / car->k[23];
                        }
                    }
                    if (ai->stuntDur > t1s && (Ai_Rand(2) == 0 || willCrash)) {
                        ai->stuntFlags = axis | 2;
                        if (willCrash) {
                            ai->stuntFlags |= 0x100;
                        }
                        if (Ai_Rand(2) == 0) {
                            ai->stuntFlags |= 0x20;
                        }
                        if (ai->stuntDur > t2s) {
                            if (Ai_Rand(2) == 0) {
                                ai->stuntFlags |= 0x40;
                            } else if (ai->stuntDur > t3s && Ai_Rand(2) == 0) {
                                ai->stuntFlags |= 0x80;
                            }
                        }
                        ai->stuntRot[0][0] = car->rot.m[0][0]; ai->stuntRot[0][1] = car->rot.m[0][1]; ai->stuntRot[0][2] = car->rot.m[0][2];
                        ai->stuntRot[1][0] = car->rot.m[1][0]; ai->stuntRot[1][1] = car->rot.m[1][1]; ai->stuntRot[1][2] = car->rot.m[1][2];
                        ai->stuntRot[2][0] = car->rot.m[2][0]; ai->stuntRot[2][1] = car->rot.m[2][1]; ai->stuntRot[2][2] = car->rot.m[2][2];
                    } else {
                        ai->stuntFlags = 1;
                    }
                }
            } else {
                if ((ai->stuntFlags & 0x100) != 0) {
                    Car_StartCrash(car, 0, 0);
                }
                ai->stuntFlags = 0;
            }
        }
    }

    /* Animate active airborne stunt rotation around the selected axis. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0 &&
            (ai->stuntFlags & 2) != 0) {
            f32 ang = 1.0f - ai->path.jumpRemTime / ai->stuntDur;
            f32 mult;
            f32 c;
            ang = (1.0f - cosf(ang * 3.14159f)) * 0.5f;
            ang *= 6.28318f;
            if ((ai->stuntFlags & 0x20) != 0) {
                ang = -ang;
            }
            if ((ai->stuntFlags & 0x80) != 0) {
                mult = 3.0f;
            } else if ((ai->stuntFlags & 0x40) != 0) {
                mult = 2.0f;
            } else {
                mult = 1.0f;
            }
            if ((ai->stuntFlags & 0x100) != 0) {
                mult += 0.5f;
            }
            ang *= mult;
            c = cosf(ang);
            s = sinf(ang);
            skewM[0][0] = skewM[0][1] = skewM[0][2] =
            skewM[1][0] = skewM[1][1] = skewM[1][2] =
            skewM[2][0] = skewM[2][1] = skewM[2][2] = 0.0f;
            skewM[2][2] = 1.0f;
            skewM[1][1] = 1.0f;
            skewM[0][0] = 1.0f;
            if ((ai->stuntFlags & 4) != 0) {
                skewM[1][1] = c; skewM[2][1] = s;
                skewM[2][2] = c; skewM[1][2] = -s;
            } else if ((ai->stuntFlags & 8) != 0) {
                skewM[0][0] = c; skewM[1][0] = s;
                skewM[1][1] = c; skewM[0][1] = -s;
            } else if ((ai->stuntFlags & 0x10) != 0) {
                skewM[0][0] = c; skewM[0][2] = s;
                skewM[2][0] = -s; skewM[2][2] = c;
            }
            car->rot.m[0][0] = ai->stuntRot[0][0] * skewM[0][0] + ai->stuntRot[0][1] * skewM[1][0] + ai->stuntRot[0][2] * skewM[2][0];
            car->rot.m[0][1] = ai->stuntRot[0][0] * skewM[0][1] + ai->stuntRot[0][1] * skewM[1][1] + ai->stuntRot[0][2] * skewM[2][1];
            car->rot.m[0][2] = ai->stuntRot[0][0] * skewM[0][2] + ai->stuntRot[0][1] * skewM[1][2] + ai->stuntRot[0][2] * skewM[2][2];
            car->rot.m[1][0] = ai->stuntRot[1][0] * skewM[0][0] + ai->stuntRot[1][1] * skewM[1][0] + ai->stuntRot[1][2] * skewM[2][0];
            car->rot.m[1][1] = ai->stuntRot[1][0] * skewM[0][1] + ai->stuntRot[1][1] * skewM[1][1] + ai->stuntRot[1][2] * skewM[2][1];
            car->rot.m[1][2] = ai->stuntRot[1][0] * skewM[0][2] + ai->stuntRot[1][1] * skewM[1][2] + ai->stuntRot[1][2] * skewM[2][2];
            car->rot.m[2][0] = ai->stuntRot[2][0] * skewM[0][0] + ai->stuntRot[2][1] * skewM[1][0] + ai->stuntRot[2][2] * skewM[2][0];
            car->rot.m[2][1] = ai->stuntRot[2][0] * skewM[0][1] + ai->stuntRot[2][1] * skewM[1][1] + ai->stuntRot[2][2] * skewM[2][1];
            car->rot.m[2][2] = ai->stuntRot[2][0] * skewM[0][2] + ai->stuntRot[2][1] * skewM[1][2] + ai->stuntRot[2][2] * skewM[2][2];
        }
    }

    /* Update visual wheel steer angle (car->yaw) and wheel spin rates. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0) {
            if (car->wheelsOnGround != 0) {
                f32 steer = ai->path.turnRate / 2.0f - ai->rollCur * 2.25f;
                steer = (steer < 0.5235984f) ? steer : 0.5235984f;
                steer = (steer > -0.5235984f) ? steer : -0.5235984f;
                car->yaw = -steer;
                if (car->col[3] != 0) {
                    car->yaw = -steer * 0.25f;
                }
            } else {
                car->yaw = 0.0f;
            }
            {
                s = car->speed;
                j = 0;
                if (j < car->nPoints) {
                    f32 *rp = &car->points[0].rate;
                    do {
                        *rp = (s / rp[-0x17]) * 2.0f;
                        j++;
                        rp += 0x1C;
                    } while (j < car->nPoints);
                }
            }
        }
    }

    /* Periodically adjust single-player rubber-banding relative to the human car. */
    for (i = 0; i < 6; i++) {
        ai = &gAi[i];
        car = ai->car;
        if (car->crashed == 0 && car->finished == 0 && car->state == 1 && ai->active != 0 &&
            RaceClock_Get() - ai->rubberTime > (u32)gTuning[TUNING_AI_RUBBER_INTERVAL] * 10) {
            ai->rubberTime = RaceClock_Get();
            if (gAiPhysicsCarCount == 1) {
                f32 dist = gAi[gAiPhysicsCar0->id].raceDist - ai->raceDist;
                if (car->lap >= gAiRaceLaps - 1) {
                    dist += gAiLastLapBias;
                }
                if (dist > gAiRubberLead + gAiRubberMargin) {
                    ai->curRubber -= (f32)gTuning[TUNING_AI_RUBBER_SLOW] / 100.0f;
                } else if (dist < gAiRubberLead - gAiRubberMargin) {
                    ai->curRubber += (f32)gTuning[TUNING_AI_RUBBER_FAST] / 100.0f;
                } else if (ai->curRubber > 0.0f) {
                    ai->curRubber -= (f32)gTuning[TUNING_AI_RUBBER_RECOVER_DN] / 100.0f;
                } else {
                    ai->curRubber += (f32)gTuning[TUNING_AI_RUBBER_RECOVER_UP] / 100.0f;
                }
            } else {
                ai->curRubber = 1.0f;
                continue;
            }
            ai->curRubber = (ai->minRubber > ai->curRubber) ? ai->minRubber : ai->curRubber;
            ai->curRubber = (ai->curRubber > ai->maxRubber) ? ai->maxRubber : ai->curRubber;
        }
    }
}

void Ai_Update(u32 dtMs) {
    Ai_Step(dtMs);
}

/* Converts a world-space collision impulse into car-local steer/throttle reactions. */
void Ai_ApplyImpulse(Car *car) {
    f32 m[3][4];
    f32 x;
    f32 y;
    f32 z;

    m[0][0] = car->rot.m[0][0];
    m[0][1] = car->rot.m[1][0];
    m[0][2] = car->rot.m[2][0];
    m[1][0] = car->rot.m[0][1];
    m[1][1] = car->rot.m[1][1];
    m[1][2] = car->rot.m[2][1];
    m[2][0] = car->rot.m[0][2];
    m[2][1] = car->rot.m[1][2];
    m[2][2] = car->rot.m[2][2];
    x = car->impulse.x * m[0][0] + car->impulse.y * m[0][1] + car->impulse.z * m[0][2];
    y = car->impulse.x * m[1][0] + car->impulse.y * m[1][1] + car->impulse.z * m[1][2];
    z = car->impulse.x * m[2][0] + car->impulse.y * m[2][1] + car->impulse.z * m[2][2];
    if (0.0f < x) {
        gAi[car->id].steer = (gAi[car->id].steer + gTuning[TUNING_AI_HIT_STEER] < 80.0f) ? gAi[car->id].steer + gTuning[TUNING_AI_HIT_STEER] : 80.0f;
        gAi[car->id].hitState = 2;
    } else {
        gAi[car->id].steer = (-80.0f < gAi[car->id].steer - gTuning[TUNING_AI_HIT_STEER]) ? gAi[car->id].steer - gTuning[TUNING_AI_HIT_STEER] : -80.0f;
        gAi[car->id].hitState = 2;
    }
    if (0.0f < y) {
        gAi[car->id].throttle = (gAi[car->id].throttle + gTuning[TUNING_AI_HIT_FWD_BOOST] < (f32)gTuning[TUNING_AI_HIT_THROTTLE_MAX]) ? gAi[car->id].throttle + gTuning[TUNING_AI_HIT_FWD_BOOST] : gTuning[TUNING_AI_HIT_THROTTLE_MAX];
        gAi[car->id].hitState = 2;
    } else {
        gAi[car->id].throttle = (gAi[car->id].throttle - gTuning[TUNING_AI_HIT_BACK_BRAKE] > (f32)(gTuning[TUNING_AI_HIT_THROTTLE_MIN] - 100)) ? gAi[car->id].throttle - gTuning[TUNING_AI_HIT_BACK_BRAKE] : gTuning[TUNING_AI_HIT_THROTTLE_MIN] - 100;
        gAi[car->id].hitState = 2;
        gAi[car->id].hitBraking = 1;
    }
    if (0.0f < z) {
        gAi[car->id].throttle = (gAi[car->id].throttle - gTuning[TUNING_AI_HIT_UP_BRAKE] > (f32)(gTuning[TUNING_AI_HIT_THROTTLE_MIN] - 100)) ? gAi[car->id].throttle - gTuning[TUNING_AI_HIT_UP_BRAKE] : gTuning[TUNING_AI_HIT_THROTTLE_MIN] - 100;
        gAi[car->id].hitState = 2;
    } else {
        gAi[car->id].throttle = (gAi[car->id].throttle + gTuning[TUNING_AI_HIT_DOWN_BOOST] < (f32)gTuning[TUNING_AI_HIT_THROTTLE_MAX]) ? gAi[car->id].throttle + gTuning[TUNING_AI_HIT_DOWN_BOOST] : gTuning[TUNING_AI_HIT_THROTTLE_MAX];
        gAi[car->id].hitState = 2;
    }
}

/* Updates remaining race distances for all 6 racers and absorbs physics impulses for AI cars. */
void Ai_SyncCars(void) {
    u32 i;
    Car *c1;
    Car *car;
    Vec3f t;
    s32 n;

    for (i = 0; i < 6; i++) {
        c1 = Car_Get(i);
        if (c1->state != 1) {
            gAi[i].path.lapRemDist = c1->trackDist / 1000.0f;
        }
        n = gAiLapCount - 1;
        gAi[i].raceDist = (u32)(n - c1->lap) * gAiLapLength + gAi[i].path.lapRemDist;
    }
    for (i = 0; i < 6; i++) {
        car = Car_Get(gAi[i].id);
        if (car->state != 1 || car->crashed != 0 || car->finished != 0) {
            continue;
        }
        if (car->impulse.x < 0.0f || 0.0f < car->impulse.x || car->impulse.y < 0.0f || 0.0f < car->impulse.y || car->impulse.z < 0.0f || 0.0f < car->impulse.z) {
            t.x = car->groundNormal.x * (car->groundNormal.x * car->impulse.x + car->groundNormal.y * car->impulse.y + car->groundNormal.z * car->impulse.z);
            t.y = car->groundNormal.y * (car->groundNormal.x * car->impulse.x + car->groundNormal.y * car->impulse.y + car->groundNormal.z * car->impulse.z);
            t.z = car->groundNormal.z * (car->groundNormal.x * car->impulse.x + car->groundNormal.y * car->impulse.y + car->groundNormal.z * car->impulse.z);
            car->impulse.x -= t.x;
            car->impulse.y -= t.y;
            car->impulse.z -= t.z;
            gAi[i].impForce.x = car->impulse.x + gAi[i].impForce.x;
            gAi[i].impForce.y = car->impulse.y + gAi[i].impForce.y;
            gAi[i].impForce.z = car->impulse.z + gAi[i].impForce.z;
            Ai_ApplyImpulse(car);
            car->impulse.x = 0.0f;
            car->impulse.y = 0.0f;
            car->impulse.z = 0.0f;
        }
        if (car->angMom.x < 0.0f || 0.0f < car->angMom.x || car->angMom.y < 0.0f || 0.0f < car->angMom.y || car->angMom.z < 0.0f || 0.0f < car->angMom.z) {
            gAi[i].angTorque.x = car->angMom.x + gAi[i].angTorque.x;
            gAi[i].angTorque.y = car->angMom.y + gAi[i].angTorque.y;
            gAi[i].angTorque.z = car->angMom.z + gAi[i].angTorque.z;
            car->angMom.x = 0.0f;
            car->angMom.y = 0.0f;
            car->angMom.z = 0.0f;
        }
    }
}

f32 Ai_GetRaceDistance(u8 i) {
    if (i < 6) {
        return gAi[i].raceDist;
    }
    return 0.0f;
}

/* Initializes AI difficulty, rubber-band parameters and car pointers for the race. */
s32 Ai_Init(RaceSetup *cfg) {
    s32 i;

    gAiRandSeed = svcRandRange(0x40000000);
    gAiIsTurboCup = (cfg->flags & 0x100) && strcmp(cfg->sub, sAiTurboCupName) == 0;
    if (gAiIsTurboCup) {
        gAiLastLapBias = 0.0f;
        gAiBaseSpeedScale = 1.0f;
        gAiRubberMin = 1.0f;
        gAiRubberMax = 1.04f;
        gAiRubberLead = 0.4f;
        gAiDifficulty = 1.0f;
        gAiRubberMargin = 2.0f;
    } else {
        gAiBaseSpeedScale = Ai_Lerp(cfg->f9C / 255.0f, gTuning[TUNING_AI_SPEED_MIN], gTuning[TUNING_AI_SPEED_MAX]) / 100.0f;
        gAiRubberMin = Ai_Lerp(cfg->f9C / 255.0f, gTuning[TUNING_AI_RUBBER_MIN_LO], gTuning[TUNING_AI_RUBBER_MIN_HI]) / 100.0f;
        gAiRubberMax = Ai_Lerp(cfg->f9C / 255.0f, gTuning[TUNING_AI_RUBBER_MAX_LO], gTuning[TUNING_AI_RUBBER_MAX_HI]) / 100.0f;
        gAiRubberLead = Ai_Lerp(cfg->f9C / 255.0f, gTuning[TUNING_AI_RUBBER_LEAD_MIN], gTuning[TUNING_AI_RUBBER_LEAD_MAX]) / 10.0f;
        gAiDifficulty = cfg->f9C / 255.0f;
        gAiRubberMargin = Ai_Lerp(cfg->f9C / 255.0f, gTuning[TUNING_AI_RUBBER_MARGIN_MIN], gTuning[TUNING_AI_RUBBER_MARGIN_MAX]) / 10.0f;
        gAiLastLapBias = Ai_Lerp(cfg->f9C / 255.0f, gTuning[TUNING_AI_LAST_LAP_BIAS], 0.0f) / 10.0f;
    }
    gAiRaceLaps = cfg->f19;
    for (i = 0; i < 6; i++) {
        gAi[i].car = Car_Get(i);
        gAi[i].id = gAi[i].car->id;
    }
    gAiLapLength = Bld_GetLapLength() / 1000.0f;
    return 1;
}

/* Scales each slot's baseSpeedPct (offset by 100) by car 0's k538, then records the first two human/physics cars. */
void Ai_StartRace(void) {
    Car *car;
    Car *c;
    u32 i;
    f32 k;

    car = Car_Get(0);
    if (gAiIsTurboCup == 0 && car->state != 1) {
        k = 1.0f - gAiDifficulty * (1.0f - car->k538);
        for (i = 0; i < Cars_GetCount(); i++) {
            gAi[i].baseSpeedPct = (gAi[i].baseSpeedPct + 100.0f) * k - 100.0f;
        }
    }
    gAiPhysicsCar1 = NULL;
    gAiPhysicsCar0 = NULL;
    for (i = 0; i < 6; i++) {
        c = Car_Get(i);
        if (c->state == 1) {
            continue;
        }
        if (gAiPhysicsCar0 == NULL) {
            gAiPhysicsCar0 = c;
        } else if (gAiPhysicsCar1 == NULL) {
            gAiPhysicsCar1 = c;
            break;
        }
    }
    if (gAiPhysicsCar0 == NULL) {
        gAiPhysicsCarCount = 0;
        return;
    }
    if (gAiPhysicsCar1 != NULL) {
        gAiPhysicsCarCount = 2;
    } else {
        gAiPhysicsCarCount = 1;
    }
}

s32 Ai_Shutdown(void) {
    return 1;
}

void Ai_InitRacer(Car *car, u8 grid, RaceSetup *cfg) {
    u32 i;

    gAi[car->id].id = car->id;
    gAi[car->id].crashChance = (s32)((cfg->f9C / 255.0f) * ((f32)gTuning[TUNING_AI_STUNT_CRASH_MAX] - (f32)gTuning[TUNING_AI_STUNT_CRASH_MIN]) + (f32)gTuning[TUNING_AI_STUNT_CRASH_MIN]);
    gAi[car->id].centerPos = car->pos;
    gAi[car->id].prevCenterPos = car->pos;
    gAi[car->id].pos = car->pos;
    gAi[car->id].prevPos = car->pos;
    gAi[car->id].rot[0][0] = car->rot.m[0][0];
    gAi[car->id].rot[0][1] = car->rot.m[0][1];
    gAi[car->id].rot[0][2] = car->rot.m[0][2];
    gAi[car->id].rot[1][0] = car->rot.m[1][0];
    gAi[car->id].rot[1][1] = car->rot.m[1][1];
    gAi[car->id].rot[1][2] = car->rot.m[1][2];
    gAi[car->id].rot[2][0] = car->rot.m[2][0];
    gAi[car->id].rot[2][1] = car->rot.m[2][1];
    gAi[car->id].rot[2][2] = car->rot.m[2][2];

    car->topSpeed = 0.0f;
    car->up.x = 0.0f;
    car->up.y = 0.0f;
    car->impulse.x = 0.0f;
    car->impulse.y = 0.0f;
    car->impulse.z = 0.0f;
    car->angMom.x = 0.0f;
    car->angMom.y = 0.0f;
    car->angMom.z = 0.0f;
    car->up.z = -1.0f;

    gAi[car->id].impForce.x = 0.0f;
    gAi[car->id].impForce.y = 0.0f;
    gAi[car->id].impForce.z = 0.0f;
    gAi[car->id].impVel.x = 0.0f;
    gAi[car->id].impVel.y = 0.0f;
    gAi[car->id].impVel.z = 0.0f;
    gAi[car->id].angTorque.x = 0.0f;
    gAi[car->id].angTorque.y = 0.0f;
    gAi[car->id].angTorque.z = 0.0f;
    gAi[car->id].angVel.x = 0.0f;
    gAi[car->id].angVel.y = 0.0f;
    gAi[car->id].angVel.z = 0.0f;

    car->speed = 0.0f;
    if (Bld_InitRacer(&gAi[car->id].path, grid) == 0) {
        gAi[car->id].active = 0;
    } else {
        gAi[car->id].active = 1;
        gAiLapCount = cfg->f19;
        for (i = 0; i < 10; i++) {
            gAi[car->id].upHist[i].x = car->rot.m[0][2];
            gAi[car->id].upHist[i].y = car->rot.m[1][2];
            gAi[car->id].upHist[i].z = car->rot.m[2][2];
        }
        gAi[car->id].upHistIdx = 0;
        for (i = 0; i < 10; i++) {
            gAi[car->id].fwdHist[i].x = car->rot.m[0][1];
            gAi[car->id].fwdHist[i].y = car->rot.m[1][1];
            gAi[car->id].fwdHist[i].z = car->rot.m[2][1];
        }
        gAi[car->id].fwdHistIdx = 0;
        gAi[car->id].latPos = 0.0f;
        gAi[car->id].latVel = 0.0f;
        gAi[car->id].latAcc = 0.0f;
        gAi[car->id].latTarget = (s32)Ai_Rand(201) - 100;
        gAi[car->id].hitBraking = 0;
        gAi[car->id].baseSpeedPct = car->k534 * 100.0f - 100.0f;
        gAi[car->id].hitState = 0;
        gAi[car->id].throttle = 0.0f;
        gAi[car->id].steer = 0.0f;
        gAi[car->id].baseSpeedPct = (gAi[car->id].baseSpeedPct + 100.0f) * gAiBaseSpeedScale - 100.0f;
        gAi[car->id].minRubber = gAiRubberMin;
        gAi[car->id].maxRubber = gAiRubberMax;
        gAi[car->id].curRubber = 1.0f;
        gAi[car->id].rubberTime = RaceClock_Get();
        gAi[car->id].rollTarget = 0.0f;
        gAi[car->id].rollCur = 0.0f;
        gAi[car->id].hasJumped = 0;
        gAi[car->id].finishSpinPending = 1;
        gAi[car->id].raceDist = (f32)(u32)gAiLapCount * gAiLapLength;
    }
}

AiPath *Ai_GetSlot(Car *car) {
    return &gAi[car->id].path;
}

void Ai_RestoreSlot(Car *car, AiPath *path) {
    s32 i;

    gAi[car->id].path = *path;
    gAi[car->id].latPos = 0.0f;
    gAi[car->id].latVel = 0.0f;
    gAi[car->id].latAcc = 0.0f;
    gAi[car->id].rampScale = 0.0f;
    gAi[car->id].pos = gAi[car->id].path.pos;
    gAi[car->id].prevPos = gAi[car->id].path.pos;
    gAi[car->id].centerPos = gAi[car->id].path.pos;
    gAi[car->id].prevCenterPos = gAi[car->id].path.pos;
    gAi[car->id].rot[0][0] = car->rot.m[0][0];
    gAi[car->id].rot[0][1] = car->rot.m[0][1];
    gAi[car->id].rot[0][2] = car->rot.m[0][2];
    gAi[car->id].rot[1][0] = car->rot.m[1][0];
    gAi[car->id].rot[1][1] = car->rot.m[1][1];
    gAi[car->id].rot[1][2] = car->rot.m[1][2];
    gAi[car->id].rot[2][0] = car->rot.m[2][0];
    gAi[car->id].rot[2][1] = car->rot.m[2][1];
    gAi[car->id].rot[2][2] = car->rot.m[2][2];
    for (i = 0; i < 10; i++) {
        gAi[car->id].upHist[i].x = car->rot.m[0][2];
        gAi[car->id].upHist[i].y = car->rot.m[1][2];
        gAi[car->id].upHist[i].z = car->rot.m[2][2];
    }
    for (i = 0; i < 10; i++) {
        gAi[car->id].fwdHist[i].x = car->rot.m[0][1];
        gAi[car->id].fwdHist[i].y = car->rot.m[1][1];
        gAi[car->id].fwdHist[i].z = car->rot.m[2][1];
    }
    gAi[car->id].upHistIdx = 0;
    gAi[car->id].fwdHistIdx = 0;
    gAi[car->id].upSmooth.x = car->rot.m[0][2];
    gAi[car->id].upSmooth.y = car->rot.m[1][2];
    gAi[car->id].upSmooth.z = car->rot.m[2][2];
    gAi[car->id].fwdSmooth.x = car->rot.m[0][2];
    gAi[car->id].fwdSmooth.y = car->rot.m[1][2];
    gAi[car->id].fwdSmooth.z = car->rot.m[2][2];
    gAi[car->id].impForce.x = 0.0f;
    gAi[car->id].impForce.y = 0.0f;
    gAi[car->id].impForce.z = 0.0f;
    gAi[car->id].impVel.x = 0.0f;
    gAi[car->id].impVel.y = 0.0f;
    gAi[car->id].impVel.z = 0.0f;
    gAi[car->id].angTorque.x = 0.0f;
    gAi[car->id].angTorque.y = 0.0f;
    gAi[car->id].angTorque.z = 0.0f;
    gAi[car->id].angVel.x = 0.0f;
    gAi[car->id].angVel.y = 0.0f;
    gAi[car->id].angVel.z = 0.0f;
    gAi[car->id].hitState = 0;
    gAi[car->id].throttle = 0.0f;
    gAi[car->id].steer = 0.0f;
    gAi[car->id].rollTarget = 0.0f;
    gAi[car->id].rollCur = 0.0f;
}
