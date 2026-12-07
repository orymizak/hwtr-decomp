#include "common.h"
#include "ultra64.h"
#include "include_asm.h"
#include "car.h"
#include "physics.h"

/* Detached car part / debris instance (0x1C4, 8 slots in gDebris). */
typedef struct {
    /* 0x000 */ s32 active;
    /* 0x004 */ u8 carId;
    /* 0x005 */ u8 partIdx;
    /* 0x006 */ u8 pad06[2];
    /* 0x008..0x08F: embedded Collider */
    /* 0x008 */ u8 colHead[0xC];
    /* 0x014 */ Vec3f colPos;
    /* 0x020 */ f32 colHalfX;
    /* 0x024 */ f32 colHalfY;
    /* 0x028 */ f32 colHalfZ;
    /* 0x02C */ Mtx3f colRot;
    /* 0x050 */ u8 pad50[0xC];
    /* 0x05C */ u16 *rooms;
    /* 0x060 */ f32 colRadius;
    /* 0x064 */ s32 colKind;
    /* 0x068 */ u8 pad68[0x28];
    /* 0x090 */ RigidBody body;
    /* 0x1A8 */ Vec3f boxBufA;
    /* 0x1B4 */ Vec3f boxBufB;
    /* 0x1C0 */ u16 roomBuf[2];
} Debris; /* size = 0x1C4 */

extern u32 (*svcRandRange)(s32);
extern void (*svcModelSetPartTransform)(u8, u8, Vec3f, Mtx3f *);
void RigidBody_Init(RigidBody *, f32, f32, f32, f32, Vec3f);
void Coll_Register(void *);
void Coll_Unregister(void *);
void RigidBody_Integrate(RigidBody *, f32);
void Mtx3_Orthonormalize(void *);

extern Debris gDebris[];

s32 Debris_Init(void) {
    u8 *e = (u8 *)&gDebris;
    u32 i;

    memset(e, 0, sizeof(Debris) * 8);
    for (i = 0; i < 8; i++) {
        *(s32 *)e = 0;
        *(u8 **)(e + 0x68) = e + 0x90;
        *(u8 **)(e + 0x54) = e + 0x1A8;
        *(u8 **)(e + 0x58) = e + 0x1B4;
        *(u8 *)(e + 0x50) = 1;
        *(u8 **)(e + 0x5C) = e + 0x1C0;
        e += sizeof(Debris);
    }
    return 1;
}

s32 Debris_Shutdown(void) {
    Debris *e = gDebris;
    u32 i;

    for (i = 0; i < 8; i++, e++) {
        if (e->active == 1) {
            Coll_Unregister(e->colHead);
            e->active = 0;
        }
    }
    return 1;
}

void Debris_Update(void) {
    Debris *e = gDebris;
    u32 i;

    for (i = 0; i < 8; i++, e++) {
        if (e->active != 0) {
            RigidBody_Integrate(&e->body, 0.01f);
            Mtx3_Orthonormalize(&e->body.r);
        }
    }
}

void Debris_Draw(void) {
    Debris *e = gDebris;
    u32 i;
    s32 one;

    for (i = 0, one = 1; i < 8; e++, i++) {
        if (e->active == one) {
            svcModelSetPartTransform(e->carId, e->partIdx, e->body.pos, &e->body.r);
        }
    }
}

