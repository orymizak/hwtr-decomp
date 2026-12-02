#include "common.h"
#include "ultra64.h"
#include "gfx.h"
#include "math.h"
#include "include_asm.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ void *dl;
} SceneSubMesh; /* size = 0x14 */

typedef struct {
    /* 0x00 */ u8 pad00[6];
    /* 0x06 */ u16 nVtx;
    /* 0x08 */ u8 alpha;
    /* 0x09 */ u8 targetAlpha;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ u32 lastFrame;
    /* 0x10 */ s32 nTris;
    /* 0x14 */ SceneSubMesh *sub;
    /* 0x18 */ u8 pad18[0x18];
    /* 0x30 */ Gfx *dl;
} SceneMesh; /* size = 0x34 */

typedef struct {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ u8 r;
    /* 0x0D */ u8 g;
    /* 0x0E */ u8 b;
    /* 0x0F */ u8 on;
} LitVtx; /* size = 0x10 */

typedef struct SceneNode {
    /* 0x00 */ f32 m[3][4];
    /* 0x30 */ s32 flags;
    /* 0x34 */ s32 frameId;
    /* 0x38 */ f32 rad;
    /* 0x3C */ SceneMesh *mesh;
    /* 0x40 */ Vtx *vtx;
    /* 0x44 */ LitVtx *litVtx;
    /* 0x48 */ void *ent;
    /* 0x4C */ struct SceneNode *next;
    /* 0x50 */ struct SceneNode *child;
} SceneNode; /* size = 0x54 */

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ s32 data;
} WorldEnt; /* size = 0x14 */

typedef struct {
    /* 0x00 */ u16 pal;
    /* 0x02 */ u8 first;
    /* 0x03 */ u8 last;
    /* 0x04 */ s16 speed;
    /* 0x06 */ u16 time;
} PalAnim; /* size = 0x08 */

typedef struct {
    /* 0x00 */ u8 pad00[8];
    /* 0x08 */ u16 col[1];
} PalData;

typedef struct {
    /* 0x00 */ u16 nNodes;
    /* 0x02 */ u16 nMeshes;
    /* 0x04 */ u16 nTex;
    /* 0x06 */ u8 pad06[6];
    /* 0x0C */ u16 nEnts;
    /* 0x0E */ u8 pad0E[4];
    /* 0x12 */ u16 nPalAnims;
    /* 0x14 */ u8 pad14[0x18];
    /* 0x2C */ SceneNode *nodes;
    /* 0x30 */ SceneMesh *meshes;
    /* 0x34 */ Texture *tex;
    /* 0x38 */ s32 p38;
    /* 0x3C */ s32 p3C;
    /* 0x40 */ s32 p40;
    /* 0x44 */ WorldEnt *ents;
    /* 0x48 */ s32 p48;
    /* 0x4C */ s32 p4C;
    /* 0x50 */ PalAnim *palAnims;
} WorldData;

typedef struct {
    /* 0x00 */ Gfx *end;
    /* 0x04 */ Gfx *start;
    /* 0x08 */ Gfx *vtxCmd;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ Gfx dl[1];
} ModelEffectDL;

typedef struct {
    /* 0x00 */ s32 n;
    /* 0x04 */ Gfx *dl;
    /* 0x08 */ Gfx *cur;
} ModelPartDL;

typedef struct {
    /* 0x000 */ u16 nNodes;
    /* 0x002 */ u16 nMeshes;
    /* 0x004 */ u16 nTex;
    /* 0x006 */ u16 pad006;
    /* 0x008 */ u16 nLods;
    /* 0x00A */ u8 pad00A[0x0A];
    /* 0x014 */ f32 shadowMinX;
    /* 0x018 */ f32 shadowMinY;
    /* 0x01C */ f32 shadowZ;
    /* 0x020 */ f32 shadowMaxX;
    /* 0x024 */ f32 shadowMaxY;
    /* 0x028 */ u8 pad028[4];
    /* 0x02C */ SceneNode *nodes;
    /* 0x030 */ SceneMesh *meshes;
    /* 0x034 */ Texture *tex;
    /* 0x038 */ u8 pad038[0x10];
    /* 0x048 */ Vec3f partPos[6];
    /* 0x090 */ Vec3f partDim[6];
    /* 0x0D8 */ u8 pad0D8[0x24];
    /* 0x0FC */ u8 partIdx;
    /* 0x0FD */ u8 curLod;
    /* 0x0FE */ s8 light;
    /* 0x0FF */ u8 nHeadlights;
    /* 0x100 */ u8 headlightAlpha;
    /* 0x101 */ u8 pad101[4];
    /* 0x105 */ u8 boostAlpha;
    /* 0x106 */ u8 pad106[2];
    /* 0x108 */ Vtx *boostVtx;
    /* 0x10C */ u8 nExhausts;
    /* 0x10D */ u8 exhaustScale;
    /* 0x10E */ u8 pad10E[2];
    /* 0x110 */ Vtx *headlightVtx;
    /* 0x114 */ Vtx *exhaustVtx;
    /* 0x118 */ Vtx *shadowQuad;
    /* 0x11C */ u8 pad11C[0xC];
    /* 0x128 */ Vec3f *exhaustPosVel;
    /* 0x12C */ ModelPartDL *headlightDLs;
    /* 0x130 */ ModelPartDL *exhaustDLs;
    /* 0x134 */ ModelEffectDL *shadow;
    /* 0x138 */ ModelEffectDL *boost;
    /* 0x13C */ Vec4f shadowPlane;
    /* 0x14C */ u8 shadowOn;
    /* 0x14D */ u8 pad14D[0x13];
    /* 0x160 */ f32 bodyMtx[3][4];
    /* 0x190 */ f32 childMtx[4][3][4];
} ModelData;

typedef struct {
    /* 0x00 */ union {
        u32 flags;
        struct {
            u32 pad : 30;
            u32 allocated : 1;
            u32 enabled : 1;
        } b;
    } u;
    /* 0x04 */ f32 radius;
    /* 0x08 */ f32 x;
    /* 0x0C */ f32 y;
    /* 0x10 */ f32 z;
    /* 0x14 */ u8 r;
    /* 0x15 */ u8 g;
    /* 0x16 */ u8 b;
    /* 0x17 */ u8 pad17;
} PointLight; /* size = 0x18 */

typedef struct {
    s16 s;
    s16 t;
} TexST;

typedef struct {
    u8 d[0x200];
} BgPaletteBlock;

extern s32 gMatCacheTrimIdx;
extern s32 gNodeCacheTrimIdx;
extern TexST gShadowQuadUVs[4];
extern Gfx gModelBoostDLPhys[];
extern Gfx gModelShadowDLPhys[];
extern f32 gHeadlightAlphas[5];
extern Vec3f gShadowQuadPts[4];
extern Vec3f sShadowLightDir;
extern s8 gDraw2DColorR;
extern s8 gDraw2DColorG;
extern s8 gDraw2DColorB;
extern Gfx gRdpSetupDL[];
extern Gfx gDraw2DSetupDL[];
extern Gfx gDrawCI8SetupDL[];
extern Gfx gDrawIA4SetupDL[];
extern Gfx gDraw2DPrimDL[];
extern void *gBgPalette;
extern void *gParticleTexBuf;
extern Texture *gParticleTextures[31];
extern u8 gFlatTexturesMode;
extern u8 gTranslucentWorldMode;
extern f32 gLodDist0;
extern f32 gLodDist1;
extern f32 gLodDist2;
extern f32 gLodDist3;
extern s32 gFrameParity;
extern s32 gPointLightCount;
extern PointLight gPointLights[16];
extern void *gZBuffer;
extern void *nuGfxCfb_ptr;
extern Vtx gVtxSegment[];

