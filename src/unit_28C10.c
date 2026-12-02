#include "common.h"
#include "ultra64.h"
#include "include_asm.h"
#include "car.h"
#include "race.h"
#include "physics.h"
typedef struct { u8 b; u8 pad[3]; s32 w[6]; } E1C8_;
extern E1C8_ D_800F316C[];
extern u8 (*svcRandRange)(u8);
extern s32 gLangText[];
extern char D_8010080C[];
typedef struct Lnk89_ { s32 *obj; s32 x; struct Lnk89_ *next; } Lnk89_;
typedef struct { u8 *def; s32 t; u8 pad8; u8 hold; } Tmr89_;
typedef struct { s32 pad0; u8 id; u8 pad5[3]; s32 on; s32 t; u8 fired; u8 pad11[7]; } Evt18_;
typedef struct { u8 p0[0x34]; s32 flags; f32 f[0x18]; Vec3f v; f32 fA4; u8 col[4]; } P_8010;
extern u16 D_800F302A;
extern u16 D_800F302C;
extern s16 D_800F302E;
extern s16 D_800F3030;
extern s16 D_800F3032;
extern s16 D_800F3034;
void Hud_ShowTurbosGained(u8, s32);
void Stats_PickupCollectedNop(u8, s32);
void Car_ApplyPickup(u8 *arg0, u8 *arg1);
extern void (*audSfxPlay)(s32, s32, f32, f32);
void RefList_Add(Lnk89_ **, s32 *);
void *Memory_Alloc(u32 size);
u8 *Pickup_PickDef(u8 *);
s32 Pickup_GetHudIcon(u8 *);
extern Evt18_ *gPickupSpawns;
extern u32 gPickupSpawnCount;
extern void (*svcTrackSetEntityVisible)(u8, s32, f32);
s32 RaceClock_Get(void);
extern Lnk89_ **gCarPickups[];
void RefList_Release(Lnk89_ **, s32 *);
void Memory_Free(void *);
s32 Car_ComputeMass(void *);
extern s32 (*D_80141768)(u8,s32);



void Car_ApplyPickup(u8 *arg0, u8 *arg1) {
    P_8010 *p = (P_8010 *)arg0;
    Car *c = (Car *)arg1;
    Vec3f v;
    Vec3f d;
    Vec3f t;

    if (c->state != 2) {
        return;
    }
    v.x = p->v.x * c->scale;
    v.y = p->v.y * c->scale;
    v.z = p->v.z * c->scale;
    t.x = c->rot.m[0][0] * v.x + c->rot.m[0][1] * v.y + c->rot.m[0][2] * v.z;
    t.y = c->rot.m[1][0] * v.x + c->rot.m[1][1] * v.y + c->rot.m[1][2] * v.z;
    t.z = c->rot.m[2][0] * v.x + c->rot.m[2][1] * v.y + c->rot.m[2][2] * v.z;
    d = t;
    c->impulse.x = d.x + c->impulse.x;
    c->impulse.y = d.y + c->impulse.y;
    c->impulse.z = d.z + c->impulse.z;
    c->k4CC *= p->fA4;
    c->col[0] += p->col[0];
    c->col[1] += p->col[1];
    c->col[2] += p->col[2];
    c->col[3] += p->col[3];
    c->k[0] *= p->f[0];
    c->k[1] *= p->f[1];
    c->k[2] *= p->f[2];
    c->k[3] *= p->f[3];
    c->k[4] *= p->f[4];
    c->k[5] *= p->f[5];
    c->k[6] *= p->f[6];
    c->k[7] *= p->f[7];
    c->k[8] *= p->f[8];
    c->k[9] *= p->f[9];
    c->k[10] *= p->f[13];
    c->k[11] *= p->f[14];
    c->k[13] *= p->f[15];
    c->k[14] *= p->f[16];
    c->k[16] *= p->f[17];
    c->k[17] *= p->f[18];
    c->k[19] *= p->f[19];
    c->k[20] *= p->f[20];
    c->k[22] *= p->f[11];
    c->k530 *= p->f[10];
    c->k[23] *= p->f[12];
    c->engine.maxRpm *= p->f[21];
    c->engine.minRpm *= p->f[22];
    c->engine.peakTorque *= p->f[23];
    if (p->flags & 8) {
        c->pickupFx[1] = 1;
    }
    if (p->flags & 0x10) {
        c->pickupFx[2] = 1;
        c->k53C *= 10.0f;
    }
    if (p->flags & 0x20) {
        c->pickupFx[3] = 1;
    }
    if (p->flags & 0x40) {
        c->pickupFx[4] = 1;
    }
    if (p->flags & 1) {
        c->pickupFx[0] = 1;
    }
    if (p->flags & 2) {
        D_80141768(c->id, 1);
    }
    if ((p->flags & 4) && c->turbos < 10) {
        Hud_ShowTurbosGained(c->id, 1);
        c->turbos++;
    }
    if (c->flags & 1) {
        if (p->flags & 0x01000000) {
            if (c->id == 0) {
                D_800F302E = D_800F302A;
            } else if (c->id == 1) {
                D_800F3030 = D_800F302A;
            }
        }
        if (p->flags & 0x02000000) {
            if (c->id == 0) {
                D_800F3032 = D_800F302C;
            } else if (c->id == 1) {
                D_800F3034 = D_800F302C;
            }
        }
        if (p->flags & 0x04000000) {
            Stats_PickupCollectedNop(c->id, 3);
        }
        if (p->flags & 0x08000000) {
            Stats_PickupCollectedNop(c->id, 4);
        }
        if (p->flags & 0x10000000) {
            Stats_PickupCollectedNop(c->id, 5);
        }
        if (p->flags & 0x20000000) {
            Stats_PickupCollectedNop(c->id, 6);
        }
        if (p->flags & 0x40000000) {
            Stats_PickupCollectedNop(c->id, 7);
        }
        if (p->flags & 0x80000000) {
            Stats_PickupCollectedNop(c->id, 8);
        }
    }
    Car_ComputeMass(c);
    c->scale = c->k[0];
    c->invScale = 1.0f / c->k[0];
}

