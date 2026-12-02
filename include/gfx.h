#ifndef GFX_H
#define GFX_H

#include "PR/mbi.h"
#include "math.h"

/* Display-list pool: a fixed head buffer plus chunks allocated on demand (one pool per frame). */
typedef struct {
    /* 0x000 */ Gfx *ptr;
    /* 0x004 */ Gfx *end;
    /* 0x008 */ Gfx head[0x41];
    /* 0x210 */ Gfx *chunks[0x41];
    /* 0x314 */ u32 capacity;
    /* 0x318 */ u32 chunkCount;
    /* 0x31C */ u8 pad31C[4];
} GfxPool; /* size = 0x320 */

/* Vertex pool: one per frame buffer, growing in chunks as needed. */
typedef struct {
    /* 0x00 */ Vtx *ptr;
    /* 0x04 */ Vtx *end;
    /* 0x08 */ Vtx *chunks[0x20];
    /* 0x88 */ u32 capacity;
    /* 0x8C */ u32 chunkCount;
} VtxPool; /* size = 0x90 */

/* Matrix/viewport/light pool: one per frame buffer, growing in chunks as needed. */
typedef struct {
    /* 0x00 */ Mtx *ptr;
    /* 0x04 */ Mtx *end;
    /* 0x08 */ Mtx *chunks[0x20];
    /* 0x88 */ u32 capacity;
    /* 0x8C */ u32 chunkCount;
} MtxPool; /* size = 0x90 */

/* Texture header: format 0 RGBA16, 1 I8, 3 RGBA32, 4 CI8 (palette + image). */
typedef struct {
    /* 0x00 */ u8 width;
    /* 0x01 */ u8 height;
    /* 0x02 */ u8 format;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ void *data;
} Texture; /* size = 0x8 */

/* Global renderer, screen, camera, frustum and frame-stats block (gScreen at 0x800F20F4). */
typedef struct {
    /* 0x00 */ u8 lightsEnabled;    /* 3D scene active for the current frame */
    /* 0x01 */ u8 lowRes;           /* 1 = 320x240 race mode, 0 = 640x480 menu mode */
    /* 0x02 */ u8 colorShift;       /* right-shift applied to light/vertex colors */
    /* 0x03 */ u8 numLights;
    /* 0x04 */ u8 lightsDirty;
    /* 0x05 */ u8 pad05;
    /* 0x06 */ u16 width;
    /* 0x08 */ u16 height;
    /* 0x0A */ u8 clearColor[3];    /* also used as fog color in Gfx_BeginScene */
    /* 0x0D */ u8 pad0D;
    /* 0x0E */ u8 bgAlpha;
    /* 0x0F */ u8 pad0F;
    /* 0x10 */ void *bgImage;
    /* 0x14 */ s16 vpX;
    /* 0x16 */ s16 vpY;
    /* 0x18 */ u16 vpW;
    /* 0x1A */ u16 vpH;
    /* 0x1C */ f32 near;
    /* 0x20 */ f32 farClip;         /* far * farScale */
    /* 0x24 */ f32 farScale;
    /* 0x28 */ f32 far;
    /* 0x2C */ f32 fov;
    /* 0x30 */ f32 aspect;
    /* 0x34 */ f32 secHalfFov;      /* 1 / cos(fov / 2) */
    /* 0x38 */ f32 negTanHalfFovX;  /* -tan(fov / 2) */
    /* 0x3C */ f32 negTanHalfFovY;  /* -tan((fov / 2) / aspect) */
    /* 0x40 */ f32 farHalfWidth;    /* negTanHalfFovX * farClip */
    /* 0x44 */ Mtx34f viewMtx;
    /* 0x74 */ Mtx *projMtx;
    /* 0x78 */ Mtx *viewMtxRsp;
    /* 0x7C */ Vp *vp;
    /* 0x80 */ s32 initFlag0;       /* set to 1 in Screen_Init, otherwise unread */
    /* 0x84 */ s32 initFlag1;       /* set to 1 in Screen_Init, otherwise unread */
    /* 0x88 */ s32 sceneTris;       /* triangles submitted by SceneNode_DrawMesh this frame */
    /* 0x8C */ s32 builtTris;       /* triangles built by Mesh_BuildDisplayList this frame */
    /* 0x90 */ s32 frameCount;
} ScreenState; /* size = 0x94 */

extern void *gBgBuffer;

extern GfxPool gGfxPools[2];  /* display-list pools, one per frame */
extern VtxPool gVtxPools[2];  /* vertex pools, one per frame */
extern MtxPool gMtxPools[2];  /* matrix pools, one per frame */
extern s32 gGfxPoolIndex;     /* index of the current frame's pool */
extern Gfx *gDisplayListHead; /* display-list write pointer */
extern Vtx *gVtxHead;         /* vertex write pointer */
extern Mtx *gMtxHead;         /* matrix write pointer */
extern ScreenState gScreen;

void GfxPool_Grow(GfxPool *pool, u32 required);
void MtxPool_Grow(MtxPool *pool, u32 required);

/* Makes room for n more commands in the current pool before writing them.
 * n is not parenthesized in the pointer sum: GFX_RESERVE(n + 8) must stay (gfx + n) + 8 to match. */
#define GFX_RESERVE(n)                                                               \
    if ((u32)(gDisplayListHead + n) >= (u32)gGfxPools[gGfxPoolIndex].end) {          \
        gGfxPools[gGfxPoolIndex].ptr = gDisplayListHead;                             \
        GfxPool_Grow(&gGfxPools[gGfxPoolIndex], (n));                                \
        gDisplayListHead = gGfxPools[gGfxPoolIndex].ptr;                             \
    }

/* Makes room for n more 64-byte Mtx slots in the current matrix pool before writing them. */
#define MTX_RESERVE(n)                                                               \
    if ((u32)(gMtxHead + n) >= (u32)gMtxPools[gGfxPoolIndex].end) {                  \
        gMtxPools[gGfxPoolIndex].ptr = gMtxHead;                                     \
        MtxPool_Grow(&gMtxPools[gGfxPoolIndex], (n));                                \
        gMtxHead = gMtxPools[gGfxPoolIndex].ptr;                                     \
    }

#endif
