#include "common.h"
#include "ultra64.h"
#include "math.h"
#include "gfx.h"
#include "world.h"
#include "race.h"
#include "physics.h"
#include "car.h"
#include "include_asm.h"

typedef struct {
    /* 0x00 */ u8 pad00[2];
    /* 0x02 */ u16 nSub;
    /* 0x04 */ u8 pad04[5];
    /* 0x09 */ u8 targetAlpha;
} WorldMesh;

typedef struct WorldNode {
    /* 0x00 */ f32 m[3][4];
    /* 0x30 */ u32 flags;
    /* 0x34 */ s32 frameId;
    /* 0x38 */ f32 radius;
    /* 0x3C */ WorldMesh *mesh;
    /* 0x40 */ u8 pad40[0xC];
    /* 0x4C */ struct WorldNode *next;
    /* 0x50 */ struct WorldNode *child;
} WorldNode; /* size = 0x54 */

typedef struct {
    /* 0x00 */ u16 nodeIdx;
    /* 0x02 */ s16 sizeX;
    /* 0x04 */ s16 sizeY;
    /* 0x06 */ s16 sizeZ;
    /* 0x08 */ s32 flags;
    /* 0x0C */ s32 weight;
    /* 0x10 */ s32 sfxBank;
    /* 0x14 */ s32 sfxVol;
} WorldLink; /* size = 0x18 */

typedef struct {
    /* 0x00 */ Vec3i pos;
    /* 0x0C */ f32 rot[9];
    /* 0x30 */ s32 flags;
    /* 0x34 */ f32 fov;
} WorldCam; /* size = 0x38 */

typedef struct {
    /* 0x00 */ Quat rot;
    /* 0x10 */ Vec3f pos;
} WorldPathKey; /* size = 0x1C */

typedef struct {
    /* 0x00 */ s32 duration;
    /* 0x04 */ u16 nodeIdx;
    /* 0x06 */ u16 keyCount;
    /* 0x08 */ s32 flags;
    /* 0x0C */ s32 id;
    /* 0x10 */ WorldPathKey *keys;
} WorldPath; /* size = 0x14 */

typedef struct {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 size;
    /* 0x10 */ u16 nodeIdx;
    /* 0x12 */ char name[0xE];
} WorldEntity; /* size = 0x20 */

typedef struct {
    /* 0x00 */ s32 nodeIdx;
    /* 0x04 */ s32 flags;
    /* 0x08 */ s32 sndType;
    /* 0x0C */ s32 vol;
} WorldMarker; /* size = 0x10 */

typedef struct TrackWorld {
    /* 0x00 */ u8 pad00[4];
    /* 0x04 */ u16 nTex;
    /* 0x06 */ u16 nLinks;
    /* 0x08 */ u16 nRootNodes;
    /* 0x0A */ u8 pad0A;
    /* 0x0B */ u8 nCams;
    /* 0x0C */ u16 nPaths;
    /* 0x0E */ u16 nEnts;
    /* 0x10 */ u16 nMarkers;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ Vec3f boundsMin;
    /* 0x20 */ Vec3f boundsMax;
    /* 0x2C */ WorldNode *nodes;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ Texture *tex;
    /* 0x38 */ WorldLink *links;
    /* 0x3C */ u8 pad3C[4];
    /* 0x40 */ WorldCam *cams;
    /* 0x44 */ WorldPath *paths;
    /* 0x48 */ WorldEntity *ents;
    /* 0x4C */ WorldMarker *markers;
} TrackWorld;

typedef struct TrackModel {
    /* 0x000 */ u8 pad000[0x2C];
    /* 0x02C */ WorldNode *nodes;
    /* 0x030 */ u8 pad030[4];
    /* 0x034 */ Texture *tex;      /* palIdx selects the palette darkened by Model_SwapPalette */
    /* 0x038 */ u8 pad038[0x1C];
    /* 0x054 */ Vec3f partPos[6];
    /* 0x09C */ u8 pad09C[0x60];
    /* 0x0FC */ u8 nParts;
    /* 0x0FD */ u8 pad0FD;
    /* 0x0FE */ s8 light;
    /* 0x0FF */ u8 pad0FF;
    /* 0x100 */ u8 headlightAlpha;
    /* 0x101 */ u8 headlightTarget;
    /* 0x102 */ u8 lightR;
    /* 0x103 */ u8 lightG;
    /* 0x104 */ u8 lightB;
    /* 0x105 */ u8 boostAlpha;
    /* 0x106 */ u8 pad106[7];
    /* 0x10D */ u8 exhaustScale;
    /* 0x10E */ u8 exhaustTarget;
    /* 0x10F */ u8 pad10F[0xD];
    /* 0x11C */ Vec3f lightPos;    /* point light position in model space */
    /* 0x128 */ u8 pad128[0x14];
    /* 0x13C */ Vec4f shadowPlane;
    /* 0x14C */ u8 shadowOn;
    /* 0x14D */ u8 color[3];
    /* 0x150 */ u8 palIdx;
    /* 0x151 */ u8 pad151;
    /* 0x152 */ u16 savedPal[7];   /* original colors 4..10 of the palette */
    /* 0x160 */ f32 mtx[7][3][4];  /* 0: model, then one per part */
} TrackModel;

typedef struct { s32 d[0x114 / 4]; } CarPhysicsData;
typedef struct { s32 d[0x40 / 4]; } CarWheelData;
typedef struct { s32 a; s32 b; } UnusedPair;

extern s32 gGameState;
extern void *gModelBuffers[2];
extern s32 gModelLoadHandles[2];
extern s32 gModelLoading[2];
extern u8 gModelMaxLod[6];
extern u8 gModelMinLod[6];
extern f32 gLodDist0;
extern f32 gLodDist1;
extern f32 gLodDist2;
extern f32 gLodDist3;
extern char *gTrackColorNames[8];
extern u8 gTrackColors[8][3];
extern s32 gSurfaceDustColors[13][3];
extern Vec3f gWaterSplashVel;
extern char sTrackWldFmt[];
extern char sTrackSkyFmt[];
extern char sCarExt[];
extern char sCwhExt[];
extern char sDupExt[];
extern u32 (*svcRandRange)(s32);

void *Memory_Alloc(s32 size);
void Memory_Free(void *ptr);
s32 File_GetSize(char *name);
s32 File_Load(char *name, void *dst);
s32 File_LoadAlloc(char *name);
s32 File_LoadAllocCopy(char *name);
s32 File_LoadAsync(char *name, void *dst);
u8 File_PollAsync(s32 handle);
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
s32 strcmp(const char *, const char *);
char *strlwr(char *);
s32 rand(void);

TrackWorld *WorldData_Relocate(s32 data);
void WorldData_SetMirrored(TrackWorld *world);
void WorldData_Free(TrackWorld *world);
void WorldData_TrimMaterialCache(TrackWorld *world, s32 frame);
void WorldData_TrimNodeCache(TrackWorld *world, s32 frame);
TrackModel *ModelData_Load(s32 data);
void ModelData_Update(void *data, s32 dt);
void ModelData_Draw(TrackModel *m, Mtx34f *cam, s32 frame, u8 maxLod, u8 minLod, u8 wrecked, u8 animate);
void ModelData_FreeCaches(TrackModel *m);
void ModelData_Free(TrackModel *m);
void SceneNode_Draw(WorldNode *node, Mtx34f *cam, s32 frame, Texture *tex);
void SceneNode_Hide(WorldNode *node);
void SceneNode_Show(WorldNode *node);
void Mesh_GetMaterialList(WorldMesh *mesh, Texture *tex, s32 *out, s32 max);
void EnvMap_Apply(TrackWorld *world);
void Clouds_Init(Vec3f *min, Vec3f *max, u8 r, u8 g, u8 b);
void Clouds_Draw(Mtx34f *cam, Vec3f *eye);
void Clouds_Free(void);
void Explosions_Update(s32 dt);
void Explosions_Draw(Mtx34f *cam, s32 pass);
void Explosions_Clear(void);
void Explosion_Spawn(Mtx34f *mtx, f32 scale, u8 big);
void SortQueue_Flush(void);
void GfxPools_Shutdown(void);
void Gfx_FlipFrameParity(void);
void Gfx_SetLookAt(Mtx34f *m);
void Gfx_SetPerspective(s32 far);
void Gfx_SetAllLightColors(u8 r, u8 g, u8 b);
void Gfx_UpdateLights(void);
void Light_Reset(void);
void Screen_SetClearColor(u8 r, u8 g, u8 b);
void PointLights_Reset(void);
void PointLight_SetColor(s32 id, s8 r, s8 g, s8 b);
void PointLight_SetPos(s32 id, f32 radius, f32 x, f32 y, f32 z);
void PointLight_Enable(s32 id);
void PointLight_Disable(s32 id);
u8 Model_GetVariant(TrackModel *m);