void *Memory_Alloc(u32 size);
void Memory_Free(void *ptr);
void *memcpy(void *dst, const void *src, u32 n);
s32 rand(void);
s32 File_GetSize();
s32 File_Load(s32 name, void *dst);
s32 Mtx_New(void *m);
u8 Frustum_TestSphere(void *cam, void *m, f32 rad);
void Mtx34_Mul(void *a, void *b, void *out);
void Mtx34_Orthonormalize(f32 *m);
Gfx *Gfx_LoadTexture(Gfx *g, Texture *t);
void Image_FillSolid(Texture *t);
void EnvMap_Apply(ModelData *m);
void Mesh_Relocate(SceneMesh *m);
void *Mesh_AllocDisplayList(SceneMesh *m);
Vtx *Mesh_AllocVtx(SceneMesh *m);
void Mesh_FillVtx(SceneMesh *m, Vtx *v);
void Mesh_BuildDisplayList(SceneMesh *m, Vtx *vtx, Gfx *dl, Texture *texs, s32 flipCull);
void *Mesh_Alloc(SceneSubMesh *sub);
void Mesh_BuildMaterialDL(SceneSubMesh *sub, Texture *tex, u8 alpha);
void SortQueue_AddMesh(SceneSubMesh *sub, s32 mtx, void *cam);
void SortQueue_Add();
void Particle_SpawnColored(Vec3f pos, s32 life, s32 kind, s32 r, s32 g, s32 b);
void SceneNode_DrawMesh(SceneNode *n, void *cam, s32 mtx, s32 id, Texture *tex);
void SceneNode_FreeCache(SceneNode *n);
void WorldData_FreeMaterialCache(WorldData *w);
void WorldData_FreeNodeCache(WorldData *w);
void ModelData_FreeCaches(ModelData *m);
void ModelData_DrawShadow();
void Mesh_ApplyPointLights(SceneNode *n, s32 id);
s32 PointLight_Alloc(void);
void PointLight_Free(s32 id);
void Image_DrawRGBA16Scaled(s32 px, s32 py, s32 timg, s32 w, s32 h, f32 sx, f32 sy);

void SceneNode_Relocate(SceneNode *n, SceneNode *nodes, SceneMesh *meshes) {
    if ((s32)n->mesh != -1) {
        n->mesh = &meshes[(s32)n->mesh];
    } else {
        n->mesh = NULL;
    }
    if ((s32)n->next != -1) {
        n->next = &nodes[(s32)n->next];
    } else {
        n->next = NULL;
    }
    if ((s32)n->child != -1) {
        n->child = &nodes[(s32)n->child];
        return;
    }
    n->child = NULL;
}

static inline void V3o_Normalize(Vec3f *v) {
    f32 inv = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);

    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

static inline void V3o_Cross(Vec3f *r, Vec3f *a, Vec3f *b) {
    r->x = a->y * b->z - b->y * a->z;
    r->y = b->x * a->z - a->x * b->z;
    r->z = a->x * b->y - b->x * a->y;
}

/* Re-orthonormalises the rotation part of a 3x4 matrix, keeping the direction of its first column. */
void Mtx34_Orthonormalize(f32 *m) {
    Vec3f a;
    Vec3f b;
    Vec3f c;
    Vec3f t;
    Vec3f u;

    a.x = m[0];
    a.y = m[4];
    a.z = m[8];
    b.x = m[1];
    b.y = m[5];
    b.z = m[9];
    c.x = 0.0f;
    c.y = 0.0f;
    c.z = 0.0f;
    V3o_Normalize(&a);
    V3o_Cross(&t, &a, &b);
    V3o_Normalize(&t);
    c = t;
    V3o_Cross(&u, &c, &a);
    V3o_Normalize(&u);
    b = u;
    m[0] = a.x;
    m[1] = b.x;
    m[2] = c.x;
    m[4] = a.y;
    m[5] = b.y;
    m[6] = c.y;
    m[8] = a.z;
    m[9] = b.z;
    m[10] = c.z;
}

void SceneNode_Draw(SceneNode *n, void *cam, s32 frameId, Texture *tex) {
    f32 m[12];
    f32 one;
    f32 zero;

    if (n != NULL) {
        one = 1.0f;
        zero = 0.0f;
        do {
            if (n->flags & 0x40) {
                if (Frustum_TestSphere(cam, n, n->rad) == 1) {
                    if (n->child != NULL) {
                        SceneNode_Draw(n->child, cam, frameId, tex);
                    }
                    if (n->mesh != NULL) {
                        Mtx34_Mul(cam, n, m);
                        if (n->flags & 1) {
                            m[9] = zero;
                            m[8] = zero;
                            m[6] = zero;
                            m[4] = zero;
                            m[2] = zero;
                            m[1] = zero;
                            m[10] = one;
                            m[5] = one;
                            m[0] = one;
                        }
                        if (n->flags & 2) {
                            ((s32 *)m)[2] = 0;
                            ((s32 *)m)[6] = 0;
                            ((s32 *)m)[8] = 0;
                            ((s32 *)m)[9] = 0;
                            m[10] = one;
                            Mtx34_Orthonormalize(m);
                        }
                        if (n->flags & 4) {
                            m[9] = zero;
                            m[8] = zero;
                            m[6] = zero;
                            m[4] = zero;
                            m[2] = zero;
                            m[1] = zero;
                            m[10] = one;
                            m[5] = one;
                            m[0] = one;
                        }
                        SceneNode_DrawMesh(n, m, Mtx_New(m), frameId, tex);
                    }
                } else if (n->frameId != frameId) {
                    n->flags &= ~0x80;
                }
            }
            n = n->next;
        } while (n != NULL);
    }
}

void SceneNode_Hide(SceneNode *n) {
    n->flags &= ~0x40;
}

void SceneNode_Show(SceneNode *n) {
    n->flags |= 0x40;
}

inline s32 SceneNode_DrawSingle(SceneNode *n, void *cam, void *worldMtx, s32 frameId, Texture *tex) {
    f32 buf[3][4];

    if (Frustum_TestSphere(cam, worldMtx, n->rad) != 1) {
        if (n->frameId != frameId) {
            n->flags &= ~0x80;
        }
        return 0;
    }
    if (n->mesh != NULL) {
        Mtx34_Mul(cam, worldMtx, buf);
        SceneNode_DrawMesh(n, buf, Mtx_New(buf), frameId, tex);
    }
    return 1;
}

inline void SceneNode_PrepareMaterial(SceneNode *n, Texture *tex) {
    SceneMesh *mesh;

    if (n->vtx == NULL) {
        n->vtx = Mesh_AllocVtx(n->mesh);
        if (n->vtx == NULL) {
            return;
        }
        Mesh_FillVtx(n->mesh, n->vtx);
    }
    if (n->mesh->dl == NULL) {
        n->mesh->dl = Mesh_AllocDisplayList(n->mesh);
        mesh = n->mesh;
        if (mesh->dl != NULL) {
            Mesh_BuildDisplayList(n->mesh, gVtxSegment, mesh->dl, tex, n->flags & 0x4000);
        }
    }
}

