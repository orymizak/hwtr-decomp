#include "common.h"
#include "ultra64.h"
#include "nusys.h"
#include "gfx.h"

extern Lights7 gLights;
extern Vec3f gDefaultLightDirs[6];
extern void (*nuGfxSwapCfbFunc)(NUScTask *);
extern void (*gGfxTaskEndFunc)(NUScTask *);
extern s32 nuGfxDisplay;
extern volatile s32 nuGfxTaskSpool;
extern u32 nuGfxCfbCounter;
extern u32 nuGfxCfbNum;
extern void **nuGfxCfb;
extern void *nuGfxCfb_ptr;
extern s32 gViModeIndex;
extern OSViMode osViModeTable[];
extern u16 gGfxLastTaskFlags;
extern void *gGfxCfbPtrs[2];
extern u64 *gGfxUcodeTable[12];
extern u64 **gGfxUcodePtr;
extern Gfx gGfxInitDLPhys[];
extern char sEnvMapDefaultName[];
extern NUScTask gGfxTasks[10];
extern NUScTask *gGfxTaskPtr;
extern s16 gGfxTaskDoneMsg;
extern s16 gGfxTaskSwapMsg;
extern OSThread gGfxEventThread;
extern OSMesg gGfxEventMesgBuf[8];
extern OSMesgQueue gGfxEventMesgQ;
extern u64 gRspDramStack[];
extern u8 gRdpFifoBuf[];
extern u64 gRspYieldBuf[];
extern void *gZBuffer;

void Gfx_EventThread(void *arg);
void Gfx_StartEventThread(void);
void Gfx_UpdateLights(void);
void Gfx_SetLightColor(s32 arg0);
void Gfx_SetupRDP(s32 w, s32 h);
void Gfx_SetViewport(void);
void Gfx_SetPerspective(u8 clipFar);
void Gfx_ClearFrame(s32 r, s32 g, s32 b, s32 w, s32 h);
void Light_Reset(void);
void Screen_SetAmbient(u8 r, u8 g, u8 b);
void Screen_SetLightDir(s32 idx, u8 x, u8 y, u8 z);
void Screen_SetLightColor(s32 idx, u8 r, u8 g, u8 b);
void Screen_ApplyLights();
void Screen_SetViewport(s32 x, s32 y, s32 w, s32 h);
void EnvMap_LoadStatic(char *name);
void EnvMap_CreateDynamic(void);
void World_SetupLod(s32 a, s32 b);
s32 GfxPools_Shutdown(void);
void nuGfxThreadStart(void);
void nuGfxSetCfb(void *cfbPtrs, s32 num);
void nuGfxSwapCfbFuncSet(void *func);
void nuGfxSwapCfb(void);
void nuGfxDisplayOn(void);
void nuGfxDisplayOff(void);
void nuGfxRetraceWait(s32 count);
s32 nuGfxTaskAllEndWait(void);