void Debris_SpawnFromCar(Car *c) {
    Vec3f d;
    Vec3f col = { 0.0f, 0.0f, 0.0f };
    Vec3f t;
    Vec3f cr;
    Mtx3f tr;
    Mtx3f rm;
    Mtx3f r;
    Debris *p;
    CarPoint *e;
    u16 *src;
    u16 *dst;
    u32 i;
    u32 j;
    f32 len;
    f32 h;

    e = c->points;
    for (i = 0; i < c->nPoints; e++, i++) {
        p = gDebris;
        for (j = 0; j < 8; j++, p++) {
            if (p->active == 0) {
                break;
            }
        }
        if (j == 8) {
            return;
        }
        p->active = 1;
        p->carId = c->id;
        p->partIdx = i;
        h = 2.0f * e->h;
        RigidBody_Init(&p->body, 0.51813471f, e->w / 2.0f, h, h, col);
        p->body.r.m[0][0] = c->rot.m[0][0];
        p->body.r.m[0][1] = c->rot.m[0][1];
        p->body.r.m[0][2] = c->rot.m[0][2];
        p->body.r.m[1][0] = c->rot.m[1][0];
        p->body.r.m[1][1] = c->rot.m[1][1];
        p->body.r.m[1][2] = c->rot.m[1][2];
        p->body.r.m[2][0] = c->rot.m[2][0];
        p->body.r.m[2][1] = c->rot.m[2][1];
        p->body.r.m[2][2] = c->rot.m[2][2];
        d.x = e->pos.x - c->center.x;
        d.y = e->pos.y - c->center.y;
        d.z = e->pos.z - c->center.z;
        t.x = c->rot.m[0][0] * d.x + c->rot.m[0][1] * d.y + c->rot.m[0][2] * d.z;
        t.y = c->rot.m[1][0] * d.x + c->rot.m[1][1] * d.y + c->rot.m[1][2] * d.z;
        t.z = c->rot.m[2][0] * d.x + c->rot.m[2][1] * d.y + c->rot.m[2][2] * d.z;
        p->body.pos = t;
        p->body.pos.x += c->pos.x;
        p->body.pos.y += c->pos.y;
        p->body.pos.z += c->pos.z;
        d.x = e->world.x - c->pos.x;
        d.y = e->world.y - c->pos.y;
        d.z = e->world.z - c->pos.z;
        len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        len = 1.0f / len;
        d.x *= len;
        d.y *= len;
        d.z *= len;
        d.x *= (f32)svcRandRange(20) * 17.6f;
        d.y *= (f32)svcRandRange(20) * 17.6f;
        d.z *= (f32)svcRandRange(20) * 17.6f;
        d.z = (f32)svcRandRange(30) * 17.6f;
        t.x = e->world.x - c->pos.x;
        t.y = e->world.y - c->pos.y;
        t.z = e->world.z - c->pos.z;
        cr.x = c->angVel.y * t.z - t.y * c->angVel.z;
        cr.y = t.x * c->angVel.z - c->angVel.x * t.z;
        cr.z = c->angVel.x * t.y - t.x * c->angVel.y;
        p->body.vel.x = c->vel.x + cr.x;
        p->body.vel.y = c->vel.y + cr.y;
        p->body.vel.z = c->vel.z + cr.z;
        p->body.vel.x += d.x;
        p->body.vel.y += d.y;
        p->body.vel.z += d.z;
        p->body.mom.x = p->body.vel.x * p->body.mass;
        p->body.mom.y = p->body.vel.y * p->body.mass;
        p->body.mom.z = p->body.vel.z * p->body.mass;
        p->body.w.x = c->rot.m[0][0];
        p->body.w.y = c->rot.m[1][0];
        p->body.w.z = c->rot.m[2][0];
        p->body.w.x *= e->rate;
        p->body.w.y *= e->rate;
        p->body.w.z *= e->rate;
        tr.m[0][0] = p->body.r.m[0][0];
        tr.m[0][1] = p->body.r.m[1][0];
        tr.m[0][2] = p->body.r.m[2][0];
        tr.m[1][0] = p->body.r.m[0][1];
        tr.m[1][1] = p->body.r.m[1][1];
        tr.m[1][2] = p->body.r.m[2][1];
        tr.m[2][0] = p->body.r.m[0][2];
        tr.m[2][1] = p->body.r.m[1][2];
        tr.m[2][2] = p->body.r.m[2][2];
        rm.m[0][0] = p->body.r.m[0][0] * p->body.inertia.m[0][0] + p->body.r.m[0][1] * p->body.inertia.m[1][0] + p->body.r.m[0][2] * p->body.inertia.m[2][0];
        rm.m[0][1] = p->body.r.m[0][0] * p->body.inertia.m[0][1] + p->body.r.m[0][1] * p->body.inertia.m[1][1] + p->body.r.m[0][2] * p->body.inertia.m[2][1];
        rm.m[0][2] = p->body.r.m[0][0] * p->body.inertia.m[0][2] + p->body.r.m[0][1] * p->body.inertia.m[1][2] + p->body.r.m[0][2] * p->body.inertia.m[2][2];
        rm.m[1][0] = p->body.r.m[1][0] * p->body.inertia.m[0][0] + p->body.r.m[1][1] * p->body.inertia.m[1][0] + p->body.r.m[1][2] * p->body.inertia.m[2][0];
        rm.m[1][1] = p->body.r.m[1][0] * p->body.inertia.m[0][1] + p->body.r.m[1][1] * p->body.inertia.m[1][1] + p->body.r.m[1][2] * p->body.inertia.m[2][1];
        rm.m[1][2] = p->body.r.m[1][0] * p->body.inertia.m[0][2] + p->body.r.m[1][1] * p->body.inertia.m[1][2] + p->body.r.m[1][2] * p->body.inertia.m[2][2];
        rm.m[2][0] = p->body.r.m[2][0] * p->body.inertia.m[0][0] + p->body.r.m[2][1] * p->body.inertia.m[1][0] + p->body.r.m[2][2] * p->body.inertia.m[2][0];
        rm.m[2][1] = p->body.r.m[2][0] * p->body.inertia.m[0][1] + p->body.r.m[2][1] * p->body.inertia.m[1][1] + p->body.r.m[2][2] * p->body.inertia.m[2][1];
        rm.m[2][2] = p->body.r.m[2][0] * p->body.inertia.m[0][2] + p->body.r.m[2][1] * p->body.inertia.m[1][2] + p->body.r.m[2][2] * p->body.inertia.m[2][2];
        r.m[0][0] = rm.m[0][0] * tr.m[0][0] + rm.m[0][1] * tr.m[1][0] + rm.m[0][2] * tr.m[2][0];
        r.m[0][1] = rm.m[0][0] * tr.m[0][1] + rm.m[0][1] * tr.m[1][1] + rm.m[0][2] * tr.m[2][1];
        r.m[0][2] = rm.m[0][0] * tr.m[0][2] + rm.m[0][1] * tr.m[1][2] + rm.m[0][2] * tr.m[2][2];
        r.m[1][0] = rm.m[1][0] * tr.m[0][0] + rm.m[1][1] * tr.m[1][0] + rm.m[1][2] * tr.m[2][0];
        r.m[1][1] = rm.m[1][0] * tr.m[0][1] + rm.m[1][1] * tr.m[1][1] + rm.m[1][2] * tr.m[2][1];
        r.m[1][2] = rm.m[1][0] * tr.m[0][2] + rm.m[1][1] * tr.m[1][2] + rm.m[1][2] * tr.m[2][2];
        r.m[2][0] = rm.m[2][0] * tr.m[0][0] + rm.m[2][1] * tr.m[1][0] + rm.m[2][2] * tr.m[2][0];
        r.m[2][1] = rm.m[2][0] * tr.m[0][1] + rm.m[2][1] * tr.m[1][1] + rm.m[2][2] * tr.m[2][1];
        r.m[2][2] = rm.m[2][0] * tr.m[0][2] + rm.m[2][1] * tr.m[1][2] + rm.m[2][2] * tr.m[2][2];
        t.x = r.m[0][0] * p->body.w.x + r.m[0][1] * p->body.w.y + r.m[0][2] * p->body.w.z;
        t.y = r.m[1][0] * p->body.w.x + r.m[1][1] * p->body.w.y + r.m[1][2] * p->body.w.z;
        t.z = r.m[2][0] * p->body.w.x + r.m[2][1] * p->body.w.y + r.m[2][2] * p->body.w.z;
        p->body.am = t;
        p->colKind = 6;
        dst = p->rooms;
        src = c->roomObj->rooms;
        if (c->state != 1) {
            src += i;
        }
        *dst = *src;
        p->colRot.m[0][0] = p->body.r.m[0][0];
        p->colRot.m[0][1] = p->body.r.m[0][1];
        p->colRot.m[0][2] = p->body.r.m[0][2];
        p->colRot.m[1][0] = p->body.r.m[1][0];
        p->colRot.m[1][1] = p->body.r.m[1][1];
        p->colRot.m[1][2] = p->body.r.m[1][2];
        p->colRot.m[2][0] = p->body.r.m[2][0];
        p->colRot.m[2][1] = p->body.r.m[2][1];
        p->colRot.m[2][2] = p->body.r.m[2][2];
        p->colPos.x = p->body.pos.x + p->body.centerOffset.x;
        p->colPos.y = p->body.pos.y + p->body.centerOffset.y;
        p->colPos.z = p->body.pos.z + p->body.centerOffset.z;
        p->colHalfX = e->w * 0.5f;
        p->colHalfY = e->h * 0.5f;
        p->colHalfZ = e->h * 0.5f;
        p->colRadius = e->h * 0.5f;
        Coll_Register(p->colHead);
    }
}