void SceneNode_DrawMesh(SceneNode *n, void *cam, s32 mtx, s32 id, Texture *tex) {
    s32 *tris;

    if (n->mesh != NULL) {
        if (n->mesh->nVtx != 0 && ((n->vtx == NULL) | (n->mesh->dl == NULL))) {
            SceneNode_PrepareMaterial(n, tex);
        }
        tris = &gScreen.sceneTris;
        *tris += n->mesh->nTris;
        if ((n->vtx != NULL) & (n->mesh->dl != NULL)) {
            if (gFrameParity == 0) {
                Mesh_ApplyPointLights(n, id);
            }
            GFX_RESERVE(3);
            gSPMatrix(gDisplayListHead++, mtx - 0x80000000, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
            gSPSegment(gDisplayListHead++, 3, (u32)n->vtx - 0x80000000);
            gSPDisplayList(gDisplayListHead++, n->mesh->dl);
            n->flags |= 0x80;
        }
        if ((tris = (s32 *)n->mesh->sub) != NULL) {
            if (((SceneSubMesh *)tris)->dl == NULL) {
                n->mesh->sub->dl = Mesh_Alloc(n->mesh->sub);
                Mesh_BuildMaterialDL(n->mesh->sub, tex, n->mesh->alpha);
            }
            SortQueue_AddMesh(n->mesh->sub, mtx, cam);
            n->mesh->lastFrame = id;
        } else {
            n->mesh->lastFrame = id;
        }
    }
    n->frameId = id;
}

void *File_LoadAlloc(s32 name) {
    void *buf;

    buf = Memory_Alloc(File_GetSize());
    File_Load(name, buf);
    return buf;
}

#define WD_RELOC(f) if ((f) != 0) { *(s32 *)&(f) += (s32)w; }

/* Turns the offsets of a loaded world file into pointers and node indices into node, mesh and
 * entry pointers; optionally flattens mesh shading and texture images (cheat switches). */
WorldData *WorldData_Relocate(WorldData *w) {
    u32 i;
    SceneNode *n;
    SceneNode *nodes;
    SceneMesh *meshes;

    *(s32 *)&w->nodes += (s32)w;
    *(s32 *)&w->meshes += (s32)w;
    *(s32 *)&w->tex += (s32)w;
    WD_RELOC(w->p40);
    if (w->ents != NULL) {
        *(s32 *)&w->ents += (s32)w;
        for (i = 0; i < w->nEnts; i++) {
            w->ents[i].data += (s32)w;
        }
    }
    WD_RELOC(w->p48);
    WD_RELOC(w->p3C);
    WD_RELOC(w->p38);
    WD_RELOC(w->p4C);
    WD_RELOC(w->palAnims);
    for (i = 0; i < w->nMeshes; i++) {
        Mesh_Relocate(&w->meshes[i]);
        if (gTranslucentWorldMode == 1) {
            w->meshes[i].alpha = 0x80;
            w->meshes[i].targetAlpha = 0x80;
        }
    }
    for (i = 0; i < w->nNodes; i++) {
        /* TODO(match-debt): byte-offset form; &w->nodes[i] adds the operands the other way round. */
        n = (SceneNode *)(i * sizeof(SceneNode) + (u32)w->nodes);
        nodes = w->nodes;
        meshes = w->meshes;
        if ((s32)n->mesh != -1) {
            n->mesh = &meshes[(s32)n->mesh];
        } else {
            n->mesh = NULL;
        }
        if ((s32)n->next != -1) {
            n->next = &nodes[(s32)n->next];
        } else {
            n->next = NULL;
        }
        if ((s32)n->child != -1) {
            n->child = &nodes[(s32)n->child];
        } else {
            n->child = NULL;
        }
        w->nodes[i].ent = &w->ents[(s32)w->nodes[i].ent];
    }
    for (i = 0; i < w->nTex; i++) {
        *(s32 *)&w->tex[i].data += (s32)w;
    }
    if (gFlatTexturesMode == 1) {
        for (i = 1; i < w->nTex; i++) {
            Image_FillSolid(&w->tex[i]);
        }
    }
    return w;
}

WorldData *WorldData_SetMirrored(WorldData *w) {
    u32 i;

    for (i = 0; i < w->nNodes; i++) {
        w->nodes[i].flags |= 0x4000;
    }
    return w;
}

void WorldData_Free(WorldData *w) {
    if (w != NULL) {
        WorldData_FreeMaterialCache(w);
        WorldData_FreeNodeCache(w);
        Memory_Free(w);
    }
}

void WorldData_FreeMaterialCache(WorldData *w) {
    s32 i;

    for (i = 0; i < w->nMeshes; i++) {
        if (w->meshes[i].dl != NULL) {
            Memory_Free(w->meshes[i].dl);
            w->meshes[i].dl = NULL;
        }
        if (w->meshes[i].sub != NULL && w->meshes[i].sub->dl != NULL) {
            Memory_Free(w->meshes[i].sub->dl);
            w->meshes[i].sub->dl = NULL;
        }
    }
}

void WorldData_TrimMaterialCache(WorldData *w, u32 t) {
    u32 n;

    if (t < 41) {
        return;
    }
    for (n = 0; n < 10; n++) {
        if (++gMatCacheTrimIdx >= w->nMeshes) {
            gMatCacheTrimIdx = 0;
        }
        if (t - w->meshes[gMatCacheTrimIdx].lastFrame > 40) {
            if (w->meshes[gMatCacheTrimIdx].dl != NULL) {
                Memory_Free(w->meshes[gMatCacheTrimIdx].dl);
                w->meshes[gMatCacheTrimIdx].dl = NULL;
            }
            if (w->meshes[gMatCacheTrimIdx].sub != NULL && w->meshes[gMatCacheTrimIdx].sub->dl != NULL) {
                Memory_Free(w->meshes[gMatCacheTrimIdx].sub->dl);
                w->meshes[gMatCacheTrimIdx].sub->dl = NULL;
            }
        }
    }
}

void WorldData_FreeNodeCache(WorldData *w) {
    s32 i;

    for (i = 0; i < w->nNodes; i++) {
        if (w->nodes[i].vtx != NULL) {
            Memory_Free(w->nodes[i].vtx);
            w->nodes[i].vtx = NULL;
            SceneNode_FreeCache(&w->nodes[i]);
        }
    }
}

void WorldData_TrimNodeCache(WorldData *w, u32 t) {
    u32 n;

    if (t < 41) {
        return;
    }
    for (n = 0; n < 10; n++) {
        if (++gNodeCacheTrimIdx >= w->nNodes) {
            gNodeCacheTrimIdx = 0;
        }
        if (t - (u32)w->nodes[gNodeCacheTrimIdx].frameId > 40 && w->nodes[gNodeCacheTrimIdx].vtx != NULL) {
            Memory_Free(w->nodes[gNodeCacheTrimIdx].vtx);
            w->nodes[gNodeCacheTrimIdx].vtx = NULL;
            SceneNode_FreeCache(&w->nodes[gNodeCacheTrimIdx]);
        }
    }
}

static inline void PalAnim_Rotate(PalAnim *a, u16 *col, u16 old) {
    u16 tmp[256];
    u32 j;
    u32 n;
    s32 steps;
    s16 d;

    d = a->time - old;
    n = a->last - a->first + 1;
    memcpy(tmp, col, n * 2);
    steps = (s32)((f32)d * (f32)a->speed) >> 10;
    a->time = steps << 10;
    steps = (n < 2) ? 0 : steps % n;
    for (j = 0; j < n; j++) {
        col[j] = tmp[steps];
        steps++;
        if (steps == n) {
            steps = 0;
        }
    }
}

void ModelData_Update(WorldData *w, s32 dt) {
    PalAnim *a;
    u32 i;
    u16 old;
    Texture *ref;
    s32 ofs;

    if (w == NULL) {
        return;
    }
    for (i = 0; i < w->nPalAnims; i++) {
        a = &w->palAnims[i];
        old = a->time;
        a->time += dt;
        ref = &w->tex[a->pal];
        /* TODO(match-debt): &((PalData *)ref->data)->col[a->first] adds the base after the index;
           the byte offset has to be its own value. */
        ofs = a->first * 2;
        PalAnim_Rotate(a, (u16 *)((u8 *)ref->data + ofs) + 4, old);
    }
}

void *File_LoadAllocFixed(s32 name) {
    void *buf;

    buf = Memory_Alloc(0x12C00);
    File_Load(name, buf);
    return buf;
}

void *File_LoadAllocCopy(s32 name) {
    void *buf;

    buf = Memory_Alloc(File_GetSize());
    File_Load(name, buf);
    return buf;
}

#define MDL_RELOC(f) if ((f) != NULL) { *(s32 *)&(f) = (s32)m + *(s32 *)&(f); }

ModelData *ModelData_Load(ModelData *m) {
    s32 i;
    Gfx *g;
    ModelPartDL *e;
    Vtx *v;
    s32 w;
    s32 h;

    ((void (*)(void))WorldData_Relocate)();
    EnvMap_Apply(m);
    if (m->headlightVtx != NULL) {
        m->headlightVtx = (Vtx *)((s32)m + (s32)m->headlightVtx);
        m->light = PointLight_Alloc();
    } else {
        m->light = -1;
    }
    MDL_RELOC(m->exhaustVtx);
    MDL_RELOC(m->boostVtx);
    MDL_RELOC(m->exhaustPosVel);
    MDL_RELOC(m->shadowQuad);
    MDL_RELOC(m->shadow);
    MDL_RELOC(m->headlightDLs);
    MDL_RELOC(m->exhaustDLs);
    MDL_RELOC(m->boost);
    if (m->nHeadlights != 0) {
        e = m->headlightDLs;
        g = (Gfx *)(((s32)&e[m->nHeadlights] + 7) & ~7);
        for (i = 0; i < m->nHeadlights; i++) {
            e[i].n = 0;
            e[i].dl = g;
            e[i].cur = g;
            gDPSetCombineLERP(g++, 0, 0, 0, SHADE, 0, 0, 0, SHADE, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
            gDPSetRenderMode(g++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
            gSPTexture(g++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_OFF);
            gSPClearGeometryMode(g++, G_FOG | G_LIGHTING | G_TEXTURE_GEN);
            gSPVertex(g++, &m->headlightVtx[i * 5], 5, 0);
            gSP2Triangles(g++, 0, 1, 2, 0, 0, 3, 1, 0);
            gSP1Triangle(g++, 0, 2, 4, 0);
            gSPEndDisplayList(g++);
        }
    }
    if (m->nExhausts != 0) {
        e = m->exhaustDLs;
        g = (Gfx *)(((s32)&e[m->nExhausts] + 7) & ~7);
        for (i = 0; i < m->nExhausts; i++) {
            e[i].n = 0;
            e[i].dl = g;
            e[i].cur = g;
            gDPSetCombineLERP(g++, 0, 0, 0, SHADE, 0, 0, 0, SHADE, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
            gDPSetRenderMode(g++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
            gSPTexture(g++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_OFF);
            gSPClearGeometryMode(g++, G_FOG | G_LIGHTING | G_TEXTURE_GEN);
            gSPVertex(g++, &m->exhaustVtx[i * 7], 7, 0);
            gSP2Triangles(g++, 0, 1, 2, 0, 0, 2, 3, 0);
            gSP2Triangles(g++, 0, 3, 4, 0, 0, 4, 5, 0);
            gSP2Triangles(g++, 0, 5, 6, 0, 0, 6, 1, 0);
            gSPEndDisplayList(g++);
        }
    }
    w = (m->tex[1].width - 1) * 64;
    h = (m->tex[1].height - 1) * 64;
    for (i = 0, v = m->shadowQuad; i < 4; i++, v++) {
        v->v.flag = 0;
        v->v.tc[0] = gShadowQuadUVs[i].s * w;
        v->v.tc[1] = gShadowQuadUVs[i].t * h;
        v->v.cn[0] = 0x60;
        v->v.cn[1] = 0x60;
        v->v.cn[2] = 0x60;
        v->v.cn[3] = 0xFF;
    }
    g = m->shadow->dl;
    m->shadow->start = g;
    gSPDisplayList(g++, gModelShadowDLPhys);
    g = Gfx_LoadTexture(g, &m->tex[1]);
    gSPTexture(g++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
    gSPClearGeometryMode(g++, G_FOG | G_LIGHTING | G_TEXTURE_GEN);
    m->shadow->vtxCmd = g;
    gSPVertex(g++, m->shadowQuad, 4, 0);
    gSP2Triangles(g++, 0, 1, 2, 0, 0, 2, 3, 0);
    gDPSetCycleType(g++, G_CYC_2CYCLE);
    gSPEndDisplayList(g++);
    m->shadow->end = g;
    if (gParticleTexBuf != NULL) {
        e = (ModelPartDL *)m->boost;
        g = ((ModelEffectDL *)e)->dl;
        ((ModelEffectDL *)e)->start = g;
        gDPPipeSync(g++);
        gDPSetPrimColor(g++, 0, 0, 255, 255, 255, 0x78);
        gSPDisplayList(g++, gModelBoostDLPhys);
        g = Gfx_LoadTexture(g, gParticleTextures[28]);
        m->boost->vtxCmd = g;
        gDPPipeSync(g++);
        gDPSetCycleType(g++, G_CYC_1CYCLE);
        gSPVertex(g++, m->boostVtx, 16, 0);
        gSP2Triangles(g++, 0, 1, 2, 0, 0, 2, 3, 0);
        gSP2Triangles(g++, 4, 5, 6, 0, 4, 6, 7, 0);
        gSP2Triangles(g++, 8, 9, 10, 0, 8, 10, 11, 0);
        gSP2Triangles(g++, 12, 13, 14, 0, 12, 14, 15, 0);
        gDPPipeSync(g++);
        gDPSetCycleType(g++, G_CYC_2CYCLE);
        gSPEndDisplayList(g++);
        m->boost->end = g;
    }
    return m;
}

inline void ModelData_SetVariant(ModelData *m, u8 alpha) {
    u32 i;
    SceneMesh *mesh;

    if (m != NULL) {
        for (i = 0; i < m->nNodes; i++) {
            mesh = m->nodes[i].mesh;
            mesh->alpha = alpha;
            if (mesh->dl != NULL) {
                Mesh_BuildDisplayList(mesh, gVtxSegment, mesh->dl, m->tex, m->nodes->flags & 0x4000);
            }
            if (mesh->sub != NULL && mesh->sub->dl != NULL) {
                Mesh_BuildMaterialDL(mesh->sub, m->tex, mesh->alpha);
            }
        }
    }
}

void ModelData_Free(ModelData *m) {
    ModelData_FreeCaches(m);
    Memory_Free(m);
}

void ModelData_FreeCaches(ModelData *m) {
    s32 i;

    if (m != NULL) {
        PointLight_Free(m->light);
        WorldData_FreeMaterialCache((WorldData *)m);
        for (i = 0; i < m->nNodes; i++) {
            if (m->nodes[i].vtx != NULL) {
                Memory_Free(m->nodes[i].vtx);
                m->nodes[i].vtx = NULL;
                SceneNode_FreeCache(&m->nodes[i]);
            }
        }
    }
}

void ModelData_Draw(ModelData *m, void *cam, s32 id, s32 maxLod, s32 minLod, u8 arg5, u8 arg6) {
    f32 viewMtx[3][4];
    f32 worldMtx[3][4];
    f32 tmpMtx[3][4];
    Vec3f vB0;
    Vec3f vC0;
    s32 lod;
    s32 i;
    s32 j;
    SceneNode *node;
    s32 mtx;
    f32 dist;
    f32 t;
    f32 (*pMtx)[4];
    Vtx *ev;
    f32 dx;
    f32 dz;
    s32 iz;
    s32 iy;
    ModelEffectDL *boost;

    if (m == NULL || !(m->nodes->flags & 0x40)) {
        return;
    }
    if (m->nodes->mesh->alpha != m->nodes->mesh->targetAlpha) {
        ModelData_SetVariant(m, m->nodes->mesh->targetAlpha);
    }
    node = &m->nodes[m->curLod];
    Mtx34_Mul(node, m->bodyMtx, worldMtx);
    if (m->headlightAlpha != 0) {
        t = (f32)m->headlightAlpha / 255.0f;
        for (i = 0; i < m->nHeadlights; i++) {
            for (lod = 0; lod < 5; lod++) {
                ev = &m->headlightVtx[i * 5 + lod];
                ev->v.cn[3] = t * gHeadlightAlphas[lod];
            }
        }
    }
    if (Frustum_TestSphere(cam, worldMtx, node->rad) != 1) {
        if (arg5 == 0 && m->headlightAlpha != 0) {
            if (Frustum_TestSphere(cam, worldMtx, node->rad + 2400.0f) == 1) {
                Mtx34_Mul(cam, worldMtx, viewMtx);
                mtx = Mtx_New(viewMtx);
                dist = -viewMtx[2][3] + viewMtx[2][1] * 1200.0f;
                for (i = 0; i < m->nHeadlights; i++) {
                    ((void (*)(void *, s32, f32))SortQueue_Add)(&m->headlightDLs[i], mtx, dist);
                }
            }
        }
        if (node->frameId != id) {
            node->flags &= ~0x80;
        }
        m->curLod = 0;
        return;
    }
    Mtx34_Mul(cam, worldMtx, viewMtx);
    mtx = Mtx_New(viewMtx);
    dist = -viewMtx[2][3];
    if (dist <= gLodDist0) {
        i = 0;
    } else if (dist <= gLodDist1) {
        i = 1;
    } else if (dist <= gLodDist2) {
        i = 2;
    } else if (dist <= gLodDist3) {
        i = 3;
    } else {
        i = m->nLods - 1;
    }
    if (i < minLod) {
        i = minLod;
    }
    if (maxLod < i) {
        i = maxLod;
    }
    if (i >= m->nLods) {
        i = m->nLods - 1;
    }
    if (i != m->curLod) {
        m->curLod = i;
        node = &m->nodes[i & 0xFF];
        Mtx34_Mul(node, m->bodyMtx, worldMtx);
        Mtx34_Mul(cam, worldMtx, viewMtx);
        dist = -viewMtx[2][3];
    }
    SceneNode_DrawMesh(node, viewMtx, mtx, id, m->tex);
    if (arg5 == 0 && m->headlightAlpha != 0) {
        dist = -viewMtx[2][3] + viewMtx[2][1] * 1200.0f;
        for (i = 0; i < m->nHeadlights; i++) {
            ((void (*)(void *, s32, f32))SortQueue_Add)(&m->headlightDLs[i], mtx, dist);
        }
    }
    if (m->nodes[1].flags & 0x40) {
        node = node->child;
        pMtx = m->childMtx[0];
        while (node != NULL) {
            if (arg5 != 1) {
                Mtx34_Mul(worldMtx, pMtx, viewMtx);
                tmpMtx[0][0] = viewMtx[0][0];
                tmpMtx[0][1] = viewMtx[0][1];
                tmpMtx[0][2] = viewMtx[0][2];
                tmpMtx[0][3] = viewMtx[0][3];
                tmpMtx[1][0] = viewMtx[1][0];
                tmpMtx[1][1] = viewMtx[1][1];
                tmpMtx[1][2] = viewMtx[1][2];
                tmpMtx[1][3] = viewMtx[1][3];
                tmpMtx[2][0] = viewMtx[2][0];
                tmpMtx[2][1] = viewMtx[2][1];
                tmpMtx[2][2] = viewMtx[2][2];
                tmpMtx[2][3] = viewMtx[2][3];
                Mtx34_Mul(tmpMtx, node, viewMtx);
            } else {
                tmpMtx[0][0] = node->m[0][0];
                tmpMtx[0][1] = node->m[0][1];
                tmpMtx[0][2] = node->m[0][2];
                tmpMtx[0][3] = node->m[0][3];
                tmpMtx[1][0] = node->m[1][0];
                tmpMtx[1][1] = node->m[1][1];
                tmpMtx[1][2] = node->m[1][2];
                tmpMtx[1][3] = node->m[1][3];
                tmpMtx[2][0] = node->m[2][0];
                tmpMtx[2][1] = node->m[2][1];
                tmpMtx[2][2] = node->m[2][2];
                tmpMtx[2][3] = node->m[2][3];
                tmpMtx[0][3] = tmpMtx[1][3] = tmpMtx[2][3] = 0.0f;
                Mtx34_Mul(pMtx, tmpMtx, viewMtx);
            }
            SceneNode_DrawSingle(node, cam, viewMtx, id, m->tex);
            node = node->next;
            pMtx += 3;
        }
    }
    if (arg5 == 0 && m->exhaustScale != 0) {
        for (i = 0; i < m->nExhausts; i++) {
            j = 0;
            if (arg6 != 0) {
                j = rand();
            }
            dist = (((f32)(j & 0x1FF) / 511.0f) * (f32)m->exhaustScale) / 180.0f;
            {
                Vec3f *pPos = &m->exhaustPosVel[i * 2];
                Vec3f *pVel = &m->exhaustPosVel[i * 2 + 1];
                m->exhaustVtx[i * 7].v.ob[0] = dist * pVel->x + pPos->x;
                m->exhaustVtx[i * 7].v.ob[1] = dist * pVel->y + pPos->y;
                m->exhaustVtx[i * 7].v.ob[2] = dist * pVel->z + pPos->z;
                ((Vtx *)((s32)i * 0x70 + (s32)m->exhaustVtx))->v.cn[2] = dist;
                ((void (*)(void *, s32, f32))SortQueue_Add)(&m->exhaustDLs[i], mtx, dist);
            }
        }
    }
    if (m->boostAlpha != 0) {
        f32 hy;
        boost = m->boost;
        gDPPipeSync(&boost->dl[0]);
        gDPSetPrimColor(&boost->dl[1], 0, 0, 0xFF, 0xFF, 0xFF, m->boostAlpha);
        {
            s32 ofs = m->partIdx * 0xC;
            vB0 = *(Vec3f *)((u8 *)m + ofs + 0x48);
            ofs = m->partIdx * 0xC;
            vC0 = *(Vec3f *)((u8 *)m + ofs + 0x90);
        }
        hy = vC0.y / 2.0f;
        dz = vC0.z / 2.2f;
        dx = vC0.x * 0.8f;
        ev = m->boostVtx;
        vB0.y -= hy;
        lod = dx;
        iz = dz;
        if (arg6 != 0) {
            iy = (rand() & 0x3F) + 0x41;
        } else {
            iy = 0x5A;
        }
        ev[0].v.ob[0] = (s32)vB0.x + lod;
        ev[0].v.ob[1] = (s32)vB0.y;
        ev[0].v.ob[2] = (s32)vB0.z - iz;
        ev[1].v.ob[0] = (s32)vB0.x + lod;
        ev[1].v.ob[1] = (s32)vB0.y;
        ev[1].v.ob[2] = (s32)vB0.z + iz;
        ev[2].v.ob[0] = (s32)vB0.x;
        ev[2].v.ob[1] = (s32)vB0.y - iy;
        ev[2].v.ob[2] = (s32)vB0.z + iz / 2;
        ev[3].v.ob[0] = (s32)vB0.x;
        ev[3].v.ob[1] = (s32)vB0.y - iy;
        ev[3].v.ob[2] = (s32)vB0.z - iz / 2;
        ev[4].v.ob[0] = (s32)vB0.x;
        ev[4].v.ob[1] = (s32)vB0.y;
        ev[4].v.ob[2] = (s32)vB0.z;
        ev[5].v.ob[0] = (s32)vB0.x + lod;
        ev[5].v.ob[1] = (s32)vB0.y;
        ev[5].v.ob[2] = (s32)vB0.z;
        ev[6].v.ob[0] = (s32)vB0.x + lod / 2;
        ev[6].v.ob[1] = (s32)vB0.y - iy;
        ev[6].v.ob[2] = (s32)vB0.z;
        ev[7].v.ob[0] = (s32)vB0.x;
        ev[7].v.ob[1] = (s32)vB0.y - iy;
        ev[7].v.ob[2] = (s32)vB0.z;
        if (arg6 != 0) {
            iy = (rand() & 0x3F) + 0x41;
        }
        ev[8].v.ob[0] = -ev[0].v.ob[0];
        ev[8].v.ob[1] = ev[0].v.ob[1];
        ev[8].v.ob[2] = ev[0].v.ob[2];
        ev[9].v.ob[0] = -ev[1].v.ob[0];
        ev[9].v.ob[1] = ev[1].v.ob[1];
        ev[9].v.ob[2] = ev[1].v.ob[2];
        ev[10].v.ob[0] = -ev[2].v.ob[0];
        ev[10].v.ob[1] = (s32)vB0.y - iy;
        ev[10].v.ob[2] = ev[2].v.ob[2];
        ev[11].v.ob[0] = -ev[3].v.ob[0];
        ev[11].v.ob[1] = (s32)vB0.y - iy;
        ev[11].v.ob[2] = ev[3].v.ob[2];
        ev[12].v.ob[0] = -ev[4].v.ob[0];
        ev[12].v.ob[1] = ev[4].v.ob[1];
        ev[12].v.ob[2] = ev[4].v.ob[2];
        ev[13].v.ob[0] = -ev[5].v.ob[0];
        ev[13].v.ob[1] = ev[5].v.ob[1];
        ev[13].v.ob[2] = ev[5].v.ob[2];
        ev[14].v.ob[0] = -ev[6].v.ob[0];
        ev[14].v.ob[1] = (s32)vB0.y - iy;
        ev[14].v.ob[2] = ev[6].v.ob[2];
        ev[15].v.ob[0] = -ev[7].v.ob[0];
        ev[15].v.ob[1] = (s32)vB0.y - iy;
        ev[15].v.ob[2] = ev[7].v.ob[2];
        ((void (*)(void *, s32, f32))SortQueue_Add)(m->boost, mtx, dist);
    }
    if ((arg6 != 0) & (arg5 == 1)) {
        for (i = 0; i < m->partIdx; i++) {
            f32 x;
            f32 y;
            f32 z;
            vB0 = m->partPos[i + 1];
            x = vB0.x;
            y = vB0.y;
            z = vB0.z;
            vC0.x = worldMtx[0][0] * x + worldMtx[0][1] * y + worldMtx[0][2] * z + worldMtx[0][3];
            vC0.y = worldMtx[1][0] * x + worldMtx[1][1] * y + worldMtx[1][2] * z + worldMtx[1][3];
            vC0.z = worldMtx[2][0] * x + worldMtx[2][1] * y + worldMtx[2][2] * z + worldMtx[2][3];
            if (rand() & 1) {
                Particle_SpawnColored(vC0, 0x46, 2, 0xFF, 0xFF, 0xFF);
            } else {
                Particle_SpawnColored(vC0, 0x46, 1, 0x14, 0x14, 0x14);
            }
        }
    }
    ((void (*)(void *, void *, void *))ModelData_DrawShadow)(m, cam, worldMtx);
}

/* Projects the shadow quad of model o onto its ground plane and queues it (view matrix cam). */
void ModelData_DrawShadow(ModelData *o, void *cam) {
    Vec3f pts[4];
    Vec3f out[4];
    Vec3f tmp;
    Vec3f dir;
    Vec4f pl;
    f32 m[3][4];
    f32 r[3][4];
    u32 i;
    u32 k;
    f32 dot;
    f32 t;
    f32 zero;
    Vtx *v;
    u8 a;
    s32 h;

    dir = sShadowLightDir;
    if (o == NULL || !o->shadowOn) {
        return;
    }
    pl = o->shadowPlane;
    gShadowQuadPts[0].x = o->shadowMinX;
    gShadowQuadPts[0].y = o->shadowMinY;
    gShadowQuadPts[1].x = o->shadowMaxX;
    gShadowQuadPts[1].y = o->shadowMinY;
    gShadowQuadPts[2].x = o->shadowMaxX;
    gShadowQuadPts[2].y = o->shadowMaxY;
    gShadowQuadPts[3].x = o->shadowMinX;
    gShadowQuadPts[3].y = o->shadowMaxY;
    for (i = 0; i < 4; i++) {
        f32 x = gShadowQuadPts[i].x;
        f32 y = gShadowQuadPts[i].y;
        f32 z = gShadowQuadPts[i].z;
        pts[i].x = o->bodyMtx[0][0] * x + o->bodyMtx[0][1] * y + o->bodyMtx[0][2] * z + o->bodyMtx[0][3];
        pts[i].y = o->bodyMtx[1][0] * x + o->bodyMtx[1][1] * y + o->bodyMtx[1][2] * z + o->bodyMtx[1][3];
        pts[i].z = o->bodyMtx[2][0] * x + o->bodyMtx[2][1] * y + o->bodyMtx[2][2] * z + o->bodyMtx[2][3];
    }
    dot = pl.x * dir.x + pl.y * dir.y + pl.z * dir.z;
    if ((dot < 0.5f) & (-0.5f < dot)) {
        return;
    }
    for (k = 0; k < 4; k++) {
        t = (pts[k].x * pl.x + pts[k].y * pl.y + pts[k].z * pl.z + pl.w - 4.0f) / -dot;
        tmp.x = dir.x * t;
        tmp.y = dir.y * t;
        tmp.z = dir.z * t;
        out[k].x = pts[k].x + tmp.x;
        out[k].y = pts[k].y + tmp.y;
        out[k].z = pts[k].z + tmp.z;
    }
    for (k = 1; k < 4; k++) {
        out[k].x -= out[0].x;
        out[k].y -= out[0].y;
        out[k].z -= out[0].z;
    }
    if ((fabsf(out[0].x) > 32767.0f) | (fabsf(out[0].y) > 32767.0f) | (fabsf(out[0].z) > 32767.0f)) {
        return;
    }
    zero = 0.0f;
    m[0][0] = m[0][1] = m[0][2] = m[0][3] = m[1][0] = m[1][1] = m[1][2] = m[1][3] = m[2][0] = m[2][1] = m[2][2] = m[2][3] = zero;
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    m[0][3] = out[0].x + out[0].y * zero + out[0].z * zero + zero;
    m[1][3] = out[0].x * zero + out[0].y + out[0].z * zero + zero;
    m[2][3] = out[0].x * zero + out[0].y * zero + out[0].z + zero;
    Mtx34_Mul(cam, m[0], r[0]);
    out[0].x = zero;
    out[0].y = zero;
    out[0].z = zero;
    h = Mtx_New(r[0]);
    v = o->shadowQuad;
    a = o->nodes->mesh->alpha;
    for (k = 0; k < 4; k++, v++) {
        v->v.ob[0] = out[k].x;
        v->v.ob[1] = out[k].y;
        v->v.ob[2] = out[k].z;
        v->v.cn[0] = 0;
        v->v.cn[1] = 0;
        v->v.cn[2] = 0;
        v->v.cn[3] = a;
    }
    SortQueue_Add(o->shadow, h, 0);
}

u8 Model_GetVariant(ModelData *m) {
    u8 alpha;

    alpha = 0xFF;
    if (m != NULL) {
        alpha = m->nodes->mesh->alpha;
    }
    return alpha;
}

void PointLights_Reset(void) {
    s32 i;

    gFrameParity = 0;
    gPointLightCount = 0;
    for (i = 0; i < 16; i++) {
        gPointLights[i].u.flags = 0;
    }
}

void PointLights_Recount(void) {
    s32 n;
    s32 i;

    n = 0;
    for (i = 0; i < 16; i++) {
        if (gPointLights[i].u.b.enabled & gPointLights[i].u.b.allocated) {
            n = i + 1;
        }
    }
    gPointLightCount = n;
}

void PointLight_SetColor(s32 i, s8 r, s8 g, s8 b) {
    if (i != -1) {
        gPointLights[i].r = r;
        gPointLights[i].g = g;
        gPointLights[i].b = b;
    }
}

void PointLight_SetPos(s32 i, f32 radius, f32 x, f32 y, f32 z) {
    if (i != -1) {
        gPointLights[i].radius = radius;
        gPointLights[i].x = x;
        gPointLights[i].y = y;
        gPointLights[i].z = z;
    }
}

void PointLight_Enable(s32 id) {
    s32 n;
    s32 i;

    if (id != -1) {
        n = 0;
        gPointLights[id].u.flags |= 1;
        for (i = 0; i < 16; i++) {
            if (gPointLights[i].u.b.enabled & gPointLights[i].u.b.allocated) {
                n = i + 1;
            }
        }
        gPointLightCount = n;
    }
}

void PointLight_Disable(s32 id) {
    s32 n;
    s32 i;

    if (id != -1) {
        n = 0;
        gPointLights[id].u.flags &= ~1;
        for (i = 0; i < 16; i++) {
            if (gPointLights[i].u.b.enabled & gPointLights[i].u.b.allocated) {
                n = i + 1;
            }
        }
        gPointLightCount = n;
    }
}

s32 PointLight_Alloc(void) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (!(gPointLights[i].u.flags & 2)) {
            gPointLights[i].u.flags = 2;
            return i;
        }
    }
    return -1;
}

void PointLight_Free(s32 id) {
    s32 n;
    s32 i;

    if (id != -1) {
        gPointLights[id].u.flags = 0;
        n = 0;
        for (i = 0; i < 16; i++) {
            if (gPointLights[i].u.b.enabled & gPointLights[i].u.b.allocated) {
                n = i + 1;
            }
        }
        gPointLightCount = n;
    }
}

void Gfx_FlipFrameParity(void) {
    if (++gFrameParity >= 2) {
        gFrameParity = 0;
    }
}

/* Transforms the mesh vertices by m; vertices whose alpha bit 0 is clear are marked off. */
void Mesh_TransformVerts(SceneNode *o) {
    Vtx *in;
    LitVtx *out;
    s32 i;
    f32 x;
    f32 y;
    f32 z;

    if (o->litVtx == NULL) {
        o->litVtx = Memory_Alloc(o->mesh->nVtx * sizeof(LitVtx));
    }
    out = o->litVtx;
    in = o->vtx;
    for (i = 0; i < o->mesh->nVtx; out++, in++, i++) {
        if (in->v.cn[3] & 1) {
            x = in->v.ob[0];
            y = in->v.ob[1];
            z = in->v.ob[2];
            out->x = o->m[0][0] * x + o->m[0][1] * y + o->m[0][2] * z + o->m[0][3];
            out->y = o->m[1][0] * x + o->m[1][1] * y + o->m[1][2] * z + o->m[1][3];
            out->z = o->m[2][0] * x + o->m[2][1] * y + o->m[2][2] * z + o->m[2][3];
            out->r = in->v.cn[0];
            out->g = in->v.cn[1];
            out->b = in->v.cn[2];
            out->on = 1;
        } else {
            out->on = 0;
        }
    }
}

void SceneNode_FreeCache(SceneNode *n) {
    if (n->litVtx != NULL) {
        Memory_Free(n->litVtx);
        n->litVtx = NULL;
        n->flags &= ~0x100;
    }
}

/* Copies the colors of the visible transformed vertices back to the input vertices. */
void Mesh_StoreColors(SceneNode *o) {
    s32 i;
    LitVtx *out;
    Vtx *in;
    s32 n = o->mesh->nVtx;

    in = o->vtx;
    out = o->litVtx;
    for (i = 0; i < n; i++) {
        if (o->litVtx[i].on & 1) {
            in->v.cn[0] = out->r;
            in->v.cn[1] = out->g;
            in->v.cn[2] = out->b;
        }
        out++;
        in++;
    }
    o->flags &= ~0x100;
}

/* Adds the colored light of nearby point lights to the mesh vertices (alloca keeps the base colors). */
void Mesh_ApplyPointLights(SceneNode *o, s32 id) {
    u8 *r;
    u8 *g;
    u8 *b;
    Vtx *dst;
    LitVtx *src;
    s32 lit;
    u32 i;
    u32 j;
    s32 k;
    s32 n;
    f32 rad;
    f32 rr;
    f32 lx;
    f32 ly;
    f32 lz;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 d;
    u32 c;
    s32 prev;
    Vtx *d0;
    LitVtx *s0;

    r = __builtin_alloca(o->mesh->nVtx + 1);
    g = __builtin_alloca(o->mesh->nVtx + 1);
    b = __builtin_alloca(o->mesh->nVtx + 1);
    if (!(o->flags & 0x200)) {
        lit = 0;
        if (o->frameId != id) {
            src = o->litVtx;
            dst = o->vtx;
            for (i = 0; i < (u32)gPointLightCount; i++) {
                rad = gPointLights[i].radius;
                rr = rad + o->rad;
                rad *= rad;
                rr *= rr;
                lx = gPointLights[i].x;
                ly = gPointLights[i].y;
                lz = gPointLights[i].z;
                if (gPointLights[i].u.flags & 1) {
                    dx = o->m[0][3] - lx;
                    dy = o->m[1][3] - ly;
                    dz = o->m[2][3] - lz;
                    if (dx * dx + dy * dy + dz * dz <= rr) {
                        if (src == NULL) {
                            Mesh_TransformVerts(o);
                            src = o->litVtx;
                        }
                        prev = lit;
                        o->flags |= 0x100;
                        lit = 1;
                        for (j = 0; j < o->mesh->nVtx; j++) {
                            if (src[j].on & 1) {
                                dx = src[j].x - lx;
                                dy = src[j].y - ly;
                                dz = src[j].z - lz;
                                d = (dx * dx + dy * dy + dz * dz) / rad;
                                if (!prev & (((u32)o->flags >> 8) & 1)) {
                                    r[j] = src[j].r;
                                    g[j] = src[j].g;
                                    b[j] = src[j].b;
                                }
                                if (d <= 1.0) {
                                    c = (f32)r[j] + (f32)gPointLights[i].r * (1.0 - d);
                                    if (c > 255) {
                                        c = 255;
                                    }
                                    r[j] = c;
                                    c = (f32)g[j] + (f32)gPointLights[i].g * (1.0 - d);
                                    if (c > 255) {
                                        c = 255;
                                    }
                                    g[j] = c;
                                    c = (f32)b[j] + (f32)gPointLights[i].b * (1.0 - d);
                                    if (c > 255) {
                                        c = 255;
                                    }
                                    b[j] = c;
                                }
                            }
                        }
                    }
                }
            }
            if (!lit & (((u32)o->flags >> 8) & 1)) {
                n = o->mesh->nVtx;
                d0 = o->vtx;
                s0 = o->litVtx;
                for (k = 0; k < n; k++) {
                    if (o->litVtx[k].on & 1) {
                        d0->v.cn[0] = s0->r;
                        d0->v.cn[1] = s0->g;
                        d0->v.cn[2] = s0->b;
                    }
                    s0++;
                    d0++;
                }
                o->flags &= ~0x100;
            } else if (lit) {
                for (i = 0; i < o->mesh->nVtx; i++) {
                    if (src[i].on & 1) {
                        dst[i].v.cn[0] = r[i];
                        dst[i].v.cn[1] = g[i];
                        dst[i].v.cn[2] = b[i];
                    }
                }
            }
        }
    }
}

void Gfx_SetupRDP(s32 w, s32 h) {
    GFX_RESERVE(6);
    gSPSegment(gDisplayListHead++, 0, 0);
    gSPLoadGeometryMode(gDisplayListHead++, 0);
    gSPTexture(gDisplayListHead++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gDPPipeSync(gDisplayListHead++);
    gDPSetScissor(gDisplayListHead++, G_SC_NON_INTERLACE, 0, 0, w - 1, h - 1);
    gSPDisplayList(gDisplayListHead++, gRdpSetupDL);
}

void Gfx_ClearFrame(u8 r, u8 g, u8 b, s32 w, s32 h) {
    GFX_RESERVE(12);
    gDPPipeSync(gDisplayListHead++);
    gDPSetDepthImage(gDisplayListHead++, OS_K0_TO_PHYSICAL(gZBuffer));
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, G_CYC_FILL);
    gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, w, OS_K0_TO_PHYSICAL(gZBuffer));
    gDPSetFillColor(gDisplayListHead++, (GPACK_ZDZ(G_MAXFBZ, 0) << 16) | GPACK_ZDZ(G_MAXFBZ, 0));
    gDPFillRectangle(gDisplayListHead++, 0, 0, w - 1, h - 1);
    gDPPipeSync(gDisplayListHead++);
    gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, w, osVirtualToPhysical(nuGfxCfb_ptr));
    gDPSetFillColor(gDisplayListHead++, (GPACK_RGBA5551(r, g, b, 1) << 16) | GPACK_RGBA5551(r, g, b, 1));
    if (gScreen.bgImage == NULL) {
        gDPFillRectangle(gDisplayListHead++, 0, 0, w - 1, h - 1);
    }
    gDPPipeSync(gDisplayListHead++);
}

void Bg_SetPalette(BgPaletteBlock *src) {
    if (src != NULL) {
        if (gBgPalette == NULL) {
            gBgPalette = Memory_Alloc(0x200);
        }
        *(BgPaletteBlock *)gBgPalette = *src;
    } else if (gBgPalette != NULL) {
        Memory_Free(gBgPalette);
        gBgPalette = NULL;
    }
}

void Bg_FadePalette(f32 k, u16 *src) {
    u16 *dst;
    s32 i;
    u16 c;
    f32 r;
    f32 g;
    f32 b;
    u16 rr;
    u16 gg;
    u16 bb;

    dst = (u16 *)gBgPalette;
    for (i = 0; i < 256; i++) {
        c = *src;
        r = (c >> 11) / 31.0;
        g = ((c & 0x7C0) >> 6) / 31.0;
        b = ((c & 0x3E) >> 1) / 31.0;
        rr = (u16)(r * k * 255.0f) >> 3;
        gg = (u16)(g * k * 255.0f) >> 3;
        bb = (u16)(b * k * 255.0f) >> 3;
        *dst = (rr << 11) | (gg << 6) | (bb << 1);
        src++;
        dst++;
    }
}

void Bg_DrawImage(u32 timg, s32 w, s32 h) {
    s32 n;
    s32 x;
    s32 y;
    s32 tw;
    s32 th;

    tw = 64;
    th = 32;
    n = ((w + 63) / tw) * ((h + 31) / th) * 10;
    if ((u32)((u32)(n * 8) + (u32)gDisplayListHead + 14 * 8) >= (u32)gGfxPools[gGfxPoolIndex].end) {
        gGfxPools[gGfxPoolIndex].ptr = gDisplayListHead;
        GfxPool_Grow(&gGfxPools[gGfxPoolIndex], n + 14);
        gDisplayListHead = gGfxPools[gGfxPoolIndex].ptr;
    }
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, G_CYC_COPY);
    gDPSetRenderMode(gDisplayListHead++, G_RM_NOOP, G_RM_NOOP2);
    gDPSetTextureLUT(gDisplayListHead++, G_TT_RGBA16);
    gDPSetTexturePersp(gDisplayListHead++, G_TP_NONE);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_POINT);
    gDPLoadTLUT_pal256(gDisplayListHead++, gBgPalette);
    timg += 0x200;
    for (x = 0; x < w; x += tw) {
        for (y = 0; y < h; y += th) {
            gDPLoadTextureTile(gDisplayListHead++, timg, G_IM_FMT_CI, G_IM_SIZ_8b, w, h, x, y, x + tw - 1, y + th - 1, 0,
                               G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOMASK,
                               G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(gDisplayListHead++, x << 2, y << 2, (x + tw - 1) << 2, (y + th - 1) << 2,
                                G_TX_RENDERTILE, x << 5, y << 5, 4 << 10, 1 << 10);
        }
    }
    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_BILERP);
}