void Model_ResetSlot(u8 i);
void World_SetupLod(s32 a, s32 b);
s32 Track_Unload(void);
void Track_LoadSky(char *name, u8 variant);
void Model_UpdateWheelEffects(void);
void Model_SwapPalette(u8 i, u8 mode);
void Model_SetHeadlights(u8 idx, u8 on, u8 fade);
s32 Model_PollLoad(u8 i);
u8 Model_Load(u8 id, char *name, s32 unused);
s32 Model_Free(u8 i);
s32 Model_Unload(u8 id);
s32 Model_Draw(u8 idx);
void Model_SetPartRotation(u8 slot, u8 part, f32 rx, f32 ry, f32 rz);
void Model_SetWheelContact(u8 slot, u8 w, u8 contact, Vec3f *pos, Vec3f *n, u8 surface);
s32 CarInfo_LoadEx(s32 unused, char *name, CarPhysicsData *a, CarWheelData *b);

s32 World_Init(void) {
    s32 i;

    gWorld.trackWorld = NULL;
    gWorld.trackSky = NULL;
    gWorld.collLevel = NULL;
    gWorld.anyWheelContact = 0;
    for (i = 0; i < 6; i++) {
        gWorld.models[i] = NULL;
        Model_ResetSlot(i);
    }
    gWorld.unusedFlag = 0;
    gWorld.flatTextures = 0;
    gWorld.translucentWorld = 0;
    gWorld.mirroredTrack = 0;
    gWorld.bigWheels = 0;
    gWorld.bigWheelsScale = 2.0f;
    World_SetupLod(1, 1);
    PointLights_Reset();
    Gfx_FlipFrameParity();
    return 1;
}

s32 Model_AllocBuffers(void) {
    if (gModelBuffers[0] == NULL) {
        gModelBuffers[0] = Memory_Alloc(0x12C00);
    }
    if (gModelBuffers[1] == NULL) {
        gModelBuffers[1] = Memory_Alloc(0x12C00);
    }
    return (gModelBuffers[0] == NULL) + (gModelBuffers[1] == NULL);
}

s32 Model_FreeBuffers(void) {
    Memory_Free(gModelBuffers[0]);
    Memory_Free(gModelBuffers[1]);
    gModelBuffers[0] = NULL;
    gModelBuffers[1] = NULL;
    return 0;
}

/* Loads "<name><track>.WLD" and applies the matching per-track RGB color (white if none). */
s32 Track_Load(RaceSetup *t) {
    char buf[64];
    TrackWorld **wp = &gWorld.trackWorld;
    u8 r;
    u8 g;
    u8 b;
    u32 i;

    sprintf(buf, sTrackWldFmt, t->name, t->track);
    if (*wp != NULL) {
        Track_Unload();
    }
    *wp = WorldData_Relocate(File_LoadAlloc(buf));
    if (gWorld.mirroredTrack == 1) {
        WorldData_SetMirrored(*wp);
    }
    EnvMap_Apply(*wp);
    b = 255;
    g = 255;
    r = 255;
    Track_LoadSky(t->name, t->track);
    for (i = 0; i < 8; i++) {
        strlwr(buf);
        if (strcmp(buf, gTrackColorNames[i]) == 0) {
            r = gTrackColors[i][0];
            g = gTrackColors[i][1];
            b = gTrackColors[i][2];
            break;
        }
    }
    Clouds_Init(&gWorld.trackWorld->boundsMin, &gWorld.trackWorld->boundsMax, r, g, b);
    return 1;
}

void Track_LoadSky(char *name, u8 variant) {
    char buf[64];
    u16 *pal = NULL;
    TrackWorld **wp;
    s32 c;
    TrackWorld *sky;
    s8 r;
    s8 g;
    s8 b;

    sprintf(buf, sTrackSkyFmt, name, variant);
    sky = WorldData_Relocate(File_LoadAlloc(buf));
    wp = &gWorld.trackSky;
    *wp = sky;
    if (gWorld.mirroredTrack == 1) {
        WorldData_SetMirrored(*wp);
    }
    if (gWorld.trackSky->nTex != 0) {
        pal = (u16 *)gWorld.trackSky->tex[1].data;
    }
    c = *pal;
    /* TODO(match-debt): the f64 round-trip and the masked u32 copy reproduce an inlined
     * RGBA5551 -> RGB888 unpack helper; a plain shift does not match. */
    {
        u32 cc = c & 0xFFFF;

        r = (f64)(s32)((cc >> 8) & 0xF8);
        g = (f64)(s32)((cc >> 3) & 0xF8);
        b = (f64)((c << 2) & 0xF8);
    }
    Screen_SetClearColor(r >> gScreen.colorShift, g >> gScreen.colorShift, b >> gScreen.colorShift);
    EnvMap_Apply(*wp);
}

s32 Track_Unload(void) {
    TrackWorld **p = &gWorld.trackWorld;

    WorldData_Free(*p);
    WorldData_Free(gWorld.trackSky);
    Clouds_Free();
    Explosions_Clear();
    *p = NULL;
    gWorld.trackSky = NULL;
    return 1;
}

u16 Track_GetMarkerCount(void) {
    return gWorld.trackWorld->nMarkers;
}

void Track_GetMarker(s32 i, Vec3f *pos, s32 *flags, s32 *sndType, s32 *vol) {
    WorldMarker *r = &gWorld.trackWorld->markers[i];
    f32 (*m)[4] = gWorld.trackWorld->nodes[r->nodeIdx].m;

    pos->x = m[0][3];
    pos->y = m[1][3];
    pos->z = m[2][3];
    *flags = r->flags;
    *sndType = r->sndType;
    *vol = r->vol;
}

void World_Update(s32 dt) {
    u32 i;
    u32 k;
    TrackModel *o;
    f32 c;
    f32 t;

    gWorld.dt = dt;
    if (dt != 0) {
        ParticlePool_Update(&gParticles);
        ParticlePool_Update(&gParticlesAlt);
        ParticlePool_Update(&gParticlesSparks);
        Explosions_Update(dt);
        ModelData_Update(gWorld.trackWorld, dt);
        for (i = 0; i < 6; i++) {
            o = gWorld.models[i];
            if (o == NULL) {
                continue;
            }
            ModelData_Update(o, dt);
            if (o->boostAlpha < 5) {
                o->boostAlpha = 0;
            } else {
                o->boostAlpha -= 5;
            }
            for (k = 0; k < 12; k++) {
                if (o->exhaustScale < o->exhaustTarget) {
                    o->exhaustScale++;
                } else if (o->exhaustTarget < o->exhaustScale) {
                    o->exhaustScale--;
                } else {
                    break;
                }
            }
            if (gWorld.lightCur[i] < gWorld.lightTgt[i]) {
                gWorld.lightCur[i] += 15;
                if (gWorld.lightCur[i] > gWorld.lightTgt[i]) {
                    gWorld.lightCur[i] = gWorld.lightTgt[i];
                }
            }
            if (gWorld.lightCur[i] > gWorld.lightTgt[i]) {
                gWorld.lightCur[i] -= 15;
                if (gWorld.lightCur[i] < gWorld.lightTgt[i]) {
                    gWorld.lightCur[i] = gWorld.lightTgt[i];
                }
            }
            if (o->headlightAlpha != o->headlightTarget) {
                c = o->headlightAlpha / 255.0f;
                t = o->headlightTarget / 255.0f;
                if (c < t) {
                    c += 0.05f;
                    if (t < c) {
                        c = t;
                    }
                } else {
                    c -= 0.05f;
                    if (c < t) {
                        c = t;
                    }
                }
                o->headlightAlpha = c * 255.0f;
                if (c != 0.0f) {
                    PointLight_SetColor(o->light, c * o->lightR, c * o->lightG, c * o->lightB);
                    PointLight_Enable(o->light);
                } else {
                    PointLight_Disable(o->light);
                }
            }
        }
        Model_UpdateWheelEffects();
        gWorld.anyWheelContact = 0;
    }
}

