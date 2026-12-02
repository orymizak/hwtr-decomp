#include "common.h"
#include "gfx.h"
#include "math.h"
#include "include_asm.h"

#define SCREEN_BG_BUFFER_SIZE 0x4B200

extern char sScreenBgExt[];
extern s32 nuGfxCfb_ptr;

void *Memory_Alloc(u32 size);
void Memory_Free(void *ptr);
s32 File_Load(char *name, void *dst);
char *strcpy(char *dst, const char *src);
char *strcat(char *dst, const char *src);
void Gfx_Init(void);
void Light_SetCount(void);
void Light_SetAmbient(u8 arg0, u8 arg1, u8 arg2);
void Light_SetDir(s32 arg0, u8 arg1, u8 arg2, u8 arg3);
void Light_SetColor(s32 arg0, u8 arg1, u8 arg2, u8 arg3);
void Light_Reset(void);
void Camera_CalcFrustum(void);
void Gfx_SetViewport(void);
void Gfx_BeginScene(void);
void Video_SetHighRes(void);
void Gfx_ClearFrame(u8 arg0, u8 arg1, u8 arg2, u16 arg3, u16 arg4);
void Bg_SetPalette(void *arg0);
void Bg_FadePalette(f32 arg0, void *arg1);
void Bg_DrawImage(void *arg0, s32 arg1, s32 arg2);
void SortQueue_Init(void);
void SortQueue_Shutdown(void);
void SortQueue_Flush(void);
void SortQueue_Swap(void);
void GfxPools_Swap(s32 arg0);
void EnvMap_Capture(s32 cfb, u16 w, u16 h);
void Gfx_FlipFrameParity(void);
Mtx *Mtx_New(Mtx34f *m);
u8 Screen_BeginFrame(s32 arg0);
void Camera_SetProjection(f32 arg0, f32 arg1, f32 arg2, f32 arg3);

s32 Screen_InitGfx(void) {
    Gfx_Init();
    return 1;
}

s32 Screen_Init(void) {
    gScreen.lightsDirty = 1;
    gScreen.lowRes = 1;
    gScreen.bgAlpha = 0xFF;
    gScreen.vpW = 320;
    gScreen.lightsEnabled = 0;
    gScreen.colorShift = 0;
    gScreen.clearColor[0] = 0;
    gScreen.clearColor[1] = 0;
    gScreen.clearColor[2] = 0;
    gScreen.bgImage = NULL;
    gScreen.vpX = 0;
    gScreen.vpY = 0;
    gScreen.vpH = 240;
    gScreen.projMtx = NULL;
    gScreen.viewMtxRsp = NULL;
    gScreen.vp = NULL;
    gScreen.near = 1.0f;
    gScreen.far = 1000.0f;
    gScreen.farScale = 1.0f;
    gScreen.farClip = 1e7f;
    gScreen.fov = 1.09f;
    gScreen.aspect = 1.33333302f;
    Camera_CalcFrustum();
    Light_Reset();
    SortQueue_Init();
    gScreen.initFlag0 = 1;
    gScreen.initFlag1 = 1;
    gScreen.sceneTris = 0;
    gScreen.builtTris = 0;
    gScreen.frameCount = 0;
    Video_SetHighRes();
    return 1;
}

s32 Screen_Shutdown(void) {
    SortQueue_Shutdown();
    return 1;
}

void Screen_SetClearColor(u8 arg0, u8 arg1, u8 arg2) {
    gScreen.clearColor[0] = arg0;
    gScreen.clearColor[1] = arg1;
    gScreen.clearColor[2] = arg2;
}

    /* TODO (Clean version): [evaluated 2026-11-18: 255.0f changes the ROM; the original divides
    in double precision]
    The alpha scaling calculation `alpha / 255.0` uses a double-precision float literal by default. 
    It should be explicitly typed as a single-precision float (`alpha / 255.0f`) to avoid 
    unnecessary type-promotion overhead on MIPS hardware.
    */
void Screen_SetBgAlpha(u8 alpha) {
    u8 *current = &gScreen.bgAlpha;

    if (alpha != *current && gScreen.bgImage != NULL) {
        *current = alpha;
        Bg_FadePalette(alpha / 255.0, gScreen.bgImage);
    }
}

    /* TODO (Clean version): [evaluated 2026-11-18: design note on the original allocation;
    no code change possible while matching]
    Allocating a large fixed-size background buffer (`SCREEN_BG_BUFFER_SIZE` / ~300 KB) 
    dynamically on demand can lead to heap fragmentation if done repeatedly. 
    It should ideally be allocated once during system startup or managed via a dedicated 
    static texture/framebuffer pool.
    */
s32 Screen_AllocBg(void) {
    if (gBgBuffer == NULL) {
        gBgBuffer = Memory_Alloc(SCREEN_BG_BUFFER_SIZE);
    }
    return gBgBuffer != NULL;
}

s32 Screen_FreeBg(void) {
    if (gBgBuffer != NULL) {
        Memory_Free(gBgBuffer);
        gBgBuffer = NULL;
        gScreen.bgImage = NULL;
    }
    return 1;
}

