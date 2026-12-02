#include "common.h"
#include "ultra64.h"
#include "nusys.h"
#include "math.h"
#include "gfx.h"
#include "include_asm.h"

typedef struct {
    u32 key;
    Gfx *dlStart;
    Gfx *dlEnd;
} MatEntry;

typedef struct {
    union {
        struct {
            s8 hi : 4;
            s8 lo : 4;
        } f;
        s8 raw;
    } u;
    u8 b1;
    u8 b2;
} SubMeshTri;

typedef struct {
    /* 0x00 */ u16 count;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ Vtx *vtx;
    /* 0x08 */ void *p08;
    /* 0x0C */ SubMeshTri *triData;
    /* 0x10 */ MatEntry *entries;
} SubMesh; /* size = 0x14 */

typedef struct {
    u16 end;
    u16 posOff;
    u16 uvOff;
    u16 colOff;
} MeshChunk;

typedef struct {
    s16 x;
    s16 y;
    s16 z;
} MeshPos;

typedef struct {
    s16 u;
    s16 v;
} MeshUv;

typedef struct {
    u8 a;
    u8 b;
} MeshCol;

typedef struct {
    /* 0x00 */ u16 magic;
    /* 0x02 */ u16 cmdCount;
    /* 0x04 */ u16 dlSize;
    /* 0x06 */ u16 vtxCount;
    /* 0x08 */ u8 alpha;
    /* 0x09 */ u8 targetAlpha;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ s32 lastFrame;
    /* 0x10 */ s32 triCount;
    /* 0x14 */ SubMesh *sub;
    /* 0x18 */ u8 *cmds;
    /* 0x1C */ MeshPos *pos;
    /* 0x20 */ MeshUv *uv;
    /* 0x24 */ MeshCol *col;
    /* 0x28 */ u8 *idx;
    /* 0x2C */ MeshChunk *chunks;
    /* 0x30 */ Gfx *dl;
} Mesh; /* size = 0x34 */

typedef struct {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ u8 r;
    /* 0x0D */ u8 g;
    /* 0x0E */ u8 b;
    /* 0x0F */ s8 on;
} MeshVtxColor; /* size = 0x10 */

typedef struct {
    /* 0x00 */ u8 pad00[0x2C];
    /* 0x2C */ u8 *root;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ Texture *tex;
} WorldSlot;

extern u16 *gDebugTextCursor;
extern WorldSlot *gWorldSlots[32];
extern OSPfsState gPakNoteStates[16];
extern s32 gPakNoteErrors[16];
extern char *gPakActionStrs[3];
extern u16 gPakActionStrLens[3];
extern s16 gPakActionOffsets[3];
extern u16 gPakFlashColors[10];
extern s32 gViModeIndex;
extern OSViMode osViModeTable[];
extern char sPakStrQuit[];
extern char sPakStrError[];
extern char sPakStrPullAgain[];
extern char sPakStrAutoRepair[];
extern char sPakStrTitle[];
extern char sPakStrHeader[];
extern char sPakStrNotUsed[];
extern char sPakStrNoData[];
extern char sWorldObjExt[];

void *Memory_Alloc(u32 size);
char *strcpy(char *dst, const char *src);
char *strcat(char *dst, const char *src);
Gfx *Gfx_LoadTexture(Gfx *dl, Texture *tex);
void MeshColors_Relocate(SubMesh *h);
f32 Math_Atan2(f32 y, f32 x);
void Debug_InitFont(void *buf);
void Debug_FormatNumber(u16 n, char *buf);
void Debug_DrawString(char *s, s32 len, u16 color, u16 shadow);
void Debug_DrawChar(s32 c, u16 color, u16 shadow);
void Debug_DrawChars(u8 *s, s32 n, u16 color, u16 shadow);
void nuGfxRetraceWait(s32 count);
void nuContDataRead(OSContPad *pads);
void nuContDataReadStart(void);
void nuContDataReadWait(void);
void nuContDataGetAll(OSContPad *pads);
void nuContPakOpen(NUContPakFile *file, u32 contNo);
void nuContPakRepairId(NUContPakFile *file);
void nuContPakFileNum(NUContPakFile *file, s32 *maxFiles, s32 *usedFiles);
void nuContPakFileState(NUContPakFile *file, OSPfsState *state);
s32 nuContPakGetFree(NUContPakFile *file);
void nuContPakCodeSet(u8 *companyCode, u8 *gameCode);
void nuContPakFileDelete(NUContPakFile *file, u8 *noteName, u8 *extName);
void GfxPools_Shutdown(void);
void *File_LoadAlloc(char *name);
WorldSlot *WorldData_Relocate(void *w);
void WorldData_Free(WorldSlot *w);
void Gfx_SetLookAt(Mtx34f *cam);
void Light_Reset(void);
void Gfx_UpdateLights(void);
void SceneNode_DrawMesh(u8 *node, Mtx34f *cam, Mtx *mtx, s32 id, Texture *tex);

static inline u32 DecodeGeomMode_(u32 bits) {
    u32 mode;

    mode = (bits & 1) ? G_SHADE : 0;
    if (bits & 2) {
        mode |= G_SHADING_SMOOTH;
    }
    if (bits & 4) {
        mode |= G_LIGHTING;
    }
    if (bits & 8) {
        mode |= G_FOG;
    }
    if (bits & 0x10) {
        mode |= G_TEXTURE_GEN;
    }
    if (bits & 0x20) {
        mode |= G_CULL_BACK;
    }
    if (bits & 0x40) {
        mode |= G_ZBUFFER;
    }
    return mode;
}