void Gfx_EventThread(void *arg) {
    NUScTask *msg;
    u32 mask;

    osCreateMesgQueue(&gGfxEventMesgQ, gGfxEventMesgBuf, 8);
    while (1) {
        osRecvMesg(&gGfxEventMesgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
        switch (*(s16 *)msg->msg) {
            case 4:
                if (nuGfxSwapCfbFunc != NULL) {
                    nuGfxSwapCfbFunc(msg);
                }
                if (nuGfxDisplay & 0x80) {
                    osViBlack(0);
                    nuGfxDisplay = 1;
                }
                break;
            case 8:
                if (gGfxTaskEndFunc != NULL) {
                    gGfxTaskEndFunc(msg);
                }
                break;
            default:
                continue;
        }
        mask = osSetIntMask(1);
        nuGfxTaskSpool--;
        osSetIntMask(mask);
    }
}

void Gfx_StartEventThread(void) {
    u32 i;

    gGfxTaskDoneMsg = 8;
    gGfxTaskSwapMsg = 4;
    nuGfxTaskSpool = 0;
    nuGfxDisplayOff();
    osCreateThread(&gGfxEventThread, 5, Gfx_EventThread, 0, gGfxEventMesgBuf, 0x3C);
    osStartThread(&gGfxEventThread);
    for (i = 0; i < 10; i++) {
        gGfxTasks[i].next = &gGfxTasks[i + 1];
        gGfxTasks[i].msgQ = &gGfxEventMesgQ;
        gGfxTasks[i].list.t.type = M_GFXTASK;
        gGfxTasks[i].list.t.flags = 0;
        gGfxTasks[i].list.t.ucode_boot = (u64 *)rspbootTextStart;
        gGfxTasks[i].list.t.ucode_boot_size = (u8 *)rspbootTextEnd - (u8 *)rspbootTextStart;
        gGfxTasks[i].list.t.ucode_size = SP_UCODE_SIZE;
        gGfxTasks[i].list.t.ucode_data_size = SP_UCODE_DATA_SIZE;
        gGfxTasks[i].list.t.dram_stack = gRspDramStack;
        gGfxTasks[i].list.t.dram_stack_size = SP_DRAM_STACK_SIZE8;
        gGfxTasks[i].list.t.output_buff = (u64 *)gRdpFifoBuf;
        gGfxTasks[i].list.t.output_buff_size = (u64 *)(gRdpFifoBuf + 0x8000); /* end of the buffer */
        gGfxTasks[i].list.t.yield_data_ptr = gRspYieldBuf;
        gGfxTasks[i].list.t.yield_data_size = OS_YIELD_DATA_SIZE;
        gGfxTasks[i].msgQ = &gGfxEventMesgQ;
    }
    gGfxTasks[9].next = &gGfxTasks[0];
    gGfxTaskPtr = &gGfxTasks[0];
}

/* Queues an RSP graphics task for dl (ucode pair ucode); flag bit 0 also flips to the next frame buffer. */
void Gfx_SendTask(Gfx *dl, s32 size, s32 ucode, u32 flags) {
    NUScTask *t;
    u16 f;
    u32 mask;
    u32 next;

    t = gGfxTaskPtr;
    t->list.t.data_ptr = (u64 *)dl;
    t->list.t.data_size = size;
    t->list.t.flags = flags >> 16;
    t->list.t.ucode = gGfxUcodePtr[ucode * 2];
    t->list.t.ucode_data = gGfxUcodePtr[ucode * 2 + 1];
    t->flags = flags & 0xFFFF;
    t->framebuffer = nuGfxCfb_ptr;
    f = gGfxLastTaskFlags;
    if (f & 4) {
        gGfxLastTaskFlags = f ^ 4;
        t->list.t.flags |= OS_TASK_DP_WAIT;
    }
    gGfxLastTaskFlags = flags;
    if (flags & 1) {
        next = (nuGfxCfbCounter + 1) % nuGfxCfbNum;
        gGfxTaskPtr->msg = &gGfxTaskSwapMsg;
        nuGfxCfbCounter = next;
        nuGfxCfb_ptr = nuGfxCfb[next];
    } else {
        gGfxTaskPtr->msg = &gGfxTaskDoneMsg;
    }
    mask = osSetIntMask(1);
    nuGfxTaskSpool++;
    osSetIntMask(mask);
    osWritebackDCacheAll();
    osSendMesg(&nusched.graphicsRequestMQ, gGfxTaskPtr, OS_MESG_BLOCK);
    gGfxTaskPtr = gGfxTaskPtr->next;
}

s32 Gfx_Init(void) {
    Gfx dl[0x101];
    NUScTask *t;
    u16 f;
    u32 mask;

    osViBlack(1);
    osViSetMode(&osViModeTable[gViModeIndex + OS_VI_NTSC_HAF1]);
    osViSetSpecialFeatures(0x5A);
    osViBlack(0);
    gScreen.width = 640;
    gScreen.height = 480;
    nuGfxThreadStart();
    nuGfxSetCfb(gGfxCfbPtrs, 2);
    gZBuffer = (void *)0x8023E000;
    nuGfxSwapCfbFuncSet(nuGfxSwapCfb);
    gGfxUcodePtr = gGfxUcodeTable;
    Gfx_StartEventThread();
    t = gGfxTaskPtr;
    f = gGfxLastTaskFlags;
    gSPDisplayList(&dl[0], gGfxInitDLPhys);
    gDPFullSync(&dl[1]);
    gSPEndDisplayList(&dl[2]);
    t->list.t.data_ptr = (u64 *)dl;
    t->list.t.data_size = 0x18;
    t->list.t.flags = 0;
    t->list.t.ucode = gGfxUcodePtr[0];
    t->list.t.ucode_data = gGfxUcodePtr[1];
    t->flags = 0;
    t->framebuffer = nuGfxCfb_ptr;
    if (f & 4) {
        gGfxLastTaskFlags = f ^ 4;
        t->list.t.flags |= OS_TASK_DP_WAIT;
    }
    gGfxLastTaskFlags = 0;
    gGfxTaskPtr->msg = &gGfxTaskDoneMsg;
    mask = osSetIntMask(1);
    nuGfxTaskSpool++;
    osSetIntMask(mask);
    osWritebackDCacheAll();
    osSendMesg(&nusched.graphicsRequestMQ, gGfxTaskPtr, OS_MESG_BLOCK);
    gGfxTaskPtr = gGfxTaskPtr->next;
    nuGfxTaskAllEndWait();
    return 1;
}

void Light_SetCount(s32 a) {
    u8 *p;

    if (a == 0) {
        a = 1;
    }
    p = &gScreen.numLights;
    if ((*p != a) | (gScreen.lightsDirty == 1)) {
        *p = a;
        gScreen.lightsDirty = 1;
        if (gScreen.lightsEnabled == 1) {
            Gfx_UpdateLights();
        }
    }
}

void Light_SetAmbient(u8 r, u8 g, u8 b) {
    if (gLights.a.l.col[0] != r) {
        gLights.a.l.col[0] = r;
        gScreen.lightsDirty = 1;
    }
    if (gLights.a.l.col[1] != g) {
        gLights.a.l.col[1] = g;
        gScreen.lightsDirty = 1;
    }
    if (gLights.a.l.col[2] != b) {
        gLights.a.l.col[2] = b;
        gScreen.lightsDirty = 1;
    }
    if (gLights.a.l.colc[0] != r) {
        gLights.a.l.colc[0] = r;
        gScreen.lightsDirty = 1;
    }
    if (gLights.a.l.colc[1] != g) {
        gLights.a.l.colc[1] = g;
        gScreen.lightsDirty = 1;
    }
    if (gLights.a.l.colc[2] != b) {
        gLights.a.l.colc[2] = b;
        gScreen.lightsDirty = 1;
    }
}

void Light_SetDir(s32 i, u8 a, u8 b, u8 c) {
    if (gLights.l[i].l.dir[0] != a) {
        gLights.l[i].l.dir[0] = a;
        gScreen.lightsDirty = 1;
    }
    if (gLights.l[i].l.dir[1] != b) {
        gLights.l[i].l.dir[1] = b;
        gScreen.lightsDirty = 1;
    }
    if (gLights.l[i].l.dir[2] != c) {
        gLights.l[i].l.dir[2] = c;
        gScreen.lightsDirty = 1;
    }
}

void Light_SetColor(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    if ((gScreen.lightsEnabled == 1) & (gScreen.lightsDirty == 0)) {
        gLights.l[arg0].l.col[0] = arg1;
        gLights.l[arg0].l.col[1] = arg2;
        gLights.l[arg0].l.col[2] = arg3;
        gLights.l[arg0].l.colc[0] = arg1;
        gLights.l[arg0].l.colc[1] = arg2;
        gLights.l[arg0].l.colc[2] = arg3;
        Gfx_SetLightColor(arg0);
    }
    if (gLights.l[arg0].l.col[0] != (u8)arg1) {
        gLights.l[arg0].l.col[0] = arg1;
        gScreen.lightsDirty = 1;
    }
    if (gLights.l[arg0].l.col[1] != (u8)arg2) {
        gLights.l[arg0].l.col[1] = arg2;
        gScreen.lightsDirty = 1;
    }
    if (gLights.l[arg0].l.col[2] != (u8)arg3) {
        gLights.l[arg0].l.col[2] = arg3;
        gScreen.lightsDirty = 1;
    }
    if (gLights.l[arg0].l.colc[0] != (u8)arg1) {
        gLights.l[arg0].l.colc[0] = arg1;
        gScreen.lightsDirty = 1;
    }
    if (gLights.l[arg0].l.colc[1] != (u8)arg2) {
        gLights.l[arg0].l.colc[1] = arg2;
        gScreen.lightsDirty = 1;
    }
    if (gLights.l[arg0].l.colc[2] != (u8)arg3) {
        gLights.l[arg0].l.colc[2] = arg3;
        gScreen.lightsDirty = 1;
    }
}

/* Resets the six light slots from gDefaultLightDirs (level 100 >> colorShift) after setting 20/20/20 ambient. */
void Light_Reset(void) {
    s32 i;

    Screen_ApplyLights(6);
    Screen_SetAmbient(0x14, 0x14, 0x14);
    gScreen.lightsDirty = 1;
    for (i = 0; i < 6; i++) {
        Screen_SetLightDir(i, gDefaultLightDirs[i].x, gDefaultLightDirs[i].y, gDefaultLightDirs[i].z);
        Screen_SetLightColor(i, 100 >> gScreen.colorShift, 100 >> gScreen.colorShift, 100 >> gScreen.colorShift);
    }
}

void Gfx_SetAllLightColors(s32 a, s32 b, s32 c) {
    s32 color;

    color = (a << 24) + ((b & 0xFF) << 16) + ((c & 0xFF) << 8);
    GFX_RESERVE(12);
    gSPLightColor(gDisplayListHead++, LIGHT_1, color);
    gSPLightColor(gDisplayListHead++, LIGHT_2, color);
    gSPLightColor(gDisplayListHead++, LIGHT_3, color);
    gSPLightColor(gDisplayListHead++, LIGHT_4, color);
    gSPLightColor(gDisplayListHead++, LIGHT_5, color);
    gSPLightColor(gDisplayListHead++, LIGHT_6, color);
}

void Gfx_UpdateLights(void) {
    Lights7 *lights;
    s32 i;

    if (gScreen.lightsDirty) {
        MTX_RESERVE(2);
        lights = (Lights7 *)gMtxHead;
        gMtxHead += 2;
        *lights = gLights;
        GFX_RESERVE(gScreen.numLights + 2);
        for (i = 0; i < gScreen.numLights; i++) {
            gSPLight(gDisplayListHead++, &lights->l[i], i + 1);
        }
        gSPLight(gDisplayListHead++, &lights->a, gScreen.numLights + 1);
        gSPNumLights(gDisplayListHead++, gScreen.numLights);
        gScreen.lightsDirty = 0;
    }
}

void Gfx_SetNumLights(void) {
    u8 n = gScreen.numLights;

    GFX_RESERVE(1);
    gSPNumLights(gDisplayListHead++, n);
}

void Gfx_SetLightColor(s32 arg0) {
    GFX_RESERVE(2);
    gMoveWd(gDisplayListHead++, G_MW_LIGHTCOL, arg0,
            (gLights.l[arg0].l.col[0] << 24) + (gLights.l[arg0].l.col[1] << 16) + (gLights.l[arg0].l.col[2] << 8));
    gMoveWd(gDisplayListHead++, G_MW_LIGHTCOL, arg0 + 4,
            (gLights.l[arg0].l.col[0] << 24) + (gLights.l[arg0].l.col[1] << 16) + (gLights.l[arg0].l.col[2] << 8));
}

void Mtx_New(s32 arg0);
void Gfx_SetLookAt(void) {
    Mtx *m;
    LookAt *l;

    m = ((Mtx *(*)(void))Mtx_New)();
    MTX_RESERVE(1);
    GFX_RESERVE(1);
    guLookAtReflect(m, (LookAt *)gMtxHead, 50.0f, 0.0f, 400.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
    l = (LookAt *)gMtxHead;
    gSPLookAt(gDisplayListHead++, l);
    gMtxHead = (Mtx *)l + 1;
}

s32 *Mtx_FromF34(f32 src[3][4], s32 *dst);
void Mtx_New(s32 src) {
    Mtx *mtx;

    MTX_RESERVE(1);
    mtx = gMtxHead;
    gMtxHead = mtx + 1;
    Mtx_FromF34((void *)src, (s32 *)mtx);
}

/* Converts a 3x4 float transform (rows = axes, translation in column 3) to a fixed-point Mtx, transposed,
 * scaled by 1/4 and with the translation clamped to the s16 range. */
s32 *Mtx_FromF34(f32 src[3][4], s32 *dst) {
    f32 mf[4][4];
    s32 i;
    s32 j;
    s32 e1;
    s32 e2;
    s32 *ai;
    s32 *af;

    mf[0][0] = src[0][0] * 0.25f;
    mf[0][1] = src[1][0] * 0.25f;
    mf[0][2] = src[2][0] * 0.25f;
    mf[1][0] = src[0][1] * 0.25f;
    mf[1][1] = src[1][1] * 0.25f;
    mf[1][2] = src[2][1] * 0.25f;
    mf[2][0] = src[0][2] * 0.25f;
    mf[2][1] = src[1][2] * 0.25f;
    mf[2][2] = src[2][2] * 0.25f;
    mf[3][0] = src[0][3] * 0.25f;
    mf[3][1] = src[1][3] * 0.25f;
    mf[3][2] = src[2][3] * 0.25f;
    mf[0][3] = 0.0f;
    mf[1][3] = 0.0f;
    mf[2][3] = 0.0f;
    mf[3][3] = 1.0f;
    mf[3][0] = (mf[3][0] < -32767.0f) ? -32767.0f : mf[3][0];
    mf[3][1] = (mf[3][1] < -32767.0f) ? -32767.0f : mf[3][1];
    mf[3][2] = (mf[3][2] < -32767.0f) ? -32767.0f : mf[3][2];
    mf[3][0] = (mf[3][0] > 32767.0f) ? 32767.0f : mf[3][0];
    mf[3][1] = (mf[3][1] > 32767.0f) ? 32767.0f : mf[3][1];
    mf[3][2] = (mf[3][2] > 32767.0f) ? 32767.0f : mf[3][2];
    ai = dst;
    af = dst + 8;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            e1 = mf[i][j * 2] * 65536.0f;
            e2 = mf[i][j * 2 + 1] * 65536.0f;
            *(ai++) = (e1 & 0xFFFF0000) | ((u32)e2 >> 16);
            *(af++) = ((e1 << 16) & 0xFFFF0000) | (e2 & 0xFFFF);
        }
    }
    return dst;
}