s32 World_Draw(Vec3f *eye, Vec3f *a, Vec3f *b, Vec3f *c) {
    f32 m[3][3];
    f32 t[3][3];
    Mtx34f out;
    Mtx34f r;
    f32 cs;
    f32 sn;
    f32 u;
    f32 v;
    s32 i;
    s32 flag;
    s32 col;
    u8 *flp;
    s32 gx;
    f32 zero;
    TrackWorld **scn;
    s32 *gp;

    flp = &gWorld.mirroredTrack;
    if (*flp == 1) {
        a->x = -a->x;
        a->y = -a->y;
        a->z = -a->z;
    }
    m[0][0] = a->x;
    m[1][0] = a->y;
    m[2][0] = a->z;
    m[0][1] = b->x;
    m[1][1] = b->y;
    m[2][1] = b->z;
    m[0][2] = c->x;
    m[1][2] = c->y;
    m[2][2] = c->z;
    t[0][0] = m[0][0];
    t[0][1] = m[1][0];
    t[0][2] = m[2][0];
    t[1][0] = m[0][1];
    t[1][1] = m[1][1];
    t[1][2] = m[2][1];
    t[2][0] = m[0][2];
    t[2][1] = m[1][2];
    t[2][2] = m[2][2];
    zero = 0.0f;
    r.m[0][0] = r.m[0][1] = r.m[0][2] = r.m[0][3] = r.m[1][0] = r.m[1][1] = r.m[1][2] = r.m[1][3] = r.m[2][0] = r.m[2][1] = r.m[2][2] = r.m[2][3] = zero;
    r.m[0][0] = r.m[1][1] = r.m[2][2] = 1.0f;
    cs = cosf(-1.570795f);
    sn = sinf(-1.570795f);
    u = r.m[0][1] * cs + r.m[0][2] * sn; v = r.m[0][2] * cs - r.m[0][1] * sn; r.m[0][1] = u; r.m[0][2] = v;
    u = r.m[1][1] * cs + r.m[1][2] * sn; v = r.m[1][2] * cs - r.m[1][1] * sn; r.m[1][1] = u; r.m[1][2] = v;
    u = r.m[2][1] * cs + r.m[2][2] * sn; v = r.m[2][2] * cs - r.m[2][1] * sn; r.m[2][1] = u; r.m[2][2] = v;
    out.m[0][0] = r.m[0][0] * t[0][0] + r.m[0][1] * t[1][0] + r.m[0][2] * t[2][0];
    out.m[0][1] = r.m[0][0] * t[0][1] + r.m[0][1] * t[1][1] + r.m[0][2] * t[2][1];
    out.m[0][2] = r.m[0][0] * t[0][2] + r.m[0][1] * t[1][2] + r.m[0][2] * t[2][2];
    out.m[0][3] = r.m[0][3];
    out.m[1][0] = r.m[1][0] * t[0][0] + r.m[1][1] * t[1][0] + r.m[1][2] * t[2][0];
    out.m[1][1] = r.m[1][0] * t[0][1] + r.m[1][1] * t[1][1] + r.m[1][2] * t[2][1];
    out.m[1][2] = r.m[1][0] * t[0][2] + r.m[1][1] * t[1][2] + r.m[1][2] * t[2][2];
    out.m[1][3] = r.m[1][3];
    out.m[2][0] = r.m[2][0] * t[0][0] + r.m[2][1] * t[1][0] + r.m[2][2] * t[2][0];
    out.m[2][1] = r.m[2][0] * t[0][1] + r.m[2][1] * t[1][1] + r.m[2][2] * t[2][1];
    out.m[2][2] = r.m[2][0] * t[0][2] + r.m[2][1] * t[1][2] + r.m[2][2] * t[2][2];
    out.m[2][3] = r.m[2][3];
    out.m[0][3] += out.m[0][0] * -eye->x + out.m[0][1] * -eye->y + out.m[0][2] * -eye->z;
    out.m[1][3] += out.m[1][0] * -eye->x + out.m[1][1] * -eye->y + out.m[1][2] * -eye->z;
    out.m[2][3] += out.m[2][0] * -eye->x + out.m[2][1] * -eye->y + out.m[2][2] * -eye->z;
    Gfx_SetLookAt(&out);
    Gfx_SetPerspective(0);
    if (gWorld.trackSky != NULL) {
        r.m[0][0] = out.m[0][0];
        r.m[0][1] = out.m[0][1];
        r.m[0][2] = out.m[0][2];
        r.m[0][3] = out.m[0][3];
        r.m[1][0] = out.m[1][0];
        r.m[1][1] = out.m[1][1];
        r.m[1][2] = out.m[1][2];
        r.m[1][3] = out.m[1][3];
        r.m[2][0] = out.m[2][0];
        r.m[2][1] = out.m[2][1];
        r.m[2][2] = out.m[2][2];
        r.m[2][3] = out.m[2][3];
        r.m[0][3] = zero;
        r.m[1][3] = zero;
        r.m[2][3] = zero;
        SceneNode_Draw(gWorld.trackSky->nodes, &r, gScreen.frameCount, gWorld.trackSky->tex);
        Clouds_Draw(&out, eye);
    }
    Gfx_SetPerspective(1);
    flag = ((gWorld.dt == 0) | (gGameState == 1)) ^ 1;
    for (i = 0; i < 6; i++) {
        if (Model_GetVariant(gWorld.models[i]) == 0xFF) {
            col = gWorld.lightCur[i];
            if (gWorld.wrecked[i] == 1) {
                col >>= 4;
            }
            Gfx_SetAllLightColors(col, col, col);
            gx = gScreen.frameCount;
            ModelData_Draw(gWorld.models[i], &out, gx, gModelMaxLod[i], gModelMinLod[i], gWorld.wrecked[i], flag);
        }
    }
    Gfx_SetAllLightColors(100, 100, 100);
    for (i = 0; i < gWorld.trackWorld->nRootNodes; i++) {
        SceneNode_Draw(&gWorld.trackWorld->nodes[i], &out, gScreen.frameCount, gWorld.trackWorld->tex);
    }
    for (i = 0; i < 6; i++) {
        if (Model_GetVariant(gWorld.models[i]) != 0xFF) {
            col = gWorld.lightCur[i];
            if (gWorld.wrecked[i] == 1) {
                col >>= 4;
            }
            Gfx_SetAllLightColors(col, col, col);
            gx = gScreen.frameCount;
            ModelData_Draw(gWorld.models[i], &out, gx, gModelMaxLod[i], gModelMinLod[i], gWorld.wrecked[i], flag);
        }
    }
    Gfx_SetAllLightColors(100, 100, 100);
    Explosions_Draw(&out, flag);
    Particles_Draw(&gParticles, &out);
    Particles_Draw(&gParticlesAlt, &out);
    Particles_Draw(&gParticlesSparks, &out);
    SortQueue_Flush();
    scn = &gWorld.trackWorld;
    gp = &gScreen.frameCount;
    WorldData_TrimMaterialCache(*scn, *gp);
    WorldData_TrimNodeCache(*scn, *gp);
    return 0;
}

void World_SetCollLevel(void *level) {
    gWorld.collLevel = level;
}

inline void Models_FreeCaches(void) {
    u32 i;

    GfxPools_Shutdown();
    for (i = 0; i < 6; i++) {
        if (gWorld.models[i] != NULL) {
            ModelData_FreeCaches(gWorld.models[i]);
        }
    }
}

inline void Model_ResetSlot(u8 i) {
    s32 j;

    gWorld.wrecked[i] = 0;
    gWorld.lightCur[i] = 100;
    gWorld.lightTgt[i] = 100;
    gWorld.paletteMode[i] = 1;
    for (j = 0; j < 6; j++) {
        gWorld.wheelState[i][j] = 0;
        gWorld.wheelSurface[i][j] = 0;
        gWorld.wheelFrames[i][j] = 0;
    }
}

s32 Color_PackRGBA5551(u32 r, u32 g, u32 b, s32 a) {
    /* TODO(match-debt): the mixed u32/s32 temporaries only fix the instruction order */
    u32 hi;
    s32 mid;

    a &= 0xFF;
    r <<= 8;
    g <<= 3;
    b >>= 2;
    hi = r & 0xF800;
    mid = g & 0x7C0;
    return a | ((b & 0x3E) | (hi | mid));
}

inline void Color_Unpack5551(u32 color, u8 *r, u8 *g, u8 *b) {
    u32 c = color & 0xFFFF;
    u8 cr = c >> 11;
    u8 cg = (c >> 6) & 0x1F;
    u8 cb = (c >> 1) & 0x1F;

    *r = cr;
    *g = cg;
    *b = cb;
}