static inline u32 FlipCull_(u32 mode) {
    u32 m2 = mode & ~(G_CULL_FRONT | G_CULL_BACK);
    u32 f = mode & G_CULL_FRONT;
    u32 b = mode & G_CULL_BACK;

    if (f) {
        m2 |= G_CULL_BACK;
    }
    if (b) {
        m2 |= G_CULL_FRONT;
    }
    return m2;
}

void Mesh_BuildDisplayList(Mesh *mesh, Vtx *vtx, Gfx *dl, Texture *texs, s32 flipCull) {
    u32 cmdCount;
    u32 curTex;
    u8 *p;
    s32 pendingTri;
    s32 v0, v1, v2;
    s32 pv0, pv1, pv2;
    u32 mode;

    if (dl == NULL) {
        return;
    }
    if (vtx == NULL) {
        gSPEndDisplayList(dl++);
        return;
    }
    cmdCount = mesh->cmdCount;
    if (cmdCount == 0) {
        return;
    }
    curTex = 0;
    p = mesh->cmds;
    pendingTri = 0;
    v0 = -1;
    pv0 = -1;
    v1 = -1;
    pv1 = -1;
    v2 = -1;
    pv2 = -1;

    gDPPipeSync(dl++);
    gDPSetCycleType(dl++, G_CYC_2CYCLE);
    gSPGeometryMode(dl++, 0xFFFFFF, 0);
    gScreen.builtTris += mesh->triCount;

    do {
        switch (*p >> 4) {
        case 0:
            v0 = p[1];
            v1 = p[2];
            v2 = p[3];
            if (!pendingTri) {
                gSP1Triangle(dl++, v0, v1, v2, 0);
            } else {
                dl--;
                gSP2Triangles(dl++, pv0, pv1, pv2, 0, v0, v1, v2, 0);
            }
            pendingTri ^= 1;
            p += 4;
            break;

        case 1:
            v0 = p[0] & 0xF;
            v1 = p[1] >> 4;
            v2 = p[1] & 0xF;
            if (!pendingTri) {
                gSP1Triangle(dl++, v0, v1, v2, 0);
            } else {
                dl--;
                gSP2Triangles(dl++, pv0, pv1, pv2, 0, v0, v1, v2, 0);
            }
            pendingTri ^= 1;
            p += 2;
            break;

        case 2:
            v1 += ((p[0] >> 2) & 3) + 1;
            v2 += (p[0] & 3) + 1;
            if (!pendingTri) {
                gSP1Triangle(dl++, v0, v1, v2, 0);
            } else {
                dl--;
                gSP2Triangles(dl++, pv0, pv1, pv2, 0, v0, v1, v2, 0);
            }
            pendingTri ^= 1;
            p += 1;
            break;

        case 3: {
            u32 tex;
            tex = p[0];
            tex &= 0xF;
            tex += p[1] << 4;
            p += 2;
            dl = Gfx_LoadTexture(dl, &texs[tex]);
            curTex = tex;
            pendingTri = 0;
            break;
        }

        case 4:
            gSPTexture(dl++, (p[1] << 9) - 1, (p[2] << 9) - 1, 0, G_TX_RENDERTILE, (p[0] & 0xF) ? G_ON : G_OFF);
            pendingTri = 0;
            p += 3;
            break;

        case 5:
            if (gScreen.lowRes == 1) {
                if (mesh->alpha == 0xFF) {
                    switch (p[0] & 0xF) {
                    case 0: { Gfx *_g = dl++; _g->words.w0 = 0xE200001C; _g->words.w1 = 0xC8112078; } break;
                    case 1: { Gfx *_g = dl++; _g->words.w0 = 0xE200001C; _g->words.w1 = 0xC8104DD8; } break;
                    case 2: { Gfx *_g = dl++; _g->words.w0 = 0xE200001C; _g->words.w1 = 0xC8112048; } break;
                    }
                } else {
                    Gfx *_g = dl++;
                    _g->words.w0 = 0xE200001C;
                    _g->words.w1 = 0xC81049D8;
                }
            } else {
                if (mesh->alpha == 0xFF) {
                    switch (p[0] & 0xF) {
                    case 0: { Gfx *_g = dl++; _g->words.w0 = 0xE200001C; _g->words.w1 = 0xC8112230; } break;
                    case 1: { Gfx *_g = dl++; _g->words.w0 = 0xE200001C; _g->words.w1 = 0xC8104E50; } break;
                    case 2: { Gfx *_g = dl++; _g->words.w0 = 0xE200001C; _g->words.w1 = 0xCB024000; } break;
                    }
                } else {
                    Gfx *_g = dl++;
                    _g->words.w0 = 0xE200001C;
                    _g->words.w1 = 0xC8104E50;
                }
            }
            pendingTri = 0;
            p += 1;
            break;

        case 6:
            if (mesh->alpha == 0xFF) {
                switch (p[0] & 0xF) {
                case 0: { Gfx *_g = dl++; _g->words.w0 = 0xFC327FFF; _g->words.w1 = 0xFFFFF638; } break;
                case 1: { Gfx *_g = dl++; _g->words.w0 = 0xFC1219FF; _g->words.w1 = 0xFFFFFE38; } break;
                case 2: { Gfx *_g = dl++; _g->words.w0 = 0xFC30FFFF; _g->words.w1 = 0xFFFFF238; } break;
                case 3: { Gfx *_g = dl++; _g->words.w0 = 0xFCFFFFFF; _g->words.w1 = 0xFFFE7838; } break;
                case 4: { Gfx *_g = dl++; _g->words.w0 = 0xFCFFFFFF; _g->words.w1 = 0xFFFCF638; } break;
                }
            } else {
                switch (p[0] & 0xF) {
                case 0: { Gfx *_g = dl++; _g->words.w0 = 0xFC327FFF; _g->words.w1 = 0xFFFFF638; } break;
                case 1: { Gfx *_g = dl++; _g->words.w0 = 0xFC1217FF; _g->words.w1 = 0xFFFFFE38; } break;
                case 2: { Gfx *_g = dl++; _g->words.w0 = 0xFC30FFFF; _g->words.w1 = 0xFFFFF238; } break;
                case 3: { Gfx *_g = dl++; _g->words.w0 = 0xFCFFFFFF; _g->words.w1 = 0xFFFE7838; } break;
                case 4: { Gfx *_g = dl++; _g->words.w0 = 0xFCFFFFFF; _g->words.w1 = 0xFFFCF638; } break;
                }
            }
            pendingTri = 0;
            p += 1;
            break;

        case 7:
            if (mesh->alpha == 0xFF) {
                gDPSetPrimColor(dl++, 0, 0, p[1], p[2], p[3], ((p[0] & 0xF) << 4) | 0xF);
            } else {
                gDPSetPrimColor(dl++, 0, 0, p[1], p[2], p[3],
                                (mesh->alpha < (((p[0] & 0xF) << 4) | 0xF)) ? mesh->alpha : (((p[0] & 0xF) << 4) | 0xF));
            }
            pendingTri = 0;
            p += 4;
            break;

        case 8:
            mode = (p[0] & 0xF) + (p[1] << 4);
            mode = DecodeGeomMode_(mode);
            if (flipCull) {
                mode = FlipCull_(mode);
            }
            gSPSetGeometryMode(dl++, mode);
            pendingTri = 0;
            p += 2;
            break;

        case 9:
            mode = (p[0] & 0xF) + (p[1] << 4);
            mode = DecodeGeomMode_(mode);
            if (flipCull) {
                mode = FlipCull_(mode);
            }
            gSPClearGeometryMode(dl++, mode);
            pendingTri = 0;
            p += 2;
            break;

        case 10:
            gDPPipeSync(dl++);
            pendingTri = 0;
            p += 1;
            break;

        case 11:
            gSPVertex(dl++, &vtx[p[2] + (p[3] << 8)], p[1] + 1, 0);
            pendingTri = 0;
            p += 4;
            break;

        case 12:
            if ((p[0] & 0xF) == 0) {
                gDPSetTextureLUT(dl++, G_TT_NONE);
            } else {
                gDPSetTextureLUT(dl++, G_TT_RGBA16);
                gDPLoadTLUT_pal256(dl++, (u8 *)texs[curTex].data + 8);
            }
            p += 1;
            break;
        }
        pv0 = v0;
        pv1 = v1;
        pv2 = v2;
    } while (--cmdCount != 0);

    gSPEndDisplayList(dl++);
}

