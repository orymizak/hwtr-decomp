#include "common.h"
#include "ultra64.h"
#include "car.h"
#include "math.h"
#include "physics.h"
#include "race.h"

/* Collision object (0x88): same layout as Collider in physics.h, with CollShape embedded at 0x0C
 * and Car * at 0x64. */
typedef struct {
    /* 0x00 */ s32 id;
    /* 0x04 */ u32 flags;
    /* 0x08 */ u8 state;
    /* 0x09 */ u8 pad09[3];
    /* 0x0C */ CollShape shape;
    /* 0x5C */ s32 kind;
    /* 0x60 */ RigidBody *body;
    /* 0x64 */ Car *car;
    /* 0x68 */ void *pickup;
    /* 0x6C */ s32 broadFrame;
    /* 0x70 */ CollNode *rooms;
    /* 0x74 */ s32 contactFrame;
    /* 0x78 */ Vec3f contactNorm;
    /* 0x84 */ u32 weight;
} CollObj; /* size = 0x88 */

/* List node holding a CollObj * (same 0x10 pool layout as CollNode). */
typedef struct CollObjNode {
    /* 0x0 */ CollObj *obj;
    /* 0x4 */ struct CollObjNode *prev;
    /* 0x8 */ struct CollObjNode *next;
    /* 0xC */ u16 cnt;
    /* 0xE */ u8 pad0E[2];
} CollObjNode; /* size = 0x10 */

/* Level room (0x14), curved-track quad (0x18), portal/plane (0x0C), edge (0x14), event (0x0C)
 * and .scn level header (0xD8). */
typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ union { u16 val; u8 b[2]; } param;
    /* 0x04 */ u8 surf;
    /* 0x05 */ s8 ox;
    /* 0x06 */ s8 oy;
    /* 0x07 */ s8 oz;
    /* 0x08 */ u16 dist;
    /* 0x0A */ u8 nPortals;
    /* 0x0B */ u8 nEdges;
    /* 0x0C */ u16 firstPortal;
    /* 0x0E */ u16 firstEdge;
    /* 0x10 */ CollObjNode *list;
} CollRoom; /* size = 0x14 */

typedef struct {
    s16 v[4][3];
} CollQuad; /* size = 0x18 */

typedef struct {
    /* 0x00 */ s16 nx;
    /* 0x02 */ s16 ny;
    /* 0x04 */ s16 nz;
    /* 0x06 */ s16 d;
    /* 0x08 */ u16 to;
    /* 0x0A */ u8 surf;
    /* 0x0B */ u8 pad0B;
} CollPortal; /* size = 0x0C */

typedef struct {
    /* 0x00 */ s16 px, py, pz;
    /* 0x06 */ s16 dx, dy, dz;
    /* 0x0C */ s16 nx, ny, nz;
    /* 0x12 */ s16 len;
} CollEdge; /* size = 0x14 */

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u16 track0;
    /* 0x04 */ u16 track1;
    /* 0x06 */ u8 pad06[6];
} CollEvent; /* size = 0x0C */

typedef struct {
    /* 0x00 */ u32 nRooms;
    /* 0x04 */ u32 nQuads;
    /* 0x08 */ u32 nPortals;
    /* 0x0C */ u32 nEdges;
    /* 0x10 */ u32 nEvents;
    /* 0x14 */ u32 nSpawns;
    /* 0x18 */ Vec3f startPos[6];
    /* 0x60 */ Quat startRot[6];
    /* 0xC0 */ CollRoom *rooms;
    /* 0xC4 */ CollQuad *quads;
    /* 0xC8 */ CollPortal *portals;
    /* 0xCC */ CollEdge *edges;
    /* 0xD0 */ CollEvent *events;
    /* 0xD4 */ u8 *spawns;
} CollLevel; /* size = 0xD8 */

/* Unpacked float plane (0x14) and edge segment (0x28). */
typedef struct {
    Vec3f n;
    f32 d;
    u16 surf;
    u16 to;
} CollPlane;

typedef struct {
    Vec3f pos;
    Vec3f dir;
    Vec3f norm;
    f32 len;
} CollSeg;

typedef struct { void *p; } CollPtr_;

extern s32 gCollFrame;
extern s32 gCollTrackFlags;
extern s32 gCollLapLength;
extern s32 gCollCheckpointCount;
extern u32 gCollCheckpointDist[];
extern u8 gCollIdUsed[];
extern CollObjNode *gCollAll;
extern CollObjNode *gCollMovers;
extern CollObjNode *gCollRacers;
extern CollObjNode *gCollCars;
extern CollObjNode *gCollBodies;
extern CollObjNode *gCollPathCars;
extern CollNode gCollNodePool[];
extern CollNode *gCollNodeFree;
extern CollLevel *gCollLevel;
extern u8 gCollTypeMask[][7];
extern u8 gCollSepCache[][128];
extern f32 gCollSepDepth[];
extern u16 gCollContactCount;
extern Contact gCollContacts[];
extern u16 gCollPairCount;
extern ContactPair gCollPairs[];
extern u8 gSurfaceFriction[];
extern char sCollScnFmt[];

extern void (*svcWorldSetCollLevel)(void *);
extern s32 (*svcFileGetSize)(char *);
extern s32 (*svcFileLoad)(char *, void *);
extern void (*svcFxCarScrape)(Contact *, f32);

s32 Bld_GetLapLength(void);
void TrackSfx_Init(u32 n, CollEvent *events);
void TrackSfx_Shutdown(void);
void TrackSfx_Trigger(u16);
void *Memory_Alloc(s32 size);
void Memory_Free(void *);
s32 AnimTrack_Start(u32 index);
void Lap_PassCheckpoint(u8, u8, s32);
void Car_Boost(Car *);
void Car_DirectionalBoost(Car *, u16, u8);
void Car_StartCrash(Car *p, u8 id, u8 flip);
void Car_NoteGroundContact(Car *);
void Car_ReportImpact(Contact *);
void Car_CheckCrashContact(Contact *);
void Car_SelfRight(Car *, Contact *);
void Car_ReportPairImpact(ContactPair *, s32);
void Car_CheckCrashPair(ContactPair *, s32);
void Pickup_Collect(Car *, void *);
void RaceAudio_OnContact(Contact *);
void RaceAudio_OnCollision(ContactPair *);
s32 RaceClock_Get(void);
f32 RigidBody_ResolveWorldContact(Contact *, f32);
void RigidBody_ResolvePairContact(ContactPair *);
void Replay_Record(void);

u8 Coll_LoadLevel(RaceSetup *o);
void CollList_InitPool(void);
void CollList_Clear(CollNode **list);
void CollList_Add(CollNode **list, s32 key);
void CollList_Remove(CollNode **list, s32 key);
void CollShape_InitCar(CollShape *s, Car *o);
void CollShape_InitPoint(CollShape *s, Car *o);
void CollShape_InitBox(CollShape *s, Vec3f size, Vec3f pos, f32 *rot, u8 box);
void CollShape_Free(CollShape *s);
void Coll_Register(CollObj *o);
void Coll_Unregister(CollObj *o);
u16 Coll_FindRoom(Vec3f pos);
void Coll_SyncObjects(void);
void Coll_BroadPhase(void);
u8 CollBox_FindSeparatingAxis(CollShape *a, CollShape *b);
void Coll_ResolveBoxPair(CollObj *a, CollObj *b);
void Coll_Solve(void);
void Coll_UpdateRooms(void);
void Coll_ProbeWheels(void);
void Coll_FindGroundPlanes(void);
void Coll_PointsVsWorld(void);
void Coll_BoxCornersVsWorld(void);
void Coll_RacersVsWorldEdges(void);
void Coll_BoxVsWorldEdges(CollObj *obj);
u8 CollBox_EdgeSeparatingAxis(CollShape *a, CollSeg *b);
void Coll_ApplyRoomFlags(CollObj *o, u16 idx, s32 arg2);

static inline void Vec3_Add_(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->x + b->x;
    dst->y = a->y + b->y;
    dst->z = a->z + b->z;
}

static inline void Vec3_Sub_(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->x - b->x;
    dst->y = a->y - b->y;
    dst->z = a->z - b->z;
}

static inline void Vec3_Scale_(Vec3f *dst, Vec3f *v, f32 s) {
    dst->x = v->x * s;
    dst->y = v->y * s;
    dst->z = v->z * s;
}

static inline void Vec3_Neg_(Vec3f *dst, Vec3f *a) {
    dst->x = -a->x;
    dst->y = -a->y;
    dst->z = -a->z;
}

static inline f32 Vec3_Dot_(Vec3f *a, Vec3f *b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static inline void Vec3_Cross_(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->y * b->z - b->y * a->z;
    dst->y = b->x * a->z - a->x * b->z;
    dst->z = a->x * b->y - b->x * a->y;
}

static inline Vec3f Mat3_MulVec_(f32 m[3][3], Vec3f *v) {
    Vec3f r;
    r.x = m[0][0] * v->x + m[0][1] * v->y + m[0][2] * v->z;
    r.y = m[1][0] * v->x + m[1][1] * v->y + m[1][2] * v->z;
    r.z = m[2][0] * v->x + m[2][1] * v->y + m[2][2] * v->z;
    return r;
}

static inline void Vec3_Norm_(Vec3f *v) {
    f32 inv = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

u8 Coll_LoadLevel(RaceSetup *o) {
    char buf[0x100];
    s32 size;
    void *mem;
    CollRoom *p;
    CollEvent *e;
    u32 i;
    u8 r;

    sprintf(buf, sCollScnFmt, o->name, o->track);
    size = svcFileGetSize(buf);
    if (size == 0) {
        return 0;
    }
    mem = Memory_Alloc(size);
    gCollLevel = mem;
    if (svcFileLoad(buf, mem) != size) {
        return 0;
    }

    /* TODO(match-debt): MEM_IN_STRUCT_P keeps the second gCollLevel load into $v1 before +0xD8. */
    gCollLevel->rooms = (CollRoom *)((u8 *)((CollPtr_ *)&gCollLevel)->p + sizeof(CollLevel));
    gCollLevel->quads = (CollQuad *)((u8 *)gCollLevel->rooms + gCollLevel->nRooms * sizeof(CollRoom));
    gCollLevel->portals = (CollPortal *)((u8 *)gCollLevel->quads + gCollLevel->nQuads * sizeof(CollQuad));
    gCollLevel->edges = (CollEdge *)((u8 *)gCollLevel->portals + gCollLevel->nPortals * sizeof(CollPortal));
    gCollLevel->events = (CollEvent *)((u8 *)gCollLevel->edges + gCollLevel->nEdges * sizeof(CollEdge));
    gCollLevel->spawns = (u8 *)gCollLevel->events + gCollLevel->nEvents * sizeof(CollEvent);

    for (i = 0; i < gCollCheckpointCount; i++) {
        gCollCheckpointDist[i] = gCollLapLength;
    }

    p = gCollLevel->rooms;
    for (i = 0; i < gCollLevel->nRooms; p++, i++) {
        if (p->flags & 1) {
            if (p->dist * 10 < gCollCheckpointDist[p->param.val - 1]) {
                gCollCheckpointDist[p->param.val - 1] = p->dist * 10;
            }
        }
    }

    p = gCollLevel->rooms;
    for (i = 0; i < gCollLevel->nRooms; p++, i++) {
        if (p->flags & 2) {
            e = &gCollLevel->events[p->param.val];
            if (e->flags & 2) {
                r = AnimTrack_Start(e->track0);
                if (!r) {
                    return 0;
                }
                if (e->flags & 4) {
                    r = AnimTrack_Start(e->track1);
                    if (!r) {
                        return 0;
                    }
                }
            }
        }
    }
    return 1;
}

s32 Coll_Init(RaceSetup *o) {
    s32 v = o->cheats;

    gCollFrame = 100;
    gCollTrackFlags = v;
    gCollLapLength = Bld_GetLapLength();
    gCollCheckpointCount = o->f1A;
    CollList_InitPool();
    if (Coll_LoadLevel(o) == 0) {
        return 0;
    }
    svcWorldSetCollLevel(gCollLevel);
    TrackSfx_Init(gCollLevel->nEvents, gCollLevel->events);
    memset(gCollIdUsed, 0, 0x80);
    return 1;
}

s32 Coll_Shutdown(void) {
    TrackSfx_Shutdown();
    CollList_Clear((CollNode **)&gCollAll);
    CollList_Clear((CollNode **)&gCollMovers);
    CollList_Clear((CollNode **)&gCollRacers);
    CollList_Clear((CollNode **)&gCollCars);
    CollList_Clear((CollNode **)&gCollBodies);
    CollList_Clear((CollNode **)&gCollPathCars);
    Memory_Free(gCollLevel);
    gCollLevel = NULL;
    return 1;
}

void Coll_AddCar(Car *o) {
    CollObj *n = Memory_Alloc(sizeof(CollObj));
    u8 i;

    memset(n, 0, sizeof(CollObj));
    if (o->state == 2) {
        CollShape_InitCar(&n->shape, o);
        n->kind = 3;
    } else if (o->state == 1) {
        CollShape_InitPoint(&n->shape, o);
        n->kind = 4;
    }
    n->body = (RigidBody *)&o->inertia;
    n->car = o;
    Coll_Register(n);
    for (i = 0; i < n->shape.nVerts; i++) {
        Coll_ApplyRoomFlags(n, n->shape.vertRooms[i], 1);
    }
    o->roomObj = (CarRoomObj *)n;
}

void Coll_RemoveById(Car *owner) {
    CollObjNode *n = gCollAll;
    CollObj *o;

    while (n != NULL) {
        o = n->obj;
        if (o->car == owner) {
            break;
        }
        n = n->next;
    }
    if (n != NULL) {
        Coll_Unregister(o);
        Memory_Free(o->shape.localVerts);
        Memory_Free(o->shape.worldVerts);
        Memory_Free(o->shape.vertRooms);
        Memory_Free(o);
    }
}

void Coll_SetCarRoom(Car *car, s32 room) {
    CollObj *o;
    u8 i;
    u16 k;

    o = (CollObj *)car->roomObj;
    for (i = 0; i < o->shape.nVerts; i++) {
        k = o->shape.vertRooms[i];
        CollList_Remove((CollNode **)&gCollLevel->rooms[k].list, (s32)o);
        CollList_Remove(&o->rooms, k);
    }
    for (i = 0; i < o->shape.nVerts; i++) {
        o->shape.vertRooms[i] = room;
        CollList_Add((CollNode **)&gCollLevel->rooms[room].list, (s32)o);
        CollList_Add(&o->rooms, room);
    }
    Coll_ApplyRoomFlags(o, room, 1);
}

void CollShape_InitCar(CollShape *n, Car *o) {
    Vec3f c;
    Vec3f v;
    Vec3f t;
    Vec3f p;
    f32 m[3][4];
    u8 cnt;
    u8 i;
    f32 x;
    f32 y;
    f32 z;

    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    v = o->extent;
    cnt = o->nPoints;
    v.x *= 0.5f;
    v.y *= 0.5f;
    v.z *= 0.5f;
    n->half = v;
    n->half.x += 1.0f;
    n->half.y += 1.0f;
    n->half.z += 1.0f;
    n->nVerts = cnt + 8;
    n->localVerts = Memory_Alloc(n->nVerts * sizeof(Vec3f));
    n->worldVerts = Memory_Alloc(n->nVerts * sizeof(Vec3f));
    memset(n->localVerts, 0, n->nVerts * sizeof(Vec3f));
    memset(n->worldVerts, 0, n->nVerts * sizeof(Vec3f));
    for (i = 0; i < cnt; i++) {
        n->localVerts[i].x = o->points[i].pos.x - o->center.x;
        n->localVerts[i].y = o->points[i].pos.y - o->center.y;
        n->localVerts[i].z = o->points[i].pos.z - o->center.z;
    }
    n->localVerts[cnt + 0].x = c.x + v.x;
    n->localVerts[cnt + 0].y = c.y + v.y;
    n->localVerts[cnt + 0].z = c.z + v.z;
    n->localVerts[cnt + 1].x = c.x + v.x;
    n->localVerts[cnt + 1].y = c.y + v.y;
    n->localVerts[cnt + 1].z = c.z - v.z;
    n->localVerts[cnt + 2].x = c.x + v.x;
    n->localVerts[cnt + 2].y = c.y - v.y;
    n->localVerts[cnt + 2].z = c.z + v.z;
    n->localVerts[cnt + 3].x = c.x + v.x;
    n->localVerts[cnt + 3].y = c.y - v.y;
    n->localVerts[cnt + 3].z = c.z - v.z;
    n->localVerts[cnt + 4].x = c.x - v.x;
    n->localVerts[cnt + 4].y = c.y + v.y;
    n->localVerts[cnt + 4].z = c.z + v.z;
    n->localVerts[cnt + 5].x = c.x - v.x;
    n->localVerts[cnt + 5].y = c.y + v.y;
    n->localVerts[cnt + 5].z = c.z - v.z;
    n->localVerts[cnt + 6].x = c.x - v.x;
    n->localVerts[cnt + 6].y = c.y - v.y;
    n->localVerts[cnt + 6].z = c.z + v.z;
    n->localVerts[cnt + 7].x = c.x - v.x;
    n->localVerts[cnt + 7].y = c.y - v.y;
    n->localVerts[cnt + 7].z = c.z - v.z;
    n->vertRooms = Memory_Alloc(n->nVerts * sizeof(u16));
    t.x = o->pos.x + o->centerOffset.x;
    t.y = o->pos.y + o->centerOffset.y;
    t.z = o->pos.z + o->centerOffset.z;
    m[0][0] = o->rot.m[0][0];
    m[0][1] = o->rot.m[0][1];
    m[0][2] = o->rot.m[0][2];
    m[0][3] = t.x;
    m[1][0] = o->rot.m[1][0];
    m[1][1] = o->rot.m[1][1];
    m[1][2] = o->rot.m[1][2];
    m[1][3] = t.y;
    m[2][0] = o->rot.m[2][0];
    m[2][1] = o->rot.m[2][1];
    m[2][2] = o->rot.m[2][2];
    m[2][3] = t.z;
    for (i = 0; i < n->nVerts; i++) {
        x = n->localVerts[i].x;
        y = n->localVerts[i].y;
        z = n->localVerts[i].z;
        p.x = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3];
        p.y = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3];
        p.z = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3];
        n->vertRooms[i] = Coll_FindRoom(p);
    }
    n->radius = sqrtf(n->half.x * n->half.x + n->half.y * n->half.y + n->half.z * n->half.z);
}