void Car_RemovePickup(P_8010 *p, Car *c) {
    if (c->state == 2) {
        c->k4CC /= p->fA4;
        c->col[0] -= p->col[0];
        c->col[1] -= p->col[1];
        c->col[2] -= p->col[2];
        c->col[3] -= p->col[3];
        c->k[0] /= p->f[0];
        c->k[1] /= p->f[1];
        c->k[2] /= p->f[2];
        c->k[3] /= p->f[3];
        c->k[4] /= p->f[4];
        c->k[5] /= p->f[5];
        c->k[6] /= p->f[6];
        c->k[7] /= p->f[7];
        c->k[8] /= p->f[8];
        c->k[9] /= p->f[9];
        c->k[10] /= p->f[13];
        c->k[11] /= p->f[14];
        c->k[13] /= p->f[15];
        c->k[14] /= p->f[16];
        c->k[16] /= p->f[17];
        c->k[17] /= p->f[18];
        c->k[19] /= p->f[19];
        c->k[20] /= p->f[20];
        c->k[22] /= p->f[11];
        c->k530 /= p->f[10];
        c->k[23] /= p->f[12];
        c->engine.maxRpm /= p->f[21];
        c->engine.minRpm /= p->f[22];
        c->engine.peakTorque /= p->f[23];
        if (p->flags & 8) {
            c->pickupFx[1] = 0;
        }
        if (p->flags & 0x10) {
            c->pickupFx[2] = 0;
            c->k53C /= 10.0f;
        }
        if (p->flags & 0x20) {
            c->pickupFx[3] = 0;
        }
        if (p->flags & 0x40) {
            c->pickupFx[4] = 0;
        }
        if (p->flags & 1) {
            c->pickupFx[0] = 0;
        }
        if (p->flags & 2) {
            D_80141768(c->id, 0);
        }
        Car_ComputeMass(c);
        c->scale = c->k[0];
        c->invScale = 1.0f / c->k[0];
    }
}

extern u8 __ctype[];
s32 strcmp(const char *, const char *);
inline s32 Str_EqualNoCase(u8 *a, u8 *b) {
    char bufA[128];
    char bufB[128];
    s32 i;

    for (i = 0; *a != 0; a++) {
        if (__ctype[*a] & 4) {
            bufA[i++] = *a - 0x20;
        } else {
            bufA[i++] = *a;
        }
    }
    bufA[i] = 0;
    for (i = 0; *b != 0; b++) {
        if (__ctype[*b] & 4) {
            bufB[i++] = *b - 0x20;
        } else {
            bufB[i++] = *b;
        }
    }
    bufB[i] = 0;
    return strcmp(bufA, bufB) == 0;
}