void Camera_CalcFrustum(void) {
    register f32 vh;
    register f32 hh;
    register f32 t;
    register f32 half;

    half = gScreen.fov * 0.5f;
    gScreen.secHalfFov = 1.0f / cosf(half);
    gScreen.negTanHalfFovX = -(sinf(half) / cosf(half));
    vh = half / gScreen.aspect;
    hh = sinf(vh) / cosf(vh);
    t = gScreen.far * gScreen.farScale;
    gScreen.negTanHalfFovY = -hh;
    gScreen.farClip = t;
    gScreen.farHalfWidth = gScreen.negTanHalfFovX * t;
}

void Gfx_SetViewport(void) {
    MTX_RESERVE(1);
    gScreen.vp = (Vp *)gMtxHead;
    gScreen.vp->vp.vscale[0] = gScreen.vpW * 2;
    gScreen.vp->vp.vscale[1] = gScreen.vpH * 2;
    gScreen.vp->vp.vscale[2] = G_MAXZ / 2;
    gScreen.vp->vp.vscale[3] = 0;
    gScreen.vp->vp.vtrans[0] = (gScreen.vpX + (gScreen.vpW >> 1)) * 4;
    gScreen.vp->vp.vtrans[1] = (gScreen.vpY + (gScreen.vpH >> 1)) * 4;
    gScreen.vp->vp.vtrans[2] = G_MAXZ / 2;
    gScreen.vp->vp.vtrans[3] = 0;
    gMtxHead++;
    GFX_RESERVE(3);
    gDPPipeSync(gDisplayListHead++);
    gDPSetScissor(gDisplayListHead++, G_SC_NON_INTERLACE,
                  gScreen.vpX, gScreen.vpY,
                  gScreen.vpX + gScreen.vpW - 1, gScreen.vpY + gScreen.vpH - 1);
    gSPViewport(gDisplayListHead++, gScreen.vp);
}