void CollShape_InitPoint(CollShape *n, Car *o) {
    s32 zero[3];
    Vec3f v;
    Vec3f p;
    s16 id;
    u8 i;

    zero[0] = 0;
    zero[1] = 0;
    zero[2] = 0;
    v = o->extent;
    v.x *= 0.5f;
    v.y *= 0.5f;
    v.z *= 0.5f;
    n->half = v;
    n->nVerts = 1;
    n->localVerts = Memory_Alloc(sizeof(Vec3f));
    n->worldVerts = Memory_Alloc(n->nVerts * sizeof(Vec3f));
    memset(n->localVerts, 0, n->nVerts * sizeof(Vec3f));
    memset(n->worldVerts, 0, n->nVerts * sizeof(Vec3f));
    ((s32 *)n->localVerts)[0] = 0;
    ((s32 *)n->localVerts)[1] = 0;
    ((s32 *)n->localVerts)[2] = 0;
    n->vertRooms = Memory_Alloc(n->nVerts * sizeof(u16));
    p.x = o->pos.x + o->centerOffset.x;
    p.y = o->pos.y + o->centerOffset.y;
    p.z = o->pos.z + o->centerOffset.z;
    id = Coll_FindRoom(p);
    for (i = 0; i < n->nVerts; i++) {
        n->vertRooms[i] = id;
    }
    n->radius = sqrtf(n->half.x * n->half.x + n->half.y * n->half.y + n->half.z * n->half.z);
}

void CollShape_InitBox(CollShape *n, Vec3f size, Vec3f pos, f32 *rot, u8 box) {
    f32 r[3][4];
    f32 m[3][4];
    Vec3f v;
    Vec3f p;
    u8 i;
    f32 x;
    f32 y;
    f32 z;

    v = size;
    v.x *= 0.5f;
    v.y *= 0.5f;
    v.z *= 0.5f;
    n->half = v;
    n->nVerts = box ? 8 : 1;
    n->localVerts = Memory_Alloc(n->nVerts * sizeof(Vec3f));
    n->worldVerts = Memory_Alloc(n->nVerts * sizeof(Vec3f));
    memset(n->localVerts, 0, n->nVerts * sizeof(Vec3f));
    memset(n->worldVerts, 0, n->nVerts * sizeof(Vec3f));
    if (box) {
        n->localVerts[0].x = v.x;
        n->localVerts[0].y = v.y;
        n->localVerts[0].z = v.z;
        n->localVerts[1].x = v.x;
        n->localVerts[1].y = v.y;
        n->localVerts[1].z = -v.z;
        n->localVerts[2].x = v.x;
        n->localVerts[2].y = -v.y;
        n->localVerts[2].z = v.z;
        n->localVerts[3].x = v.x;
        n->localVerts[3].y = -v.y;
        n->localVerts[3].z = -v.z;
        n->localVerts[4].x = -v.x;
        n->localVerts[4].y = v.y;
        n->localVerts[4].z = v.z;
        n->localVerts[5].x = -v.x;
        n->localVerts[5].y = v.y;
        n->localVerts[5].z = -v.z;
        n->localVerts[6].x = -v.x;
        n->localVerts[6].y = -v.y;
        n->localVerts[6].z = v.z;
        n->localVerts[7].x = -v.x;
        n->localVerts[7].y = -v.y;
        n->localVerts[7].z = -v.z;
    } else {
        ((s32 *)n->localVerts)[0] = 0;
        ((s32 *)n->localVerts)[1] = 0;
        ((s32 *)n->localVerts)[2] = 0;
    }
    n->vertRooms = Memory_Alloc(n->nVerts * sizeof(u16));
    m[0][0] = m[0][1] = m[0][2] = m[0][3] = m[1][0] = m[1][1] = m[1][2] = m[1][3] = m[2][0] = m[2][1] = m[2][2] = m[2][3] = 0.0f;
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    m[0][3] = m[0][0] * pos.x + m[0][1] * pos.y + m[0][2] * pos.z + m[0][3];
    m[1][3] = m[1][0] * pos.x + m[1][1] * pos.y + m[1][2] * pos.z + m[1][3];
    m[2][3] = m[2][0] * pos.x + m[2][1] * pos.y + m[2][2] * pos.z + m[2][3];
    r[0][0] = m[0][0] * rot[0] + m[0][1] * rot[3] + m[0][2] * rot[6];
    r[0][1] = m[0][0] * rot[1] + m[0][1] * rot[4] + m[0][2] * rot[7];
    r[0][2] = m[0][0] * rot[2] + m[0][1] * rot[5] + m[0][2] * rot[8];
    r[0][3] = m[0][3];
    r[1][0] = m[1][0] * rot[0] + m[1][1] * rot[3] + m[1][2] * rot[6];
    r[1][1] = m[1][0] * rot[1] + m[1][1] * rot[4] + m[1][2] * rot[7];
    r[1][2] = m[1][0] * rot[2] + m[1][1] * rot[5] + m[1][2] * rot[8];
    r[1][3] = m[1][3];
    r[2][0] = m[2][0] * rot[0] + m[2][1] * rot[3] + m[2][2] * rot[6];
    r[2][1] = m[2][0] * rot[1] + m[2][1] * rot[4] + m[2][2] * rot[7];
    r[2][2] = m[2][0] * rot[2] + m[2][1] * rot[5] + m[2][2] * rot[8];
    r[2][3] = m[2][3];
    for (i = 0; i < n->nVerts; i++) {
        x = n->localVerts[i].x;
        y = n->localVerts[i].y;
        z = n->localVerts[i].z;
        p.x = r[0][0] * x + r[0][1] * y + r[0][2] * z + r[0][3];
        p.y = r[1][0] * x + r[1][1] * y + r[1][2] * z + r[1][3];
        p.z = r[2][0] * x + r[2][1] * y + r[2][2] * z + r[2][3];
        n->worldVerts[i] = p;
        n->vertRooms[i] = Coll_FindRoom(p);
    }
    n->pos = pos;
    n->rot[0][0] = rot[0];
    n->rot[0][1] = rot[1];
    n->rot[0][2] = rot[2];
    n->rot[1][0] = rot[3];
    n->rot[1][1] = rot[4];
    n->rot[1][2] = rot[5];
    n->rot[2][0] = rot[6];
    n->rot[2][1] = rot[7];
    n->rot[2][2] = rot[8];
    n->radius = sqrtf(n->half.x * n->half.x + n->half.y * n->half.y + n->half.z * n->half.z);
}

void CollShape_Free(CollShape *r) {
    if (r->localVerts != NULL) {
        Memory_Free(r->localVerts);
    }
    if (r->worldVerts != NULL) {
        Memory_Free(r->worldVerts);
    }
    if (r->vertRooms != NULL) {
        Memory_Free(r->vertRooms);
    }
}

void Coll_Register(CollObj *o) {
    u32 i;
    u16 k;
    CollRoom *r;
    CollPortal *pt;
    u32 lo;
    u32 hi;

    for (i = 0; i < o->shape.nVerts; i++) {
        k = o->shape.vertRooms[i];
        CollList_Add((CollNode **)&gCollLevel->rooms[k].list, (s32)o);
        CollList_Add(&o->rooms, k);
    }
    if (o->kind == 4) {
        r = &gCollLevel->rooms[o->shape.vertRooms[0]];
        pt = &gCollLevel->portals[r->firstPortal];
        for (i = 0; i < r->nPortals; i++, pt++) {
            if (pt->surf == 0) {
                ((void (*)(void *, void *, u16))CollList_Add)(&gCollLevel->rooms[pt->to].list, o, pt->to);
            }
        }
    }
    CollList_Add((CollNode **)&gCollAll, (s32)o);
    if ((o->kind != 0) & (o->kind != 5)) {
        CollList_Add((CollNode **)&gCollMovers, (s32)o);
    }
    if (o->kind == 3) {
        CollList_Add((CollNode **)&gCollRacers, (s32)o);
    }
    if (o->kind == 3 || o->kind == 4) {
        CollList_Add((CollNode **)&gCollCars, (s32)o);
    }
    if (((o->kind == 1) | (o->kind == 3)) || o->kind == 6) {
        CollList_Add((CollNode **)&gCollBodies, (s32)o);
    }
    if (o->kind == 4) {
        CollList_Add((CollNode **)&gCollPathCars, (s32)o);
    }
    if ((o->kind == 0) | (o->kind == 5)) {
        lo = 0x20;
        hi = 0x80;
    } else {
        lo = 0;
        hi = 0x20;
    }
    for (i = lo; i < hi; i++) {
        if (gCollIdUsed[i] == 0) {
            o->id = i;
            gCollIdUsed[i] = 1;
            break;
        }
    }
}

void Coll_Unregister(CollObj *o) {
    u32 i;
    u16 k;
    CollRoom *r;
    CollPortal *pt;

    gCollIdUsed[o->id] = 0;
    CollList_Remove((CollNode **)&gCollAll, (s32)o);
    if ((o->kind != 0) & (o->kind != 5)) {
        CollList_Remove((CollNode **)&gCollMovers, (s32)o);
    }
    if (o->kind == 3) {
        CollList_Remove((CollNode **)&gCollRacers, (s32)o);
    }
    if (o->kind == 3 || o->kind == 4) {
        CollList_Remove((CollNode **)&gCollCars, (s32)o);
    }
    if (((o->kind == 1) | (o->kind == 3)) || o->kind == 6) {
        CollList_Remove((CollNode **)&gCollBodies, (s32)o);
    }
    if (o->kind == 4) {
        CollList_Remove((CollNode **)&gCollPathCars, (s32)o);
    }
    for (i = 0; i < o->shape.nVerts; i++) {
        k = o->shape.vertRooms[i];
        CollList_Remove((CollNode **)&gCollLevel->rooms[k].list, (s32)o);
        CollList_Remove(&o->rooms, k);
    }
    if (o->kind == 4) {
        r = &gCollLevel->rooms[o->shape.vertRooms[0]];
        pt = &gCollLevel->portals[r->firstPortal];
        for (i = 0; i < r->nPortals; i++, pt++) {
            if (pt->surf == 0) {
                CollList_Remove((CollNode **)&gCollLevel->rooms[pt->to].list, (s32)o);
            }
        }
    }
    CollList_Clear(&o->rooms);
}

u16 Coll_FindRoom(Vec3f pos) {
    Vec3f p;
    Vec3f d;
    CollPlane pl;
    f32 best;
    f32 m;
    f32 dist;
    CollRoom *w;
    CollPortal *l;
    u16 i;
    u16 j;
    u16 bi;

    best = -60000.0f;
    bi = 0;
    m = 0.0f;
    w = gCollLevel->rooms;
    for (i = 0; i < gCollLevel->nRooms; w++, i++) {
        if (!(w->flags & 0x800)) {
            p.x = w->ox << 8;
            p.y = w->oy << 8;
            p.z = w->oz << 8;
            d.x = pos.x - p.x;
            d.y = pos.y - p.y;
            d.z = pos.z - p.z;
            l = &gCollLevel->portals[w->firstPortal];
            for (j = 0; j < w->nPortals; l++, j++) {
                pl.n.x = l->nx / 4096.0f;
                pl.n.y = l->ny / 4096.0f;
                pl.n.z = l->nz / 4096.0f;
                pl.d = l->d;
                pl.surf = l->surf;
                pl.to = l->to;
                dist = d.x * pl.n.x + d.y * pl.n.y + d.z * pl.n.z + pl.d;
                if ((j == 0) | (dist < m)) {
                    m = dist;
                }
            }
            if (0.0f < m) {
                return i;
            }
            if (best < m) {
                best = m;
                bi = i;
            }
        }
    }
    return bi;
}

void Coll_Update(void) {
    u32 i;
    Contact *e;
    ContactPair *pr;
    Car *pl;
    Car *pa;
    Car *pb;
    u8 changed;
    u8 isRacer;
    u8 isCar;
    u8 flag;
    f32 f;
    f32 r;

    gCollPairCount = 0;
    gCollContactCount = 0;
    gCollFrame++;
    Coll_SyncObjects();
    Coll_BroadPhase();
    Coll_Solve();
    for (i = 0, e = gCollContacts; i < gCollContactCount; e++, i++) {
        changed = e->o->contactFrame != gCollFrame;
        if (changed) {
            RaceAudio_OnContact(e);
        }
        isRacer = e->o->kind == 3;
        isCar = 0;
        if (isRacer || e->o->kind == 4) {
            isCar = 1;
        }
        flag = 0;
        if (isCar) {
            flag = ((Car *)e->o->owner)->crashed;
        }
        pl = e->o->owner;
        if (isRacer && !flag) {
            if (changed) {
                Car_NoteGroundContact(pl);
                if (pl->flags & 1) {
                    Car_ReportImpact(e);
                }
            }
            Car_CheckCrashContact(e);
            if (pl->hasGroundPlane && e->n.x * pl->planeN.x + e->n.y * pl->planeN.y + e->n.z * pl->planeN.z > 0.866f) {
                Car_SelfRight(pl, e);
            }
            pl->lastHitTime = RaceClock_Get();
        }
        e->o->contactFrame = gCollFrame;
        e->o->contactNorm = e->n;
        f = gSurfaceFriction[e->surface] / 100.0f;
        if (isCar && !isRacer && !flag) {
            f *= 4.0f;
        }
        r = RigidBody_ResolveWorldContact(e, f);
        if (isRacer & changed) {
            svcFxCarScrape(e, r);
        }
    }
    for (i = 0, pr = gCollPairs; i < gCollPairCount; pr++, i++) {
        pa = NULL;
        if (pr->o0->kind == 3 || pr->o0->kind == 4) {
            pa = pr->o0->owner;
        }
        pb = NULL;
        if (pr->o1->kind == 3 || pr->o1->kind == 4) {
            pb = pr->o1->owner;
        }
        RaceAudio_OnCollision(pr);
        if (pa != NULL) {
            if (pa->flags & 1) {
                Car_ReportPairImpact(pr, 0);
            }
            Car_CheckCrashPair(pr, 0);
        }
        if (pb != NULL) {
            if (pb->flags & 1) {
                Car_ReportPairImpact(pr, 1);
            }
            Car_CheckCrashPair(pr, 1);
        }
        if (pa != NULL) {
            if (pa->pickupFx[2]) {
                pr->o0->flags |= 0x20;
            }
            if (pa->pickupFx[3]) {
                pr->o0->flags |= 0x40;
            }
        }
        if (pb != NULL) {
            if (pb->pickupFx[2]) {
                pr->o1->flags |= 0x20;
            }
            if (pb->pickupFx[3]) {
                pr->o1->flags |= 0x40;
            }
        }
        if ((pr->o0->flags & 0x20) && (pr->o1->flags & 0x20)) {
            pr->o0->flags &= ~0x20;
            pr->o1->flags &= ~0x20;
        }
        if ((pr->o0->flags & 0x40) && (pr->o1->flags & 0x40)) {
            pr->o0->flags &= ~0x40;
            pr->o1->flags &= ~0x40;
        }
        RigidBody_ResolvePairContact(pr);
        if (pa != NULL) {
            pr->o0->flags &= ~0x60;
        }
        if (pb != NULL) {
            pr->o1->flags &= ~0x60;
        }
        if (pa != NULL && pb != NULL && (pa->flags & 1) && (pb->flags & 1)) {
            Replay_Record();
        }
    }
}