extern u8 D_80100720[];
extern Lnk89_ **D_80118488;
extern u8 (*svcTrackLoadDup)(u8 *, void *);
s32 PickupModel_Load(u8 *s) {
    Lnk89_ *n;
    u8 found;
    void *obj;

    if (Str_EqualNoCase(s, D_80100720)) {
        return 0;
    }
    found = 0;
    n = *D_80118488;
    while (n != NULL && !found) {
        if (Str_EqualNoCase(s, (u8 *)n->obj)) {
            found = 1;
        }
        n = n->next;
    }
    if (found) {
        return 0;
    }
    obj = Memory_Alloc(0xB0);
    RefList_Add(D_80118488, obj);
    if (svcTrackLoadDup(s, obj)) {
        return 1;
    }
    RefList_Release(D_80118488, obj);
    Memory_Free(obj);
    return 0;
}

extern u8 D_80100720[];
extern u8 D_80100728[];
extern u8 D_80100730[];
extern u8 D_80100738[];
extern u8 D_80100744[];
extern u8 D_8010074C[];
extern u8 D_80100754[];
extern u8 D_8010075C[];
extern u8 D_80100764[];
extern u8 D_8010076C[];
extern u8 D_80100774[];
extern u8 D_8010077C[];

s32 Pickup_TypeFromName(u8 *name) {
    if (Str_EqualNoCase(name, D_80100728)) { /* "turbo" */
        return 1;
    }
    if (Str_EqualNoCase(name, D_80100730)) { /* "brakes" */
        return 2;
    }
    if (Str_EqualNoCase(name, D_80100738)) { /* "handling" */
        return 3;
    }
    if (Str_EqualNoCase(name, D_80100744)) { /* "gyro" */
        return 4;
    }
    if (Str_EqualNoCase(name, D_8010074C)) { /* "sticky" */
        return 5;
    }
    if (Str_EqualNoCase(name, D_80100720)) { /* "random" */
        return 6;
    }
    if (Str_EqualNoCase(name, D_80100754)) { /* "stealth" */
        return 7;
    }
    if (Str_EqualNoCase(name, D_8010075C)) { /* "boing" */
        return 8;
    }
    if (Str_EqualNoCase(name, D_80100764)) { /* "steel" */
        return 9;
    }
    if (Str_EqualNoCase(name, D_8010076C)) { /* "rubber" */
        return 10;
    }
    if (Str_EqualNoCase(name, D_80100774)) { /* "points" */
        return 12;
    }
    if (Str_EqualNoCase(name, D_8010077C)) { /* "4x4" */
        return 11;
    }
    return 0;
}

extern u8 D_800F3028;
extern s32 D_800FA07C[][3];
extern s32 D_800FA0AC[][3];
extern u32 (*svcTrackGetEntityCount)(void);
extern void (*svcTrackGetEntity)(u32, Vec3f *, f32 *, char *);
Lnk89_ **RefList_New(void);
void CollShape_InitBox(Vec3i *, Vec3f, Vec3f, f32 *, s32);
void Coll_Register(Collider *o);
/* Creates the per-car pickup lists and one collision box per track pickup spawn. */
u8 Pickup_Init(RaceSetup *cfg) {
    Vec3f pos;
    char name[80];
    f32 m[9];
    Vec3f dims;
    f32 size;
    Collider *c;
    u32 i;

    for (i = 0; i < 6; i++) {
        gCarPickups[i] = RefList_New();
    }
    D_800F302A = D_800FA07C[cfg->cup][cfg->track - 1];
    D_800F302C = D_800FA0AC[cfg->cup][cfg->track - 1];
    D_800F302E = -1;
    D_800F3030 = -1;
    D_800F3032 = -1;
    D_800F3034 = -1;
    D_80118488 = RefList_New();
    gPickupSpawnCount = svcTrackGetEntityCount();
    gPickupSpawns = Memory_Alloc(gPickupSpawnCount * sizeof(Evt18_));
    for (i = 0; i < gPickupSpawnCount; i++) {
        svcTrackGetEntity(i, &pos, &size, name);
        c = Memory_Alloc(sizeof(Collider));
        memset(c, 0, sizeof(Collider));
        m[0] = m[1] = m[2] = m[3] = m[4] = m[5] = m[6] = m[7] = m[8] = 0.0f;
        m[0] = m[4] = m[8] = 1.0f;
        dims.x = size;
        dims.y = size;
        dims.z = size;
        CollShape_InitBox(&c->pos, dims, pos, m, 0);
        c->kind = 5;
        *(Evt18_ **)((u8 *)c + 0x68) = &gPickupSpawns[i];
        Coll_Register(c);
        *(Collider **)((u8 *)&gPickupSpawns[i] + 0x14) = c;
        gPickupSpawns[i].pad0 = (s32)Memory_Alloc(strlen(name) + 1);
        strcpy((char *)gPickupSpawns[i].pad0, name);
        gPickupSpawns[i].id = i;
        gPickupSpawns[i].on = Pickup_TypeFromName((u8 *)gPickupSpawns[i].pad0);
        gPickupSpawns[i].fired = 1;
        PickupModel_Load((u8 *)name);
    }
    for (i = 0; i < 6; i++) {
        Car_Get(i)->pickupIcon = 0;
    }
    D_800F3028 = 1;
    return 1;
}

