#include "common.h"
#include "ultra64.h"
#include "include_asm.h"
#include "car.h"
#include "race.h"
#include "physics.h"

typedef struct {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 pad[3];
    /* 0x04 */ s32 langIds[6];
} TrickNamePool; /* size = 0x1C */

typedef struct RefNode {
    /* 0x00 */ void *obj;
    /* 0x04 */ s32 refCount;
    /* 0x08 */ struct RefNode *next;
} RefNode;

typedef struct {
    /* 0x00 */ char name[0x2C];
    /* 0x2C */ s32 duration;
    /* 0x30 */ s32 param;
    /* 0x34 */ s32 flags;
    /* 0x38 */ f32 mult[0x18];
    /* 0x98 */ Vec3f impulse;
    /* 0xA4 */ f32 steerScale;
    /* 0xA8 */ u8 col[4];
    /* 0xAC */ u8 hold;
    /* 0xAD */ u8 padAD[3];
} PickupDef; /* size = 0xB0 */

typedef struct {
    /* 0x00 */ PickupDef *def;
    /* 0x04 */ s32 startTime;
    /* 0x08 */ u8 param;
    /* 0x09 */ u8 hold;
} ActivePickup; /* size = 0xC */

typedef struct {
    /* 0x00 */ char *name;
    /* 0x04 */ u8 id;
    /* 0x05 */ u8 pad5[3];
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 collectedTime;
    /* 0x10 */ u8 active;
    /* 0x11 */ u8 pad11[3];
    /* 0x14 */ Collider *coll;
} PickupSpawn; /* size = 0x18 */

extern TrickNamePool gTrickNames[];
extern u8 (*svcRandRange)(u8);
extern s32 gLangText[];
extern char sTrickNameFmt[];
extern u16 gTrackUnlockCar1;
extern u16 gTrackUnlockCar2;
extern s16 gP1UnlockCar1;
extern s16 gP2UnlockCar1;
extern s16 gP1UnlockCar2;
extern s16 gP2UnlockCar2;
void Hud_ShowTurbosGained(u8, s32);
void Stats_PickupCollectedNop(u8, s32);
void Car_ApplyPickup(PickupDef *p, Car *c);
extern void (*audSfxPlay)(s32, s32, f32, f32);
void RefList_Add(RefNode **, void *);
void *Memory_Alloc(u32 size);
PickupDef *Pickup_PickDef(PickupSpawn *);
s32 Pickup_GetHudIcon(u8 *);
extern PickupSpawn *gPickupSpawns;
extern u32 gPickupSpawnCount;
extern void (*svcTrackSetEntityVisible)(u8, s32, f32);
s32 RaceClock_Get(void);
extern RefNode **gCarPickups[];
void RefList_Release(RefNode **, void *);
void Memory_Free(void *);
s32 Car_ComputeMass(void *);
extern s32 (*svcModelSetStealth)(u8, s32);

