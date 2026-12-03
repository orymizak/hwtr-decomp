#include "common.h"
#include "ultra64.h"
#include "gfx.h"
#include "include_asm.h"

/* One translucent mesh entry stored in a SortQueue: material ID plus full and continuation DLs. */
typedef struct {
    /* 0x00 */ s32 matId;
    /* 0x04 */ Gfx *setupAndDrawDL;
    /* 0x08 */ Gfx *drawOnlyDL;
} SortMeshDL; /* size = 0x0C */

/* Subset of a Mesh passed to SortQueue_AddMesh / SortQueue_AddMeshTo. */
typedef struct {
    /* 0x00 */ u16 nSub;
    /* 0x02 */ u8 pad02[6];
    /* 0x08 */ s16 *centers;        /* nSub * 3 local-space centers */
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ SortMeshDL *subDLs;  /* nSub entries */
} SortMesh;

/* Depth-sorted translucent draw queue (0x41F0 bytes; two instances live in gSortQueueBufs). */
typedef struct {
    /* 0x0000 */ u32 magic;         /* 0xA87BC3E8 */
    /* 0x0004 */ s32 start;
    /* 0x0008 */ s32 end;
    /* 0x000C */ Gfx *dlPtr;
    /* 0x0010 */ SortMeshDL *dl[600];
    /* 0x0970 */ Mtx *mtx[600];
    /* 0x12D0 */ f32 depth[600];
    /* 0x1C30 */ Gfx dlBuf[0x4B8];
} SortQueue; /* size = 0x41F0 */

extern SortQueue *gSortQueues[2];
extern SortQueue gSortQueueBufs[2];
extern s32 gSortQueueIndex;

void SortQueue_Sort(SortQueue *q);
void SortQueue_Draw(SortQueue *q);

void SortQueue_AddMeshTo(SortQueue *q, SortMesh *m, Mtx *mtx, f32 *viewMtx) {
    s32 j;
    s32 i;

    if ((u32)(m->nSub + q->end) < 599U) {
        j = q->end;
        for (i = 0; i < m->nSub; j++, i++) {
            q->dl[j] = &m->subDLs[i];
            q->mtx[j] = mtx;
            q->depth[j] = viewMtx[8] * m->centers[i * 3] + viewMtx[9] * m->centers[i * 3 + 1] +
                          viewMtx[10] * m->centers[i * 3 + 2] + viewMtx[11];
        }
        q->end = j;
    }
}

void SortQueue_AddTo(SortQueue *q, SortMeshDL *dl, Mtx *mtx, f32 depth) {
    s32 n = q->end;

    if ((u32)(n + 1) < 599U) {
        q->dl[n] = dl;
        q->mtx[n] = mtx;
        q->depth[n] = depth;
        q->end++;
    }
}

#define SORTQ_SWAP(i, j) { \
    ta = q->dl[i]; q->dl[i] = q->dl[j]; q->dl[j] = ta; \
    tk = q->depth[i]; q->depth[i] = q->depth[j]; q->depth[j] = tk; \
    tb = q->mtx[i]; q->mtx[i] = q->mtx[j]; q->mtx[j] = tb; \
}

void SortQueue_Sort(SortQueue *q) {
    s32 stack[50];
    s32 *sp;
    s32 l;
    s32 r;
    s32 i;
    s32 j;
    SortMeshDL *ta;
    Mtx *tb;
    f32 tk;
    f32 pivot;

    l = q->start;
    r = q->end - 1;
    if (r - l < 2) {
        return;
    }
    sp = stack;
    for (;;) {
        if (r - l < 7) {
            for (j = l + 1; j <= r; j++) {
                pivot = q->depth[j];
                for (i = j - 1; i >= l; i--) {
                    if (q->depth[i] <= pivot) {
                        break;
                    }
                    SORTQ_SWAP(i, i + 1);
                }
            }
            if (sp == stack) {
                break;
            }
            r = *sp--;
            l = *sp--;
        } else {
            SORTQ_SWAP(l, (l + r) >> 1);
            if (q->depth[l + 1] > q->depth[r]) {
                SORTQ_SWAP(r, l + 1);
            }
            if (q->depth[l] > q->depth[r]) {
                SORTQ_SWAP(r, l);
            }
            if (q->depth[l + 1] > q->depth[l]) {
                SORTQ_SWAP(l, l + 1);
            }
            i = l + 1;
            j = r;
            pivot = q->depth[l];
            for (;;) {
                do {
                    i++;
                } while (q->depth[i] < pivot);
                do {
                    j--;
                } while (q->depth[j] > pivot);
                if (j < i) {
                    break;
                }
                SORTQ_SWAP(j, i);
            }
            SORTQ_SWAP(j, l);
            sp += 2;
            if (r - i + 1 >= j - l) {
                sp[0] = r;
                sp[-1] = i;
                r = j - 1;
            } else {
                sp[0] = j - 1;
                sp[-1] = l;
                l = i;
            }
        }
    }
}