void Model_SwapPalette(u8 i, u8 mode) {
    u16 *dst;
    u32 k;
    u8 r, g, b;

    if (gWorld.models[i] != NULL && gWorld.models[i]->palIdx != 0 && gWorld.paletteMode[i] != mode) {
        gWorld.paletteMode[i] = mode;
        k = gWorld.models[i]->palIdx;
        dst = ((Texture *)((u8 *)gWorld.models[i]->tex + (k << 3)))->data;
        dst += 4;
        if (mode == 1) {
            for (k = 0; k < 7; k++) {
                dst[k] = gWorld.models[i]->savedPal[k];
            }
        } else {
            for (k = 0; k < 7; k++) {
                gWorld.models[i]->savedPal[k] = dst[k];
                Color_Unpack5551(dst[k], &r, &g, &b);
                r >>= 1;
                g >>= 1;
                b >>= 1;
                {
                    u32 hi = r >> 3;
                    u32 mid = g >> 3;
                    u32 lo = b >> 3;
                    u32 a = hi << 11;
                    u32 c = mid << 6;
                    u32 d = lo << 1;
                    dst[k] = d | (a | c) | 1;
                }
            }
        }
    }
}

void Model_FlashOff(u8 i) {
    gWorld.models[i]->boostAlpha = 0;
}

void Model_FlashOn(u8 i) {
    gWorld.models[i]->boostAlpha = 0xFF;
}

void Model_SetAlpha(u8 i, s8 val) {
    TrackModel *m = gWorld.models[i];

    if (m != NULL) {
        m->nodes->mesh->targetAlpha = val;
    }
}

void Model_SetVisible(u8 i, u8 on) {
    TrackModel *m = gWorld.models[i];

    if (m != NULL) {
        if (on) {
            m->nodes->flags |= 0x40;
            return;
        }
        m->nodes->flags &= ~0x40;
    }
}

u8 Model_LoadDefault(u8 a, char *b) {
    return Model_Load(a, b, 0);
}

/* Starts loading a model file asynchronously, waiting for any previous load in that slot. */
s32 Model_LoadAsync(u8 id, char *name, u8 mode) {
    char path[64];
    u32 i;
    s32 h;

    if (gModelLoading[id] != 0) {
        while (!(u8)Model_PollLoad(id)) {
        }
    }
    gModelMaxLod[id] = mode ^ 1;
    gModelMinLod[id] = mode ^ 1;
    strcpy(path, name);
    strcat(path, sCarExt);
    if (gWorld.models[id] != NULL) {
        Model_Free(id);
    }
    GfxPools_Shutdown();
    for (i = 0; i < 6; i++) {
        if (gWorld.models[i] != NULL) {
            ModelData_FreeCaches(gWorld.models[i]);
        }
    }
    h = File_LoadAsync(path, gModelBuffers[id]);
    gModelLoadHandles[id] = h;
    if (h != -1) {
        gModelLoading[id] = 1;
        return 1;
    }
    return 0;
}

s32 Model_PollLoad(u8 i) {
    s32 j;

    if (File_PollAsync(gModelLoadHandles[i]) == 0) {
        return 0;
    }
    gModelLoading[i] = 0;
    gWorld.models[i] = ModelData_Load((s32)gModelBuffers[i]);
    for (j = 0; j < gWorld.models[i]->nParts; j++) {
        Model_SetPartRotation(i, j, 0.0f, 0.0f, 0.0f);
    }
    return 1;
}

u8 Model_Load(u8 id, char *name, s32 unused) {
    char path[64];
    s32 j;

    strcpy(path, name);
    strcat(path, sCarExt);
    if (gWorld.models[id] != NULL) {
        Model_Unload(id);
    }
    gWorld.models[id] = ModelData_Load(File_LoadAllocCopy(path));
    for (j = 0; j < gWorld.models[id]->nParts; j++) {
        Model_SetPartRotation(id, j, 0.0f, 0.0f, 0.0f);
    }
    Model_ResetSlot(id);
    return 1;
}

s32 Model_Free(u8 i) {
    ModelData_FreeCaches(gWorld.models[i]);
    gWorld.models[i] = NULL;
    return 1;
}

s32 Model_Unload(u8 id) {
    Models_FreeCaches();
    if (gWorld.models[id] != NULL) {
        ModelData_Free(gWorld.models[id]);
        gWorld.models[id] = NULL;
        return 1;
    }
    return 0;
}

void Model_DrawWithLookAt(s32 arg0) {
    Gfx_SetLookAt(&gScreen.viewMtx);
    Model_Draw(arg0 & 0xFF);
}

void World_SetupLod(s32 a, s32 b) {
    u8 y = 1;
    u8 x = 24;
    f32 *p;
    s32 i;

    if ((a == 0) & (b == 0)) {
        x = 0;
        y = 0;
    }
    for (i = 0; i < 6; i++) {
        gModelMaxLod[i] = x;
        gModelMinLod[i] = y;
    }
    p = &gLodDist0;
    *p = 700.0f;
    gLodDist1 = 1400.0f;
    gLodDist2 = 2800.0f;
    gLodDist3 = 4800.0f;
    if (a != 1) {
        *p = 490.0f;
        gLodDist1 = 980.0f;
        gLodDist2 = 1960.0f;
        gLodDist3 = 3360.0f;
    } else {
        gModelMinLod[0] = 0;
    }
}

s32 Model_Draw(u8 idx) {
    if (gWorld.models[idx] != NULL) {
        Light_Reset();
        Gfx_UpdateLights();
        GFX_RESERVE(1);
        gDPSetTexturePersp(gDisplayListHead++, G_TP_PERSP);
        ModelData_Draw(gWorld.models[idx], &gScreen.viewMtx, gScreen.frameCount, gModelMaxLod[idx], gModelMinLod[idx], 0, 0);
    }
    return 0;
}

void Model_GetColor(u8 i, u8 *r, u8 *g, u8 *b) {
    TrackModel *m = gWorld.models[i];

    *r = m->color[0];
    *g = m->color[1];
    *b = m->color[2];
}

/* Sets the model matrix from position p and rotation r (3x3), mirrored when the track is; moves
 * the model's point light with it. */
s32 Model_SetTransform(u8 idx, Vec3f *p, f32 *r) {
    f32 m[3][4];
    u8 *o;
    TrackModel *l;
    f32 x;
    f32 y;
    f32 z;

    /* TODO(match-debt): the matrix is written through byte offsets (o->mtx[0]); as struct
     * members GCC moves the gWorld.mirroredTrack load above the last stores. */
    o = (u8 *)gWorld.models[idx];
    if (o == NULL) {
        return 1;
    }
    m[0][0] = m[0][1] = m[0][2] = m[0][3] = m[1][0] = m[1][1] = m[1][2] = m[1][3] = m[2][0] = m[2][1] = m[2][2] = m[2][3] = 0.0f;
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    m[0][3] = p->x * m[0][0] + p->y * m[0][1] + p->z * m[0][2] + m[0][3];
    m[1][3] = p->x * m[1][0] + p->y * m[1][1] + p->z * m[1][2] + m[1][3];
    m[2][3] = p->x * m[2][0] + p->y * m[2][1] + p->z * m[2][2] + m[2][3];
    *(f32 *)(o + 0x160) = m[0][0] * r[0] + m[0][1] * r[3] + m[0][2] * r[6];
    *(f32 *)(o + 0x164) = m[0][0] * r[1] + m[0][1] * r[4] + m[0][2] * r[7];
    *(f32 *)(o + 0x168) = m[0][0] * r[2] + m[0][1] * r[5] + m[0][2] * r[8];
    *(f32 *)(o + 0x16C) = m[0][3];
    *(f32 *)(o + 0x170) = m[1][0] * r[0] + m[1][1] * r[3] + m[1][2] * r[6];
    *(f32 *)(o + 0x174) = m[1][0] * r[1] + m[1][1] * r[4] + m[1][2] * r[7];
    *(f32 *)(o + 0x178) = m[1][0] * r[2] + m[1][1] * r[5] + m[1][2] * r[8];
    *(f32 *)(o + 0x17C) = m[1][3];
    *(f32 *)(o + 0x180) = m[2][0] * r[0] + m[2][1] * r[3] + m[2][2] * r[6];
    *(f32 *)(o + 0x184) = m[2][0] * r[1] + m[2][1] * r[4] + m[2][2] * r[7];
    *(f32 *)(o + 0x188) = m[2][0] * r[2] + m[2][1] * r[5] + m[2][2] * r[8];
    *(f32 *)(o + 0x18C) = m[2][3];
    if (gWorld.mirroredTrack == 1) {
        *(f32 *)(o + 0x160) = -*(f32 *)(o + 0x160);
        *(f32 *)(o + 0x170) = -*(f32 *)(o + 0x170);
        *(f32 *)(o + 0x180) = -*(f32 *)(o + 0x180);
    }
    l = gWorld.models[idx];
    if (l->headlightAlpha != 0) {
        x = l->lightPos.x;
        y = l->lightPos.y;
        z = l->lightPos.z;
        PointLight_SetPos(l->light, 1600.0f,
            *(f32 *)(o + 0x160) * x + *(f32 *)(o + 0x164) * y + *(f32 *)(o + 0x168) * z + *(f32 *)(o + 0x16C),
            *(f32 *)(o + 0x170) * x + *(f32 *)(o + 0x174) * y + *(f32 *)(o + 0x178) * z + *(f32 *)(o + 0x17C),
            *(f32 *)(o + 0x180) * x + *(f32 *)(o + 0x184) * y + *(f32 *)(o + 0x188) * z + *(f32 *)(o + 0x18C));
    }
}