void Car_ApplyPickup(PickupDef *p, Car *c) {
    Vec3f v;
    Vec3f d;
    Vec3f t;

    if (c->state != 2) {
        return;
    }
    v.x = p->impulse.x * c->scale;
    v.y = p->impulse.y * c->scale;
    v.z = p->impulse.z * c->scale;
    t.x = c->rot.m[0][0] * v.x + c->rot.m[0][1] * v.y + c->rot.m[0][2] * v.z;
    t.y = c->rot.m[1][0] * v.x + c->rot.m[1][1] * v.y + c->rot.m[1][2] * v.z;
    t.z = c->rot.m[2][0] * v.x + c->rot.m[2][1] * v.y + c->rot.m[2][2] * v.z;
    d = t;
    c->impulse.x = d.x + c->impulse.x;
    c->impulse.y = d.y + c->impulse.y;
    c->impulse.z = d.z + c->impulse.z;
    c->k4CC *= p->steerScale;
    c->col[0] += p->col[0];
    c->col[1] += p->col[1];
    c->col[2] += p->col[2];
    c->col[3] += p->col[3];
    c->k[0] *= p->mult[0];
    c->k[1] *= p->mult[1];
    c->k[2] *= p->mult[2];
    c->k[3] *= p->mult[3];
    c->k[4] *= p->mult[4];
    c->k[5] *= p->mult[5];
    c->k[6] *= p->mult[6];
    c->k[7] *= p->mult[7];
    c->k[8] *= p->mult[8];
    c->k[9] *= p->mult[9];
    c->k[10] *= p->mult[13];
    c->k[11] *= p->mult[14];
    c->k[13] *= p->mult[15];
    c->k[14] *= p->mult[16];
    c->k[16] *= p->mult[17];
    c->k[17] *= p->mult[18];
    c->k[19] *= p->mult[19];
    c->k[20] *= p->mult[20];
    c->k[22] *= p->mult[11];
    c->k530 *= p->mult[10];
    c->k[23] *= p->mult[12];
    c->engine.maxRpm *= p->mult[21];
    c->engine.minRpm *= p->mult[22];
    c->engine.peakTorque *= p->mult[23];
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
        svcModelSetStealth(c->id, 1);
    }
    if ((p->flags & 4) && c->turbos < 10) {
        Hud_ShowTurbosGained(c->id, 1);
        c->turbos++;
    }
    if (c->flags & 1) {
        if (p->flags & 0x01000000) {
            if (c->id == 0) {
                gP1UnlockCar1 = gTrackUnlockCar1;
            } else if (c->id == 1) {
                gP2UnlockCar1 = gTrackUnlockCar1;
            }
        }
        if (p->flags & 0x02000000) {
            if (c->id == 0) {
                gP1UnlockCar2 = gTrackUnlockCar2;
            } else if (c->id == 1) {
                gP2UnlockCar2 = gTrackUnlockCar2;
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

void Car_RemovePickup(PickupDef *p, Car *c) {
    if (c->state == 2) {
        c->k4CC /= p->steerScale;
        c->col[0] -= p->col[0];
        c->col[1] -= p->col[1];
        c->col[2] -= p->col[2];
        c->col[3] -= p->col[3];
        c->k[0] /= p->mult[0];
        c->k[1] /= p->mult[1];
        c->k[2] /= p->mult[2];
        c->k[3] /= p->mult[3];
        c->k[4] /= p->mult[4];
        c->k[5] /= p->mult[5];
        c->k[6] /= p->mult[6];
        c->k[7] /= p->mult[7];
        c->k[8] /= p->mult[8];
        c->k[9] /= p->mult[9];
        c->k[10] /= p->mult[13];
        c->k[11] /= p->mult[14];
        c->k[13] /= p->mult[15];
        c->k[14] /= p->mult[16];
        c->k[16] /= p->mult[17];
        c->k[17] /= p->mult[18];
        c->k[19] /= p->mult[19];
        c->k[20] /= p->mult[20];
        c->k[22] /= p->mult[11];
        c->k530 /= p->mult[10];
        c->k[23] /= p->mult[12];
        c->engine.maxRpm /= p->mult[21];
        c->engine.minRpm /= p->mult[22];
        c->engine.peakTorque /= p->mult[23];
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
            svcModelSetStealth(c->id, 0);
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

extern u8 sPickupNameRandom[];
extern RefNode **gPickupDefs;
extern u8 (*svcTrackLoadDup)(u8 *, void *);
s32 PickupModel_Load(u8 *s) {
    RefNode *n;
    u8 found;
    void *obj;

    if (Str_EqualNoCase(s, sPickupNameRandom)) {
        return 0;
    }
    found = 0;
    n = *gPickupDefs;
    while (n != NULL && !found) {
        if (Str_EqualNoCase(s, (u8 *)n->obj)) {
            found = 1;
        }
        n = n->next;
    }
    if (found) {
        return 0;
    }
    obj = Memory_Alloc(sizeof(PickupDef));
    RefList_Add(gPickupDefs, obj);
    if (svcTrackLoadDup(s, obj)) {
        return 1;
    }
    RefList_Release(gPickupDefs, obj);
    Memory_Free(obj);
    return 0;
}

extern u8 sPickupNameRandom[];
extern u8 sPickupNameTurbo[];
extern u8 sPickupNameBrakes[];
extern u8 sPickupNameHandling[];
extern u8 sPickupNameGyro[];
extern u8 sPickupNameSticky[];
extern u8 sPickupNameStealth[];
extern u8 sPickupNameBoing[];
extern u8 sPickupNameSteel[];
extern u8 sPickupNameRubber[];
extern u8 sPickupNamePoints[];
extern u8 sPickupName4x4[];

s32 Pickup_TypeFromName(u8 *name) {
    if (Str_EqualNoCase(name, sPickupNameTurbo)) { /* "turbo" */
        return 1;
    }
    if (Str_EqualNoCase(name, sPickupNameBrakes)) { /* "brakes" */
        return 2;
    }
    if (Str_EqualNoCase(name, sPickupNameHandling)) { /* "handling" */
        return 3;
    }
    if (Str_EqualNoCase(name, sPickupNameGyro)) { /* "gyro" */
        return 4;
    }
    if (Str_EqualNoCase(name, sPickupNameSticky)) { /* "sticky" */
        return 5;
    }
    if (Str_EqualNoCase(name, sPickupNameRandom)) { /* "random" */
        return 6;
    }
    if (Str_EqualNoCase(name, sPickupNameStealth)) { /* "stealth" */
        return 7;
    }
    if (Str_EqualNoCase(name, sPickupNameBoing)) { /* "boing" */
        return 8;
    }
    if (Str_EqualNoCase(name, sPickupNameSteel)) { /* "steel" */
        return 9;
    }
    if (Str_EqualNoCase(name, sPickupNameRubber)) { /* "rubber" */
        return 10;
    }
    if (Str_EqualNoCase(name, sPickupNamePoints)) { /* "points" */
        return 12;
    }
    if (Str_EqualNoCase(name, sPickupName4x4)) { /* "4x4" */
        return 11;
    }
    return 0;
}

extern u8 gPickupActive;
extern s32 gTrackUnlockCar1Table[][3];
extern s32 gTrackUnlockCar2Table[][3];
extern u32 (*svcTrackGetEntityCount)(void);
extern void (*svcTrackGetEntity)(u32, Vec3f *, f32 *, char *);
RefNode **RefList_New(void);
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
    gTrackUnlockCar1 = gTrackUnlockCar1Table[cfg->cup][cfg->track - 1];
    gTrackUnlockCar2 = gTrackUnlockCar2Table[cfg->cup][cfg->track - 1];
    gP1UnlockCar1 = -1;
    gP2UnlockCar1 = -1;
    gP1UnlockCar2 = -1;
    gP2UnlockCar2 = -1;
    gPickupDefs = RefList_New();
    gPickupSpawnCount = svcTrackGetEntityCount();
    gPickupSpawns = Memory_Alloc(gPickupSpawnCount * sizeof(PickupSpawn));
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
        c->pickup = &gPickupSpawns[i];
        Coll_Register(c);
        gPickupSpawns[i].coll = c;
        gPickupSpawns[i].name = Memory_Alloc(strlen(name) + 1);
        strcpy(gPickupSpawns[i].name, name);
        gPickupSpawns[i].id = i;
        gPickupSpawns[i].type = Pickup_TypeFromName((u8 *)gPickupSpawns[i].name);
        gPickupSpawns[i].active = 1;
        PickupModel_Load((u8 *)name);
    }
    for (i = 0; i < 6; i++) {
        Car_Get(i)->pickupIcon = 0;
    }
    gPickupActive = 1;
    return 1;
}

extern u8 gPickupActive;
void Coll_Unregister(void *);
void CollShape_Free(void *);
void RefList_Free(RefNode **);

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
    RefNode *n;
    void *x;

    if (gPickupActive != 0) {
        gPickupActive = 0;
        SetBit64(res->unlockedCars[0], gP1UnlockCar1);
        SetBit64(res->unlockedCars[0], gP1UnlockCar2);
        SetBit64(res->unlockedCars[1], gP2UnlockCar1);
        SetBit64(res->unlockedCars[1], gP2UnlockCar2);

        if (gPickupSpawns != NULL) {
            for (i = 0; i < gPickupSpawnCount; i++) {
                Coll_Unregister(gPickupSpawns[i].coll);
                CollShape_Free(&gPickupSpawns[i].coll->pos);
                if (gPickupSpawns[i].name != NULL) {
                    Memory_Free(gPickupSpawns[i].name);
                    Memory_Free(gPickupSpawns[i].coll);
                    gPickupSpawns[i].name = NULL;
                    gPickupSpawns[i].coll = NULL;
                }
            }
            Memory_Free(gPickupSpawns);
            gPickupSpawns = NULL;
        }

        for (i = 0; i < 6; i++) {
            RefNode **p = gCarPickups[i];
            if (p != NULL) {
                n = *p;
                if (n != NULL) {
                    do {
                        x = n->obj;
                        n = n->next;
                        Memory_Free(x);
                    } while (n != NULL);
                    p = gCarPickups[i];
                }
                RefList_Free(p);
                gCarPickups[i] = NULL;
            }
        }

        for (n = *gPickupDefs; n != NULL; ) {
            x = n->obj;
            n = n->next;
            Memory_Free(x);
        }
        RefList_Free(gPickupDefs);
    }
    return 1;
}

extern u8 sPickupNameUncar1[];
extern u8 sPickupNameUncar2[];
char *strcpy(char *, const char *);

static inline void Pickup_PickRandomName(u8 *dst) {
    RefNode *m;
    s32 cnt;
    s32 k;
    s32 r;

    cnt = 0;
    for (m = *gPickupDefs; m != NULL; m = m->next) {
        cnt++;
    }
    r = ((s32 (*)(s32))svcRandRange)(cnt);
    for (k = 0, m = *gPickupDefs; m != NULL; m = m->next, k++) {
        u8 *name = (u8 *)m->obj;

        if (k == r) {
            strcpy((char *)dst, (char *)name);
            break;
        }
    }
}

PickupDef *Pickup_PickDef(PickupSpawn *pickup) {
    u8 name[0x50];
    RefNode *n;

    if (Str_EqualNoCase((u8 *)pickup->name, sPickupNameRandom)) {
        do {
            Pickup_PickRandomName(name);
        } while (Str_EqualNoCase(name, sPickupNameUncar1) || Str_EqualNoCase(name, sPickupNameUncar2));
    } else {
        strcpy((char *)name, pickup->name);
    }
    for (n = *gPickupDefs; n != NULL; n = n->next) {
        PickupDef *def = (PickupDef *)n->obj;

        if (Str_EqualNoCase(name, (u8 *)def->name)) {
            return def;
        }
    }
    return NULL;
}

void Pickup_ClearCar(Car *o) {
    RefNode *n = *gCarPickups[o->id];
    ActivePickup *x;

    while (n != NULL) {
        x = (ActivePickup *)n->obj;
        n = n->next;
        Car_RemovePickup(x->def, o);
        RefList_Release(gCarPickups[o->id], x);
        Memory_Free(x);
    }
}

s32 Pickup_GetHudIcon(u8 *name) {
    /* "turbo" is tested twice; the second string was probably meant to be another name. */
    if (Str_EqualNoCase(name, sPickupNameTurbo) || Str_EqualNoCase(name, sPickupNameTurbo)) { /* "turbo" */
        return 1;
    }
    if (Str_EqualNoCase(name, sPickupNameBrakes)) { /* "brakes" */
        return 2;
    }
    if (Str_EqualNoCase(name, sPickupNameHandling)) { /* "handling" */
        return 3;
    }
    if (Str_EqualNoCase(name, sPickupNameGyro)) { /* "gyro" */
        return 4;
    }
    if (Str_EqualNoCase(name, sPickupNameSticky)) { /* "sticky" */
        return 5;
    }
    if (Str_EqualNoCase(name, sPickupNameRandom)) { /* "random" */
        return 6;
    }
    if (Str_EqualNoCase(name, sPickupNameStealth)) { /* "stealth" */
        return 7;
    }
    if (Str_EqualNoCase(name, sPickupNameBoing)) { /* "boing" */
        return 8;
    }
    if (Str_EqualNoCase(name, sPickupNameSteel)) { /* "steel" */
        return 9;
    }
    if (Str_EqualNoCase(name, sPickupNameRubber)) { /* "rubber" */
        return 10;
    }
    if (Str_EqualNoCase(name, sPickupNamePoints)) { /* "points" */
        return 12;
    }
    if (Str_EqualNoCase(name, sPickupName4x4)) { /* "4x4" */
        return 11;
    }
    return 0;
}

s32 Pickup_Collect(Car *o, PickupSpawn *q) {
    PickupDef *d;
    ActivePickup *t;
    RefNode *l;
    RefNode *m;
    s32 n;
    ActivePickup *nt;
    s32 r;

    if (q->active == 0) {
        return 0;
    }
    d = Pickup_PickDef(q);
    if (d == NULL) {
        return 0;
    }

    l = *gCarPickups[o->id];
    while (l != NULL) {
        t = (ActivePickup *) l->obj;
        l = l->next;
        Car_RemovePickup(t->def, o);
        RefList_Release(gCarPickups[o->id], t);
        Memory_Free(t);
    }

    m = *gCarPickups[o->id];
    n = 0;
    while (m != NULL) {
        n += (((ActivePickup *) m->obj)->hold != 0);
        m = m->next;
    }

    if (n == 0) {
        nt = Memory_Alloc(sizeof(ActivePickup));
        nt->startTime = RaceClock_Get();
        nt->def = d;
        nt->hold = d->hold;
        nt->param = d->param;
        if (d->hold != 0) {
            m = *gCarPickups[o->id];
            while (m != NULL) {
                t = (ActivePickup *) m->obj;
                m = m->next;
                if (t->hold != 0) {
                    Car_RemovePickup(t->def, o);
                    RefList_Release(gCarPickups[o->id], t);
                    Memory_Free(t);
                    break;
                }
            }
        }
        RefList_Add(gCarPickups[o->id], nt);
        if (nt->hold == 0) {
            Car_ApplyPickup(d, Car_Get(o->id));
        }
        svcTrackSetEntityVisible(q->id, 0, 0.0f);
        r = Pickup_GetHudIcon((u8 *)d->name);
        o->pickupIcon = r;
        if (r == 1) {
            o->pickupIcon = 0;
        }
        if (o->flags & 3) {
            audSfxPlay(0x18, 0, 1.0f, 1.0f);
        }
    }
    q->collectedTime = RaceClock_Get();
    q->active = 0;
    return 1;
}

void Pickup_Update(void) {
    s32 now;
    u32 i;
    s32 n;
    RefNode *l;
    RefNode *next;
    ActivePickup *t;
    Car *p;

    now = RaceClock_Get();
    for (i = 0; i < 6; i++) {
        p = Car_Get(i);
        l = *gCarPickups[i];
        n = 0;
        while (l != NULL) {
            t = (ActivePickup *) l->obj;
            next = l->next;
            n++;
            if (t->hold == 1) {
                t->startTime = RaceClock_Get();
            } else if ((u32) (now - t->startTime) > (u32) (t->def->duration * 1000)) {
                Car_RemovePickup(t->def, p);
                RefList_Release(gCarPickups[i], t);
                Memory_Free(t);
            }
            l = next;
        }
        if (n == 0) {
            p->pickupIcon = 0;
        }
    }
    for (i = 0; i < gPickupSpawnCount; i++) {
        if (gPickupSpawns[i].active == 0 && (u32) (now - gPickupSpawns[i].collectedTime) > 10000 && gPickupSpawns[i].type != 0) {
            gPickupSpawns[i].active = 1;
            svcTrackSetEntityVisible(gPickupSpawns[i].id, 1, 1.0f);
        }
    }
}

extern u8 gTrickPriority[];
extern u8 gTrickTurbos[];
extern s32 gTrickPoints[];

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
            pts = gTrickPoints[0];
            turbos = gTrickTurbos[0];
        } else if (airTime < 3000) {
            tricks[0] = 1;
            pts = gTrickPoints[1];
            turbos = gTrickTurbos[1];
        } else if (airTime < 4000) {
            tricks[0] = 2;
            pts = gTrickPoints[2];
            turbos = gTrickTurbos[2];
        } else {
            tricks[0] = 3;
            pts = (airTime / 1000) * gTrickPoints[3];
            turbos = gTrickTurbos[3];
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
            pts += gTrickPoints[12];
            turbos += gTrickTurbos[12];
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
        pts += gTrickPoints[tricks[1]];
        turbos += gTrickTurbos[tricks[1]];
    } else if (val > 1080) {
        if (!combo) {
            tricks[1] = 10;
            counts[0] = 3;
        }
        pts += gTrickPoints[tricks[1]];
        turbos += gTrickTurbos[tricks[1]];
    } else if (val > 720) {
        if (!combo) {
            tricks[1] = 9;
            counts[0] = 2;
        }
        pts += gTrickPoints[tricks[1]];
        turbos += gTrickTurbos[tricks[1]];
    } else if (val > 360) {
        if (!combo) {
            tricks[1] = 8;
            counts[0] = 1;
        }
        pts += gTrickPoints[tricks[1]];
        turbos += gTrickTurbos[tricks[1]];
    } else if (val < -1440) {
        if (!combo) {
            tricks[1] = 7;
            counts[0] = 4;
        }
        pts += gTrickPoints[tricks[1]];
        turbos += gTrickTurbos[tricks[1]];
    } else if (val < -1080) {
        if (!combo) {
            tricks[1] = 6;
            counts[0] = 3;
        }
        pts += gTrickPoints[tricks[1]];
        turbos += gTrickTurbos[tricks[1]];
    } else if (val < -720) {
        if (!combo) {
            tricks[1] = 5;
            counts[0] = 2;
        }
        pts += gTrickPoints[tricks[1]];
        turbos += gTrickTurbos[tricks[1]];
    } else if (val < -360) {
        if (!combo) {
            tricks[1] = 4;
            counts[0] = 1;
        }
        pts += gTrickPoints[tricks[1]];
        turbos += gTrickTurbos[tricks[1]];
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
        pts += gTrickPoints[34];
        turbos += gTrickTurbos[34];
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
        pts += gTrickPoints[tricks[2]];
        turbos += gTrickTurbos[tricks[2]];
    } else if (val > 1080) {
        if (!combo) {
            tricks[2] = 32;
            counts[1] = 3;
        }
        pts += gTrickPoints[tricks[2]];
        turbos += gTrickTurbos[tricks[2]];
    } else if (val > 720) {
        if (!combo) {
            tricks[2] = 31;
            counts[1] = 2;
        }
        pts += gTrickPoints[tricks[2]];
        turbos += gTrickTurbos[tricks[2]];
    } else if (val > 360) {
        if (!combo) {
            tricks[2] = 30;
            counts[1] = 1;
        }
        pts += gTrickPoints[tricks[2]];
        turbos += gTrickTurbos[tricks[2]];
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
            pts += gTrickPoints[29];
            turbos += gTrickTurbos[29];
            val = absA + absB;
        } else if (absA >= 360 && absB >= 360) {
            combo = 1;
            tricks[3] = 28;
            pts += gTrickPoints[28];
            turbos += gTrickTurbos[28];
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
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 2700) {
        if (!combo) {
            tricks[3] = 26;
            counts[2] = 7;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 2520) {
        if (!combo) {
            tricks[3] = 25;
            counts[2] = 7;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 2340) {
        if (!combo) {
            tricks[3] = 24;
            counts[2] = 6;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 2160) {
        if (!combo) {
            tricks[3] = 23;
            counts[2] = 6;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 1980) {
        if (!combo) {
            tricks[3] = 22;
            counts[2] = 5;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 1800) {
        if (!combo) {
            tricks[3] = 21;
            counts[2] = 5;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 1620) {
        if (!combo) {
            tricks[3] = 20;
            counts[2] = 4;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 1440) {
        if (!combo) {
            tricks[3] = 19;
            counts[2] = 4;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 1260) {
        if (!combo) {
            tricks[3] = 18;
            counts[2] = 3;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 1080) {
        if (!combo) {
            tricks[3] = 17;
            counts[2] = 3;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 900) {
        if (!combo) {
            tricks[3] = 16;
            counts[2] = 2;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 720) {
        if (!combo) {
            tricks[3] = 15;
            counts[2] = 2;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 540) {
        if (!combo) {
            tricks[3] = 14;
            counts[2] = 1;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
    } else if (val > 360) {
        if (!combo) {
            tricks[3] = 13;
            counts[2] = 1;
        }
        pts += gTrickPoints[tricks[3]];
        turbos += gTrickTurbos[tricks[3]];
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
                *outPts = pts + gTrickPoints[35];
                *outTurbos = turbos + gTrickTurbos[35];
                *outTrick = 35;
                break;
            case 5:
                *outPts = pts + gTrickPoints[37];
                *outTurbos = turbos + gTrickTurbos[37];
                *outTrick = 37;
                break;
            case 7:
                *outPts = pts + gTrickPoints[36];
                *outTurbos = turbos + gTrickTurbos[36];
                *outTrick = 36;
                break;
            case 8:
                *outPts = pts + gTrickPoints[38];
                *outTurbos = turbos + gTrickTurbos[38];
                *outTrick = 38;
                break;
            case 12:
                *outPts = pts + gTrickPoints[39];
                *outTurbos = turbos + gTrickTurbos[39];
                *outTrick = 39;
                break;
            case 15:
                *outPts = pts + gTrickPoints[40];
                *outTurbos = turbos + gTrickTurbos[40];
                *outTrick = 40;
                break;
            case 21:
                *outPts = pts + gTrickPoints[41];
                *outTurbos = turbos + gTrickTurbos[41];
                *outTrick = 41;
                break;
            case 24:
                *outPts = pts + gTrickPoints[42];
                *outTurbos = turbos + gTrickTurbos[42];
                *outTrick = 42;
                break;
            case 10:
                *outPts = pts + gTrickPoints[43];
                *outTurbos = turbos + gTrickTurbos[43];
                *outTrick = 43;
                break;
            case 11:
                *outPts = pts + gTrickPoints[45];
                *outTurbos = turbos + gTrickTurbos[45];
                *outTrick = 45;
                break;
            case 19:
                *outPts = pts + gTrickPoints[44];
                *outTurbos = turbos + gTrickTurbos[44];
                *outTrick = 44;
                break;
            case 20:
                *outPts = pts + gTrickPoints[46];
                *outTurbos = turbos + gTrickTurbos[46];
                *outTrick = 46;
                break;
            case 13:
            case 14:
            case 16:
            case 17:
            case 22:
            case 23:
            case 25:
                *outPts = pts + gTrickPoints[47];
                *outTurbos = turbos + gTrickTurbos[47];
                *outTrick = 47;
                break;
            case 26:
                *outPts = pts + gTrickPoints[48];
                *outTurbos = turbos + gTrickTurbos[48];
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
            if (tricks[i] != -1 && gTrickPriority[tricks[best]] < gTrickPriority[tricks[i]]) {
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
        sprintf(out, sTrickNameFmt, gLangText[gTrickNames[i].langIds[svcRandRange(gTrickNames[i].count)]]);
    }
}