extern u8 D_800F3028;
void Coll_Unregister(void *);
void CollShape_Free(void *);
void RefList_Free(Lnk89_ **);

static inline void SetBit64(u32 *words, s16 bit) {
    if (bit >= 0) {
        if (bit < 32) {
            words[0] |= 1 << bit;
        } else if (bit < 64) {
            words[1] |= 1 << (bit - 32);
        }
    }
}

u8 Pickup_Shutdown(RaceResult *res) {
    u32 i;
    Lnk89_ ***pp;
    Lnk89_ *n;
    void *x;

    if (D_800F3028 != 0) {
        D_800F3028 = 0;
        SetBit64((u32 *)((u8 *)res + 4), (s16)D_800F302E);
        SetBit64((u32 *)((u8 *)res + 4), (s16)D_800F3032);
        SetBit64((u32 *)((u8 *)res + 0xC), (s16)D_800F3030);
        SetBit64((u32 *)((u8 *)res + 0xC), (s16)D_800F3034);

        if (gPickupSpawns != NULL) {
            for (i = 0; i < gPickupSpawnCount; i++) {
                Coll_Unregister(*(void **)((u8 *)&gPickupSpawns[i] + 0x14));
                CollShape_Free((u8 *)*(void **)((u8 *)&gPickupSpawns[i] + 0x14) + 0xC);
                if (gPickupSpawns[i].pad0 != 0) {
                    Memory_Free((void *)gPickupSpawns[i].pad0);
                    Memory_Free(*(void **)((u8 *)&gPickupSpawns[i] + 0x14));
                    gPickupSpawns[i].pad0 = 0;
                    *(void **)((u8 *)&gPickupSpawns[i] + 0x14) = NULL;
                }
            }
            Memory_Free(gPickupSpawns);
            gPickupSpawns = NULL;
        }

        pp = gCarPickups;
        do {
            /* TODO(match-debt): pinning p to a0 keeps the original allocation (49 words differ without it). */
            register Lnk89_ **p asm("$4") = *pp;
            if (p != NULL) {
                for (n = *p; n != NULL; ) {
                    x = n->obj;
                    n = n->next;
                    Memory_Free(x);
                }
                RefList_Free(*pp);
                *pp = NULL;
            }
            pp++;
        } while (pp < gCarPickups + 6);

        for (n = *D_80118488; n != NULL; ) {
            x = n->obj;
            n = n->next;
            Memory_Free(x);
        }
        RefList_Free(D_80118488);
    }
    return 1;
}

extern u8 D_80100780[];
extern u8 D_80100788[];
char *strcpy(char *, const char *);

static inline void Pickup_PickRandomName(u8 *dst) {
    Lnk89_ *m;
    s32 cnt;
    s32 k;
    s32 r;

    cnt = 0;
    for (m = *D_80118488; m != NULL; m = m->next) {
        cnt++;
    }
    r = ((s32 (*)(s32))svcRandRange)(cnt);
    for (k = 0, m = *D_80118488; m != NULL; m = m->next, k++) {
        u8 *name = (u8 *)m->obj;

        if (k == r) {
            strcpy((char *)dst, (char *)name);
            break;
        }
    }
}