/* Sets wheel contact state and updates wheel part rotation. Declared inline: GCC 2.7.2 keeps the RTL of
   inline functions, which changes the register allocation of the parameters (it also matches at -O3). */
inline void Model_SetWheel(u8 slot, u8 w, f32 rx, f32 ry, f32 rz, s32 unused, u8 surface, u8 contact, Vec3f *pos, Vec3f *n) {
    Model_SetWheelContact(slot, w, contact, pos, n, surface);
    Model_SetPartRotation(slot, w, rx, ry, rz);
}

/* Wheel w of model slot touched (contact 1) or left the ground; keeps the contact points and counters
 * used by the skid and dust effects. */
void Model_SetWheelContact(u8 slot, u8 w, u8 contact, Vec3f *pos, Vec3f *n, u8 surface) {
    if (gWorld.dt == 0) {
        contact = 0;
    }
    gWorld.wheelSurface[slot][w] = surface;
    if (contact != 1) {
        gWorld.wheelState[slot][w] = 0;
        if (gWorld.wheelFrames[slot][w] != 0) {
            gWorld.wheelFrames[slot][w]--;
        }
    } else {
        if (gWorld.wheelFrames[slot][w] != 80) {
            gWorld.wheelFrames[slot][w]++;
        }
        if (gWorld.wheelState[slot][w] == 0) {
            gWorld.wheelContact[slot][w].pos = *pos;
            gWorld.wheelContact[slot][w].n = *n;
            gWorld.wheelTouchPos[slot][w] = *pos;
            gWorld.wheelState[slot][w] = 1;
        } else {
            gWorld.wheelContact[slot][w].lastPos = *pos;
            gWorld.wheelContact[slot][w].lastN = *n;
            gWorld.wheelState[slot][w] = 2;
        }
        gWorld.anyWheelContact = 1;
    }
}

void Model_UpdateWheelEffects(void) {
    u32 j;
    u32 i;
    Vec3f pos;
    s32 c0;
    s32 c1;
    s32 c2;
    s32 b;
    s32 surf;

    if (gWorld.anyWheelContact == 1) {
        for (i = 0; i < 6; i++) {
            if (gWorld.models[i] != NULL) {
                for (j = 0; j < gWorld.models[i]->nParts; j++) {
                    if (gWorld.wheelState[i][j] == 2) {
                        b = gWorld.wheelFrames[i][j];
                        if ((rand() & 0x7F) < 0x6E) {
                            c0 = gSurfaceDustColors[gWorld.wheelSurface[i][j]][0];
                            c1 = gSurfaceDustColors[gWorld.wheelSurface[i][j]][1];
                            c2 = gSurfaceDustColors[gWorld.wheelSurface[i][j]][2];
                            pos = gWorld.wheelContact[i][j].lastPos;
                            {
                                TrackModel *m = gWorld.models[i];
                                pos.x += m->mtx[0][2][0] * 20.0f;
                                pos.y += m->mtx[0][2][1] * 20.0f;
                                pos.z += m->mtx[0][2][2] * 20.0f;
                            }
                            surf = gWorld.wheelSurface[i][j];
                            if (surf == 11 || surf == 12) {
                                Particle_SpawnJitteredVel(pos, gWaterSplashVel);
                            } else {
                                Particle_SpawnColored(pos, b, 1, c0, c1, c2);
                            }
                            if ((rand() & 0x7F) < 0x3C) {
                                if (surf == 11 || surf == 12) {
                                    Particle_SpawnJitteredVel(pos, gWaterSplashVel);
                                } else {
                                    Particle_SpawnColored(pos, b, 1, c0, c1, c2);
                                }
                            }
                        }
                        if (gWorld.wheelState[i][j] == 2) {
                            SkidMark_AddQuad(
                                gWorld.wheelContact[i][j].pos,
                                gWorld.wheelContact[i][j].n,
                                gWorld.wheelContact[i][j].lastPos,
                                gWorld.wheelContact[i][j].lastN,
                                gWorld.wheelTouchPos[i][j],
                                gWorld.wheelFrames[i][j],
                                gWorld.wheelSurface[i][j]
                            );
                            gWorld.wheelContact[i][j].pos = gWorld.wheelContact[i][j].lastPos;
                            gWorld.wheelContact[i][j].n = gWorld.wheelContact[i][j].lastN;
                            gWorld.wheelState[i][j] = 1;
                        }
                    }
                }
            }
        }
    }
}

void Model_RotateAllParts(u8 i, f32 v) {
    u32 j;

    for (j = 0; j < gWorld.models[i]->nParts; j++) {
        Model_SetPartRotation(i, j, 0.0f, 0.0f, v);
    }
}

static inline void Mtx34_Translate_(f32 m[3][4], f32 x, f32 y, f32 z) {
    m[0][3] += m[0][0] * x + m[0][1] * y + m[0][2] * z;
    m[1][3] += m[1][0] * x + m[1][1] * y + m[1][2] * z;
    m[2][3] += m[2][0] * x + m[2][1] * y + m[2][2] * z;
}

static inline void Mtx34_RotateZ_(f32 m[3][4], f32 ang) {
    f32 c = cosf(ang);
    f32 s = sinf(ang);
    f32 a, b;

    a = m[0][0] * c + m[0][1] * s; b = m[0][1] * c - m[0][0] * s; m[0][0] = a; m[0][1] = b;
    a = m[1][0] * c + m[1][1] * s; b = m[1][1] * c - m[1][0] * s; m[1][0] = a; m[1][1] = b;
    a = m[2][0] * c + m[2][1] * s; b = m[2][1] * c - m[2][0] * s; m[2][0] = a; m[2][1] = b;
}

static inline void Mtx34_RotateX_(f32 m[3][4], f32 ang) {
    f32 c = cosf(ang);
    f32 s = sinf(ang);
    f32 a, b;

    a = m[0][1] * c + m[0][2] * s; b = m[0][2] * c - m[0][1] * s; m[0][1] = a; m[0][2] = b;
    a = m[1][1] * c + m[1][2] * s; b = m[1][2] * c - m[1][1] * s; m[1][1] = a; m[1][2] = b;
    a = m[2][1] * c + m[2][2] * s; b = m[2][2] * c - m[2][1] * s; m[2][1] = a; m[2][2] = b;
}

void Model_SetPartRotation(u8 slot, u8 part, f32 rx, f32 ry, f32 rz) {
    f32 m[3][4];
    Vec3f piv;
    TrackModel *mdl;
    WorldNode *node;
    s32 i;

    if (gWorld.wrecked[slot] == 1) {
        return;
    }
    mdl = gWorld.models[slot];
    if (mdl == NULL || part >= mdl->nParts) {
        return;
    }
    piv = mdl->partPos[part];
    m[0][0] = m[0][1] = m[0][2] = m[0][3] =
    m[1][0] = m[1][1] = m[1][2] = m[1][3] =
    m[2][0] = m[2][1] = m[2][2] = m[2][3] = 0.0f;
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    Mtx34_Translate_(m, piv.x, piv.y, piv.z);
    Mtx34_Translate_(m, 0.0f, 0.0f, ry);
    Mtx34_RotateZ_(m, -rx);
    Mtx34_RotateX_(m, -rz);
    Mtx34_Translate_(m, -piv.x, -piv.y, -piv.z);

    node = mdl->nodes->child;
    if (node == NULL) {
        return;
    }
    for (i = 0; i < part; i++) {
        node = node->next;
        if (node == NULL) {
            return;
        }
    }

    mdl->mtx[part + 1][0][0] = m[0][0];
    mdl->mtx[part + 1][0][1] = m[0][1];
    mdl->mtx[part + 1][0][2] = m[0][2];
    mdl->mtx[part + 1][0][3] = m[0][3];
    mdl->mtx[part + 1][1][0] = m[1][0];
    mdl->mtx[part + 1][1][1] = m[1][1];
    mdl->mtx[part + 1][1][2] = m[1][2];
    mdl->mtx[part + 1][1][3] = m[1][3];
    mdl->mtx[part + 1][2][0] = m[2][0];
    mdl->mtx[part + 1][2][1] = m[2][1];
    mdl->mtx[part + 1][2][2] = m[2][2];
    mdl->mtx[part + 1][2][3] = m[2][3];

    if (gWorld.bigWheels == 1) {
        mdl->mtx[part + 1][0][0] *= gWorld.bigWheelsScale;
        mdl->mtx[part + 1][0][1] *= gWorld.bigWheelsScale;
        mdl->mtx[part + 1][0][2] *= gWorld.bigWheelsScale;
        mdl->mtx[part + 1][1][0] *= gWorld.bigWheelsScale;
        mdl->mtx[part + 1][1][1] *= gWorld.bigWheelsScale;
        mdl->mtx[part + 1][1][2] *= gWorld.bigWheelsScale;
        mdl->mtx[part + 1][2][0] *= gWorld.bigWheelsScale;
        mdl->mtx[part + 1][2][1] *= gWorld.bigWheelsScale;
        mdl->mtx[part + 1][2][2] *= gWorld.bigWheelsScale;
    }
}