void Debris_RemoveForCar(Car *car) {
    Debris *e = gDebris;
    u32 i;

    for (i = 0; i < 8; e++, i++) {
        if (e->active == 1 && e->carId == car->id) {
            Coll_Unregister(e->colHead);
            e->active = 0;
        }
    }
}

void Car_StartCrash(Car *p, u8 id, u8 flip);
/* Crashes the car when the impact speed along the contact normal exceeds a threshold that grows with
 * its k53C factor (clamped to [0.25, 4]) and the normal's alignment with the car's forward axis. */
void Car_CheckCrashContact(Contact *h) {
    Car *car;
    Vec3f fwd;
    f32 s;
    f32 d;
    f32 speed;
    f32 limit;
    f32 nx;
    f32 ny;
    f32 nz;

    car = h->o->owner;
    s = MIN(MAX(car->k53C, 0.25f), 4.0f);
    fwd.x = car->rot.m[0][2];
    fwd.y = car->rot.m[1][2];
    fwd.z = car->rot.m[2][2];
    nx = h->n.x;
    ny = h->n.y;
    nz = h->n.z;
    d = nx * fwd.x + ny * fwd.y + nz * fwd.z;
    d = MAX(d, 0.0f);
    s += d;
    speed = -(car->vel.x * nx + car->vel.y * ny + car->vel.z * nz);
    if (s < 1.0f) {
        limit = (s - 0.25f) * 938.6667f + -704.0f + 2112.0f;
    } else {
        limit = (s - 1.0f) * 821.3333f + 0.0f + 2112.0f;
    }
    if (limit < speed) {
        Car_StartCrash(car, 0, 0);
    }
}