u8 *Pickup_PickDef(u8 *pickup) {
    u8 **req = (u8 **)pickup;
    u8 name[0x50];
    Lnk89_ *n;

    if (Str_EqualNoCase(*req, D_80100720)) {
        do {
            Pickup_PickRandomName(name);
        } while (Str_EqualNoCase(name, D_80100780) || Str_EqualNoCase(name, D_80100788));
    } else {
        strcpy((char *)name, (char *)*req);
    }
    for (n = *D_80118488; n != NULL; n = n->next) {
        u8 *def = (u8 *)n->obj;

        if (Str_EqualNoCase(name, def)) {
            return def;
        }
    }
    return NULL;
}

void Pickup_ClearCar(u8 *o) {
    Lnk89_ *n = *gCarPickups[*o];
    s32 *x;

    while (n != NULL) {
        x = n->obj;
        n = n->next;
        Car_RemovePickup((void *)*x, o);
        RefList_Release(gCarPickups[*o], x);
        Memory_Free(x);
    }
}


s32 Pickup_GetHudIcon(u8 *name) {
    /* "turbo" is tested twice; the second string was probably meant to be another name. */
    if (Str_EqualNoCase(name, D_80100728) || Str_EqualNoCase(name, D_80100728)) { /* "turbo" */
        return 1;
    }
    if (Str_EqualNoCase(name, D_80100730)) { /* "brakes" */
        return 2;
    }
    if (Str_EqualNoCase(name, D_80100738)) { /* "handling" */
        return 3;
    }
    if (Str_EqualNoCase(name, D_80100744)) { /* "gyro" */
        return 4;
    }
    if (Str_EqualNoCase(name, D_8010074C)) { /* "sticky" */
        return 5;
    }
    if (Str_EqualNoCase(name, D_80100720)) { /* "random" */
        return 6;
    }
    if (Str_EqualNoCase(name, D_80100754)) { /* "stealth" */
        return 7;
    }
    if (Str_EqualNoCase(name, D_8010075C)) { /* "boing" */
        return 8;
    }
    if (Str_EqualNoCase(name, D_80100764)) { /* "steel" */
        return 9;
    }
    if (Str_EqualNoCase(name, D_8010076C)) { /* "rubber" */
        return 10;
    }
    if (Str_EqualNoCase(name, D_80100774)) { /* "points" */
        return 12;
    }
    if (Str_EqualNoCase(name, D_8010077C)) { /* "4x4" */
        return 11;
    }
    return 0;
}

s32 Pickup_Collect(u8 *o, u8 *q) {
    u8 *d;
    Tmr89_ *t;
    Lnk89_ *l;
    Lnk89_ *m;
    s32 n;
    Tmr89_ *nt;
    s32 r;

    if (q[0x10] == 0) {
        return 0;
    }
    d = Pickup_PickDef(q);
    if (d == NULL) {
        return 0;
    }

    l = *gCarPickups[*o];
    while (l != NULL) {
        t = (Tmr89_ *) l->obj;
        l = l->next;
        Car_RemovePickup(t->def, o);
        RefList_Release(gCarPickups[*o], (s32 *) t);
        Memory_Free(t);
    }

    m = *gCarPickups[*o];
    n = 0;
    while (m != NULL) {
        n += (((Tmr89_ *) m->obj)->hold != 0);
        m = m->next;
    }

    if (n == 0) {
        nt = Memory_Alloc(0xC);
        nt->t = RaceClock_Get();
        nt->def = d;
        nt->hold = d[0xAC];
        nt->pad8 = *(s32 *) (d + 0x30);
        if (d[0xAC] != 0) {
            m = *gCarPickups[*o];
            while (m != NULL) {
                t = (Tmr89_ *) m->obj;
                m = m->next;
                if (t->hold != 0) {
                    Car_RemovePickup(t->def, o);
                    RefList_Release(gCarPickups[*o], (s32 *) t);
                    Memory_Free(t);
                    break;
                }
            }
        }
        RefList_Add(gCarPickups[*o], (s32 *) nt);
        if (nt->hold == 0) {
            Car_ApplyPickup(d, Car_Get(*o));
        }
        svcTrackSetEntityVisible(q[4], 0, 0.0f);
        r = Pickup_GetHudIcon(d);
        *(s32 *) (o + 0x6DC) = r;
        if (r == 1) {
            *(s32 *) (o + 0x6DC) = 0;
        }
        if (*(s32 *) (o + 4) & 3) {
            audSfxPlay(0x18, 0, 1.0f, 1.0f);
        }
    }
    *(s32 *) (q + 0xC) = RaceClock_Get();
    q[0x10] = 0;
    return 1;
}