void Mesh_FillVtx(Mesh *m, Vtx *v) {
    MeshChunk *ch;
    s32 i;
    MeshPos *p;
    MeshUv *t;
    MeshCol *c;
    u16 col;

    ch = m->chunks;
    for (i = 0; i < m->vtxCount; ch++) {
        while (i < ch->end) {
            p = &m->pos[m->idx[i * 3] + ch->posOff];
            t = &m->uv[m->idx[i * 3 + 1] + ch->uvOff];
            c = &m->col[m->idx[i * 3 + 2] + ch->colOff];

            v->v.ob[0] = p->x;
            v->v.ob[1] = p->y;
            v->v.ob[2] = p->z;
            v->v.flag = 0;
            v->v.tc[0] = t->u;
            v->v.tc[1] = t->v;

            col = (c->a << 8) + c->b;
            if ((col & 1) == 0) {
                v->v.cn[0] = (((s16)col >> 8) & 0xF8) + 4;
                v->v.cn[1] = (((s16)col >> 3) & 0xF8) + 4;
                v->v.cn[2] = ((col << 2) & 0xF8) + 4;
                v->v.cn[3] = 0xFF;
            } else {
                v->v.cn[0] = (((s16)col >> 8) & 0xF0) + 8;
                v->v.cn[1] = (((s16)col >> 4) & 0xF0) + 8;
                v->v.cn[2] = (((s8)col & 0xF0) + 8);
                v->v.cn[3] = 1;
                v->v.cn[0] >>= gScreen.colorShift;
                v->v.cn[1] >>= gScreen.colorShift;
                v->v.cn[2] >>= gScreen.colorShift;
            }
            v++;
            i++;
        }
    }
}