void Model_SetShadowPlane(u8 i, u8 val, Vec4f *src) {
    gWorld.models[i]->shadowOn = val;
    gWorld.models[i]->shadowPlane = *src;
}

void Model_SetEngineShake(u8 i, f32 v) {
    gWorld.models[i]->exhaustTarget = v * 240.0f;
}

inline void Model_SetLightIntensity(u8 i, f32 v, u8 flag) {
    if (v == 0.0f) {
        v = 0.2f;
    }
    gWorld.lightTgt[i] = v * 100.0f;
    if (!flag) {
        gWorld.lightCur[i] = v * 100.0f;
    }
}

void Model_ApplyFlags(u8 id, u32 flags) {
    Model_SetHeadlights(id, (flags >> 1) & 1, ((flags >> 3) ^ 1) & 1);
    Model_SetLightIntensity(id, !(flags & 1) ? 1.0f : 0.0f, ((flags >> 3) ^ 1) & 1);
    Model_SwapPalette(id, (flags >> 2) & 1);
}

void Model_SetHeadlights(u8 idx, u8 on, u8 fade) {
    TrackModel *o = gWorld.models[idx];
    f32 c;

    c = 0.0f;
    /* TODO(match-debt): the do/while(0) block and the duplicated Disable branch below only
       change register allocation (`on` must not stay in a1); no natural form found yet. */
    do {
        if (on == 1) {
            c = 0.5f;
        }
    } while (0);

    o->headlightTarget = c * 255.0f;
    if (fade == 0) {
        o->headlightAlpha = o->headlightTarget;
        if (c != 0.0f) {
            PointLight_SetColor(o->light, c * o->lightR, c * o->lightG, c * o->lightB);
            PointLight_Enable(o->light);
        } else if (on || fade) {
            PointLight_Disable(o->light);
        } else {
            PointLight_Disable(o->light);
        }
    }
}

s32 CarInfo_Load(char *name, CarPhysicsData *a, CarWheelData *b) {
    return CarInfo_LoadEx(0, name, a, b) & 0xFF;
}

s32 CarInfo_LoadEx(s32 unused, char *name, CarPhysicsData *a, CarWheelData *b) {
    char path[32];
    u8 *buf;

    strcpy(path, name);
    strcat(path, sCwhExt);
    buf = Memory_Alloc(File_GetSize(path));
    File_Load(path, buf);
    *a = *(CarPhysicsData *)(buf + 4);
    *b = *(CarWheelData *)(buf + 0x118);
    Memory_Free(buf);
    return 1;
}

/* Unless mode is 2, passes the model matrix moved 96 units along its local Y axis to Explosion_Spawn. */
void Model_Wreck(u8 slot, u8 mode, UnusedPair unused) {
    Mtx34f m;

    gWorld.wrecked[slot] = 1;
    gWorld.models[slot]->nodes[1].flags &= ~0x40;
    if (mode != 2) {
        m.m[0][0] = gWorld.models[slot]->mtx[0][0][0];
        m.m[0][1] = gWorld.models[slot]->mtx[0][0][1];
        m.m[0][2] = gWorld.models[slot]->mtx[0][0][2];
        m.m[0][3] = gWorld.models[slot]->mtx[0][0][3];
        m.m[1][0] = gWorld.models[slot]->mtx[0][1][0];
        m.m[1][1] = gWorld.models[slot]->mtx[0][1][1];
        m.m[1][2] = gWorld.models[slot]->mtx[0][1][2];
        m.m[1][3] = gWorld.models[slot]->mtx[0][1][3];
        m.m[2][0] = gWorld.models[slot]->mtx[0][2][0];
        m.m[2][1] = gWorld.models[slot]->mtx[0][2][1];
        m.m[2][2] = gWorld.models[slot]->mtx[0][2][2];
        m.m[2][3] = gWorld.models[slot]->mtx[0][2][3];
        m.m[0][3] += m.m[0][0] * 0.0f + m.m[0][1] * 96.0f + m.m[0][2] * 0.0f;
        m.m[1][3] += m.m[1][0] * 0.0f + m.m[1][1] * 96.0f + m.m[1][2] * 0.0f;
        m.m[2][3] += m.m[2][0] * 0.0f + m.m[2][1] * 96.0f + m.m[2][2] * 0.0f;
        Explosion_Spawn(&m, 1.0f, 1);
    }
    gWorld.models[slot]->boostAlpha = 0;
}

void Model_Repair(u8 slot) {
    u32 i;

    gWorld.wrecked[slot] = 0;
    for (i = 0; i < gWorld.models[slot]->nParts; i++) {
        Model_SetPartRotation(slot, i, 0.0f, 0.0f, 0.0f);
    }
    gWorld.models[slot]->nodes[1].flags |= 0x40;
}

/* Sets part's matrix from rotation rot and position pos; scaled by bigWheelsScale when bigWheels is
 * set. Only for a wrecked model, whose parts are then drawn separately (flag 0x40). */
void Model_SetPartTransform(u8 slot, u8 part, Vec3f pos, f32 (*rot)[3]) {
    f32 m[3][4];
    TrackModel *mdl;

    if (gWorld.wrecked[slot]) {
        mdl = gWorld.models[slot];
        mdl->nodes[1].flags |= 0x40;
        if (mdl != NULL && part < mdl->nParts) {
            m[0][0] = rot[0][0];
            m[0][1] = rot[0][1];
            m[0][2] = rot[0][2];
            m[0][3] = pos.x;
            m[1][0] = rot[1][0];
            m[1][1] = rot[1][1];
            m[1][2] = rot[1][2];
            m[1][3] = pos.y;
            m[2][0] = rot[2][0];
            m[2][1] = rot[2][1];
            m[2][2] = rot[2][2];
            m[2][3] = pos.z;
            mdl->mtx[part + 1][0][0] = m[0][0];
            mdl->mtx[part + 1][0][1] = m[0][1];
            mdl->mtx[part + 1][0][2] = m[0][2];
            mdl->mtx[part + 1][0][3] = m[0][3];
            mdl->mtx[part + 1][1][0] = m[1][0];
            mdl->mtx[part + 1][1][1] = m[1][1];
            mdl->mtx[part + 1][1][2] = m[1][2];
            mdl->mtx[part + 1][1][3] = m[1][3];
            mdl->mtx[part + 1][2][0] = m[2][0];
            mdl->mtx[part + 1][2][1] = m[2][1];
            mdl->mtx[part + 1][2][2] = m[2][2];
            mdl->mtx[part + 1][2][3] = m[2][3];
            if (gWorld.bigWheels == 1) {
                mdl->mtx[part + 1][0][0] *= gWorld.bigWheelsScale;
                mdl->mtx[part + 1][0][1] *= gWorld.bigWheelsScale;
                mdl->mtx[part + 1][0][2] *= gWorld.bigWheelsScale;
                mdl->mtx[part + 1][1][0] *= gWorld.bigWheelsScale;
                mdl->mtx[part + 1][1][1] *= gWorld.bigWheelsScale;
                mdl->mtx[part + 1][1][2] *= gWorld.bigWheelsScale;
                mdl->mtx[part + 1][2][0] *= gWorld.bigWheelsScale;
                mdl->mtx[part + 1][2][1] *= gWorld.bigWheelsScale;
                mdl->mtx[part + 1][2][2] *= gWorld.bigWheelsScale;
            }
        }
    }
}

u16 Track_GetLinkCount(void) {
    return gWorld.trackWorld->nLinks;
}