void Gfx_SetPerspective(u8 clipFar) {
    u16 perspNorm;
    f32 far;
    f32 near;

    far = gScreen.farClip;
    far *= 0.25f;
    near = gScreen.near;
    near *= 0.25f;
    if (clipFar != 1) {
        far = 32000.0f;
    }
    MTX_RESERVE(1);
    gScreen.projMtx = gMtxHead;
    gMtxHead++;
    guPerspective(gScreen.projMtx, &perspNorm,
                  ((gScreen.fov / gScreen.aspect) * 180.0f) / 3.1415927f,
                  gScreen.aspect, near, far + 500.0f, 6.0f);
    GFX_RESERVE(6);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(gScreen.projMtx),
              G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    gSPPerspNormalize(gDisplayListHead++, perspNorm);
    gSPClipRatio(gDisplayListHead++, FRUSTRATIO_1);
}

/* Starts the 3D scene once per frame: RDP and geometry modes, projection, viewport, lights and fog. */
void Gfx_BeginScene(void) {
    u8 *on = &gScreen.lightsEnabled;

    if (*on != 1) {
        *on = 1;
        Gfx_SetupRDP(gScreen.width, gScreen.height);
        GFX_RESERVE(4);
        gDPPipeSync(gDisplayListHead++);
        gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
        gSPLoadGeometryMode(gDisplayListHead++, 0);
        gSPSetGeometryMode(gDisplayListHead++, G_ZBUFFER | G_SHADE | G_CULL_BACK | G_SHADING_SMOOTH);
        Gfx_SetPerspective(0);
        if (gScreen.vp == NULL) {
            Gfx_SetViewport();
        }
        Light_Reset();
        Gfx_UpdateLights();
        GFX_RESERVE(3);
        gDPPipeSync(gDisplayListHead++);
        gDPSetFogColor(gDisplayListHead++, gScreen.clearColor[0], gScreen.clearColor[1], gScreen.clearColor[2], 0x20);
        gSPFogFactor(gDisplayListHead++, 0x15BD, 0xEA43);
    }
}