#define TRANSFORM_SHAPE_(sp) { \
    s = (sp); \
    m[0] = s->rot[0][0]; \
    m[1] = s->rot[0][1]; \
    m[2] = s->rot[0][2]; \
    m[3] = s->pos.x; \
    m[4] = s->rot[1][0]; \
    m[5] = s->rot[1][1]; \
    m[6] = s->rot[1][2]; \
    m[7] = s->pos.y; \
    m[8] = s->rot[2][0]; \
    m[9] = s->rot[2][1]; \
    m[10] = s->rot[2][2]; \
    m[11] = s->pos.z; \
    for (i = 0, src = s->localVerts, dst = s->worldVerts; i < s->nVerts; src++, dst++, i++) { \
        f32 x = src->x; \
        f32 y = src->y; \
        f32 z = src->z; \
        dst->x = m[0] * x + m[1] * y + m[2] * z + m[3]; \
        dst->y = m[4] * x + m[5] * y + m[6] * z + m[7]; \
        dst->z = m[8] * x + m[9] * y + m[10] * z + m[11]; \
    } \
}

void Coll_SyncObjects(void) {
    CollObjNode *it;
    CollObj *o;
    RigidBody *b;
    Car *c;
    CollShape *s;
    f32 m[12];
    u8 i;
    Vec3f *src;
    Vec3f *dst;

    for (it = gCollAll; it != NULL; it = it->next) {
        o = it->obj;
        if (o->kind != 0 && o->kind != 2 && o->kind != 5) {
            b = o->body;
            if (!b->frozen) {
                f32 speed;
                f32 angSpeed;

                o->shape.pos.x = b->pos.x + b->centerOffset.x;
                o->shape.pos.y = b->pos.y + b->centerOffset.y;
                o->shape.pos.z = b->pos.z + b->centerOffset.z;
                o->shape.rot[0][0] = b->r.m[0][0];
                o->shape.rot[0][1] = b->r.m[0][1];
                o->shape.rot[0][2] = b->r.m[0][2];
                o->shape.rot[1][0] = b->r.m[1][0];
                o->shape.rot[1][1] = b->r.m[1][1];
                o->shape.rot[1][2] = b->r.m[1][2];
                o->shape.rot[2][0] = b->r.m[2][0];
                o->shape.rot[2][1] = b->r.m[2][1];
                o->shape.rot[2][2] = b->r.m[2][2];

                TRANSFORM_SHAPE_(&o->shape);

                speed = b->speed;
                angSpeed = b->wlen;
                if (o->kind == 3) {
                    c = o->car;
                    if (c->wheelsOnGround == c->nPoints) {
                        if (((speed < 24.0f) & (angSpeed < 0.17453279f)) &&
                            !(c->throttle < 0.0f) && !(c->throttle > 0.0f) &&
                            !(c->brake < 0.0f) && !(c->brake > 0.0f)) {
                            b->sleepFrames++;
                            if ((u32)b->sleepFrames >= 40) {
                                b->frozen = 1;
                            }
                        } else {
                            b->sleepFrames = 0;
                        }
                    }
                } else {
                    if ((speed < 96.0f) & (angSpeed < 1.570795f)) {
                        b->sleepFrames++;
                        if ((u32)b->sleepFrames >= 100) {
                            b->frozen = 1;
                        }
                    } else {
                        b->sleepFrames = 0;
                    }
                }
            }
        } else if (o->kind == 2) {
            TRANSFORM_SHAPE_(&o->shape);
        }
    }
}

#define ABS_F_(v) ((v) < 0.0f ? -(v) : (v))
#define MAX_F_(a, b) ((a) > (b) ? (a) : (b))

void Coll_BroadPhase(void) {
    f32 d[3];
    f32 r;
    f32 m;
    CollObjNode *it;
    CollObjNode *jt;
    CollNode *ri;
    CollObj *a;
    CollObj *b;
    CollShape *pa;
    CollShape *pb;
    s32 res;

    for (it = gCollCars; it != NULL; it = it->next) {
        a = it->obj;
        if (a->flags & 1) {
            continue;
        }
        for (jt = it->next; jt != NULL; jt = jt->next) {
            b = jt->obj;
            if (b->flags & 1) {
                continue;
            }
            d[0] = b->shape.pos.x - a->shape.pos.x;
            d[1] = b->shape.pos.y - a->shape.pos.y;
            d[2] = b->shape.pos.z - a->shape.pos.z;
            pa = &a->shape;
            pb = &b->shape;
            m = MAX_F_(MAX_F_(ABS_F_(d[0]), ABS_F_(d[1])), ABS_F_(d[2]));
            r = pa->radius + pb->radius;
            if (m < r + r * 0.5f) {
                res = CollBox_FindSeparatingAxis(pa, pb);
                if (res != 0) {
                    gCollSepCache[a->id][b->id] = res;
                } else {
                    Coll_ResolveBoxPair(a, b);
                }
            }
        }
    }
    for (it = gCollMovers; it != NULL; it = it->next) {
        a = it->obj;
        if ((a->body != NULL && a->body->frozen != 0) || (a->flags & 1)) {
            continue;
        }
        for (ri = a->rooms; ri != NULL; ri = ri->next) {
            CollRoom *rm = &gCollLevel->rooms[ri->key];
            for (jt = rm->list; jt != NULL; jt = jt->next) {
                b = jt->obj;
                if (b == a || (b->flags & 1) || ((b->body == NULL || b->body->frozen == 0) && b->broadFrame == gCollFrame)) {
                    continue;
                }
                if (!gCollTypeMask[a->kind][b->kind]) {
                    continue;
                }
                d[0] = b->shape.pos.x - a->shape.pos.x;
                d[1] = b->shape.pos.y - a->shape.pos.y;
                d[2] = b->shape.pos.z - a->shape.pos.z;
                pa = &a->shape;
                pb = &b->shape;
                m = MAX_F_(MAX_F_(ABS_F_(d[0]), ABS_F_(d[1])), ABS_F_(d[2]));
                r = pa->radius + pb->radius;
                if (m < r + r * 0.5f) {
                    res = CollBox_FindSeparatingAxis(pa, pb);
                    if (res != 0) {
                        gCollSepCache[a->id][b->id] = res;
                    } else if (b->kind == 5) {
                        Pickup_Collect(a->car, b->pickup);
                    } else {
                        Coll_ResolveBoxPair(a, b);
                    }
                }
            }
        }
        a->broadFrame = gCollFrame;
    }
}

u8 CollBox_FindSeparatingAxis(CollShape *a, CollShape *b) {
    f32 mt[3][3];
    f32 R[3][3];
    Vec3f d;
    Vec3f t;
    f32 tx, ty, tz;
    f32 ax, ay, az;
    f32 bx, by, bz;
    f32 r00, r01, r02, r10, r11, r12, r20, r21, r22;
    f32 a00, a01, a02, a10, a11, a12, a20, a21, a22;
    f32 v;
    f32 sep;
    f32 eps = 0.001f;

    mt[0][0] = a->rot[0][0]; mt[0][1] = a->rot[1][0]; mt[0][2] = a->rot[2][0];
    mt[1][0] = a->rot[0][1]; mt[1][1] = a->rot[1][1]; mt[1][2] = a->rot[2][1];
    mt[2][0] = a->rot[0][2]; mt[2][1] = a->rot[1][2]; mt[2][2] = a->rot[2][2];

    R[0][0] = mt[0][0] * b->rot[0][0] + mt[0][1] * b->rot[1][0] + mt[0][2] * b->rot[2][0];
    R[0][1] = mt[0][0] * b->rot[0][1] + mt[0][1] * b->rot[1][1] + mt[0][2] * b->rot[2][1];
    R[0][2] = mt[0][0] * b->rot[0][2] + mt[0][1] * b->rot[1][2] + mt[0][2] * b->rot[2][2];
    R[1][0] = mt[1][0] * b->rot[0][0] + mt[1][1] * b->rot[1][0] + mt[1][2] * b->rot[2][0];
    R[1][1] = mt[1][0] * b->rot[0][1] + mt[1][1] * b->rot[1][1] + mt[1][2] * b->rot[2][1];
    R[1][2] = mt[1][0] * b->rot[0][2] + mt[1][1] * b->rot[1][2] + mt[1][2] * b->rot[2][2];
    R[2][0] = mt[2][0] * b->rot[0][0] + mt[2][1] * b->rot[1][0] + mt[2][2] * b->rot[2][0];
    R[2][1] = mt[2][0] * b->rot[0][1] + mt[2][1] * b->rot[1][1] + mt[2][2] * b->rot[2][1];
    R[2][2] = mt[2][0] * b->rot[0][2] + mt[2][1] * b->rot[1][2] + mt[2][2] * b->rot[2][2];

    d.x = b->pos.x - a->pos.x;
    d.y = b->pos.y - a->pos.y;
    d.z = b->pos.z - a->pos.z;
    t = Mat3_MulVec_(mt, &d);

    tx = t.x; ty = t.y; tz = t.z;
    ax = a->half.x; ay = a->half.y; az = a->half.z;
    bx = b->half.x; by = b->half.y; bz = b->half.z;
    r00 = R[0][0]; r01 = R[0][1]; r02 = R[0][2];
    r10 = R[1][0]; r11 = R[1][1]; r12 = R[1][2];
    r20 = R[2][0]; r21 = R[2][1]; r22 = R[2][2];

    a00 = r00; if (a00 < 0.0f) a00 = -a00; a00 += eps;
    a01 = r01; if (a01 < 0.0f) a01 = -a01; a01 += eps;
    a02 = r02; if (a02 < 0.0f) a02 = -a02; a02 += eps;
    a10 = r10; if (a10 < 0.0f) a10 = -a10; a10 += eps;
    a11 = r11; if (a11 < 0.0f) a11 = -a11; a11 += eps;
    a12 = r12; if (a12 < 0.0f) a12 = -a12; a12 += eps;
    a20 = r20; if (a20 < 0.0f) a20 = -a20; a20 += eps;
    a21 = r21; if (a21 < 0.0f) a21 = -a21; a21 += eps;
    a22 = r22; if (a22 < 0.0f) a22 = -a22; a22 += eps;

    v = tx; if (v < 0.0f) v = -v;
    sep = v - (ax + (bx * a00 + (by * a01 + bz * a02)));
    if (sep > 0.0f) return 1;
    gCollSepDepth[1] = sep;

    v = tx * r00 + (ty * r10 + tz * r20); if (v < 0.0f) v = -v;
    sep = v - (bx + (ax * a00 + (ay * a10 + az * a20)));
    if (sep > 0.0f) return 2;
    gCollSepDepth[2] = sep;

    v = ty; if (v < 0.0f) v = -v;
    sep = v - (ay + (bx * a10 + (by * a11 + bz * a12)));
    if (sep > 0.0f) return 3;
    gCollSepDepth[3] = sep;

    v = tx * r01 + (ty * r11 + tz * r21); if (v < 0.0f) v = -v;
    sep = v - (by + (ax * a01 + (ay * a11 + az * a21)));
    if (sep > 0.0f) return 4;
    gCollSepDepth[4] = sep;

    v = tz; if (v < 0.0f) v = -v;
    sep = v - (az + (bx * a20 + (by * a21 + bz * a22)));
    if (sep > 0.0f) return 5;
    gCollSepDepth[5] = sep;

    v = tx * r02 + (ty * r12 + tz * r22); if (v < 0.0f) v = -v;
    sep = v - (bz + (ax * a02 + (ay * a12 + az * a22)));
    if (sep > 0.0f) return 6;
    gCollSepDepth[6] = sep;

    v = tz * r10 - ty * r20; if (v < 0.0f) v = -v;
    sep = v - (ay * a20 + (az * a10 + (by * a02 + bz * a01)));
    if (sep > 0.0f) return 7;
    gCollSepDepth[7] = sep;

    v = tz * r11 - ty * r21; if (v < 0.0f) v = -v;
    sep = v - (ay * a21 + (az * a11 + (bx * a02 + bz * a00)));
    if (sep > 0.0f) return 8;
    gCollSepDepth[8] = sep;

    v = tz * r12 - ty * r22; if (v < 0.0f) v = -v;
    sep = v - (ay * a22 + (az * a12 + (bx * a01 + by * a00)));
    if (sep > 0.0f) return 9;
    gCollSepDepth[9] = sep;

    v = tx * r20 - tz * r00; if (v < 0.0f) v = -v;
    sep = v - (ax * a20 + (az * a00 + (by * a12 + bz * a11)));
    if (sep > 0.0f) return 10;
    gCollSepDepth[10] = sep;

    v = tx * r21 - tz * r01; if (v < 0.0f) v = -v;
    sep = v - (ax * a21 + (az * a01 + (bx * a12 + bz * a10)));
    if (sep > 0.0f) return 11;
    gCollSepDepth[11] = sep;

    v = tx * r22 - tz * r02; if (v < 0.0f) v = -v;
    sep = v - (ax * a22 + (az * a02 + (bx * a11 + by * a10)));
    if (sep > 0.0f) return 12;
    gCollSepDepth[12] = sep;

    v = ty * r00 - tx * r10; if (v < 0.0f) v = -v;
    sep = v - (ax * a10 + (ay * a00 + (by * a22 + bz * a21)));
    if (sep > 0.0f) return 13;
    gCollSepDepth[13] = sep;

    v = ty * r01 - tx * r11; if (v < 0.0f) v = -v;
    sep = v - (ax * a11 + (ay * a01 + (bx * a22 + bz * a20)));
    if (sep > 0.0f) return 14;
    gCollSepDepth[14] = sep;

    v = ty * r02 - tx * r12; if (v < 0.0f) v = -v;
    sep = v - (ax * a12 + (ay * a02 + (bx * a21 + by * a20)));
    if (sep > 0.0f) return 15;
    gCollSepDepth[15] = sep;

    return 0;
}