void Pickup_Update(void) {
    s32 now;
    u32 i;
    s32 n;
    Lnk89_ *l;
    Lnk89_ *next;
    Tmr89_ *t;
    Car *p;

    now = RaceClock_Get();
    for (i = 0; i < 6; i++) {
        p = Car_Get(i);
        l = *gCarPickups[i];
        n = 0;
        while (l != NULL) {
            t = (Tmr89_ *) l->obj;
            next = l->next;
            n++;
            if (t->hold == 1) {
                t->t = RaceClock_Get();
            } else if ((u32) (now - t->t) > (u32) (*(s32 *) (t->def + 0x2C) * 1000)) {
                Car_RemovePickup(t->def, p);
                RefList_Release(gCarPickups[i], (s32 *) t);
                Memory_Free(t);
            }
            l = next;
        }
        if (n == 0) {
            p->pickupIcon = 0;
        }
    }
    for (i = 0; i < gPickupSpawnCount; i++) {
        if (gPickupSpawns[i].fired == 0 && (u32) (now - gPickupSpawns[i].t) > 10000 && gPickupSpawns[i].on != 0) {
            gPickupSpawns[i].fired = 1;
            svcTrackSetEntityVisible(gPickupSpawns[i].id, 1, 1.0f);
        }
    }
}

extern u8 D_800F3040[];
extern u8 D_800F3074[];
extern s32 D_800F30A8[];