void Track_GetLink(s32 i, f32 *pos, f32 *rot, f32 *size, s32 *weight, s32 *flags, s32 *sfxBank, s32 *sfxVol) {
    WorldLink *n = &gWorld.trackWorld->links[i];
    f32 (*m)[4] = gWorld.trackWorld->nodes[n->nodeIdx].m;

    rot[0] = m[0][0];
    rot[1] = m[0][1];
    rot[2] = m[0][2];
    rot[3] = m[1][0];
    rot[4] = m[1][1];
    rot[5] = m[1][2];
    rot[6] = m[2][0];
    rot[7] = m[2][1];
    rot[8] = m[2][2];
    pos[0] = m[0][3];
    pos[1] = m[1][3];
    pos[2] = m[2][3];
    size[0] = n->sizeX;
    size[1] = n->sizeY;
    size[2] = n->sizeZ;
    *weight = n->weight;
    *flags = n->flags;
    *sfxBank = n->sfxBank;
    *sfxVol = n->sfxVol;
}

void Track_SetLinkTransform(s32 idx, Vec3f pos, f32 *m) {
    f32 (*q)[4] = gWorld.trackWorld->nodes[gWorld.trackWorld->links[idx].nodeIdx].m;

    q[0][0] = m[0];
    q[0][1] = m[1];
    q[0][2] = m[2];
    q[1][0] = m[3];
    q[1][1] = m[4];
    q[1][2] = m[5];
    q[2][0] = m[6];
    q[2][1] = m[7];
    q[2][2] = m[8];
    q[0][3] = pos.x;
    q[1][3] = pos.y;
    q[2][3] = pos.z;
}

void Fx_BurstAt(WorldNode *o, Vec3f v) {
    Vec3f d;
    Vec3f p;
    u32 s;
    f32 len;
    u32 i, n;

    if (o == NULL) {
        return;
    }
    s = o->radius / 2.5f;
    v.x /= 14.0f;
    v.y /= 14.0f;
    v.z /= 14.0f;
    len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    n = (rand() & 7) + 12;
    for (i = 0; i < n; i++) {
        p.x = o->m[0][3];
        p.y = o->m[1][3];
        p.z = o->m[2][3];
        p.x += (f32)((rand() & 0x7F) - 64) / 128.0f * (f32)s;
        p.y += (f32)((rand() & 0x7F) - 64) / 128.0f * (f32)s;
        p.z += (f32)((rand() & 0x7F) - 64) / 128.0f * (f32)s;
        d.x = v.x + ((f32)(rand() & 0x7F) - 64.0f) / 64.0f * len;
        d.y = v.y + ((f32)(rand() & 0x7F) - 64.0f) / 64.0f * len;
        d.z = v.z + ((f32)(rand() & 0x7F) - 64.0f) / 64.0f * len;
        Particle_SpawnJitteredVel(p, d);
    }
    n = (rand() & 7) + 12;
    v.x /= 3.0f;
    v.y /= 3.0f;
    v.z /= 3.0f;
    for (i = 0; i < n; i++) {
        p.x = o->m[0][3];
        p.y = o->m[1][3];
        p.z = o->m[2][3];
        p.x += (f32)((rand() & 0x7F) - 64) / 128.0f * (f32)s;
        p.y += (f32)((rand() & 0x7F) - 64) / 128.0f * (f32)s;
        p.z += (f32)((rand() & 0x7F) - 64) / 128.0f * (f32)s;
        d.x = v.x + ((f32)(rand() & 0x7F) - 64.0f) / 127.0f * len;
        d.y = v.y + ((f32)(rand() & 0x7F) - 64.0f) / 127.0f * len;
        d.z = v.z + ((f32)(rand() & 0x7F) - 64.0f) / 127.0f * len;
        Particle_SpawnWithVel(p, d);
    }
}

void Fx_ShatterMesh(WorldNode *o, Vec3f vel, Texture *tex) {
    Vec3f v;
    Vec3f p;
    s32 idx[16];
    WorldMesh *m;
    u32 n;
    u32 sz;
    u32 i;
    f32 sp;

    if (o == NULL) {
        return;
    }
    m = o->mesh;
    if (m != NULL) {
        n = m->nSub >> 1;
        if (n > 16) {
            n = 16;
        }
        if (n < 6) {
            n = 6;
        }
    } else {
        n = (rand() & 7) + 7;
    }
    Mesh_GetMaterialList(m, tex, idx, 16);
    sz = o->radius / 2.5f;
    vel.x /= 14.0f;
    vel.y /= 14.0f;
    vel.z /= 14.0f;
    sp = sqrtf(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z);
    for (i = 0; i < n; i++) {
        p.x = o->m[0][3];
        p.y = o->m[1][3];
        p.z = o->m[2][3];
        p.x += ((rand() & 0x7F) - 64) / 128.0f * sz;
        p.y += ((rand() & 0x7F) - 64) / 128.0f * sz;
        p.z += ((rand() & 0x7F) - 64) / 128.0f * sz;
        v.x = vel.x + ((rand() & 0x7F) - 64.0f) / 127.0f * sp;
        v.y = vel.y + ((rand() & 0x7F) - 64.0f) / 127.0f * sp;
        v.z = vel.z + ((rand() & 0x7F) - 64.0f) / 127.0f * sp;
        Particle_SpawnBurst(p, sz, &tex[idx[rand() & 0xF]], v);
    }
}

/* Hides a breakable track object and plays its effects at pos (link flag 0x20: burst instead of
 * explosion and shatter). */
void Track_SmashObject(s32 i, Vec3f pos) {
    WorldNode *node = &gWorld.trackWorld->nodes[gWorld.trackWorld->links[i].nodeIdx];

    SceneNode_Hide(node);
    if (((node->flags >> 13) & 1) & !(((u32)gWorld.trackWorld->links[i].flags >> 5) & 1)) {
        Explosion_Spawn((Mtx34f *)node, node->radius / 900.0f, 0);
    }
    if (gWorld.trackWorld->links[i].flags & 0x20) {
        Fx_BurstAt(node, pos);
    }
    if ((node->flags & 0x3000) != 0 & !(((u32)gWorld.trackWorld->links[i].flags >> 5) & 1)) {
        Fx_ShatterMesh(node, pos, gWorld.trackWorld->tex);
    }
}

void Fx_SpawnSpark(Vec3f pos, Vec3f vel) {
    Particle pt;

    pt.pos = pos;
    pt.vel = vel;
    pt.vel.x /= -15.0f;
    pt.vel.y /= -15.0f;
    pt.vel.z = pt.vel.z / -15.0f + 1.0f;
    pt.flags = 0x20;
    pt.life = 1000;
    pt.kind = 4;
    pt.alpha = 0x8C00;
    pt.q.y = 0.0f;
    pt.q.z = 0.0f;
    pt.q.w = 0.0f;
    pt.alphaVel = -0x200;
    pt.gravity = -3.0f;
    pt.q.x = 4.0f;
    pt.b = (rand() & 0xF) - 0x65;
    pt.g = (rand() & 0xF) - 0x65;
    pt.r = (rand() & 0xF) - 0x65;
    pt.radius = 100.0f;
    ParticlePool_Push(&gParticlesSparks, &pt);
}

void Fx_SpawnPaintChips(Contact *h, f32 speed, Vec3f pos, Vec3f vel) {
    Particle pt;
    TrackModel *o;
    f32 r;

    if (h == NULL || h->o == NULL || h->o->kind != 3) {
        return;
    }
    o = gWorld.models[((Car *)h->o->owner)->id];
    if (o == NULL) {
        return;
    }
    if (speed < 200.0f) {
        return;
    }
    pt.pos = pos;
    pt.vel = vel;
    pt.vel.x /= 15.0f;
    pt.vel.y /= 15.0f;
    pt.vel.z /= 15.0f;
    pt.vel.x += rand() & 3;
    pt.vel.y += rand() & 3;
    pt.vel.z += (rand() & 3) + 20;
    pt.flags = 0x41;
    pt.q.y = 0.0f;
    pt.gravity = -2.0f;
    pt.q.x = 20.0f;
    pt.q.z = rand();
    pt.q.w = ((rand() & 0xFF) - 128.0f) / 1000.0f;
    pt.life = 1000;
    pt.kind = 0;
    pt.alpha = 0xFF00;
    pt.alphaVel = 0;
    r = (rand() % 21) / 100.0;
    pt.b = (u8)((0.8 - r) * o->color[2]) >> gScreen.colorShift;
    pt.g = (u8)((0.8 - r) * o->color[1]) >> gScreen.colorShift;
    pt.r = (u8)((0.8 - r) * o->color[0]) >> gScreen.colorShift;
    if (gWorld.wrecked[((Car *)h->o->owner)->id] == 1) {
        pt.r >>= 4;
        pt.b >>= 4;
        pt.g >>= 4;
    }
    if (gWorld.lightTgt[((Car *)h->o->owner)->id] != 100) {
        pt.b >>= 2;
        pt.g >>= 2;
        pt.r >>= 2;
    }
    pt.radius = 100.0f;
    ParticlePool_Push(&gParticlesSparks, &pt);
}