void Draw2D_SetColor(s8 r, s8 g, s8 b) {
    gDraw2DColorR = r;
    gDraw2DColorG = g;
    gDraw2DColorB = b;
}

void Draw2D_Begin(void) {
    GFX_RESERVE(3);
    gSPDisplayList(gDisplayListHead++, gDraw2DSetupDL);
    gDPPipeSync(gDisplayListHead++);
    gDPSetPrimColor(gDisplayListHead++, 0, 0, (u8)gDraw2DColorR, (u8)gDraw2DColorG, (u8)gDraw2DColorB, 0xFF);
}

void Image_DrawRGBA16(s32 x, s32 y, s32 timg, s32 w, s32 h) {
    if (w >= -x && h >= -y && x < gScreen.width && y < gScreen.height) {
        Image_DrawRGBA16Scaled(x, y, timg, w, h, 1.0f, 1.0f);
    }
}

void Image_DrawRGBA16Scaled(s32 px, s32 py, s32 timg, s32 w, s32 h, f32 sx, f32 sy) {
    s32 n;
    s32 x;
    s32 y;
    s32 tw;
    s32 th;
    f32 dsdx;
    f32 dtdy;

    tw = 64;
    th = 32;
    n = ((w + 63) / tw) * ((h + 31) / th) * 10;
    dsdx = (1.0f / sx) * 1024.0f;
    dtdy = (1.0f / sy) * 1024.0f;
    GFX_RESERVE(n);
    for (x = 0; x < w; x += tw) {
        if (w - x < tw) {
            tw = w - x;
        }
        th = 32;
        for (y = 0; y < h; y += th) {
            if (h - y < th) {
                th = h - y;
            }
            gDPLoadTextureTile(gDisplayListHead++, timg, G_IM_FMT_RGBA, G_IM_SIZ_16b, w, h, x, y, x + tw - 1, y + th - 1, 0,
                               G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOMASK,
                               G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(gDisplayListHead++, (px + (s32)(sx * x)) << 2, (py + (s32)(sy * y)) << 2,
                                (px + (s32)(sx * x) + (s32)(sx * tw)) << 2, (py + (s32)(sy * y) + (s32)(sy * th)) << 2,
                                G_TX_RENDERTILE, x << 5, y << 5, (u32)dsdx, (u32)dtdy);
        }
    }
}

void Image_BeginCI8(void) {
    GFX_RESERVE(1);
    gSPDisplayList(gDisplayListHead++, gDrawCI8SetupDL);
}

void Image_DrawCI8Scaled(s32 px, s32 py, u32 timg, s32 w, s32 h, f32 sx, f32 sy) {
    s32 n;
    s32 x;
    s32 y;
    s32 tw;
    s32 th;
    f32 dsdx;
    f32 dtdy;

    tw = 64;
    th = 32;
    dsdx = (1.0f / sx) * 1024.0f;
    dtdy = (1.0f / sy) * 1024.0f;
    n = ((w + 63) / tw) * ((h + 31) / th) * 10;
    GFX_RESERVE(n + 8);
    gDPLoadTLUT_pal256(gDisplayListHead++, timg);
    gDPSetTextureLUT(gDisplayListHead++, G_TT_RGBA16);
    timg += 0x200;
    for (x = 0; x < w; x += tw) {
        if (w - x < tw) {
            tw = w - x;
        }
        th = 32;
        for (y = 0; y < h; y += th) {
            if (h - y < th) {
                th = h - y;
            }
            gDPLoadTextureTile(gDisplayListHead++, timg, G_IM_FMT_CI, G_IM_SIZ_8b, w, h, x, y, x + tw - 1, y + th - 1, 0,
                               G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOMASK,
                               G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(gDisplayListHead++, (px + (s32)(sx * x)) << 2, (py + (s32)(sy * y)) << 2,
                                (px + (s32)(sx * x) + (s32)(sx * tw)) << 2, (py + (s32)(sy * y) + (s32)(sy * th)) << 2,
                                G_TX_RENDERTILE, x << 5, y << 5, (u32)dsdx, (u32)dtdy);
        }
    }
    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
}

void Image_BeginIA4(void) {
    GFX_RESERVE(1);
    gSPDisplayList(gDisplayListHead++, gDrawIA4SetupDL);
}

void Image_DrawIA4Scaled(s32 px, s32 py, u32 timg, s32 w, s32 h, f32 sx, f32 sy) {
    s32 n;
    s32 x;
    s32 y;
    s32 tw;
    s32 th;
    f32 dsdx;
    f32 dtdy;

    tw = 64;
    th = 32;
    n = ((w + 63) / tw) * ((h + 63) / tw) * 10;
    dsdx = (1.0f / sx) * 1024.0f;
    dtdy = (1.0f / sy) * 1024.0f;
    GFX_RESERVE(n);
    for (x = 0; x < w; x += tw) {
        if (w - x < tw) {
            tw = w - x;
        }
        th = 32;
        for (y = 0; y < h; y += th) {
            if (h - y < th) {
                th = h - y;
            }
            gDPLoadTextureTile_4b(gDisplayListHead++, timg, G_IM_FMT_IA, w, h, x, y, x + tw - 1, y + th - 1, 0,
                                  G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, G_TX_NOMASK, G_TX_NOMASK,
                                  G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(gDisplayListHead++, (px + (s32)(sx * x)) << 2, (py + (s32)(sy * y)) << 2,
                                (px + (s32)(sx * x) + (s32)(sx * tw)) << 2, (py + (s32)(sy * y) + (s32)(sy * th)) << 2,
                                G_TX_RENDERTILE, x << 5, y << 5, (u32)dsdx, (u32)dtdy);
        }
    }
}

void Draw2D_BeginPrim(s32 r, s32 g, s32 b, s32 a) {
    GFX_RESERVE(3);
    gDPPipeSync(gDisplayListHead++);
    gDPSetPrimColor(gDisplayListHead++, 0, 0, r, g, b, a);
    gSPDisplayList(gDisplayListHead++, gDraw2DPrimDL);
}