s32 Screen_LoadBg(char *name) {
    char buf[0x20];
    void **p;

    if (gBgBuffer == NULL) {
        return 0;
    }
    if (name != NULL) {
        strcpy(buf, name);
        strcat(buf, sScreenBgExt);
        name = buf;
        p = &gScreen.bgImage;
        if (*p == NULL) {
            *p = gBgBuffer;
        }
        if (File_Load(name, *p) == 0) {
            *p = NULL;
            Bg_SetPalette(NULL);
            gScreen.bgAlpha = 0xFF;
            return 0;
        }
    } else {
        void **q = &gScreen.bgImage;
        if (*q != NULL) {
            *q = NULL;
        }
    }
    Bg_SetPalette(gScreen.bgImage);
    gScreen.bgAlpha = 0xFF;
    return 1;
}

s32 Screen_BeginFrameDefault(void) {
    return Screen_BeginFrame(0);
}

u8 Screen_BeginFrame(s32 arg0) {
    Gfx_ClearFrame(gScreen.clearColor[0], gScreen.clearColor[1], gScreen.clearColor[2], gScreen.width, gScreen.height);
    if (gScreen.bgImage != NULL) {
        Bg_DrawImage(gScreen.bgImage, 640, 480);
    }
    Gfx_BeginScene();
    return 1;
}

s32 Screen_EndFrame(void) {
    SortQueue_Flush();
    SortQueue_Swap();

    GFX_RESERVE(2);
    gDPFullSync(gDisplayListHead++);
    gSPEndDisplayList(gDisplayListHead++);
    EnvMap_Capture(nuGfxCfb_ptr, gScreen.width, gScreen.height);
    GfxPools_Swap(1);
    gScreen.lightsEnabled = 0;
    gScreen.projMtx = NULL;
    gScreen.viewMtxRsp = NULL;
    gScreen.vp = NULL;
    gScreen.lightsDirty = 1;
    gScreen.sceneTris = 0;
    gScreen.builtTris = 0;
    gScreen.frameCount++;
    Gfx_FlipFrameParity();
    return 1;
}

s32 Screen_FlushFrame(void) {
    SortQueue_Flush();
    SortQueue_Swap();

    GFX_RESERVE(2);
    gDPFullSync(gDisplayListHead++);
    gSPEndDisplayList(gDisplayListHead++);
    GfxPools_Swap(0);
    gScreen.lightsDirty = 1;
    gScreen.lightsEnabled = 0;
    gScreen.projMtx = NULL;
    gScreen.viewMtxRsp = NULL;
    gScreen.vp = NULL;
    gScreen.sceneTris = 0;
    gScreen.builtTris = 0;
    return 1;
}

u16 Screen_GetWidth(void) {
    return gScreen.width;
}

u16 Screen_GetHeight(void) {
    return gScreen.height;
}

void Screen_SetViewport(s16 x, s16 y, s16 width, s16 height) {
    gScreen.vpX = x;
    gScreen.vpW = width;
    gScreen.vpH = height;
    gScreen.vpY = (gScreen.height - y) - height;
    Gfx_SetViewport();
}

    /* TODO (Clean version): [evaluated 2026-11-18: the address now uses OS_K0_TO_PHYSICAL; a
    separate helper function would add code to the ROM]
    Passing model-view matrices through custom transformation pipelines (`Mtx_New`) 
    and manually writing low-level display list commands with hardware offsets (`0xDA380003`) 
    should be encapsulated into a clean matrix stack helper (e.g., `Matrix_LoadModelView(...)`).
    */
void Camera_Apply(Mtx34f *m) {
    Mtx34f t;
    gScreen.viewMtx = *m;
    t = *m;
    gScreen.viewMtxRsp = Mtx_New(&t);
    GFX_RESERVE(1);
    gSPMatrix(gDisplayListHead++, (u32)gScreen.viewMtxRsp - 0x80000000, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
}

/* Projection scale factors (double literals, as in the original arithmetic). */
#define CAM_FOV_SCALE 1.04      /* every perspective */
#define CAM_RACE_FAR_SCALE 1.2  /* race view: farther clip plane */
#define CAM_RACE_FOV_SCALE 1.15 /* race view: wider field of view */
void Camera_SetPerspective(f32 near, f32 far, f32 fov, f32 aspect) {
    Camera_SetProjection(near, far, fov * CAM_FOV_SCALE, aspect);
}

void Camera_SetPerspectiveRace(f32 near, f32 far, f32 fov, f32 aspect) {
    Camera_SetProjection(near, far * CAM_RACE_FAR_SCALE, fov * CAM_RACE_FOV_SCALE, aspect);
}

void Camera_SetProjection(f32 arg0, f32 arg1, f32 arg2, f32 arg3) {
    s32 changedA;
    s32 changedB;

    gScreen.near = arg0;
    gScreen.aspect = arg3;
    changedA = gScreen.fov != arg2;
    changedB = gScreen.far != arg1;
    if (changedA | changedB) {
        gScreen.far = arg1;
        gScreen.fov = arg2;
        Camera_CalcFrustum();
    }
}

void Screen_SetAmbient(u8 arg0, u8 arg1, u8 arg2) {
    Light_SetAmbient(arg0, arg1, arg2);
}

void Screen_SetLightDir(s32 arg0, u8 arg1, u8 arg2, u8 arg3) {
    Light_SetDir(arg0, arg1, arg2, arg3);
}

void Screen_SetLightColor(s32 arg0, u8 arg1, u8 arg2, u8 arg3) {
    Light_SetColor(arg0, arg1, arg2, arg3);
}

void Screen_ApplyLights(void) {
    Light_SetCount();
}

void Screen_SetColorShift(u8 arg0) {
    if (arg0 == 1) {
        gScreen.colorShift = 2;
    } else {
        gScreen.colorShift = 0;
    }
}