void SortQueue_Draw(SortQueue *q) {
    Gfx *g;
    Mtx *mtx;
    s32 matId;
    u32 i;

    matId = -1;
    g = q->dlPtr;
    mtx = NULL;
    GFX_RESERVE(1);
    gSPDisplayList(gDisplayListHead, OS_K0_TO_PHYSICAL(g));
    gDPPipeSync(g++);
    gDPSetDepthSource(g++, G_ZS_PIXEL);
    gDPSetTexturePersp(g++, G_TP_PERSP);
    gDPSetCycleType(g++, G_CYC_2CYCLE);
    gSPClearGeometryMode(g++, 0xFFFFFFFF);
    gSPSetGeometryMode(g++, G_ZBUFFER | G_SHADE | G_FOG | G_SHADING_SMOOTH);
    gDisplayListHead++;
    for (i = q->start; i < (u32)q->end; i++) {
        if (q->mtx[i] != mtx) {
            mtx = q->mtx[i];
            gSPMatrix(g++, OS_K0_TO_PHYSICAL(mtx), G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
        }
        if (q->dl[i]->matId != matId) {
            matId = q->dl[i]->matId;
            gSPDisplayList(g++, OS_K0_TO_PHYSICAL(q->dl[i]->setupAndDrawDL));
        } else {
            gSPDisplayList(g++, OS_K0_TO_PHYSICAL(q->dl[i]->drawOnlyDL));
        }
    }
    gSPEndDisplayList(g++);
    q->dlPtr = g;
    q->start = q->end;
}

void SortQueue_Init(void) {
    gSortQueues[0] = &gSortQueueBufs[0];
    gSortQueues[1] = &gSortQueueBufs[1];
    gSortQueues[0]->end = 0;
    gSortQueues[1]->end = 0;
    gSortQueues[0]->start = 0;
    gSortQueues[1]->start = 0;
    gSortQueues[0]->dlPtr = gSortQueues[0]->dlBuf;
    gSortQueues[1]->dlPtr = gSortQueues[1]->dlBuf;
    gSortQueues[0]->magic = 0xA87BC3E8;
    gSortQueues[1]->magic = 0xA87BC3E8;
    gSortQueueIndex = 0;
}

void SortQueue_Shutdown(void) {
    gSortQueues[0] = NULL;
    gSortQueues[1] = NULL;
}

/* Queues the mesh sub-DLs with their view depth in the current queue. */
void SortQueue_AddMesh(SortMesh *m, Mtx *mtx, f32 *viewMtx) {
    SortQueue *q = gSortQueues[gSortQueueIndex];
    s32 j;
    s32 i;

    if ((u32)(m->nSub + q->end) < 599U) {
        j = q->end;
        for (i = 0; i < m->nSub; j++, i++) {
            q->dl[j] = &m->subDLs[i];
            q->mtx[j] = mtx;
            q->depth[j] = viewMtx[8] * m->centers[i * 3] + viewMtx[9] * m->centers[i * 3 + 1] +
                          viewMtx[10] * m->centers[i * 3 + 2] + viewMtx[11];
        }
        q->end = j;
    }
}

void SortQueue_Add(SortMeshDL *dl, Mtx *mtx, f32 depth) {
    SortQueue *q = gSortQueues[gSortQueueIndex];
    s32 n = q->end;

    if ((u32)(n + 1) < 599U) {
        q->dl[n] = dl;
        q->mtx[n] = mtx;
        q->depth[n] = depth;
        q->end++;
    }
}

void SortQueue_Flush(void) {
    SortQueue_Sort(gSortQueues[gSortQueueIndex]);
    SortQueue_Draw(gSortQueues[gSortQueueIndex]);
}

void SortQueue_Swap(void) {
    s32 i = gSortQueueIndex ^ 1;

    gSortQueues[i]->start = 0;
    gSortQueues[i]->end = 0;
    gSortQueueIndex = i;
    gSortQueues[i]->dlPtr = gSortQueues[i]->dlBuf;
}