void TrackObj_Smash(void *, f32, f32, f32);
void Car_CheckCrashPair(Collider **pair, u8 which) {
    Collider *a;
    Collider *b;
    Car *car;
    Car *other;
    f32 s;
    f32 f;
    f32 dist;
    f32 th;
    s32 fl;
    Vec3f d;

    a = which == 0 ? pair[0] : pair[1];
    b = which == 0 ? pair[1] : pair[0];
    car = a->owner;
    other = b->owner;
    f = car->k53C;
    s = MIN(MAX(f, 0.25f), 4.0f);
    if (b->kind == 6) {
        return;
    }
    if (other != NULL && (other->pickupFx[2] != 0 || (other->pickupFx[3] != 0 && ((Collider *)car->roomObj)->kind == 4))) {
        Car_StartCrash(car, 0, 0);
        return;
    }
    fl = b->flags;
    if (fl & 8) {
        Car_StartCrash(car, 0, 0);
        return;
    }
    if (fl & 2) {
        if (b->weight < 10000 || car->pickupFx[1] != 0 || (car->w540 & 1)) {
            TrackObj_Smash(b, a->body->vel.x, a->body->vel.y, a->body->vel.z);
            return;
        }
    } else if (fl & 4) {
        if ((car->pickupFx[2] == 0) & (s < 3.9f)) {
            car->impulse.z += (f32)b->weight * 264.0f / 100.0f * car->scale;
        }
        TrackObj_Smash(b, a->body->vel.x, a->body->vel.y, a->body->vel.z);
    }
    if (car->pickupFx[2] != 0 || car->pickupFx[3] != 0) {
        return;
    }
    if (b->body != NULL) {
        d.x = car->vel.x - b->body->vel.x;
        d.y = car->vel.y - b->body->vel.y;
        d.z = car->vel.z - b->body->vel.z;
    } else {
        d = car->vel;
    }
    dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (s < 1.0f) {
        th = (s - 0.25f) * 938.6667f + -704.0f + 2112.0f;
    } else {
        th = (s - 1.0f) * 821.3333f + 0.0f + 2112.0f;
    }
    if (th < dist) {
        Car_StartCrash(car, 0, 0);
        return;
    }
}