void Coll_ResolveBoxPair(CollObj *a, CollObj *b) {
    Vec3f t;
    Vec3f u;
    Vec3f v;
    Vec3f n;
    CollShape *pa;
    Vec3f *va;
    Vec3f *vb;
    u8 flag;
    CollShape *pb;
    CollShape *x;
    CollShape *y;
    RigidBody *qa;
    RigidBody *qb;
    u8 code;
    Vec3f *p;
    f32 best;
    f32 d;
    f32 dd;
    u8 i;
    f32 inv;

    flag = 0;
    pb = &b->shape;
    va = a->shape.worldVerts;
    pa = &a->shape;
    vb = b->shape.worldVerts;
    x = pa;
    qa = a->body;
    qb = b->body;
    y = pb;
    if (a->kind == 3) {
        va += a->car->nPoints;
        if (a->car->pickupFx[1] != 0 || (a->car->w540 & 1)) {
            flag = 1;
        }
    }
    if (b->kind == 3) {
        vb += b->car->nPoints;
    }
    code = gCollSepCache[a->id][b->id];
    if (code == 0 && a->body != NULL) {
        t = a->shape.pos;
        a->shape.pos.x = t.x - a->body->vel.x;
        a->shape.pos.y = t.y - a->body->vel.y;
        a->shape.pos.z = t.z - a->body->vel.z;
        code = CollBox_FindSeparatingAxis(&a->shape, &b->shape);
        gCollSepCache[a->id][b->id] = code;
        a->shape.pos = t;
    }
    if (code == 0) {
        n.x = x->pos.x - y->pos.x;
        n.y = x->pos.y - y->pos.y;
        n.z = x->pos.z - y->pos.z;
    } else {
        switch (code) {
            case 1: u.x = x->rot[0][1]; u.y = x->rot[1][1]; u.z = x->rot[2][1]; v.x = x->rot[0][2]; v.y = x->rot[1][2]; v.z = x->rot[2][2]; break;
            case 2: u.x = y->rot[0][1]; u.y = y->rot[1][1]; u.z = y->rot[2][1]; v.x = y->rot[0][2]; v.y = y->rot[1][2]; v.z = y->rot[2][2]; break;
            case 3: u.x = x->rot[0][2]; u.y = x->rot[1][2]; u.z = x->rot[2][2]; v.x = x->rot[0][0]; v.y = x->rot[1][0]; v.z = x->rot[2][0]; break;
            case 4: u.x = y->rot[0][2]; u.y = y->rot[1][2]; u.z = y->rot[2][2]; v.x = y->rot[0][0]; v.y = y->rot[1][0]; v.z = y->rot[2][0]; break;
            case 5: u.x = x->rot[0][0]; u.y = x->rot[1][0]; u.z = x->rot[2][0]; v.x = x->rot[0][1]; v.y = x->rot[1][1]; v.z = x->rot[2][1]; break;
            case 6: u.x = y->rot[0][0]; u.y = y->rot[1][0]; u.z = y->rot[2][0]; v.x = y->rot[0][1]; v.y = y->rot[1][1]; v.z = y->rot[2][1]; break;
            case 7: u.x = x->rot[0][0]; u.y = x->rot[1][0]; u.z = x->rot[2][0]; v.x = y->rot[0][0]; v.y = y->rot[1][0]; v.z = y->rot[2][0]; break;
            case 8: u.x = x->rot[0][0]; u.y = x->rot[1][0]; u.z = x->rot[2][0]; v.x = y->rot[0][1]; v.y = y->rot[1][1]; v.z = y->rot[2][1]; break;
            case 9: u.x = x->rot[0][0]; u.y = x->rot[1][0]; u.z = x->rot[2][0]; v.x = y->rot[0][2]; v.y = y->rot[1][2]; v.z = y->rot[2][2]; break;
            case 10: u.x = x->rot[0][1]; u.y = x->rot[1][1]; u.z = x->rot[2][1]; v.x = y->rot[0][0]; v.y = y->rot[1][0]; v.z = y->rot[2][0]; break;
            case 11: u.x = x->rot[0][1]; u.y = x->rot[1][1]; u.z = x->rot[2][1]; v.x = y->rot[0][1]; v.y = y->rot[1][1]; v.z = y->rot[2][1]; break;
            case 12: u.x = x->rot[0][1]; u.y = x->rot[1][1]; u.z = x->rot[2][1]; v.x = y->rot[0][2]; v.y = y->rot[1][2]; v.z = y->rot[2][2]; break;
            case 13: u.x = x->rot[0][2]; u.y = x->rot[1][2]; u.z = x->rot[2][2]; v.x = y->rot[0][0]; v.y = y->rot[1][0]; v.z = y->rot[2][0]; break;
            case 14: u.x = x->rot[0][2]; u.y = x->rot[1][2]; u.z = x->rot[2][2]; v.x = y->rot[0][1]; v.y = y->rot[1][1]; v.z = y->rot[2][1]; break;
            case 15: u.x = x->rot[0][2]; u.y = x->rot[1][2]; u.z = x->rot[2][2]; v.x = y->rot[0][2]; v.y = y->rot[1][2]; v.z = y->rot[2][2]; break;
        }
        n.x = u.y * v.z - v.y * u.z;
        n.y = v.x * u.z - u.x * v.z;
        n.z = u.x * v.y - v.x * u.y;
    }
    if (sqrtf(n.x * n.x + n.y * n.y + n.z * n.z) < 0.1f) {
        return;
    }
    inv = 1.0f / sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
    n.x *= inv;
    n.y *= inv;
    n.z *= inv;
    t.x = y->pos.x - x->pos.x;
    t.y = y->pos.y - x->pos.y;
    t.z = y->pos.z - x->pos.z;
    if (t.x * n.x + t.y * n.y + t.z * n.z < 0.0f) {
        n.x = -n.x;
        n.y = -n.y;
        n.z = -n.z;
    }
    if ((code == 1) | (code == 3) || code == 5) {
        if (code == 1) {
            t.x = n.x * x->half.x;
            t.y = n.y * x->half.x;
            t.z = n.z * x->half.x;
        } else if (code == 3) {
            t.x = n.x * x->half.y;
            t.y = n.y * x->half.y;
            t.z = n.z * x->half.y;
        } else {
            t.x = n.x * x->half.z;
            t.y = n.y * x->half.z;
            t.z = n.z * x->half.z;
        }
        t.x += x->pos.x;
        t.y += x->pos.y;
        t.z += x->pos.z;
        dd = -(n.x * t.x + n.y * t.y + n.z * t.z);
        p = vb;
        best = 1000.0f;
        for (i = 0; i < ((pb->nVerts < 8) ? pb->nVerts : 8); p++, i++) {
            d = p->x * n.x + p->y * n.y + p->z * n.z + dd;
            if (d < 0.0f) {
                d = -d;
            }
            if (d < best) {
                best = d;
                t = *p;
            }
        }
        if (gCollPairCount < 16) {
            ContactPair *r = &gCollPairs[gCollPairCount];
            r->o0 = (Collider *)b;
            r->o1 = (Collider *)a;
            r->p = t;
            r->n = n;
            gCollPairCount++;
        }
    } else if ((code == 2) | (code == 4) || code == 6) {
        n.x = -n.x;
        n.y = -n.y;
        n.z = -n.z;
        if (code == 2) {
            t.x = n.x * y->half.x;
            t.y = n.y * y->half.x;
            t.z = n.z * y->half.x;
        } else if (code == 4) {
            t.x = n.x * y->half.y;
            t.y = n.y * y->half.y;
            t.z = n.z * y->half.y;
        } else {
            t.x = n.x * y->half.z;
            t.y = n.y * y->half.z;
            t.z = n.z * y->half.z;
        }
        t.x += y->pos.x;
        t.y += y->pos.y;
        t.z += y->pos.z;
        dd = -(n.x * t.x + n.y * t.y + n.z * t.z);
        p = va;
        best = 1000.0f;
        for (i = 0; i < ((pa->nVerts < 8) ? pa->nVerts : 8); p++, i++) {
            d = p->x * n.x + p->y * n.y + p->z * n.z + dd;
            if (d < 0.0f) {
                d = -d;
            }
            if (d < best) {
                best = d;
                t = *p;
            }
        }
        if (gCollPairCount < 16) {
            ContactPair *r = &gCollPairs[gCollPairCount];
            r->o0 = (Collider *)a;
            r->o1 = (Collider *)b;
            r->p = t;
            r->n = n;
            gCollPairCount++;
        }
        n.x = -n.x;
        n.y = -n.y;
        n.z = -n.z;
    } else {
        t.x = y->pos.x - x->pos.x;
        t.y = y->pos.y - x->pos.y;
        t.z = y->pos.z - x->pos.z;
        t.x *= 0.5f;
        t.y *= 0.5f;
        t.z *= 0.5f;
        t.x = x->pos.x + t.x;
        t.y = x->pos.y + t.y;
        t.z = x->pos.z + t.z;
        if (gCollPairCount < 16) {
            ContactPair *r = &gCollPairs[gCollPairCount];
            r->o0 = (Collider *)b;
            r->o1 = (Collider *)a;
            r->p = t;
            r->n = n;
            gCollPairCount++;
        }
    }
    n.x *= gCollSepDepth[code];
    n.y *= gCollSepDepth[code];
    n.z *= gCollSepDepth[code];
    if ((a->kind != 0) & (a->kind != 2)) {
        if ((b->kind != 0) & (b->kind != 2)) {
            n.x *= 0.5f;
            n.y *= 0.5f;
            n.z *= 0.5f;
        }
        if ((a->kind != 0) & (a->kind != 2)) {
            if (!(b->flags & 4) && (!(b->flags & 2) || ((b->weight >= 10000) & !flag))) {
                t.x = qa->pos.x + qa->centerOffset.x;
                t.y = qa->pos.y + qa->centerOffset.y;
                t.z = qa->pos.z + qa->centerOffset.z;
                t.x += n.x;
                t.y += n.y;
                t.z += n.z;
                qa->pos.x = t.x - qa->centerOffset.x;
                qa->pos.y = t.y - qa->centerOffset.y;
                qa->pos.z = t.z - qa->centerOffset.z;
                qa->frozen = 0;
            }
        }
    }
    n.x = -n.x;
    n.y = -n.y;
    n.z = -n.z;
    if ((b->kind != 0) & (b->kind != 2)) {
        t.x = qb->pos.x + qb->centerOffset.x;
        t.y = qb->pos.y + qb->centerOffset.y;
        t.z = qb->pos.z + qb->centerOffset.z;
        t.x += n.x;
        t.y += n.y;
        t.z += n.z;
        qb->pos.x = t.x - qb->centerOffset.x;
        qb->pos.y = t.y - qb->centerOffset.y;
        qb->pos.z = t.z - qb->centerOffset.z;
        qb->frozen = 0;
    }
}

void Coll_Solve(void) {
    CollObjNode *it;
    CollObj *o;
    Car *c;

    Coll_UpdateRooms();
    Coll_ProbeWheels();
    Coll_FindGroundPlanes();
    Coll_PointsVsWorld();
    Coll_BoxCornersVsWorld();
    Coll_RacersVsWorldEdges();
    for (it = gCollCars; it != NULL; it = it->next) {
        o = it->obj;
        if (o->flags & 0x10) {
            Coll_ApplyRoomFlags(o, *o->shape.vertRooms, 0);
            o->flags &= ~0x10;
        }
    }
    for (it = gCollCars; it != NULL; it = it->next) {
        o = it->obj;
        c = o->car;
        if (c->flags & 0x800) {
            Car_StartCrash(c, 0, 1);
        } else if (c->flags & 0x1000) {
            Car_StartCrash(c, 0, 0);
        } else if (c->flags & 0x2000) {
            Car_StartCrash(c, 0, 0);
        }
    }
}

void Coll_UpdateRooms(void) {
    CollPlane pl;
    Vec3f org;
    Vec3f d;
    Vec3f rel;
    s32 old[14];
    s32 new[14];
    CollObjNode *it;
    CollObj *o;
    CollShape *b;
    CollNode *ri;
    CollRoom *rm;
    CollPortal *p;
    u32 n, i, k;
    s32 room;
    RigidBody *pp;
    u8 busy;
    f32 dot;

    for (it = gCollMovers; it != NULL; it = it->next) {
        o = it->obj;
        busy = 0;
        if ((pp = o->body) != NULL) {
            busy = pp->frozen;
        }
        if (busy) {
            continue;
        }
        n = o->shape.nVerts;
        b = &o->shape;
        for (i = 0; i < n; i++) {
            new[i] = old[i] = b->vertRooms[i];
        }
        for (ri = o->rooms; ri != NULL; ri = ri->next) {
            room = ri->key;
            rm = &gCollLevel->rooms[room];
            org.x = rm->ox << 8;
            org.y = rm->oy << 8;
            org.z = rm->oz << 8;
            rel.x = o->shape.pos.x - org.x;
            rel.y = o->shape.pos.y - org.y;
            rel.z = o->shape.pos.z - org.z;
            p = &gCollLevel->portals[rm->firstPortal];
            for (i = 0; i < rm->nPortals; p++, i++) {
                if (p->surf == 0) {
                    pl.n.x = p->nx / 4096.0f;
                    pl.n.y = p->ny / 4096.0f;
                    pl.n.z = p->nz / 4096.0f;
                    pl.d = p->d;
                    pl.surf = p->surf;
                    pl.to = p->to;
                    dot = rel.x * pl.n.x + rel.y * pl.n.y + rel.z * pl.n.z + pl.d;
                    if (n == 1) {
                        if (dot < 0.0f) {
                            new[0] = pl.to;
                        }
                    } else if (dot < o->shape.radius) {
                        for (k = 0; k < n; k++) {
                            if (old[k] == room) {
                                d.x = b->worldVerts[k].x - org.x;
                                d.y = b->worldVerts[k].y - org.y;
                                d.z = b->worldVerts[k].z - org.z;
                                if ((dot = d.x * pl.n.x + d.y * pl.n.y + d.z * pl.n.z + pl.d) < 0.0f) {
                                    new[k] = pl.to;
                                }
                            }
                        }
                    }
                }
            }
        }
        for (i = 0; i < n; i++) {
            if (new[i] != old[i]) {
                CollList_Remove((CollNode **)&gCollLevel->rooms[old[i]].list, (s32)o);
                CollList_Remove(&o->rooms, old[i]);
                b->vertRooms[i] = new[i];
                CollList_Add((CollNode **)&gCollLevel->rooms[new[i]].list, (s32)o);
                CollList_Add(&o->rooms, new[i]);
                if (i == 0 && (o->kind == 3 || o->kind == 4)) {
                    o->flags |= 0x10;
                    if (o->kind == 4) {
                        rm = &gCollLevel->rooms[old[0]];
                        p = &gCollLevel->portals[rm->firstPortal];
                        for (k = 0; k < rm->nPortals; p++, k++) {
                            if (p->surf == 0) {
                                CollList_Remove((CollNode **)&gCollLevel->rooms[p->to].list, (s32)o);
                            }
                        }
                        rm = &gCollLevel->rooms[new[0]];
                        p = &gCollLevel->portals[rm->firstPortal];
                        for (k = 0; k < rm->nPortals; p++, k++) {
                            if (p->surf == 0) {
                                CollList_Add((CollNode **)&gCollLevel->rooms[p->to].list, (s32)o);
                            }
                        }
                    }
                }
            }
        }
    }
}