void Mesh_Relocate(Mesh *h) {
    if (h->sub != NULL) {
        h->sub = (SubMesh *)((u32)h->sub + (u32)h);
        MeshColors_Relocate(h->sub);
    }
    h->lastFrame = 0;
    h->magic = 0xF6B1;
    h->dl = NULL;
    h->cmds = (u8 *)((u32)h->cmds + (u32)h);
    h->pos = (MeshPos *)((u32)h->pos + (u32)h);
    h->uv = (MeshUv *)((u32)h->uv + (u32)h);
    h->col = (MeshCol *)((u32)h->col + (u32)h);
    h->idx = (u8 *)((u32)h->idx + (u32)h);
    h->chunks = (MeshChunk *)((u32)h->chunks + (u32)h);
}

void *Mesh_AllocDisplayList(Mesh *m) {
    return Memory_Alloc(m->dlSize * sizeof(Gfx));
}

void *Mesh_AllocVtx(Mesh *m) {
    void *buf;
    u16 n = m->vtxCount;

    buf = NULL;
    if (n != 0) {
        buf = Memory_Alloc(n * sizeof(Vtx));
    }
    return buf;
}

void Mesh_CopyColors(MeshVtxColor *src, MeshVtxColor *dst, u32 n) {
    u32 i;

    for (i = 0; i < n; i++, src++) {
        if (src->on != 0) {
            dst->r = src->r << 3;
            dst->g = src->g << 3;
            dst->b = src->b << 3;
        }
        dst++;
    }
}

void MeshColors_Relocate(SubMesh *h) {
    u8 *sh;
    s32 i;

    h->entries = NULL;
    h->vtx = (Vtx *)((u32)h->vtx + (u32)h);
    h->p08 = (void *)((u32)h->p08 + (u32)h);
    h->triData = (SubMeshTri *)((u32)h->triData + (u32)h);
    for (i = 0; i < h->count * 3; i++) {
        sh = &gScreen.colorShift;
        if (h->vtx[i].v.cn[3] & 1) {
            h->vtx[i].v.cn[0] >>= *sh;
            h->vtx[i].v.cn[1] >>= *sh;
            h->vtx[i].v.cn[2] >>= *sh;
        }
    }
}

void *Mesh_Alloc(SubMesh *sub) {
    return Memory_Alloc(sub->count * 12 + sub->count * 160 + sub->count * 48 + 16);
}