extern inline void Fx_SpawnSparkInline(Vec3f pos, Vec3f vel) {
    f32 pad[2];
    Particle pt;

    pt.pos = pos;
    pt.vel = vel;
    pt.vel.x /= -15.0f;
    pt.vel.y /= -15.0f;
    pt.vel.z = pt.vel.z / -15.0f + 1.0f;
    pt.flags = 0x20;
    pt.life = 1000;
    pt.kind = 4;
    pt.alpha = 0x8C00;
    pt.q.y = 0.0f;
    pt.q.z = 0.0f;
    pt.q.w = 0.0f;
    pt.alphaVel = -0x200;
    pt.gravity = -3.0f;
    pt.q.x = 4.0f;
    pt.b = (rand() & 0xF) - 0x65;
    pt.g = (rand() & 0xF) - 0x65;
    pt.r = (rand() & 0xF) - 0x65;
    pt.radius = 100.0f;
    ParticlePool_Push(&gParticlesSparks, &pt);
}

void Fx_CarScrape(Contact *h, f32 speed) {
    Vec3f t;
    Vec3f v;
    Vec3f ax;
    Vec3f ay;
    Vec3f az;
    Vec3f q;
    Vec3f p;
    RigidBody *b;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 d;
    f32 k;

    if (h->surface == 1) {
        return;
    }
    b = h->o->body;
    v = b->vel;
    if (v.x * v.x + v.y * v.y + v.z * v.z > 100.0f) {
        d = v.x * h->n.x + v.y * h->n.y + v.z * h->n.z;
        t.x = h->n.x * d;
        t.y = h->n.y * d;
        t.z = h->n.z * d;
        v.x = v.x - t.x;
        v.y = v.y - t.y;
        v.z = v.z - t.z;
        t.x = h->n.x * 10.0f;
        t.y = h->n.y * 10.0f;
        t.z = h->n.z * 60.0f;
        v.x = v.x + t.x;
        v.y = v.y + t.y;
        v.z = v.z + t.z;
        ax.x = b->r.m[0][0];
        ax.y = b->r.m[1][0];
        ax.z = b->r.m[2][0];
        ay.x = b->r.m[0][1];
        ay.y = b->r.m[1][1];
        ay.z = b->r.m[2][1];
        az.x = b->r.m[0][2];
        az.y = b->r.m[1][2];
        az.z = b->r.m[2][2];
        dx = ax.x * h->n.x + ax.y * h->n.y + ax.z * h->n.z;
        dy = ay.x * h->n.x + ay.y * h->n.y + ay.z * h->n.z;
        dz = az.x * h->n.x + az.y * h->n.y + az.z * h->n.z;
        if ((dx < 0.0f ? -dx : dx) > 0.9f) {
            if (dx > 0.0f) {
                t.x = -h->o->half.x;
                t.y = 0.0f;
                t.z = 0.0f;
            } else {
                t.x = h->o->half.x;
                t.y = 0.0f;
                t.z = 0.0f;
            }
            k = svcRandRange(2000) * 0.001f + -1.0f;
            t.y += k * h->o->half.y;
            k = svcRandRange(2000) * 0.001f + -1.0f;
            t.z += k * h->o->half.z;
            p.x = b->r.m[0][0] * t.x + b->r.m[0][1] * t.y + b->r.m[0][2] * t.z;
            p.y = b->r.m[1][0] * t.x + b->r.m[1][1] * t.y + b->r.m[1][2] * t.z;
            p.z = b->r.m[2][0] * t.x + b->r.m[2][1] * t.y + b->r.m[2][2] * t.z;
            q = p;
            q.x += b->pos.x;
            q.y += b->pos.y;
            q.z += b->pos.z;
        } else if ((dy < 0.0f ? -dy : dy) > 0.9f) {
            if (dy > 0.0f) {
                t.x = 0.0f;
                t.y = -h->o->half.y;
                t.z = 0.0f;
            } else {
                t.x = 0.0f;
                t.y = h->o->half.y;
                t.z = 0.0f;
            }
            k = svcRandRange(2000) * 0.001f + -1.0f;
            t.x += k * h->o->half.x;
            k = svcRandRange(2000) * 0.001f + -1.0f;
            t.z += k * h->o->half.z;
            p.x = b->r.m[0][0] * t.x + b->r.m[0][1] * t.y + b->r.m[0][2] * t.z;
            p.y = b->r.m[1][0] * t.x + b->r.m[1][1] * t.y + b->r.m[1][2] * t.z;
            p.z = b->r.m[2][0] * t.x + b->r.m[2][1] * t.y + b->r.m[2][2] * t.z;
            q = p;
            q.x += b->pos.x;
            q.y += b->pos.y;
            q.z += b->pos.z;
        } else if ((dz < 0.0f ? -dz : dz) > 0.9f) {
            if (dz > 0.0f) {
                t.x = 0.0f;
                t.y = 0.0f;
                t.z = -h->o->half.z;
            } else {
                t.x = 0.0f;
                t.y = 0.0f;
                t.z = h->o->half.z;
            }
            k = svcRandRange(2000) * 0.001f + -1.0f;
            t.x += k * h->o->half.x;
            k = svcRandRange(2000) * 0.001f + -1.0f;
            t.y += k * h->o->half.y;
            p.x = b->r.m[0][0] * t.x + b->r.m[0][1] * t.y + b->r.m[0][2] * t.z;
            p.y = b->r.m[1][0] * t.x + b->r.m[1][1] * t.y + b->r.m[1][2] * t.z;
            p.z = b->r.m[2][0] * t.x + b->r.m[2][1] * t.y + b->r.m[2][2] * t.z;
            q = p;
            q.x += b->pos.x;
            q.y += b->pos.y;
            q.z += b->pos.z;
        } else {
            q = h->p;
        }
        Fx_SpawnSparkInline(q, v);
        Fx_SpawnPaintChips(h, speed, q, v);
    }
}

u16 Track_GetPathCount(void) {
    return gWorld.trackWorld->nPaths;
}

void Track_GetPath(s32 i, s32 *duration, s32 *keyCount, s32 *flags, s32 *id) {
    WorldPath *e = &gWorld.trackWorld->paths[i];

    *duration = e->duration;
    *keyCount = e->keyCount;
    *flags = e->flags;
    *id = e->id;
}

void Track_GetPathKey(s32 a, s32 b, Vec3f *v, Quat *q) {
    *v = gWorld.trackWorld->paths[a].keys[b].pos;
    *q = gWorld.trackWorld->paths[a].keys[b].rot;
}

void Track_SetPathTransform(s32 i, Vec3f *t, f32 *m) {
    f32 (*d)[4] = gWorld.trackWorld->nodes[gWorld.trackWorld->paths[i].nodeIdx].m;

    d[0][0] = m[0];
    d[0][1] = m[1];
    d[0][2] = m[2];
    d[0][3] = t->x;
    d[1][0] = m[3];
    d[1][1] = m[4];
    d[1][2] = m[5];
    d[1][3] = t->y;
    d[2][0] = m[6];
    d[2][1] = m[7];
    d[2][2] = m[8];
    d[2][3] = t->z;
}

u8 Track_GetCameraCount(void) {
    return gWorld.trackWorld->nCams;
}

void Track_GetCamera(u8 i, Vec3i *pos, f32 *rot, s32 *flags, f32 *fov) {
    WorldCam *c = &gWorld.trackWorld->cams[i];

    *pos = c->pos;
    *flags = c->flags;
    *fov = c->fov;
    rot[0] = c->rot[0];
    rot[1] = c->rot[1];
    rot[2] = c->rot[2];
    rot[3] = c->rot[3];
    rot[4] = c->rot[4];
    rot[5] = c->rot[5];
    rot[6] = c->rot[6];
    rot[7] = c->rot[7];
    rot[8] = c->rot[8];
}

s32 Track_LoadDup(char *name, void *dst) {
    char buf[64];

    strcpy(buf, name);
    strcat(buf, sDupExt);
    File_Load(buf, dst);
    return 1;
}

u16 Track_GetEntityCount(void) {
    return gWorld.trackWorld->nEnts;
}

void Track_GetEntity(s32 i, Vec3f *v, f32 *s, char *name) {
    *v = gWorld.trackWorld->ents[i].pos;
    *s = gWorld.trackWorld->ents[i].size;
    strcpy(name, gWorld.trackWorld->ents[i].name);
}

void Track_SetEntityVisible(s32 i, s8 on) {
    WorldNode *node = &gWorld.trackWorld->nodes[gWorld.trackWorld->ents[i].nodeIdx];

    if (!(on & 0xFF)) {
        SceneNode_Hide(node);
        return;
    }
    SceneNode_Show(node);
}