void Coll_ProbeWheels(void) {
    Vec3f tmp;
    Vec3f q0;
    Vec3f q1;
    Vec3f q2;
    Vec3f q3;
    Vec3f u;
    CollPlane pl;
    Vec3f rpos;
    Vec3f wpos;
    Vec3f rel;
    Vec3f p0;
    Vec3f p1;
    Vec3f v;
    f32 bestDist[2][6];
    f32 minDist[2][6];
    f32 maxDist[2][6];
    u32 surfType[2][6];
    u32 surfGrip[2][6];
    Vec3f hitNormal[2][6];
    f32 wheelRad[2][6];
    Vec3f carUp[2];
    Vec3f n0;
    Vec3f n1;
    CollObjNode *node;
    CollObj *o;
    Car *car;
    CollShape *b;
    CollNode *rn;
    CollRoom *room;
    CollPortal *pt;
    CollQuad *seg;
    u32 id;
    u32 nWheels;
    u32 i;
    u32 j;
    u32 roomIdx;
    f32 d0, d1, t, s, inv, dist, dotN, pen, force, k;
    f32 e0, e1;

    for (node = gCollRacers; node != NULL; node = node->next) {
        o = node->obj;
        car = o->car;
        if (car->frozen == 0 && car->crashed == 0) {
            id = car->id;
            nWheels = car->nPoints;
            carUp[id].x = car->rot.m[0][2];
            carUp[id].y = car->rot.m[1][2];
            carUp[id].z = car->rot.m[2][2];
            for (i = 0; i < nWheels; i++) {
                minDist[id][i] = (car->points[i].flags & 1) ? car->f5FC : car->f5F8;
                maxDist[id][i] = (car->points[i].flags & 1) ? car->k[18] : car->k[12];
                bestDist[id][i] = -minDist[id][i];
                wheelRad[id][i] = car->points[i].h * 0.5f;
            }
        }
    }

    for (node = gCollRacers; node != NULL; node = node->next) {
        o = node->obj;
        car = o->car;
        if (car->frozen == 0 && car->crashed == 0) {
            b = &o->shape;
            nWheels = car->nPoints;
            id = car->id;
            for (rn = o->rooms; rn != NULL; rn = rn->next) {
                roomIdx = rn->key;
                room = &gCollLevel->rooms[roomIdx];
                if (room->flags & 0x800) {
                    f32 pd0, pd1;
                    f32 scale = 0.01f;
                    f32 minDot = 0.9f;
                    rpos.x = (f32)(room->ox << 8);
                    rpos.y = (f32)(room->oy << 8);
                    rpos.z = (f32)(room->oz << 8);
                    pt = &gCollLevel->portals[room->firstPortal];
                    n0.x = pt->nx / 4096.0f;
                    n0.y = pt->ny / 4096.0f;
                    n0.z = pt->nz / 4096.0f;
                    pd0 = pt->d;
                    pt++;
                    n1.x = pt->nx / 4096.0f;
                    n1.y = pt->ny / 4096.0f;
                    n1.z = pt->nz / 4096.0f;
                    pd1 = pt->d;
                    seg = &gCollLevel->quads[room->param.val];
                    q0.x = seg->v[0][0];
                    q0.y = seg->v[0][1];
                    q0.z = seg->v[0][2];
                    q1.x = seg->v[2][0];
                    q1.y = seg->v[2][1];
                    q1.z = seg->v[2][2];
                    seg++;
                    q2.x = seg->v[0][0];
                    q2.y = seg->v[0][1];
                    q2.z = seg->v[0][2];
                    q3.x = seg->v[2][0];
                    q3.y = seg->v[2][1];
                    q3.z = seg->v[2][2];
                    for (j = 0; j < nWheels; j++) {
                        if (b->vertRooms[j] == roomIdx) {
                            wpos.x = b->worldVerts[j].x - rpos.x;
                            wpos.y = b->worldVerts[j].y - rpos.y;
                            wpos.z = b->worldVerts[j].z - rpos.z;
                            d0 = wpos.x * n0.x + wpos.y * n0.y + wpos.z * n0.z + pd0;
                            d1 = wpos.x * n1.x + wpos.y * n1.y + wpos.z * n1.z + pd1;
                            t = d1 / (d0 + d1);
                            s = 1.0f - t;
                            p0.x = q0.x * t + q2.x * s;
                            p0.y = q0.y * t + q2.y * s;
                            p0.z = q0.z * t + q2.z * s;
                            p1.x = q1.x * t + q3.x * s;
                            p1.y = q1.y * t + q3.y * s;
                            p1.z = q1.z * t + q3.z * s;
                            u.x = (p1.x - p0.x) * scale;
                            u.y = (p1.y - p0.y) * scale;
                            u.z = (p1.z - p0.z) * scale;
                            tmp.x = wpos.x - p0.x;
                            tmp.y = wpos.y - p0.y;
                            tmp.z = wpos.z - p0.z;
                            e0 = u.x * tmp.x + u.y * tmp.y + u.z * tmp.z;
                            tmp.x = p1.x - wpos.x;
                            tmp.y = p1.y - wpos.y;
                            tmp.z = p1.z - wpos.z;
                            e1 = u.x * tmp.x + u.y * tmp.y + u.z * tmp.z;
                            t = e0 / (e0 + e1);
                            s = 1.0f - t;
                            v.x = (q2.x - q0.x) * s + (q3.x - q1.x) * t;
                            v.y = (q2.y - q0.y) * s + (q3.y - q1.y) * t;
                            v.z = (q2.z - q0.z) * s + (q3.z - q1.z) * t;
                            tmp.x = u.y * v.z - v.y * u.z;
                            tmp.y = v.x * u.z - u.x * v.z;
                            tmp.z = u.x * v.y - v.x * u.y;
                            inv = 1.0f / sqrtf(tmp.x * tmp.x + tmp.y * tmp.y + tmp.z * tmp.z);
                            tmp.x *= inv;
                            tmp.y *= inv;
                            tmp.z *= inv;
                            u.x = wpos.x - p0.x;
                            u.y = wpos.y - p0.y;
                            u.z = wpos.z - p0.z;
                            dist = tmp.x * u.x + tmp.y * u.y + tmp.z * u.z;
                            dotN = carUp[id].x * tmp.x + carUp[id].y * tmp.y + carUp[id].z * tmp.z;
                            if (dotN > minDot) {
                                pen = -((dist - wheelRad[id][j]) / dotN);
                                if (pen > bestDist[id][j]) {
                                    bestDist[id][j] = pen;
                                    hitNormal[id][j] = tmp;
                                    surfType[id][j] = room->surf;
                                    surfGrip[id][j] = gSurfaceFriction[room->surf];
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    for (node = gCollRacers; node != NULL; node = node->next) {
        o = node->obj;
        car = o->car;
        if (car->frozen == 0 && car->crashed == 0) {
            b = &o->shape;
            nWheels = car->nPoints;
            id = car->id;
            for (rn = o->rooms; rn != NULL; rn = rn->next) {
                roomIdx = rn->key;
                room = &gCollLevel->rooms[roomIdx];
                if (!(room->flags & 0x800)) {
                    rpos.x = (f32)(room->ox << 8);
                    rpos.y = (f32)(room->oy << 8);
                    rpos.z = (f32)(room->oz << 8);
                    rel.x = o->shape.pos.x - rpos.x;
                    rel.y = o->shape.pos.y - rpos.y;
                    rel.z = o->shape.pos.z - rpos.z;
                    pt = &gCollLevel->portals[room->firstPortal];
                    for (i = 0; i < room->nPortals; pt++, i++) {
                        if (pt->surf != 0 && pt->surf != 1 && pt->surf != 3 && pt->surf != 4) {
                            pl.n.x = pt->nx / 4096.0f;
                            pl.n.y = pt->ny / 4096.0f;
                            pl.n.z = pt->nz / 4096.0f;
                            pl.d = pt->d;
                            pl.surf = pt->surf;
                            pl.to = pt->to;
                            dist = rel.x * pl.n.x + rel.y * pl.n.y + rel.z * pl.n.z + pl.d;
                            if (dist < o->shape.radius) {
                                for (j = 0; j < nWheels; j++) {
                                    if (b->vertRooms[j] == roomIdx) {
                                        wpos.x = b->worldVerts[j].x - rpos.x;
                                        wpos.y = b->worldVerts[j].y - rpos.y;
                                        wpos.z = b->worldVerts[j].z - rpos.z;
                                        dist = wpos.x * pl.n.x + wpos.y * pl.n.y + wpos.z * pl.n.z + pl.d;
                                        dotN = carUp[id].x * pl.n.x + carUp[id].y * pl.n.y + carUp[id].z * pl.n.z;
                                        if (dotN > 0.9f) {
                                            pen = -((dist - car->points[j].h * 0.5f) / dotN);
                                            if (pen > bestDist[id][j]) {
                                                bestDist[id][j] = pen;
                                                hitNormal[id][j] = pl.n;
                                                surfType[id][j] = pl.surf;
                                                surfGrip[id][j] = gSurfaceFriction[pl.surf];
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    for (node = gCollRacers; node != NULL; node = node->next) {
        o = node->obj;
        car = o->car;
        if (car->frozen == 0 && car->crashed == 0) {
            b = &o->shape;
            nWheels = car->nPoints;
            id = car->id;
            for (i = 0; i < nWheels; i++) {
                if (bestDist[id][i] > -minDist[id][i]) {
                    bestDist[id][i] = (bestDist[id][i] < maxDist[id][i]) ? bestDist[id][i] : maxDist[id][i];
                    if (car->points[i].flags & 1) {
                        k = car->k[16];
                    } else {
                        k = car->k[10];
                    }
                    force = car->f5F4 + bestDist[id][i] * k;
                    force = (force < 0.0f) ? 0.0f : force;
                    car->points[i].contact = 1;
                    car->points[i].surface = surfType[id][i];
                    car->points[i].n = hitNormal[id][i];
                    car->points[i].gripScale = (f32)surfGrip[id][i] / 100.0f;
                    car->points[i].springForce = force;
                    tmp.x = hitNormal[id][i].x * (car->points[i].h * -0.5f);
                    tmp.y = hitNormal[id][i].y * (car->points[i].h * -0.5f);
                    tmp.z = hitNormal[id][i].z * (car->points[i].h * -0.5f);
                    car->points[i].pt.x = b->worldVerts[i].x + tmp.x;
                    car->points[i].pt.y = b->worldVerts[i].y + tmp.y;
                    car->points[i].pt.z = b->worldVerts[i].z + tmp.z;
                } else {
                    car->points[i].contact = 0;
                }
                car->points[i].suspLen = bestDist[id][i];
            }
        }
    }
}

void Coll_FindGroundPlanes(void) {
    Vec3f n;
    Vec3f wn;
    Vec3f a;
    Vec3f b;
    CollPlane pl;
    Vec3f rpos;
    Vec3f rel;
    Vec3f p0;
    Vec3f p1;
    s32 needRoom[6];
    CollObjNode *node;
    CollObj *o;
    Car *car;
    CollNode *rn;
    CollRoom *room;
    CollPortal *pt;
    s32 i;
    f32 bestUp = 0.0f;
    f32 bestAll = 0.0f;
    f32 dist;

    for (node = gCollCars; node != NULL; node = node->next) {
        o = node->obj;
        if (o->body->frozen == 0) {
            u8 id;
            car = o->car;
            id = car->id;
            car->hasGroundPlane = 0;
            car->hasGroundNormal = 0;
            needRoom[id] = 1;
            if (o->kind == 3) {
                for (i = car->nPoints - 1; i >= 0; i--) {
                    if (car->points[i].contact != 0) {
                        wn = car->points[i].n;
                        car->hasGroundNormal = 1;
                        car->groundNormal = wn;
                        car->groundDist = -(wn.x * car->points[i].pt.x + wn.y * car->points[i].pt.y + wn.z * car->points[i].pt.z);
                        if ((car->flags & 0x400) || wn.z > 0.5f) {
                            car->hasGroundPlane = 1;
                            car->planePt.x = 0.0f;
                            car->planePt.y = 0.0f;
                            car->planePt.z = 0.0f;
                            car->planeN = wn;
                            car->planeDist = car->groundDist;
                            if (car->flags & 0x400) {
                                car->up.x = -wn.x;
                                car->up.y = -wn.y;
                                car->up.z = -wn.z;
                            }
                            needRoom[id] = 0;
                            break;
                        }
                    }
                }
            }
        }
    }

    for (node = gCollCars; node != NULL; node = node->next) {
        o = node->obj;
        if (o->body->frozen == 0) {
            car = o->car;
            if (needRoom[car->id] != 0) {
                for (rn = o->rooms; rn != NULL; rn = rn->next) {
                    room = &gCollLevel->rooms[rn->key];
                    rpos.x = (f32)(room->ox << 8);
                    rpos.y = (f32)(room->oy << 8);
                    rpos.z = (f32)(room->oz << 8);
                    rel.x = o->shape.pos.x - rpos.x;
                    rel.y = o->shape.pos.y - rpos.y;
                    rel.z = o->shape.pos.z - rpos.z;
                    if (room->flags & 0x800) {
                        f32 d0, d1, t, s, inv;
                        CollQuad *seg;

                        pl.n.x = gCollLevel->portals[room->firstPortal].nx / 4096.0f;
                        pl.n.y = gCollLevel->portals[room->firstPortal].ny / 4096.0f;
                        pl.n.z = gCollLevel->portals[room->firstPortal].nz / 4096.0f;
                        pl.d = gCollLevel->portals[room->firstPortal].d;
                        pl.surf = gCollLevel->portals[room->firstPortal].surf;
                        pl.to = gCollLevel->portals[room->firstPortal].to;
                        d0 = rel.x * pl.n.x + rel.y * pl.n.y + rel.z * pl.n.z + pl.d;

                        pl.n.x = gCollLevel->portals[room->firstPortal + 1].nx / 4096.0f;
                        pl.n.y = gCollLevel->portals[room->firstPortal + 1].ny / 4096.0f;
                        pl.n.z = gCollLevel->portals[room->firstPortal + 1].nz / 4096.0f;
                        pl.d = gCollLevel->portals[room->firstPortal + 1].d;
                        pl.surf = gCollLevel->portals[room->firstPortal + 1].surf;
                        pl.to = gCollLevel->portals[room->firstPortal + 1].to;
                        d1 = rel.x * pl.n.x + rel.y * pl.n.y + rel.z * pl.n.z + pl.d;

                        t = d1 / (d0 + d1);
                        s = 1.0f - t;
                        seg = &gCollLevel->quads[room->param.val];
                        a.x = seg[0].v[2][0];
                        a.y = seg[0].v[2][1];
                        a.z = seg[0].v[2][2];
                        b.x = seg[1].v[2][0];
                        b.y = seg[1].v[2][1];
                        b.z = seg[1].v[2][2];
                        p0.x = a.x * t + b.x * s;
                        p0.y = a.y * t + b.y * s;
                        p0.z = a.z * t + b.z * s;

                        a.x = seg[0].v[3][0];
                        a.y = seg[0].v[3][1];
                        a.z = seg[0].v[3][2];
                        b.x = seg[1].v[3][0];
                        b.y = seg[1].v[3][1];
                        b.z = seg[1].v[3][2];
                        p1.x = a.x * t + b.x * s;
                        p1.y = a.y * t + b.y * s;
                        p1.z = a.z * t + b.z * s;

                        n.x = p1.x - p0.x;
                        n.y = p1.y - p0.y;
                        n.z = p1.z - p0.z;
                        inv = 1.0f / sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
                        n.x *= inv;
                        n.y *= inv;
                        n.z *= inv;

                        a.x = rel.x - p0.x;
                        a.y = rel.y - p0.y;
                        a.z = rel.z - p0.z;
                        dist = n.x * a.x + n.y * a.y + n.z * a.z;

                        if (car->hasGroundNormal == 0 || dist < bestAll) {
                            car->hasGroundNormal = 1;
                            car->groundNormal = n;
                            car->groundDist = -(p0.x * n.x + p0.y * n.y + p0.z * n.z);
                            bestAll = dist;
                        }
                        if ((car->hasGroundPlane == 0 || dist < bestUp) &&
                            -(n.x * car->up.x + n.y * car->up.y + n.z * car->up.z) > 0.5f) {
                            car->hasGroundPlane = 1;
                            car->planePt = rpos;
                            car->planeN = n;
                            car->planeDist = -(p0.x * n.x + p0.y * n.y + p0.z * n.z);
                            bestUp = dist;
                        }
                        if (room->flags & 0x2000) {
                            car->up.x = -n.x;
                            car->up.y = -n.y;
                            car->up.z = -n.z;
                        }
                    } else {
                        pt = &gCollLevel->portals[room->firstPortal];
                        for (i = 0; i < room->nPortals; pt++, i++) {
                            if (pt->surf != 0) {
                                pl.n.x = pt->nx / 4096.0f;
                                pl.n.y = pt->ny / 4096.0f;
                                pl.n.z = pt->nz / 4096.0f;
                                pl.d = pt->d;
                                pl.surf = pt->surf;
                                pl.to = pt->to;
                                dist = rel.x * pl.n.x + rel.y * pl.n.y + rel.z * pl.n.z + pl.d;
                                if ((s16)pl.surf != 1) {
                                    if (car->hasGroundNormal == 0 || dist < bestAll) {
                                        car->hasGroundNormal = 1;
                                        car->groundNormal = pl.n;
                                        car->groundDist = pl.d;
                                        bestAll = dist;
                                    }
                                    if ((car->hasGroundPlane == 0 || dist < bestUp) && pl.n.z > 0.5f) {
                                        car->hasGroundPlane = 1;
                                        car->planePt = rpos;
                                        car->planeN = pl.n;
                                        car->planeDist = pl.d;
                                        bestUp = dist;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    for (node = gCollCars; node != NULL; node = node->next) {
        o = node->obj;
        if (o->body->frozen == 0) {
            car = o->car;
            if (car->hasGroundPlane != 0 && car->hasGroundNormal != 0) {
                car->groundNormal = car->planeN;
                car->groundDist = car->planeDist - (car->planeN.x * car->planePt.x + car->planeN.y * car->planePt.y + car->planeN.z * car->planePt.z);
            }
        }
    }
}

#define VEC3_SCALE_M(dst, v, s) \
    { \
        (dst).x = (v).x * (s); \
        (dst).y = (v).y * (s); \
        (dst).z = (v).z * (s); \
    }

#define CHECK_WALL_PVW(idx, ca, cb) \
    { \
        Vec3_Sub_(&wn, &(cb), &(ca)); \
        Vec3_Sub_(&wv, &rel, &(ca)); \
        wd[idx] = Vec3_Dot_(&wn, &wv); \
        if (!(wd[idx] > 0.0f) || obj->kind == 6) { \
            f32 inv = 1.0f / sqrtf(Vec3_Dot_(&wn, &wn)); \
            Vec3_Scale_(&wn, &wn, inv); \
            wd[idx] = Vec3_Dot_(&wn, &wv); \
            wnorm[idx] = wn; \
            if (obj->kind == 6) { \
                wd[idx] -= obj->shape.radius; \
            } \
        } \
    }

void Coll_PointsVsWorld(void) {
    Vec3f push;
    Vec3f wn;
    Vec3f wv;
    CollPlane pl;
    Vec3f origin;
    Vec3f rel;
    Vec3f objRel;
    Vec3f c0, c1, c2, c3;
    f32 wd[4];
    Vec3f wnorm[4];
    Vec3f pt;
    Vec3f q0_0, q1_0, q0_2, q1_2, q0_1, q1_1, q0_3, q1_3;
    Vec3f pn0;
    Vec3f pn1;
    Vec3f r1;
    Vec3f vrot1;
    Vec3f vrot2;
    f32 pd0;
    s16 pe0;
    u16 pf0;
    f32 pd1;
    s16 pe1;
    u16 pf1;
    CollObjNode *bnode;
    CollObj *obj;
    RigidBody *body;
    CollShape *shape;
    Car *car;
    u32 startVert;
    Vec3f *vp;
    CollNode *rnode;
    CollRoom *room;
    CollPortal *plane;
    CollQuad *quad;
    u32 roomIdx;
    u32 i, j;
    f32 dist;
    f32 vn;
    Contact *c;

    for (bnode = gCollBodies; bnode != NULL; bnode = bnode->next) {
        obj = bnode->obj;
        body = obj->body;
        if (body->frozen) {
            continue;
        }
        shape = &obj->shape;
        if (obj->kind == 3) {
            car = obj->car;
            startVert = car->nPoints;
        } else {
            car = NULL;
            startVert = 0;
        }
        for (rnode = obj->rooms; rnode != NULL; rnode = rnode->next) {
            roomIdx = rnode->key;
            room = &gCollLevel->rooms[roomIdx];
            if (room->flags & 0x800) {
                continue;
            }
            origin.x = (f32)(room->ox << 8);
            origin.y = (f32)(room->oy << 8);
            origin.z = (f32)(room->oz << 8);
            Vec3_Sub_(&objRel, &shape->pos, &origin);
            plane = &gCollLevel->portals[room->firstPortal];
            for (i = 0; i < room->nPortals; plane++, i++) {
                if (plane->surf != 0) {
                    pl.n.x = (f32)plane->nx / 4096.0f;
                    pl.n.y = (f32)plane->ny / 4096.0f;
                    pl.n.z = (f32)plane->nz / 4096.0f;
                    pl.d = (f32)plane->d;
                    pl.surf = plane->surf;
                    pl.to = plane->to;
                    dist = Vec3_Dot_(&objRel, &pl.n) + pl.d;
                    if (dist < obj->shape.radius) {
                        vp = &shape->worldVerts[startVert];
                        for (j = startVert; j < shape->nVerts; vp++, j++) {
                            if (shape->vertRooms[j] == roomIdx) {
                                pt = *vp;
                                if (obj->kind == 6) {
                                    VEC3_SCALE_M(wn, pl.n, obj->shape.radius);
                                    Vec3_Sub_(&pt, &pt, &wn);
                                }
                                Vec3_Sub_(&wn, &pt, &origin);
                                dist = Vec3_Dot_(&wn, &pl.n) + pl.d;
                                if (!(dist > 0.0f)) {
                                    if ((pl.surf == 3) & (car != NULL)) {
                                        car->flags |= 0x2000;
                                    }
                                    if ((pl.surf == 4) & (car != NULL)) {
                                        car->flags |= 0x1000;
                                    }
                                    Vec3_Sub_(&r1, &pt, &body->pos);
                                    Vec3_Cross_(&vrot1, &body->w, &r1);
                                    Vec3_Add_(&wn, &body->vel, &vrot1);
                                    vn = Vec3_Dot_(&wn, &pl.n);
                                    if (vn < 0.0f) {
                                        if (gCollContactCount < 16) {
                                            c = &gCollContacts[gCollContactCount];
                                            c->o = (Collider *)obj;
                                            c->p = pt;
                                            c->n = pl.n;
                                            c->surface = pl.surf;
                                            gCollContactCount++;
                                        }
                                    }
                                    if (-dist > 50.0f) {
                                        if (car != NULL) {
                                            car->flags |= 0x800;
                                        } else {
                                            body->frozen = 1;
                                        }
                                    } else {
                                        VEC3_SCALE_M(push, pl.n, -dist);
                                        Vec3_Add_(&body->pos, &body->pos, &push);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    for (bnode = gCollBodies; bnode != NULL; bnode = bnode->next) {
        obj = bnode->obj;
        body = obj->body;
        if (body->frozen) {
            continue;
        }
        shape = &obj->shape;
        if (obj->kind == 3) {
            car = obj->car;
            startVert = car->nPoints;
        } else {
            car = NULL;
            startVert = 0;
        }
        for (rnode = obj->rooms; rnode != NULL; rnode = rnode->next) {
            roomIdx = rnode->key;
            room = &gCollLevel->rooms[roomIdx];
            if (!(room->flags & 0x800)) {
                continue;
            }
            origin.x = (f32)(room->ox << 8);
            origin.y = (f32)(room->oy << 8);
            origin.z = (f32)(room->oz << 8);
            plane = &gCollLevel->portals[room->firstPortal];
            pn0.x = (f32)plane->nx / 4096.0f;
            pn0.y = (f32)plane->ny / 4096.0f;
            pn0.z = (f32)plane->nz / 4096.0f;
            pd0 = (f32)plane->d;
            pe0 = plane->surf;
            pf0 = plane->to;
            plane++;
            pn1.x = (f32)plane->nx / 4096.0f;
            pn1.y = (f32)plane->ny / 4096.0f;
            pn1.z = (f32)plane->nz / 4096.0f;
            pd1 = (f32)plane->d;
            pe1 = plane->surf;
            pf1 = plane->to;

            quad = &gCollLevel->quads[room->param.val];
            q0_0.x = (f32)quad->v[0][0]; q0_0.y = (f32)quad->v[0][1]; q0_0.z = (f32)quad->v[0][2];
            q0_2.x = (f32)quad->v[2][0]; q0_2.y = (f32)quad->v[2][1]; q0_2.z = (f32)quad->v[2][2];
            q0_1.x = (f32)quad->v[1][0]; q0_1.y = (f32)quad->v[1][1]; q0_1.z = (f32)quad->v[1][2];
            q0_3.x = (f32)quad->v[3][0]; q0_3.y = (f32)quad->v[3][1]; q0_3.z = (f32)quad->v[3][2];
            quad++;
            q1_0.x = (f32)quad->v[0][0]; q1_0.y = (f32)quad->v[0][1]; q1_0.z = (f32)quad->v[0][2];
            q1_2.x = (f32)quad->v[2][0]; q1_2.y = (f32)quad->v[2][1]; q1_2.z = (f32)quad->v[2][2];
            q1_1.x = (f32)quad->v[1][0]; q1_1.y = (f32)quad->v[1][1]; q1_1.z = (f32)quad->v[1][2];
            q1_3.x = (f32)quad->v[3][0]; q1_3.y = (f32)quad->v[3][1]; q1_3.z = (f32)quad->v[3][2];

            {
                vp = &shape->worldVerts[startVert];
                for (i = startVert; i < shape->nVerts; vp++, i++) {
                    if (shape->vertRooms[i] == roomIdx) {
                        f32 d0, d1, t;

                        Vec3_Sub_(&rel, vp, &origin);
                        d0 = Vec3_Dot_(&rel, &pn0) + pd0;
                        d1 = Vec3_Dot_(&rel, &pn1) + pd1;
                        t = d1 / (d0 + d1);

                        c0.x = q0_0.x * t + q1_0.x * (1.0f - t);
                        c0.y = q0_0.y * t + q1_0.y * (1.0f - t);
                        c0.z = q0_0.z * t + q1_0.z * (1.0f - t);
                        c2.x = q0_2.x * t + q1_2.x * (1.0f - t);
                        c2.y = q0_2.y * t + q1_2.y * (1.0f - t);
                        c2.z = q0_2.z * t + q1_2.z * (1.0f - t);
                        c1.x = q0_1.x * t + q1_1.x * (1.0f - t);
                        c1.y = q0_1.y * t + q1_1.y * (1.0f - t);
                        c1.z = q0_1.z * t + q1_1.z * (1.0f - t);
                        c3.x = q0_3.x * t + q1_3.x * (1.0f - t);
                        c3.y = q0_3.y * t + q1_3.y * (1.0f - t);
                        c3.z = q0_3.z * t + q1_3.z * (1.0f - t);

                        CHECK_WALL_PVW(0, c2, c3);
                        CHECK_WALL_PVW(1, c0, c2);
                        CHECK_WALL_PVW(2, c1, c0);
                        CHECK_WALL_PVW(3, c3, c1);

                        for (j = 0; j < 4; j++) {
                            if (!(wd[j] > 0.0f)) {
                                pt = *vp;
                                if (obj->kind == 6) {
                                    VEC3_SCALE_M(wn, wnorm[j], obj->shape.radius);
                                    Vec3_Sub_(&pt, &pt, &wn);
                                }
                                Vec3_Sub_(&r1, &pt, &body->pos);
                                Vec3_Cross_(&vrot2, &body->w, &r1);
                                Vec3_Add_(&wn, &body->vel, &vrot2);
                                vn = wn.x * wnorm[j].x + wn.y * wnorm[j].y + wn.z * wnorm[j].z;
                                if (vn < 0.0f) {
                                    if (gCollContactCount < 16) {
                                        c = &gCollContacts[gCollContactCount];
                                        c->o = (Collider *)obj;
                                        c->p = pt;
                                        c->n = wnorm[j];
                                        if (j != 0) {
                                            c->surface = 1;
                                        } else {
                                            c->surface = 2;
                                        }
                                        gCollContactCount++;
                                    }
                                }
                                if (-wd[j] > 50.0f) {
                                    if (car != NULL) {
                                        car->flags |= 0x800;
                                    } else {
                                        body->frozen = 1;
                                    }
                                } else {
                                    Vec3_Add_(&wn, &body->pos, &body->centerOffset);
                                    VEC3_SCALE_M(push, wnorm[j], -wd[j]);
                                    Vec3_Add_(&wn, &wn, &push);
                                    Vec3_Sub_(&body->pos, &wn, &body->centerOffset);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
#undef CHECK_WALL_PVW

static inline f32 SubAbs_(f32 d, f32 p) {
    if (p < 0.0f) {
        return d + p;
    }
    return d - p;
}

#define CHECK_WALL_BCW(idx, ca, cb) \
    { \
        f32 inv; \
        Vec3_Sub_(&wn, &(cb), &(ca)); \
        Vec3_Sub_(&wv, &rel, &(ca)); \
        inv = 1.0f / sqrtf(Vec3_Dot_(&wn, &wn)); \
        Vec3_Scale_(&wn, &wn, inv); \
        wd[idx] = Vec3_Dot_(&wn, &wv); \
        wd[idx] = SubAbs_(wd[idx], Vec3_Dot_(&wn, &ax0)); \
        wd[idx] = SubAbs_(wd[idx], Vec3_Dot_(&wn, &ax1)); \
        wd[idx] = SubAbs_(wd[idx], Vec3_Dot_(&wn, &ax2)); \
        wnorm[idx] = wn; \
    }

void Coll_BoxCornersVsWorld(void) {
    Vec3f push;
    Vec3f wn;
    Vec3f wv;
    CollPlane pl;
    Vec3f origin;
    Vec3f rel;
    Vec3f c0, c1, c2, c3;
    f32 wd[4];
    Vec3f wnorm[4];
    Vec3f pt;
    Vec3f q0_0, q1_0, q0_2, q1_2, q0_1, q1_1, q0_3, q1_3;
    Vec3f pn0;
    Vec3f pn1;
    Vec3f ax0, ax1, ax2;
    Vec3f r1;
    Vec3f vrot1;
    Vec3f vrot2;
    CollObjNode *bnode;
    CollObj *obj;
    RigidBody *body;
    CollShape *shape;
    Car *car;
    CollRoom *room;
    CollPortal *plane;
    CollQuad *quad;
    u32 i, k;
    f32 dist;
    f32 vn;
    Contact *c;

    for (bnode = gCollPathCars; bnode != NULL; bnode = bnode->next) {
        obj = bnode->obj;
        body = obj->body;
        if (body->frozen) {
            continue;
        }
        car = obj->car;
        shape = &obj->shape;
        if (!car->crashed && !car->finished) {
            continue;
        }
        room = &gCollLevel->rooms[*obj->shape.vertRooms];
        if (room->flags & 0x800) {
            continue;
        }
        ax0.x = car->rot.m[0][0]; ax0.y = car->rot.m[1][0]; ax0.z = car->rot.m[2][0];
        ax1.x = car->rot.m[0][1]; ax1.y = car->rot.m[1][1]; ax1.z = car->rot.m[2][1];
        ax2.x = car->rot.m[0][2]; ax2.y = car->rot.m[1][2]; ax2.z = car->rot.m[2][2];
        VEC3_SCALE_M(ax0, ax0, obj->shape.half.x);
        VEC3_SCALE_M(ax1, ax1, obj->shape.half.y);
        VEC3_SCALE_M(ax2, ax2, car->center.z);
        origin.x = (f32)(room->ox << 8);
        origin.y = (f32)(room->oy << 8);
        origin.z = (f32)(room->oz << 8);
        plane = &gCollLevel->portals[room->firstPortal];
        for (i = 0; i < room->nPortals; plane++, i++) {
            if (plane->surf != 0) {
                pl.n.x = (f32)plane->nx / 4096.0f;
                pl.n.y = (f32)plane->ny / 4096.0f;
                pl.n.z = (f32)plane->nz / 4096.0f;
                pl.d = (f32)plane->d;
                pl.surf = plane->surf;
                pl.to = plane->to;
                pt = shape->pos;
                if (Vec3_Dot_(&pl.n, &ax0) > 0.0f) { Vec3_Neg_(&ax0, &ax0); }
                if (Vec3_Dot_(&pl.n, &ax1) > 0.0f) { Vec3_Neg_(&ax1, &ax1); }
                if (Vec3_Dot_(&pl.n, &ax2) > 0.0f) { Vec3_Neg_(&ax2, &ax2); }
                Vec3_Add_(&pt, &pt, &ax0);
                Vec3_Add_(&pt, &pt, &ax1);
                Vec3_Add_(&pt, &pt, &ax2);
                Vec3_Sub_(&rel, &pt, &origin);
                dist = Vec3_Dot_(&rel, &pl.n) + pl.d;
                if (!(dist > 0.0f)) {
                    if (pl.surf == 3) {
                        car->flags |= 0x2000;
                    }
                    if (pl.surf == 4) {
                        car->flags |= 0x1000;
                    }
                    Vec3_Sub_(&r1, &pt, &body->pos);
                    Vec3_Cross_(&vrot1, &body->w, &r1);
                    Vec3_Add_(&wn, &body->vel, &vrot1);
                    vn = Vec3_Dot_(&wn, &pl.n);
                    if (vn < 0.0f) {
                        if (gCollContactCount < 16) {
                            c = &gCollContacts[gCollContactCount];
                            c->o = (Collider *)obj;
                            c->p = pt;
                            c->n = pl.n;
                            c->surface = pl.surf;
                            gCollContactCount++;
                        }
                    }
                    if (-dist > 50.0f) {
                        if (car != NULL) {
                            car->flags |= 0x800;
                        } else {
                            body->frozen = 1;
                        }
                    } else {
                        VEC3_SCALE_M(push, pl.n, -dist);
                        Vec3_Add_(&body->pos, &body->pos, &push);
                    }
                }
            }
        }
    }

    for (bnode = gCollPathCars; bnode != NULL; bnode = bnode->next) {
        s32 pd0s, pd1s;
        f32 d0, d1, t, s;

        obj = bnode->obj;
        body = obj->body;
        if (body->frozen) {
            continue;
        }
        car = obj->car;
        shape = &obj->shape;
        if (!car->crashed && !car->finished) {
            continue;
        }
        room = &gCollLevel->rooms[*obj->shape.vertRooms];
        if (!(room->flags & 0x800)) {
            continue;
        }
        ax0.x = car->rot.m[0][0]; ax0.y = car->rot.m[1][0]; ax0.z = car->rot.m[2][0];
        ax1.x = car->rot.m[0][1]; ax1.y = car->rot.m[1][1]; ax1.z = car->rot.m[2][1];
        ax2.x = car->rot.m[0][2]; ax2.y = car->rot.m[1][2]; ax2.z = car->rot.m[2][2];
        VEC3_SCALE_M(ax0, ax0, obj->shape.half.x);
        VEC3_SCALE_M(ax1, ax1, obj->shape.half.y);
        VEC3_SCALE_M(ax2, ax2, car->center.z);
        pt = shape->pos;
        origin.x = (f32)(room->ox << 8);
        origin.y = (f32)(room->oy << 8);
        origin.z = (f32)(room->oz << 8);
        Vec3_Sub_(&rel, &pt, &origin);
        plane = &gCollLevel->portals[room->firstPortal];
        pn0.x = (f32)plane->nx / 4096.0f;
        pn0.y = (f32)plane->ny / 4096.0f;
        pn0.z = (f32)plane->nz / 4096.0f;
        pd0s = plane->d;
        plane++;
        pn1.x = (f32)plane->nx / 4096.0f;
        pn1.y = (f32)plane->ny / 4096.0f;
        pn1.z = (f32)plane->nz / 4096.0f;
        pd1s = plane->d;

        quad = &gCollLevel->quads[room->param.val];
        q0_0.x = (f32)quad->v[0][0]; q0_0.y = (f32)quad->v[0][1]; q0_0.z = (f32)quad->v[0][2];
        q0_2.x = (f32)quad->v[2][0]; q0_2.y = (f32)quad->v[2][1]; q0_2.z = (f32)quad->v[2][2];
        q0_1.x = (f32)quad->v[1][0]; q0_1.y = (f32)quad->v[1][1]; q0_1.z = (f32)quad->v[1][2];
        q0_3.x = (f32)quad->v[3][0]; q0_3.y = (f32)quad->v[3][1]; q0_3.z = (f32)quad->v[3][2];
        quad++;
        q1_0.x = (f32)quad->v[0][0]; q1_0.y = (f32)quad->v[0][1]; q1_0.z = (f32)quad->v[0][2];
        q1_2.x = (f32)quad->v[2][0]; q1_2.y = (f32)quad->v[2][1]; q1_2.z = (f32)quad->v[2][2];
        q1_1.x = (f32)quad->v[1][0]; q1_1.y = (f32)quad->v[1][1]; q1_1.z = (f32)quad->v[1][2];
        q1_3.x = (f32)quad->v[3][0]; q1_3.y = (f32)quad->v[3][1]; q1_3.z = (f32)quad->v[3][2];

        d0 = Vec3_Dot_(&rel, &pn0) + (f32)pd0s;
        d1 = Vec3_Dot_(&rel, &pn1) + (f32)pd1s;
        t = d1 / (d0 + d1);
        s = 1.0f - t;

        c0.x = q0_0.x * t + q1_0.x * s;
        c0.y = q0_0.y * t + q1_0.y * s;
        c0.z = q0_0.z * t + q1_0.z * s;
        c2.x = q0_2.x * t + q1_2.x * s;
        c2.y = q0_2.y * t + q1_2.y * s;
        c2.z = q0_2.z * t + q1_2.z * s;
        c3.x = q0_3.x * t + q1_3.x * s;
        c3.y = q0_3.y * t + q1_3.y * s;
        c3.z = q0_3.z * t + q1_3.z * s;
        c1.x = q0_1.x * t + q1_1.x * s;
        c1.y = q0_1.y * t + q1_1.y * s;
        c1.z = q0_1.z * t + q1_1.z * s;

        CHECK_WALL_BCW(0, c2, c3);
        CHECK_WALL_BCW(1, c0, c2);
        CHECK_WALL_BCW(2, c1, c0);
        CHECK_WALL_BCW(3, c3, c1);

        for (k = 0; k < 4; k++) {
            if (!(wd[k] > 0.0f)) {
                pt = shape->pos;
                if (wnorm[k].x * ax0.x + wnorm[k].y * ax0.y + wnorm[k].z * ax0.z > 0.0f) { Vec3_Neg_(&ax0, &ax0); }
                if (wnorm[k].x * ax1.x + wnorm[k].y * ax1.y + wnorm[k].z * ax1.z > 0.0f) { Vec3_Neg_(&ax1, &ax1); }
                if (wnorm[k].x * ax2.x + wnorm[k].y * ax2.y + wnorm[k].z * ax2.z > 0.0f) { Vec3_Neg_(&ax2, &ax2); }
                Vec3_Add_(&pt, &pt, &ax0);
                Vec3_Add_(&pt, &pt, &ax1);
                Vec3_Add_(&pt, &pt, &ax2);
                Vec3_Sub_(&r1, &pt, &body->pos);
                Vec3_Cross_(&vrot2, &body->w, &r1);
                Vec3_Add_(&wn, &body->vel, &vrot2);
                vn = wn.x * wnorm[k].x + wn.y * wnorm[k].y + wn.z * wnorm[k].z;
                if (vn < 0.0f) {
                    if (gCollContactCount < 16) {
                        c = &gCollContacts[gCollContactCount];
                        c->o = (Collider *)obj;
                        c->p = pt;
                        c->n = wnorm[k];
                        if (k != 0) {
                            c->surface = 1;
                        } else {
                            c->surface = 2;
                        }
                        gCollContactCount++;
                    }
                }
                if (-wd[k] > 50.0f) {
                    if (car != NULL) {
                        car->flags |= 0x800;
                    } else {
                        body->frozen = 1;
                    }
                } else {
                    Vec3_Add_(&wn, &body->pos, &body->centerOffset);
                    VEC3_SCALE_M(push, wnorm[k], -wd[k]);
                    Vec3_Add_(&wn, &wn, &push);
                    Vec3_Sub_(&body->pos, &wn, &body->centerOffset);
                }
            }
        }
    }
}
#undef VEC3_SCALE_M
#undef CHECK_WALL_BCW

void Coll_RacersVsWorldEdges(void) {
    CollObjNode *n;

    for (n = gCollRacers; n != NULL; n = n->next) {
        CollObj *o = n->obj;

        if (o->body->frozen == 0 && o->rooms->next != NULL) {
            Coll_BoxVsWorldEdges(o);
        }
    }
}

static inline f32 MinF_(f32 a, f32 b) {
    return (a < b) ? a : b;
}

void Coll_BoxVsWorldEdges(CollObj *obj) {
    CollSeg seg;
    Vec3f tmp;
    Vec3f lpos;
    Vec3f ldir;
    Vec3f push;
    Vec3f p0;
    Vec3f p1;
    f32 mt[3][3];
    CollNode *node;
    RigidBody *body;
    CollShape *box;
    CollRoom *tri;
    CollEdge *edge;
    u32 i;

    node = obj->rooms;
    if (node->next == NULL) {
        return;
    }
    body = obj->body;
    box = &obj->shape;
    while (node != NULL) {
        tri = &gCollLevel->rooms[node->key];
        edge = &gCollLevel->edges[tri->firstEdge];
        for (i = 0; i < tri->nEdges; i++) {
            seg.pos.x = (f32)edge->px;
            seg.pos.y = (f32)edge->py;
            seg.pos.z = (f32)edge->pz;
            seg.dir.x = (f32)edge->dx / 4096.0f;
            seg.dir.y = (f32)edge->dy / 4096.0f;
            seg.dir.z = (f32)edge->dz / 4096.0f;
            seg.norm.x = (f32)edge->nx / 4096.0f;
            seg.norm.y = (f32)edge->ny / 4096.0f;
            seg.norm.z = (f32)edge->nz / 4096.0f;
            seg.len = (f32)edge->len;
            if (!CollBox_EdgeSeparatingAxis(box, &seg)) {
                f32 hx, hy, hz;
                f32 dxp, dxm, dyp, dym, dzp, dzm;
                f32 dx, dy, dz;
                f32 t;
                s32 axis;

                mt[0][0] = box->rot[0][0]; mt[0][1] = box->rot[1][0]; mt[0][2] = box->rot[2][0];
                mt[1][0] = box->rot[0][1]; mt[1][1] = box->rot[1][1]; mt[1][2] = box->rot[2][1];
                mt[2][0] = box->rot[0][2]; mt[2][1] = box->rot[1][2]; mt[2][2] = box->rot[2][2];

                Vec3_Sub_(&tmp, &seg.pos, &box->pos);
                lpos = Mat3_MulVec_(mt, &tmp);
                ldir = Mat3_MulVec_(mt, &seg.dir);
                push = Mat3_MulVec_(mt, &seg.norm);

                tmp.x = ldir.x * seg.len;
                tmp.y = ldir.y * seg.len;
                tmp.z = ldir.z * seg.len;
                Vec3_Add_(&p0, &lpos, &tmp);
                Vec3_Sub_(&p1, &lpos, &tmp);

                hx = box->half.x;
                hy = box->half.y;
                hz = box->half.z;

                {
                    u8 a, b;

                    a = (p0.x < hx);
                    b = (p1.x < hx);
                    if (a != b) {
                        t = (hx - lpos.x) / ldir.x;
                        Vec3_Scale_(&tmp, &ldir, t);
                        Vec3_Add_(&tmp, &lpos, &tmp);
                        if (!a) {
                            p0 = tmp;
                        } else {
                            p1 = tmp;
                        }
                    }
                    a = (p0.x > -hx);
                    b = (p1.x > -hx);
                    if (a != b) {
                        t = (-hx - lpos.x) / ldir.x;
                        Vec3_Scale_(&tmp, &ldir, t);
                        Vec3_Add_(&tmp, &lpos, &tmp);
                        if (!a) {
                            p0 = tmp;
                        } else {
                            p1 = tmp;
                        }
                    }
                    a = (p0.y < hy);
                    b = (p1.y < hy);
                    if (a != b) {
                        t = (hy - lpos.y) / ldir.y;
                        Vec3_Scale_(&tmp, &ldir, t);
                        Vec3_Add_(&tmp, &lpos, &tmp);
                        if (!a) {
                            p0 = tmp;
                        } else {
                            p1 = tmp;
                        }
                    }
                    a = (p0.y > -hy);
                    b = (p1.y > -hy);
                    if (a != b) {
                        t = (-hy - lpos.y) / ldir.y;
                        Vec3_Scale_(&tmp, &ldir, t);
                        Vec3_Add_(&tmp, &lpos, &tmp);
                        if (!a) {
                            p0 = tmp;
                        } else {
                            p1 = tmp;
                        }
                    }
                    a = (p0.z < hz);
                    b = (p1.z < hz);
                    if (a != b) {
                        t = (hz - lpos.z) / ldir.z;
                        Vec3_Scale_(&tmp, &ldir, t);
                        Vec3_Add_(&tmp, &lpos, &tmp);
                        if (!a) {
                            p0 = tmp;
                        } else {
                            p1 = tmp;
                        }
                    }
                    a = (p0.z > -hz);
                    b = (p1.z > -hz);
                    if (a != b) {
                        t = (-hz - lpos.z) / ldir.z;
                        Vec3_Scale_(&tmp, &ldir, t);
                        Vec3_Add_(&tmp, &lpos, &tmp);
                        if (!a) {
                            p0 = tmp;
                        } else {
                            p1 = tmp;
                        }
                    }
                }

                dxp = hx - ((p0.x < p1.x) ? p0.x : p1.x);
                dxm = ((p0.x > p1.x) ? p0.x : p1.x) - (-hx);
                dyp = hy - ((p0.y < p1.y) ? p0.y : p1.y);
                dym = ((p0.y > p1.y) ? p0.y : p1.y) - (-hy);
                dzp = hz - ((p0.z < p1.z) ? p0.z : p1.z);
                dzm = ((p0.z > p1.z) ? p0.z : p1.z) - (-hz);

                dx = MinF_(dxp, dxm);
                dy = MinF_(dyp, dym);
                dz = MinF_(dzp, dzm);

                if (dx > 0.0f && dy > 0.0f && dz > 0.0f) {
                    if (dx < dy && dx < dz) {
                        axis = 0;
                        t = (dxp < dxm) ? -dxp : dxm;
                    } else if (dy < dz) {
                        axis = 1;
                        t = (dyp < dym) ? -dyp : dym;
                    } else {
                        axis = 2;
                        t = (dzp < dzm) ? -dzp : dzm;
                    }
                    push.x = body->r.m[0][axis];
                    push.y = body->r.m[1][axis];
                    push.z = body->r.m[2][axis];
                    Vec3_Scale_(&push, &push, t);
                    Vec3_Add_(&tmp, &body->pos, &body->centerOffset);
                    Vec3_Add_(&tmp, &tmp, &push);
                    Vec3_Sub_(&body->pos, &tmp, &body->centerOffset);

                    t = Vec3_Dot_(&seg.norm, &body->vel);
                    if (t < 0.0f) {
                        tmp = Mat3_MulVec_(box->rot, &p0);
                        Vec3_Add_(&p0, &tmp, &box->pos);
                        tmp = Mat3_MulVec_(box->rot, &p1);
                        Vec3_Add_(&p1, &tmp, &box->pos);
                        if (gCollContactCount < 16) {
                            Contact *c = &gCollContacts[gCollContactCount];
                            c->o = (Collider *)obj;
                            c->p = p0;
                            c->n = seg.norm;
                            c->surface = 1;
                            gCollContactCount++;
                            if (gCollContactCount < 16) {
                                c = &gCollContacts[gCollContactCount];
                                c->o = (Collider *)obj;
                                c->p = p1;
                                c->n = seg.norm;
                                c->surface = 1;
                                gCollContactCount++;
                            }
                        }
                    }
                }
            }
            edge++;
        }
        node = node->next;
    }
}

u8 CollBox_EdgeSeparatingAxis(CollShape *a, CollSeg *b) {
    Vec3f dir;
    f32 mt[3][3];
    Vec3f d;
    Vec3f t;
    f32 dx, dy, dz;
    f32 tx, ty, tz;
    f32 hx, hy, hz;
    f32 len;
    f32 ax, ay, az;
    f32 v;
    f32 sep;
    f32 eps = 0.001f;

    mt[0][0] = a->rot[0][0]; mt[0][1] = a->rot[1][0]; mt[0][2] = a->rot[2][0];
    mt[1][0] = a->rot[0][1]; mt[1][1] = a->rot[1][1]; mt[1][2] = a->rot[2][1];
    mt[2][0] = a->rot[0][2]; mt[2][1] = a->rot[1][2]; mt[2][2] = a->rot[2][2];

    dir = Mat3_MulVec_(mt, &b->dir);

    d.x = b->pos.x - a->pos.x;
    d.y = b->pos.y - a->pos.y;
    d.z = b->pos.z - a->pos.z;
    t = Mat3_MulVec_(mt, &d);

    tx = t.x;
    ty = t.y;
    tz = t.z;
    hx = a->half.x;
    hy = a->half.y;
    hz = a->half.z;
    len = b->len;
    dx = dir.x;
    dy = dir.y;
    dz = dir.z;

    ax = dx;
    if (ax < 0.0f) {
        ax = -ax;
    }
    ax += eps;

    ay = dy;
    if (ay < 0.0f) {
        ay = -ay;
    }
    ay += eps;

    az = dz;
    if (az < 0.0f) {
        az = -az;
    }
    az += eps;

    v = tx;
    if (v < 0.0f) {
        v = -v;
    }
    sep = v - (hx + len * ax);
    if (sep > 0.0f) {
        return 1;
    }
    gCollSepDepth[1] = sep;

    v = tx * dx + (ty * dy + tz * dz);
    if (v < 0.0f) {
        v = -v;
    }
    sep = v - (len + (hx * ax + (hy * ay + hz * az)));
    if (sep > 0.0f) {
        return 2;
    }
    gCollSepDepth[2] = sep;

    v = ty;
    if (v < 0.0f) {
        v = -v;
    }
    sep = v - (hy + len * ay);
    if (sep > 0.0f) {
        return 3;
    }
    gCollSepDepth[3] = sep;

    v = tz;
    if (v < 0.0f) {
        v = -v;
    }
    sep = v - (hz + len * az);
    if (sep > 0.0f) {
        return 5;
    }
    gCollSepDepth[5] = sep;

    v = tz * dy - ty * dz;
    if (v < 0.0f) {
        v = -v;
    }
    sep = v - (hy * az + hz * ay);
    if (sep > 0.0f) {
        return 7;
    }
    gCollSepDepth[7] = sep;

    v = tx * dz - tz * dx;
    if (v < 0.0f) {
        v = -v;
    }
    sep = v - (hx * az + hz * ax);
    if (sep > 0.0f) {
        return 10;
    }
    gCollSepDepth[10] = sep;

    v = ty * dx - tx * dy;
    if (v < 0.0f) {
        v = -v;
    }
    sep = v - (hx * ay + hy * ax);
    if (sep > 0.0f) {
        return 13;
    }
    gCollSepDepth[13] = sep;

    return 0;
}

void Coll_ApplyRoomFlags(CollObj *o, u16 idx, s32 arg2) {
    CollRoom *r;
    Car *c;
    u32 m;

    r = &gCollLevel->rooms[idx];
    if (o->kind == 3 || o->kind == 4) {
        c = o->car;
        if (c->crashed == 0) {
            if ((r->flags & 1) && (u8)arg2 == 0) {
                Lap_PassCheckpoint(c->id, r->param.b[1], 1);
            }
            if (r->flags & 0x10) {
                c->flags2 |= 1;
            } else {
                c->flags2 &= ~1;
            }
            if ((r->flags & 8) || (gCollTrackFlags & 0x80)) {
                c->flags2 |= 2;
            } else {
                c->flags2 &= ~2;
            }
            c->flags &= ~0x1C;
            m = r->flags & 0x9000;
            if (m == 0x9000) {
                c->flags |= 0x10;
            } else if (m == 0x8000) {
                c->flags |= 8;
            } else if (m == 0x1000) {
                c->flags |= 4;
            }
            if (r->flags & 0x40) {
                c->flags |= 0x20;
            } else {
                c->flags &= ~0x20;
            }
            if (r->flags & 0x80) {
                c->flags |= 0x40;
            } else {
                c->flags &= ~0x40;
            }
            if (r->flags & 4) {
                c->flags |= 0x80;
            } else {
                c->flags &= ~0x80;
            }
            if (r->flags & 0x100) {
                c->flags |= 0x100;
            } else {
                c->flags &= ~0x100;
            }
            if (r->flags & 0x200) {
                c->flags |= 0x200;
            } else {
                c->flags &= ~0x200;
            }
            if (r->flags & 0x400) {
                c->flags |= 0x4000;
            } else {
                c->flags &= ~0x4000;
                c->trackDist = r->dist * 10;
                if (c->trackDist < gCollCheckpointDist[c->checkpoint]) {
                    c->trackDist += gCollLapLength;
                }
            }
            if (r->flags & 0x2000) {
                c->flags |= 0x400;
            } else {
                c->up.x = 0.0f;
                c->up.y = 0.0f;
                c->flags &= ~0x400;
                c->up.z = -1.0f;
            }
            if (r->flags & 0x20) {
                c->topSpeed = r->param.val / 256.0f * GRAVITY;
            } else {
                c->topSpeed = GRAVITY;
            }
            if ((r->flags & 0x4000) && c->state == 2) {
                if (r->flags & 0x800) {
                    Car_Boost(c);
                } else {
                    Car_DirectionalBoost(c, r->param.val, r->surf);
                }
            }
            if (r->flags & 2) {
                TrackSfx_Trigger(r->param.val);
            }
        }
    }
}

void CollList_InitPool(void) {
    s32 i;

    gCollNodeFree = gCollNodePool;
    for (i = 0; i < 512; i++) {
        gCollNodePool[i].prev = (i != 0) ? &gCollNodePool[i - 1] : NULL;
        gCollNodePool[i].next = (i != 511) ? &gCollNodePool[i + 1] : NULL;
    }
}

void CollList_Clear(CollNode **list) {
    CollNode *n = *list;

    while (n != NULL) {
        CollNode *c = n;
        CollNode *old;

        n = n->next;
        old = gCollNodeFree;
        c->prev = NULL;
        gCollNodeFree = c;
        c->next = old;
        old->prev = c;
    }
    memset(list, 0, 4);
}

void CollList_Add(CollNode **list, s32 key) {
    CollNode *n;
    CollNode *nx;

    for (n = *list; n != NULL; n = n->next) {
        if (n->key == key) {
            break;
        }
    }
    if (n == NULL) {
        n = gCollNodeFree;
        nx = n->next;
        nx->prev = NULL;
        n->key = key;
        n->prev = NULL;
        n->next = *list;
        n->cnt = 0;
        *list = n;
        gCollNodeFree = nx;
        if (n->next != NULL) {
            n->next->prev = n;
        }
    }
    n->cnt++;
}

void CollList_Remove(CollNode **list, s32 key) {
    CollNode *n;
    CollNode *free;

    for (n = *list; n != NULL; n = n->next) {
        if (n->key == key) {
            break;
        }
    }
    if (n != NULL) {
        if (--n->cnt == 0) {
            if (n->next != NULL) {
                n->next->prev = n->prev;
            }
            if (n->prev != NULL) {
                n->prev->next = n->next;
            }
            if (n == *list) {
                *list = n->next;
            }
            free = gCollNodeFree;
            n->prev = NULL;
            gCollNodeFree = n;
            n->next = free;
            free->prev = n;
        }
    }
}

/* Wrong-way detection: when every wheel touches the ground and the car moves forward through a room,
 * find the portal it is heading for (the one whose normal faces the velocity most); driving towards
 * a room with a higher distance for over 500 ms raises the wrong-way flag. */
void Car_CheckWrongWay(Car *c, u32 dt) {
    CollRoom *room;
    CollPortal *p;
    u32 i;
    s32 best;
    f32 bestDot;
    f32 dot;
    f32 fwdSpeed;
    CollPlane pl;
    Vec3f fwd;
    u16 curDist;
    u16 nextDist;

    bestDot = 0.0f;
    best = -1;
    if (c->wheelsOnGround == c->nPoints) {
        fwd.x = c->rot.m[0][1];
        fwd.y = c->rot.m[1][1];
        fwd.z = c->rot.m[2][1];
        fwdSpeed = fwd.x * c->vel.x + fwd.y * c->vel.y + fwd.z * c->vel.z;
        room = &gCollLevel->rooms[c->roomObj->list->key];
        if (!(room->flags & 0x400) && fwdSpeed > 176.0f) {
            p = &gCollLevel->portals[room->firstPortal];
            for (i = 0; i < room->nPortals; p++, i++) {
                if (p->surf != 0) {
                    continue;
                }
                pl.n.x = p->nx / 4096.0f;
                pl.n.y = p->ny / 4096.0f;
                pl.n.z = p->nz / 4096.0f;
                pl.d = p->d;
                pl.surf = p->surf;
                pl.to = p->to;
                dot = c->vel.x * pl.n.x + c->vel.y * pl.n.y + c->vel.z * pl.n.z;
                if (best == -1 || dot < bestDot) {
                    best = pl.to;
                    bestDot = dot;
                }
            }
            if (best == -1) {
                c->wrongWayTime = 0;
            } else {
                curDist = room->dist;
                nextDist = gCollLevel->rooms[best].dist;
                if (c->wrongWayTime != 0) {
                    c->wrongWayTime += dt;
                    if (nextDist < curDist) {
                        c->wrongWayTime = 0;
                    }
                } else if (curDist < nextDist) {
                    c->wrongWayTime = dt;
                }
            }
        } else {
            c->wrongWayTime = 0;
        }
    }
    if (c->wrongWayTime > 500) {
        c->wrongWay = 1;
    } else {
        c->wrongWay = 0;
    }
}

void Coll_GetStartPos(u8 i, Vec3f *v, Quat *q) {
    if (gCollLevel != NULL) {
        *v = gCollLevel->startPos[i];
        *q = gCollLevel->startRot[i];
    }
}

#define PLCONV(l) \
    pl.n.x = (l).nx / 4096.0f; \
    pl.n.y = (l).ny / 4096.0f; \
    pl.n.z = (l).nz / 4096.0f; \
    pl.d = (l).d; \
    pl.surf = (l).surf; \
    pl.to = (l).to;
#define LERP(V, k) \
    t.x = q[0].v[k][0]; t.y = q[0].v[k][1]; t.z = q[0].v[k][2]; \
    s.x = t.x * r; s.y = t.y * r; s.z = t.z * r; \
    t.x = q[1].v[k][0]; t.y = q[1].v[k][1]; t.z = q[1].v[k][2]; \
    u.x = t.x * (1.0f - r); u.y = t.y * (1.0f - r); u.z = t.z * (1.0f - r); \
    V.x = s.x + u.x; V.y = s.y + u.y; V.z = s.z + u.z;

u8 Coll_ClipCamera(u8 id, Vec3f *pos) {
    CollPlane pl;
    Vec3f p;
    Vec3f d;
    Vec3f acc;
    Vec3f t;
    Vec3f s;
    Vec3f u;
    Vec3f v0;
    Vec3f v2;
    Vec3f v1;
    Vec3f v3;
    CollObj *o;
    CollRoom *w;
    CollPortal *l;
    CollQuad *q;
    u32 cnt;
    u8 found;
    s32 prev;
    s32 cur;
    u32 j;
    u8 hit;
    f32 d0;
    f32 d1;
    f32 r;
    f32 len;
    f32 dist;

    o = (CollObj *)Car_Get(id)->roomObj;
    if (o->kind == 3) {
        cur = o->shape.vertRooms[2];
    } else {
        cur = o->rooms->key;
    }
    cnt = 0;
    found = 0;
    prev = -1;
    do {
        w = &gCollLevel->rooms[cur];
        p.x = w->ox << 8;
        p.y = w->oy << 8;
        p.z = w->oz << 8;
        d.x = pos->x - p.x;
        d.y = pos->y - p.y;
        d.z = pos->z - p.z;
        l = &gCollLevel->portals[w->firstPortal];
        for (j = 0; j < w->nPortals; l++, j++) {
            if (l->surf == 0) {
                PLCONV(*l);
                if (d.x * pl.n.x + d.y * pl.n.y + d.z * pl.n.z + pl.d < 0.0f) {
                    if (pl.to == prev) {
                        found = 1;
                    }
                    prev = cur;
                    cur = pl.to;
                    break;
                }
            }
        }
        if (++cnt > 100) {
            return 0;
        }
        if (j == w->nPortals) {
            found = 1;
        }
    } while (!found);
    w = &gCollLevel->rooms[cur];
    p.x = w->ox << 8;
    p.y = w->oy << 8;
    p.z = w->oz << 8;
    d.x = pos->x - p.x;
    d.y = pos->y - p.y;
    d.z = pos->z - p.z;
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    hit = 0;
    if (w->flags & 0x800) {
        PLCONV(gCollLevel->portals[w->firstPortal]);
        d0 = d.x * pl.n.x + d.y * pl.n.y + d.z * pl.n.z + pl.d;
        PLCONV(gCollLevel->portals[w->firstPortal + 1]);
        d1 = d.x * pl.n.x + d.y * pl.n.y + d.z * pl.n.z + pl.d;
        r = d1 / (d0 + d1);
        q = &gCollLevel->quads[w->param.val];
        LERP(v0, 0);
        LERP(v1, 1);
        LERP(v2, 2);
        LERP(v3, 3);
        s.x = v2.x - v0.x;
        s.y = v2.y - v0.y;
        s.z = v2.z - v0.z;
        len = sqrtf(s.x * s.x + s.y * s.y + s.z * s.z);
        u.x = v1.x - v0.x;
        u.y = v1.y - v0.y;
        u.z = v1.z - v0.z;
        s.x *= 1.0f / len;
        s.y *= 1.0f / len;
        s.z *= 1.0f / len;
        len = sqrtf(u.x * u.x + u.y * u.y + u.z * u.z);
        u.x *= 1.0f / len;
        u.y *= 1.0f / len;
        u.z *= 1.0f / len;
        t.x = d.x - v0.x;
        t.y = d.y - v0.y;
        t.z = d.z - v0.z;
        dist = t.x * s.x + t.y * s.y + t.z * s.z;
        if (dist < 48.0f) {
            t.x = s.x * (48.0f - dist);
            t.y = s.y * (48.0f - dist);
            t.z = s.z * (48.0f - dist);
            hit = 1;
            acc.x += t.x;
            acc.y += t.y;
            acc.z += t.z;
        }
        t.x = d.x - v0.x;
        t.y = d.y - v0.y;
        t.z = d.z - v0.z;
        dist = t.x * u.x + t.y * u.y + t.z * u.z;
        if (dist < 48.0f) {
            t.x = u.x * (48.0f - dist);
            t.y = u.y * (48.0f - dist);
            t.z = u.z * (48.0f - dist);
            hit = 1;
            acc.x += t.x;
            acc.y += t.y;
            acc.z += t.z;
        }
        t.x = v3.x - d.x;
        t.y = v3.y - d.y;
        t.z = v3.z - d.z;
        dist = t.x * s.x + t.y * s.y + t.z * s.z;
        if (dist < 48.0f) {
            t.x = s.x * (48.0f - dist);
            t.y = s.y * (48.0f - dist);
            t.z = s.z * (48.0f - dist);
            hit = 1;
            acc.x -= t.x;
            acc.y -= t.y;
            acc.z -= t.z;
        }
        t.x = v3.x - d.x;
        t.y = v3.y - d.y;
        t.z = v3.z - d.z;
        dist = t.x * u.x + t.y * u.y + t.z * u.z;
        if (dist < 48.0f) {
            t.x = u.x * (48.0f - dist);
            t.y = u.y * (48.0f - dist);
            t.z = u.z * (48.0f - dist);
            hit = 1;
            acc.x -= t.x;
            acc.y -= t.y;
            acc.z -= t.z;
        }
    } else {
        l = &gCollLevel->portals[w->firstPortal];
        for (j = 0; j < w->nPortals; l++, j++) {
            if (l->surf != 0) {
                PLCONV(*l);
                dist = d.x * pl.n.x + d.y * pl.n.y + d.z * pl.n.z + pl.d;
                if (dist < 48.0f) {
                    t.x = pl.n.x * (48.0f - dist);
                    t.y = pl.n.y * (48.0f - dist);
                    t.z = pl.n.z * (48.0f - dist);
                    hit = 1;
                    acc.x += t.x;
                    acc.y += t.y;
                    acc.z += t.z;
                }
            }
        }
    }
    pos->x += acc.x;
    pos->y += acc.y;
    pos->z += acc.z;
    return hit;
}
#undef PLCONV
#undef LERP

s32 Coll_GetRoomAxis(u8 carIdx, Vec3f *outAxis, Vec3f *outUp) {
    CollPlane pl;
    Vec3f n1;
    Vec3f n2;
    Vec3f org;
    Vec3f d1;
    Vec3f d2;
    Vec3f sum;
    Vec3f up;
    CollObj *obj;
    CollRoom *r1;
    CollRoom *r2;
    CollPortal *l;
    u32 i;
    u8 has1;
    u8 has2;
    f32 dist1;
    f32 dist2;
    f32 total;
    f32 w;

    dist2 = 0.0f;
    dist1 = 0.0f;
    obj = (CollObj *)Car_Get(carIdx)->roomObj;
    r1 = &gCollLevel->rooms[obj->shape.vertRooms[0]];
    if ((r1->flags & 0x9000) != 0x9000) {
        return 0;
    }

    org.x = r1->ox << 8;
    org.y = r1->oy << 8;
    org.z = r1->oz << 8;
    d1.x = obj->shape.worldVerts->x - org.x;
    d1.y = obj->shape.worldVerts->y - org.y;
    d1.z = obj->shape.worldVerts->z - org.z;

    has1 = 0;
    has2 = 0;
    r2 = NULL;
    l = &gCollLevel->portals[r1->firstPortal];
    for (i = 0; i < r1->nPortals; l++, i++) {
        if (l->surf == 0) {
            pl.n.x = l->nx / 4096.0f;
            pl.n.y = l->ny / 4096.0f;
            pl.n.z = l->nz / 4096.0f;
            pl.d = l->d;
            pl.surf = l->surf;
            pl.to = l->to;
            if ((pl.n.z < 0.0f ? -pl.n.z : pl.n.z) < 0.5f) {
                if (!has1) {
                    dist1 = d1.x * pl.n.x + d1.y * pl.n.y + d1.z * pl.n.z + pl.d;
                    n1 = pl.n;
                    has1 = 1;
                } else if (!has2) {
                    dist2 = d1.x * pl.n.x + d1.y * pl.n.y + d1.z * pl.n.z + pl.d;
                    n2 = pl.n;
                    n2.x = -n2.x;
                    n2.y = -n2.y;
                    n2.z = -n2.z;
                    has2 = 1;
                }
            } else {
                r2 = &gCollLevel->rooms[pl.to];
            }
        }
    }

    dist1 = dist2 / (dist1 + dist2);
    n1.x *= dist1;
    n1.y *= dist1;
    n1.z *= dist1;
    dist2 = 1.0f - dist1;
    n2.x *= dist2;
    n2.y *= dist2;
    n2.z *= dist2;
    sum.x = n1.x + n2.x;
    sum.y = n1.y + n2.y;
    sum.z = n1.z + n2.z;
    Vec3_Norm_(&sum);
    *outAxis = sum;

    org.x = r2->ox << 8;
    org.y = r2->oy << 8;
    org.z = r2->oz << 8;
    d2.x = obj->shape.worldVerts->x - org.x;
    d2.y = obj->shape.worldVerts->y - org.y;
    d2.z = obj->shape.worldVerts->z - org.z;

    total = 0.0f;
    l = &gCollLevel->portals[r1->firstPortal];
    for (i = 0; i < r1->nPortals; l++, i++) {
        if (l->surf != 0) {
            pl.n.x = l->nx / 4096.0f;
            pl.n.y = l->ny / 4096.0f;
            pl.n.z = l->nz / 4096.0f;
            pl.d = l->d;
            pl.surf = l->surf;
            pl.to = l->to;
            total += d1.x * pl.n.x + d1.y * pl.n.y + d1.z * pl.n.z + pl.d;
        }
    }
    l = &gCollLevel->portals[r2->firstPortal];
    for (i = 0; i < r2->nPortals; l++, i++) {
        if (l->surf != 0) {
            pl.n.x = l->nx / 4096.0f;
            pl.n.y = l->ny / 4096.0f;
            pl.n.z = l->nz / 4096.0f;
            pl.d = l->d;
            pl.surf = l->surf;
            pl.to = l->to;
            total += d2.x * pl.n.x + d2.y * pl.n.y + d2.z * pl.n.z + pl.d;
        }
    }

    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 0.0f;
    l = &gCollLevel->portals[r1->firstPortal];
    for (i = 0; i < r1->nPortals; l++, i++) {
        if (l->surf != 0) {
            pl.n.x = l->nx / 4096.0f;
            pl.n.y = l->ny / 4096.0f;
            pl.n.z = l->nz / 4096.0f;
            pl.d = l->d;
            pl.surf = l->surf;
            pl.to = l->to;
            w = 1.0f - (d1.x * pl.n.x + d1.y * pl.n.y + d1.z * pl.n.z + pl.d) / total;
            sum.x = pl.n.x * w;
            sum.y = pl.n.y * w;
            sum.z = pl.n.z * w;
            up.x += sum.x;
            up.y += sum.y;
            up.z += sum.z;
        }
    }
    l = &gCollLevel->portals[r2->firstPortal];
    for (i = 0; i < r2->nPortals; l++, i++) {
        if (l->surf != 0) {
            pl.n.x = l->nx / 4096.0f;
            pl.n.y = l->ny / 4096.0f;
            pl.n.z = l->nz / 4096.0f;
            pl.d = l->d;
            pl.surf = l->surf;
            pl.to = l->to;
            w = 1.0f - (d2.x * pl.n.x + d2.y * pl.n.y + d2.z * pl.n.z + pl.d) / total;
            sum.x = pl.n.x * w;
            sum.y = pl.n.y * w;
            sum.z = pl.n.z * w;
            up.x += sum.x;
            up.y += sum.y;
            up.z += sum.z;
        }
    }

    Vec3_Norm_(&up);
    *outUp = up;
    return 1;
}

s32 Coll_GetSpawnCount(void) {
    return gCollLevel->nSpawns;
}

s32 Coll_GetSpawn(s32 i) {
    return (s32)(gCollLevel->spawns + i * 0x18);
}