void Mesh_BuildMaterialDL(SubMesh *sub, Texture *tex, u8 alpha) {
    MatEntry *ent;
    Vtx *vtxBuf;
    Gfx *dl;
    s32 i;
    u8 a;
    u32 k;

    ent = sub->entries;
    if (ent != NULL) {
        vtxBuf = (Vtx *)(((u32)ent + sub->count * 12 + 7) & ~7);
        dl = (Gfx *)(((u32)vtxBuf + sub->count * 48 + 7) & ~7);
        for (i = 0; i < sub->count * 3; i++) {
            vtxBuf[i] = sub->vtx[i];
        }
        for (i = 0; i < sub->count; i++) {
            ent[i].key = (sub->triData[i].b2 << 8) | sub->triData[i].b1 |
                         ((u8)sub->triData[i].u.f.lo << 16) | ((u8)sub->triData[i].u.f.hi << 20);
            ent[i].dlStart = dl;
            a = (sub->triData[i].u.f.hi << 4) | 0xF;
            if (alpha != 0xFF) {
                if (alpha < a) {
                    a = alpha;
                }
            }
            switch (sub->triData[i].u.f.lo) {
                case 0:
                    k = (u16)ent[i].key;
                    gDPSetPrimColor(dl++, 0, 0, 0xFF, 0xFF, 0xFF, a);
                    gDPSetCombineLERP(dl++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
                    if (gScreen.lowRes == 1) {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
                    } else {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_ZB_XLU_SURF2);
                    }
                    dl = Gfx_LoadTexture(dl, &tex[k]);
                    gSPTexture(dl++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
                    gSPClearGeometryMode(dl++, G_LIGHTING | G_TEXTURE_GEN);
                    gSPSetGeometryMode(dl++, G_FOG);
                    break;
                case 1:
                    k = (u16)ent[i].key;
                    gDPSetPrimColor(dl++, 0, 0, 0xFF, 0xFF, 0xFF, a);
                    gDPSetCombineLERP(dl++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
                    if (gScreen.lowRes == 1) {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
                    } else {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_ZB_XLU_SURF2);
                    }
                    dl = Gfx_LoadTexture(dl, &tex[k]);
                    gSPTexture(dl++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
                    gSPClearGeometryMode(dl++, G_TEXTURE_GEN);
                    gSPSetGeometryMode(dl++, G_FOG | G_LIGHTING);
                    break;
                case 2:
                    k = ent[i].key;
                    gDPSetPrimColor(dl++, 0, 0, ((s32)k >> 7) & 0xF8, ((s32)k >> 2) & 0xF8, (k << 3) & 0xF8, a);
                    gDPSetCombineLERP(dl++, PRIMITIVE, 0, SHADE, 0, 0, 0, 0, PRIMITIVE, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
                    if (gScreen.lowRes == 1) {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
                    } else {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_ZB_XLU_SURF2);
                    }
                    gSPTexture(dl++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_OFF);
                    gSPClearGeometryMode(dl++, G_LIGHTING | G_TEXTURE_GEN);
                    gSPSetGeometryMode(dl++, G_FOG);
                    break;
                case 3:
                    k = ent[i].key;
                    gDPSetPrimColor(dl++, 0, 0, ((s32)k >> 7) & 0xF8, ((s32)k >> 2) & 0xF8, (k << 3) & 0xF8, a);
                    gDPSetCombineLERP(dl++, PRIMITIVE, 0, SHADE, 0, 0, 0, 0, PRIMITIVE, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
                    if (gScreen.lowRes == 1) {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
                    } else {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_ZB_XLU_SURF2);
                    }
                    gSPTexture(dl++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_OFF);
                    gSPClearGeometryMode(dl++, G_TEXTURE_GEN);
                    gSPSetGeometryMode(dl++, G_FOG | G_LIGHTING);
                    break;
                case 5:
                    k = (u16)ent[i].key;
                    gDPSetPrimColor(dl++, 0, 0, 0xFF, 0xFF, 0xFF, a);
                    gDPSetCombineLERP(dl++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
                    if (gScreen.lowRes == 1) {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
                    } else {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_ZB_XLU_SURF2);
                    }
                    dl = Gfx_LoadTexture(dl, &tex[k]);
                    gSPTexture(dl++, 0x10000 / tex[k].width, 0x10000 / tex[k].height, 0, G_TX_RENDERTILE, G_ON);
                    gSPSetGeometryMode(dl++, G_FOG | G_LIGHTING | G_TEXTURE_GEN);
                    break;
                case 4:
                    k = (u16)ent[i].key;
                    gDPSetPrimColor(dl++, 0, 0, 0xFF, 0xFF, 0xFF, a);
                    gDPSetCombineLERP(dl++, TEXEL0, 0, SHADE, 0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
                    if (gScreen.lowRes == 1) {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
                    } else {
                        gDPSetRenderMode(dl++, G_RM_FOG_SHADE_A, G_RM_ZB_XLU_SURF2);
                    }
                    dl = Gfx_LoadTexture(dl, &tex[k]);
                    gSPTexture(dl++, 0x10000 / tex[k].width, 0x10000 / tex[k].height, 0, G_TX_RENDERTILE, G_ON);
                    gSPClearGeometryMode(dl++, G_LIGHTING);
                    gSPSetGeometryMode(dl++, G_FOG | G_TEXTURE_GEN);
                    break;
            }
            ent[i].dlEnd = dl;
            ent[i].key ^= (u32)tex;
            gSPVertex(dl++, &vtxBuf[i * 3], 3, 0);
            gSP1Triangle(dl++, 0, 1, 2, 0);
            gDPPipeSync(dl++);
            gSPEndDisplayList(dl++);
        }
    }
}

void Mesh_GetMaterialList(Mesh *mesh, Texture *mats, u32 *out, u32 max) {
    u32 count;
    u32 i;
    u8 *p;
    u32 m;
    SubMesh *sub;

    count = 0;
    out[0] = 0;
    if (mesh != NULL) {
        p = mesh->cmds;
        i = mesh->cmdCount;
        if (i != 0) {
            do {
                switch (*p >> 4) {
                    case 0:
                        p += 4;
                        break;
                    case 1:
                        p += 2;
                        break;
                    case 2:
                        p += 1;
                        break;
                    case 3:
                        m = (*p & 0xF) + (p[1] << 4);
                        if (mats[m].format != 4 && m != 0) {
                            out[count++] = m;
                            if (count == max) {
                                return;
                            }
                        }
                        p += 2;
                        break;
                    case 4:
                        p += 3;
                        break;
                    case 5:
                        p += 1;
                        break;
                    case 6:
                        p += 1;
                        break;
                    case 7:
                        p += 4;
                        break;
                    case 8:
                        p += 2;
                        break;
                    case 9:
                        p += 2;
                        break;
                    case 10:
                        p += 1;
                        break;
                    case 11:
                        p += 4;
                        break;
                    case 12:
                        p += 1;
                        break;
                }
            } while (--i != 0);
        }
        sub = mesh->sub;
        if (sub != NULL) {
            for (i = 0; i != sub->count; i++) {
                m = (sub->triData[i].b2 << 8) | sub->triData[i].b1;
                if (mats[m].format != 4 && m != 0) {
                    out[count++] = m;
                    if (count == max) {
                        return;
                    }
                }
            }
        }
    }
    count += (count == 0);
    for (i = count; i < max; i++) {
        out[i] = out[i - count];
    }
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

/* Re-orthonormalises the rotation part of a 3x3 matrix, keeping the direction of its first column. */
void Mtx3_Orthonormalize(f32 *m) {
    Vec3f a;
    Vec3f b;
    Vec3f c;
    Vec3f t;
    Vec3f u;

    a.x = m[0];
    a.y = m[3];
    a.z = m[6];
    b.x = m[1];
    b.y = m[4];
    b.z = m[7];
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
    m[3] = a.y;
    m[4] = b.y;
    m[5] = c.y;
    m[6] = a.z;
    m[7] = b.z;
    m[8] = c.z;
}

f32 Math_Asin(f32 x) {
    f32 c;
    f32 r;

    if (fabsf(x) > 1.0f) {
        return 0.0f;
    }
    c = sqrtf(1.0f - x * x);
    if (c != 0.0f) {
        return Math_Atan2(x, c);
    }
    r = 1.5707964f;
    if (!(x > 0.0f)) {
        r = -1.5707964f;
    }
    return r;
}

f32 Math_Acos(f32 x) {
    f32 s;

    if (fabsf(x) > 1.0f) {
        return 0.0f;
    }
    s = sqrtf(1.0f - x * x);
    if (s != 0.0f) {
        return 1.5707963267948966 - Math_Atan2(x, s);
    }
    if (x > 0.0f) {
        return 0.0f;
    }
    return 3.1415927f;
}

f32 Math_Atan2(f32 y, f32 x) {
    f32 t;
    f32 a;
    f32 s;
    f32 r;
    s32 i;

    if ((x == 0.0f) & (y == 0.0f)) {
        return 0.0f;
    }
    if (x == 0.0f) {
        if (y > 0.0f) {
            return 1.5707964f;
        }
        return -1.5707964f;
    }
    /* TODO(match-debt): both arms are identical (x is already known non-zero); the redundant
       test only changes FP register allocation. */
    if (x) {
        t = y / x;
        a = t;
    } else {
        t = y / x;
        a = t;
    }
    if (!(fabsf(t) <= 1.0f)) {
        a = 1.0f / t;
    }
    s = 0.0f;
    for (i = 14; i > 0; i--) {
        s = (f32)(i * i) * a * a / ((f32)(i * 2 + 1) + s);
    }
    r = a / (s + 1.0f);
    if (t > 1.0f) {
        r = 1.5707963267948966 - r;
    }
    if (t < -1.0f) {
        r = -1.5707963267948966 - r;
    }
    if (x > 0.0f) {
        return r;
    }
    if (y > 0.0f) {
        return r + 3.141592653589793;
    }
    return r - 3.141592653589793;
}

f32 Math_Abs(f32 x) {
    if (0.0f <= x) {
        return x;
    }
    return -x;
}

void Mtx34_Mul(f32 a[3][4], f32 b[3][4], f32 out[3][4]) {
    out[0][0] = a[0][0] * b[0][0] + a[0][1] * b[1][0] + a[0][2] * b[2][0];
    out[0][1] = a[0][0] * b[0][1] + a[0][1] * b[1][1] + a[0][2] * b[2][1];
    out[0][2] = a[0][0] * b[0][2] + a[0][1] * b[1][2] + a[0][2] * b[2][2];
    out[0][3] = a[0][0] * b[0][3] + a[0][1] * b[1][3] + a[0][2] * b[2][3] + a[0][3];
    out[1][0] = a[1][0] * b[0][0] + a[1][1] * b[1][0] + a[1][2] * b[2][0];
    out[1][1] = a[1][0] * b[0][1] + a[1][1] * b[1][1] + a[1][2] * b[2][1];
    out[1][2] = a[1][0] * b[0][2] + a[1][1] * b[1][2] + a[1][2] * b[2][2];
    out[1][3] = a[1][0] * b[0][3] + a[1][1] * b[1][3] + a[1][2] * b[2][3] + a[1][3];
    out[2][0] = a[2][0] * b[0][0] + a[2][1] * b[1][0] + a[2][2] * b[2][0];
    out[2][1] = a[2][0] * b[0][1] + a[2][1] * b[1][1] + a[2][2] * b[2][1];
    out[2][2] = a[2][0] * b[0][2] + a[2][1] * b[1][2] + a[2][2] * b[2][2];
    out[2][3] = a[2][0] * b[0][3] + a[2][1] * b[1][3] + a[2][2] * b[2][3] + a[2][3];
}

#define PAK_FB ((u16 *)0x80300000)

static inline void PakMenu_SetCursor(s32 x, s32 y) {
    gDebugTextCursor = PAK_FB + (y * 640 + x);
}

/* Draws row item of the Controller Pak menu (640-wide debug framebuffer): number, note name,
 * size in pages and the note type label; row 16 is the exit line. */
void PakMenu_Draw(s32 type, s32 item, u16 color, u16 typeColor, u16 shadow) {
    char buf[8];
    s32 y = item * 20 + 84;

    if (item < 16) {
        if (gPakNoteErrors[item] == 0) {
            PakMenu_SetCursor(126, y);
            Debug_DrawChars((u8 *)gPakNoteStates[item].game_name, 16, color, shadow);
            if (gPakNoteStates[item].ext_name[0] != 0) {
                Debug_DrawChar(0x3C, color, shadow);
                gDebugTextCursor -= 8;
                Debug_DrawChar(gPakNoteStates[item].ext_name[0], color, shadow);
            }
            PakMenu_SetCursor(406, y);
            Debug_FormatNumber((gPakNoteStates[item].file_size + 255) >> 8, buf);
            Debug_DrawString(buf, 3, color, shadow);
            gDebugTextCursor += gPakActionOffsets[type];
            Debug_DrawString(gPakActionStrs[type], gPakActionStrLens[type], typeColor, shadow);
        }
        if (item < 9) {
            PakMenu_SetCursor(99, y);
            Debug_DrawChar(item + 0x11, color, shadow);
        } else {
            PakMenu_SetCursor(92, y);
            Debug_DrawChar(0x11, color, shadow);
            PakMenu_SetCursor(100, y);
            Debug_DrawChar(item + 7, color, shadow);
        }
        PakMenu_SetCursor(111, y);
        Debug_DrawChar(0x3E, color, shadow);
    } else {
        PakMenu_SetCursor(94, item * 20 + 88);
        Debug_DrawString(sPakStrQuit, 4, color, shadow);
    }
}

void Debug_ShowNumber(u16 n) {
    char buf[8];
    s32 y;
    s32 x;

    Debug_FormatNumber(n, buf);
    gDebugTextCursor = (u16 *)0x8037FB2C;
    for (y = 0; y < 16; y++) {
        for (x = 0; x < 48; x++) {
            ((u16 *)0x8037FB2C)[y * 640 + x] = 0;
        }
    }
    Debug_DrawString(buf, 3, 0xFFFF, 1);
}

u32 PakMenu_Run(s32 ctrl) {
    OSContPad pads[4];
    NUContPakFile file;
    s32 maxFiles;
    s32 usedFiles;
    s32 i;
    u32 status;
    u32 special;
    s32 savedMode;
    void *savedFb;
    s32 freePages;
    s32 screenMode;
    s32 item;
    s32 prevItem;
    s32 mode;
    s32 prevMode;
    s32 flash;
    u16 btn;
    u16 rep;
    u16 holdCount;
    u16 col;
    u16 typeCol;

    special = 0;
    nuContPakOpen(&file, ctrl);
    mode = file.error;
    if (mode != 0 && mode != 10) {
        return 0;
    }

    Debug_InitFont((void *)0x80200000);
    for (i = 0; i < 0x25800U; i++) {
        ((u32 *)0x80300000)[i] = 0;
    }

    status = osViGetStatus();
    if (status & 8) {
        special |= 1;
    } else {
        special |= 2;
    }
    if (status & 4) {
        special |= 4;
    } else {
        special |= 8;
    }
    if (status & 0x10) {
        special |= 0x10;
    } else {
        special |= 0x20;
    }
    if (status & 0x10000) {
        special |= 0x40;
    } else {
        special |= 0x80;
    }

    savedFb = osViGetCurrentFramebuffer();
    osViSwapBuffer((void *)0x80300000);
    savedMode = osViGetCurrentMode();
    osViSetMode(&osViModeTable[gViModeIndex + OS_VI_NTSC_HPF1]);
    osViBlack(0);

    if (mode == 10) {
        gDebugTextCursor = (u16 *)0x8032BD40;
        Debug_DrawString(sPakStrError, 0x14, 0xF801, 0x52BF);
        gDebugTextCursor = (u16 *)0x80351500;
        Debug_DrawString(sPakStrPullAgain, 0x1B, 0x52BF, 0x52BF);
        gDebugTextCursor = (u16 *)0x803578C0;
        Debug_DrawString(sPakStrAutoRepair, 0x16, 0x52BF, 0x52BF);
        osWritebackDCacheAll();
        nuGfxRetraceWait(1);
        do {
            nuContDataRead(pads);
            if (pads[ctrl].button != 0) {
                if (pads[ctrl].button == 0x30) {
                    nuContPakRepairId(&file);
                }
                nuContPakOpen(&file, ctrl);
                mode = file.error;
            }
        } while (mode != 0);
    }

    nuContPakFileNum(&file, &maxFiles, &usedFiles);
    if (file.error != 0) {
        return 0;
    }
    for (i = 0; i < 16; i++) {
        file.file_no = i;
        nuContPakFileState(&file, &gPakNoteStates[i]);
        gPakNoteErrors[i] = file.error;
    }
    freePages = nuContPakGetFree(&file);
    if (file.error != 0) {
        return 0;
    }
    goto start_menu;

err_screen:
    screenMode = 1;
    goto redraw;

start_menu:
    screenMode = 0;
    freePages >>= 8;
redraw:
    for (i = 0; i < 0x25800U; i++) {
        ((u32 *)0x802D4000)[i] = 0;
    }
    switch (screenMode) {
    case 0:
        gDebugTextCursor = (u16 *)0x8030B4C0;
        Debug_DrawString(sPakStrTitle, 0x14, 0x52BF, 1);
        gDebugTextCursor = (u16 *)0x803140C0;
        Debug_DrawString(sPakStrHeader, 0x17, 0xFFFF, 1);
        gDebugTextCursor = (u16 *)0x8037FA24;
        Debug_DrawString(sPakStrNotUsed, 9, 0xFFFF, 1);
        Debug_ShowNumber(freePages);
        for (i = 0; i < 17; i++) {
            PakMenu_Draw(0, i, 0xFFFF, 1, 1);
        }
        break;
    case 1:
        gDebugTextCursor = (u16 *)0x8033E940;
        Debug_DrawString(sPakStrNoData, 0x10, 0x52BF, 0x52BF);
        usedFiles = 0;
        break;
    }

    osWritebackDCacheAll();
    holdCount = 0;
    nuGfxRetraceWait(1);
    rep = 0;
    item = 16;
    btn = 0x400;
    flash = 0;
    mode = 0;

    while (1) {
        prevItem = item;
        prevMode = mode;
        switch (mode) {
        case 0:
            if (btn & 0x8000) {
                if (item == 16) {
                    osViBlack(1);
                    osViSetMode(&osViModeTable[savedMode]);
                    osViSetSpecialFeatures(special);
                    osViSwapBuffer(savedFb);
                    osViBlack(0);
                    return (screenMode == 1) ? 1 : 3;
                }
                for (i = 0; i < 17; i++) {
                    PakMenu_Draw(0, i, 0x843, 1, 1);
                }
                mode = 2;
            } else if ((btn | rep) & 0x800) {
                item--;
                while (gPakNoteErrors[item] != 0) {
                    if (item < 0) {
                        break;
                    }
                    item--;
                }
                if (item == -1) {
                    item = 16;
                }
            } else if ((btn | rep) & 0x400) {
            next_item:
                if (item == 16) {
                    item = -1;
                }
                item++;
                while (gPakNoteErrors[item] != 0) {
                    if (item >= 16) {
                        break;
                    }
                    item++;
                    if (gPakNoteErrors[item] == 0) {
                        break;
                    }
                }
            } else if (btn & 0x4000) {
                item = 16;
            }
            break;
        case 1:
            if (btn & 0x400) {
                mode = 2;
            }
            if (btn & 0x4000) {
                mode = 0;
            }
            if (btn & 0x8000) {
                nuContPakCodeSet((u8 *)&gPakNoteStates[item].company_code, (u8 *)&gPakNoteStates[item].game_code);
                nuContPakFileDelete(&file, (u8 *)gPakNoteStates[item].game_name, (u8 *)gPakNoteStates[item].ext_name);
                if (file.error != 0) {
                    goto err_screen;
                }
                PakMenu_Draw(1, item, 1, 1, 1);
                PakMenu_Draw(2, item, 1, 1, 1);
                gPakNoteErrors[item] = -1;
                freePages += ((gPakNoteStates[item].file_size + 0xFF) >> 8) & 0xFF;
                Debug_ShowNumber(freePages);
                mode = 0;
                goto next_item;
            }
            break;
        case 2:
            if (btn & 0x800) {
                mode = 1;
            }
            if (btn & 0xC000) {
                mode = 0;
            }
            break;
        }

        if (usedFiles == 0) {
            item = 16;
        }
        if (mode != prevMode) {
            typeCol = 0xFFFF;
            if (mode == 0) {
                for (i = 0; i < 17; i++) {
                    PakMenu_Draw(0, i, 0xFFFF, 1, 1);
                }
                typeCol = 1;
            }
            PakMenu_Draw(1, prevItem, 0xFFFF, typeCol, 1);
            PakMenu_Draw(2, prevItem, 0xFFFF, typeCol, 1);
            flash = 0;
        } else if (item != prevItem) {
            PakMenu_Draw(0, prevItem, 0xFFFF, 1, 1);
            flash = 0;
        }

        col = gPakFlashColors[flash / 3];
        PakMenu_Draw(mode, item, col, col, col);
        flash++;
        if (flash == 30) {
            flash = 0;
        }

        nuContDataReadStart();
        osWritebackDCacheAll();
        nuGfxRetraceWait(1);
        nuContDataReadWait();

        if (pads[ctrl].stick_y > 8) {
            pads[ctrl].button |= 0x800;
        }
        if (pads[ctrl].stick_y < -8) {
            pads[ctrl].button |= 0x400;
        }
        btn = pads[ctrl].button;
        nuContDataGetAll(pads);
        if (pads[ctrl].stick_y > 8) {
            pads[ctrl].button |= 0x800;
        }
        if (pads[ctrl].stick_y < -8) {
            pads[ctrl].button |= 0x400;
        }
        rep = pads[ctrl].button & btn;
        if (rep != 0) {
            holdCount++;
            if ((holdCount >> 5) == 0 || (holdCount & 7) != 0) {
                rep = 0;
            }
        } else {
            holdCount = 0;
        }
        btn = pads[ctrl].button & (pads[ctrl].button ^ btn);
    }
}

s32 World_InitSlots(void) {
    s32 i;

    for (i = 0; i < 32; i++) {
        gWorldSlots[i] = NULL;
    }
    return 1;
}

s32 World_Load(u8 i, char *name) {
    char buf[64];
    WorldSlot **slots;
    WorldSlot **p;

    if (i < 32) {
        slots = gWorldSlots;
        p = &slots[i];
        strcpy(buf, name);
        strcat(buf, sWorldObjExt);
        *p = WorldData_Relocate(File_LoadAlloc(buf));
    }
    return 1;
}

s32 World_Free(u8 i) {
    if (i < 32) {
        if (gWorldSlots[i] == NULL) {
            return 1;
        }
        GfxPools_Shutdown();
        WorldData_Free(gWorldSlots[i]);
        gWorldSlots[i] = NULL;
        return 1;
    }
    return 1;
}

s32 World_DrawSlot(u8 i) {
    WorldSlot **slots;
    WorldSlot **p;
    WorldSlot *world;
    u8 *root;
    Mtx34f *cam;
    Gfx *gfx;

    if (i < 32) {
        slots = gWorldSlots;
        p = &slots[i];
        if (*p == NULL) {
            return 1;
        }
        root = (*p)->root;
        cam = &gScreen.viewMtx;
        Gfx_SetLookAt(cam);
        Light_Reset();
        Gfx_UpdateLights();
        GFX_RESERVE(1);
        gfx = gDisplayListHead;
        gDPSetTexturePersp(gfx, G_TP_PERSP);
        world = *p;
        gDisplayListHead = gfx + 1;
        SceneNode_DrawMesh(root, cam, gScreen.viewMtxRsp, 0, world->tex);
    }
    return 1;
}