/* Sphere-in-frustum test: o's translation transformed by view matrix m, radius r. */
u8 Frustum_TestSphere(f32 (*m)[4], f32 (*o)[4], f32 r) {
    f32 vz;
    f32 depth;
    f32 rs;
    f32 v;
    f32 lim;

    vz = m[2][0] * o[0][3] + m[2][1] * o[1][3] + m[2][2] * o[2][3] + m[2][3];
    depth = -vz;
    if (gScreen.farClip < depth - r) {
        return 0;
    }
    if (depth + r < gScreen.near) {
        return 0;
    }
    rs = r * gScreen.secHalfFov;
    v = m[0][0] * o[0][3] + m[0][1] * o[1][3] + m[0][2] * o[2][3] + m[0][3];
    lim = vz * gScreen.negTanHalfFovX;
    if (v + rs < -lim) {
        return 0;
    }
    if (lim < v - rs) {
        return 0;
    }
    v = m[1][0] * o[0][3] + m[1][1] * o[1][3] + m[1][2] * o[2][3] + m[1][3];
    lim = vz * gScreen.negTanHalfFovY;
    if (v + rs < -lim) {
        return 0;
    }
    if (lim < v - rs) {
        return 0;
    }
    return 1;
}

void Gfx_WaitTasks(void) {
    nuGfxTaskAllEndWait();
}