typedef struct { u16 kind; u8 id; u8 idx; s8 rot[6]; s16 pos[3]; } DebrisReplayRec;
/* Packs the active parts into 16-byte records (two rotation rows as s8, position as s16); returns the
 * bytes written, 0 if out (size bytes) is too small. */
u32 Debris_SaveReplay(DebrisReplayRec *out, u32 size) {
    u32 n;
    Debris *e;
    u32 i;
    DebrisReplayRec *r;
    s32 v;

    n = 0;
    for (e = gDebris, i = 0; i < 8; e++, i++) {
        if (e->active == 0) {
            continue;
        }
        n += sizeof(DebrisReplayRec);
        if (size < n) {
            return 0;
        }
        r = out++;
        r->kind = e->active;
        v = e->body.r.m[0][0] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        r->rot[0] = v;
        v = e->body.r.m[0][1] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        r->rot[1] = v;
        v = e->body.r.m[0][2] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        r->rot[2] = v;
        v = e->body.r.m[1][0] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        r->rot[3] = v;
        v = e->body.r.m[1][1] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        r->rot[4] = v;
        v = e->body.r.m[1][2] * 127.0f;
        if (v < -127) {
            v = -127;
        }
        if (v > 127) {
            v = 127;
        }
        r->rot[5] = v;
        r->pos[0] = e->body.pos.x;
        r->pos[1] = e->body.pos.y;
        r->pos[2] = e->body.pos.z;
        if (e->active == 1) {
            r->id = e->carId;
            r->idx = e->partIdx;
        }
    }
    if (n == 0) {
        return (size >= 4) ? 4 : 0;
    }
    return n;
}

/* Restores the parts from Debris_SaveReplay records; the third rotation row is rebuilt as the cross
 * product of the first two. A 4-byte block means no parts. */
void Debris_LoadReplay(DebrisReplayRec *in, u32 size) {
    Debris *e;
    u32 i;

    if (size == 4) {
        for (i = 0; i < 8; i++) {
            gDebris[i].active = 0;
        }
    } else {
        for (e = gDebris, i = 0; i < 8; e++, i++) {
            if (i * sizeof(DebrisReplayRec) < size) {
                e->active = in->kind;
                e->body.r.m[0][0] = in->rot[0] / 127.0f;
                e->body.r.m[0][1] = in->rot[1] / 127.0f;
                e->body.r.m[0][2] = in->rot[2] / 127.0f;
                e->body.r.m[1][0] = in->rot[3] / 127.0f;
                e->body.r.m[1][1] = in->rot[4] / 127.0f;
                e->body.r.m[1][2] = in->rot[5] / 127.0f;
                VEC3_CROSS(*(Vec3f *)e->body.r.m[2], *(Vec3f *)e->body.r.m[0], *(Vec3f *)e->body.r.m[1]);
                e->body.pos.x = in->pos[0];
                e->body.pos.y = in->pos[1];
                e->body.pos.z = in->pos[2];
                if (e->active == 1) {
                    e->carId = in->id;
                    e->partIdx = in->idx;
                }
                in++;
            } else {
                e->active = 0;
            }
        }
    }
}