void Trick_Evaluate(s32 pitchA, s32 pitchB, s32 rollA, s32 rollB, s32 yawA, s32 yawB,
                    u32 airTime, u8 *outTurbos, s16 *outTrick, s32 *outPts) {
    s32 pts = 0;
    s16 tricks[4] = { -1, -1, -1, -1 };
    u8 counts[3] = { 0, 0, 0 };
    u8 turbos = 0;
    u8 combo;
    s32 a;
    s32 b;
    s32 absA;
    s32 absB;
    s32 val;
    u8 best;
    u8 i;

    if (airTime >= 1000) {
        if (airTime < 2000) {
            tricks[0] = 0;
            pts = D_800F30A8[0];
            turbos = D_800F3074[0];
        } else if (airTime < 3000) {
            tricks[0] = 1;
            pts = D_800F30A8[1];
            turbos = D_800F3074[1];
        } else if (airTime < 4000) {
            tricks[0] = 2;
            pts = D_800F30A8[2];
            turbos = D_800F3074[2];
        } else {
            tricks[0] = 3;
            pts = (airTime / 1000) * D_800F30A8[3];
            turbos = D_800F3074[3];
        }
    }

    combo = 0;
    if (pitchA >= 0) {
        a = pitchA + 45;
    } else {
        a = pitchA - 45;
    }
    b = (pitchB < 0) ? (pitchB - 45) : (pitchB + 45);
    absA = a;
    absB = b;
    if (absA < 0) {
        absA = -absA;
    }
    if (absB < 0) {
        absB = -absB;
    }
    if ((a < 0 && b >= 0) || (a >= 0 && b < 0)) {
        if (absA >= 360 && absB >= 360) {
            combo = 1;
            tricks[1] = 12;
            pts += D_800F30A8[12];
            turbos += D_800F3074[12];
            val = absA + absB;
        } else {
            val = (absA < absB) ? b : a;
        }
    } else {
        val = (absA < absB) ? b : a;
    }

    if (val > 1440) {
        if (!combo) {
            tricks[1] = 11;
            counts[0] = 4;
        }
        pts += D_800F30A8[tricks[1]];
        turbos += D_800F3074[tricks[1]];
    } else if (val > 1080) {
        if (!combo) {
            tricks[1] = 10;
            counts[0] = 3;
        }
        pts += D_800F30A8[tricks[1]];
        turbos += D_800F3074[tricks[1]];
    } else if (val > 720) {
        if (!combo) {
            tricks[1] = 9;
            counts[0] = 2;
        }
        pts += D_800F30A8[tricks[1]];
        turbos += D_800F3074[tricks[1]];
    } else if (val > 360) {
        if (!combo) {
            tricks[1] = 8;
            counts[0] = 1;
        }
        pts += D_800F30A8[tricks[1]];
        turbos += D_800F3074[tricks[1]];
    } else if (val < -1440) {
        if (!combo) {
            tricks[1] = 7;
            counts[0] = 4;
        }
        pts += D_800F30A8[tricks[1]];
        turbos += D_800F3074[tricks[1]];
    } else if (val < -1080) {
        if (!combo) {
            tricks[1] = 6;
            counts[0] = 3;
        }
        pts += D_800F30A8[tricks[1]];
        turbos += D_800F3074[tricks[1]];
    } else if (val < -720) {
        if (!combo) {
            tricks[1] = 5;
            counts[0] = 2;
        }
        pts += D_800F30A8[tricks[1]];
        turbos += D_800F3074[tricks[1]];
    } else if (val < -360) {
        if (!combo) {
            tricks[1] = 4;
            counts[0] = 1;
        }
        pts += D_800F30A8[tricks[1]];
        turbos += D_800F3074[tricks[1]];
    }

    combo = 0;
    if (rollA >= 0) {
        a = rollA + 45;
    } else {
        a = rollA - 45;
    }
    b = (rollB < 0) ? (rollB - 45) : (rollB + 45);
    absA = a;
    absB = b;
    if (absA < 0) {
        absA = -absA;
    }
    if (absB < 0) {
        absB = -absB;
    }
    if (((a < 0 && b >= 0) || (a >= 0 && b < 0)) && (absA >= 360 && absB >= 360)) {
        combo = 1;
        tricks[2] = 34;
        pts += D_800F30A8[34];
        turbos += D_800F3074[34];
        val = absA + absB;
    } else if (absA < absB) {
        val = absB;
    } else {
        val = absA;
    }

    if (val > 1440) {
        if (!combo) {
            tricks[2] = 33;
            counts[1] = 4;
        }
        pts += D_800F30A8[tricks[2]];
        turbos += D_800F3074[tricks[2]];
    } else if (val > 1080) {
        if (!combo) {
            tricks[2] = 32;
            counts[1] = 3;
        }
        pts += D_800F30A8[tricks[2]];
        turbos += D_800F3074[tricks[2]];
    } else if (val > 720) {
        if (!combo) {
            tricks[2] = 31;
            counts[1] = 2;
        }
        pts += D_800F30A8[tricks[2]];
        turbos += D_800F3074[tricks[2]];
    } else if (val > 360) {
        if (!combo) {
            tricks[2] = 30;
            counts[1] = 1;
        }
        pts += D_800F30A8[tricks[2]];
        turbos += D_800F3074[tricks[2]];
    }

    combo = 0;
    if (yawA >= 0) {
        a = yawA + 45;
    } else {
        a = yawA - 45;
    }
    b = (yawB < 0) ? (yawB - 45) : (yawB + 45);
    absA = a;
    absB = b;
    if (absA < 0) {
        absA = -absA;
    }
    if (absB < 0) {
        absB = -absB;
    }
    if ((a < 0 && b >= 0) || (a >= 0 && b < 0)) {
        if (absA >= 720 && absB >= 720) {
            combo = 1;
            tricks[3] = 29;
            pts += D_800F30A8[29];
            turbos += D_800F3074[29];
            val = absA + absB;
        } else if (absA >= 360 && absB >= 360) {
            combo = 1;
            tricks[3] = 28;
            pts += D_800F30A8[28];
            turbos += D_800F3074[28];
            val = absA + absB;
        } else {
            val = absA;
            if (val < absB) {
                val = absB;
            }
        }
    } else {
        val = absA;
        if (val < absB) {
            val = absB;
        }
    }

    if (val > 2880) {
        if (!combo) {
            tricks[3] = 27;
            counts[2] = 8;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 2700) {
        if (!combo) {
            tricks[3] = 26;
            counts[2] = 7;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 2520) {
        if (!combo) {
            tricks[3] = 25;
            counts[2] = 7;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 2340) {
        if (!combo) {
            tricks[3] = 24;
            counts[2] = 6;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 2160) {
        if (!combo) {
            tricks[3] = 23;
            counts[2] = 6;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 1980) {
        if (!combo) {
            tricks[3] = 22;
            counts[2] = 5;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 1800) {
        if (!combo) {
            tricks[3] = 21;
            counts[2] = 5;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 1620) {
        if (!combo) {
            tricks[3] = 20;
            counts[2] = 4;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 1440) {
        if (!combo) {
            tricks[3] = 19;
            counts[2] = 4;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 1260) {
        if (!combo) {
            tricks[3] = 18;
            counts[2] = 3;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 1080) {
        if (!combo) {
            tricks[3] = 17;
            counts[2] = 3;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 900) {
        if (!combo) {
            tricks[3] = 16;
            counts[2] = 2;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 720) {
        if (!combo) {
            tricks[3] = 15;
            counts[2] = 2;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 540) {
        if (!combo) {
            tricks[3] = 14;
            counts[2] = 1;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    } else if (val > 360) {
        if (!combo) {
            tricks[3] = 13;
            counts[2] = 1;
        }
        pts += D_800F30A8[tricks[3]];
        turbos += D_800F3074[tricks[3]];
    }

    if ((counts[0] != 0) + (counts[1] != 0) + (counts[2] != 0) >= 2) {
        if (counts[0] > 2) {
            counts[0] = 2;
        }
        if (counts[1] > 2) {
            counts[1] = 2;
        }
        if (counts[2] > 2) {
            counts[2] = 2;
        }
        switch (counts[2] * 9 + counts[1] * 3 + counts[0]) {
            case 4:
                *outPts = pts + D_800F30A8[35];
                *outTurbos = turbos + D_800F3074[35];
                *outTrick = 35;
                break;
            case 5:
                *outPts = pts + D_800F30A8[37];
                *outTurbos = turbos + D_800F3074[37];
                *outTrick = 37;
                break;
            case 7:
                *outPts = pts + D_800F30A8[36];
                *outTurbos = turbos + D_800F3074[36];
                *outTrick = 36;
                break;
            case 8:
                *outPts = pts + D_800F30A8[38];
                *outTurbos = turbos + D_800F3074[38];
                *outTrick = 38;
                break;
            case 12:
                *outPts = pts + D_800F30A8[39];
                *outTurbos = turbos + D_800F3074[39];
                *outTrick = 39;
                break;
            case 15:
                *outPts = pts + D_800F30A8[40];
                *outTurbos = turbos + D_800F3074[40];
                *outTrick = 40;
                break;
            case 21:
                *outPts = pts + D_800F30A8[41];
                *outTurbos = turbos + D_800F3074[41];
                *outTrick = 41;
                break;
            case 24:
                *outPts = pts + D_800F30A8[42];
                *outTurbos = turbos + D_800F3074[42];
                *outTrick = 42;
                break;
            case 10:
                *outPts = pts + D_800F30A8[43];
                *outTurbos = turbos + D_800F3074[43];
                *outTrick = 43;
                break;
            case 11:
                *outPts = pts + D_800F30A8[45];
                *outTurbos = turbos + D_800F3074[45];
                *outTrick = 45;
                break;
            case 19:
                *outPts = pts + D_800F30A8[44];
                *outTurbos = turbos + D_800F3074[44];
                *outTrick = 44;
                break;
            case 20:
                *outPts = pts + D_800F30A8[46];
                *outTurbos = turbos + D_800F3074[46];
                *outTrick = 46;
                break;
            case 13:
            case 14:
            case 16:
            case 17:
            case 22:
            case 23:
            case 25:
                *outPts = pts + D_800F30A8[47];
                *outTurbos = turbos + D_800F3074[47];
                *outTrick = 47;
                break;
            case 26:
                *outPts = pts + D_800F30A8[48];
                *outTurbos = turbos + D_800F3074[48];
                *outTrick = 48;
                break;
            case 0:
            default:
                *outPts = 0;
                *outTurbos = 0;
                break;
        }
    } else {
        best = 0;
        for (i = 1; i < 4; i++) {
            if (tricks[i] != -1 && D_800F3040[tricks[best]] < D_800F3040[tricks[i]]) {
                best = i;
            }
        }
        if (tricks[best] == -1) {
            *outPts = 0;
            *outTurbos = 0;
        } else {
            *outPts = pts;
            *outTurbos = turbos;
            *outTrick = tricks[best];
        }
    }
    if (*outTurbos > 10) {
        *outTurbos = 10;
    }
}

void Trick_GetName(u16 i, char *out) {
    if (i < 49) {
        sprintf(out, D_8010080C, gLangText[D_800F316C[i].w[svcRandRange(D_800F316C[i].b)]]);
    }
}