s32 Video_SetLowRes(void) {
    osViSetMode(&osViModeTable[gViModeIndex + OS_VI_NTSC_LAN1]);
    nuGfxDisplayOff();
    nuGfxRetraceWait(2);
    osViSetSpecialFeatures(0x5A);
    gGfxCfbPtrs[0] = (void *)0x803B5000;
    gGfxCfbPtrs[1] = (void *)0x803DA800;
    gScreen.lowRes = 1;
    nuGfxSetCfb(gGfxCfbPtrs, 2);
    gScreen.width = 320;
    gScreen.height = 240;
    Screen_SetViewport(0, 0, 320, 240);
    Gfx_ClearFrame(0, 0, 0, gScreen.width, gScreen.height);
    EnvMap_CreateDynamic();
    World_SetupLod(1, 1);
    nuGfxDisplayOn();
    GfxPools_Shutdown();
    return 1;
}

s32 Video_SetHighRes(void) {
    u16 *p;

    osViSetMode(&osViModeTable[gViModeIndex + OS_VI_NTSC_HAF1]);
    nuGfxDisplayOff();
    nuGfxRetraceWait(2);
    osViSetSpecialFeatures(0x5A);
    gGfxCfbPtrs[0] = (void *)0x802D4000;
    gGfxCfbPtrs[1] = (void *)0x8036A000;
    nuGfxSetCfb(gGfxCfbPtrs, 2);
    p = &gScreen.width;
    *p = 640;
    gScreen.height = 480;
    Screen_SetViewport(0, 0, 640, 480);
    Gfx_ClearFrame(0, 0, 0, *p, gScreen.height);
    gScreen.lowRes = 0;
    World_SetupLod(0, 0);
    EnvMap_LoadStatic(sEnvMapDefaultName);
    GfxPools_Shutdown();
    nuGfxDisplayOn();
    return 1;
}
