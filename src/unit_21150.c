#include "common.h"
#include "math.h"
#include "race.h"
#include "ai.h"
#include "include_asm.h"

/* Parsed .BLD file header (gBldHeader at 0x80114808, all fields little-endian in file). */
typedef struct {
    /* 0x00 */ u16 magic;           /* 0xDF00 */
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ s32 lapLength;
    /* 0x08 */ u16 nodeDataSize;
    /* 0x0A */ u16 respawnDataSize;
    /* 0x0C */ u16 startOffsets[6];
    /* 0x18 */ u8 *nodeData;
    /* 0x1C */ u8 *respawnData;
} BldHeader; /* size = 0x20 */

typedef struct {
    /* 0x00 */ u8 op;
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ Vec3f pos;
    /* 0x10 */ f32 rightWidth;
    /* 0x14 */ f32 leftWidth;
    /* 0x18 */ u16 flags;
    /* 0x1A */ u16 remTime;
} BldWaypointNode;

typedef struct {
    /* 0x00 */ u8 op;
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ u16 target;
} BldJumpNode;

typedef struct {
    /* 0x00 */ u8 op;
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 pad05[3];
    /* 0x08 */ u32 flags[2];
    /* 0x10 */ u16 targets[2];
    /* 0x14 */ u8 weights[2][16];
} BldBranchNode;

typedef union {
    u8 op;
    BldWaypointNode wp;
    BldJumpNode jmp;
    BldBranchNode branch;
} BldNode; /* size = 0x34 */

extern u8 *gBldData;
extern BldHeader gBldHeader;
extern u8 gBldMirrorX;
extern char sBldSubFmt[];
extern char sBldTrackFmt[];
extern s32 (*svcFileGetSize)(char *);
extern s32 (*svcFileLoad)(char *, void *);

void *Memory_Alloc(s32 size);
void Memory_Free(void *ptr);
s32 sprintf(char *buf, const char *fmt, ...);
f32 Math_Acos(f32 x);
Vec3f Vec3_Lerp(f32 t, Vec3f a, Vec3f b);

s32 Bld_Free(void);
u8 Bld_ReadNode(BldNode *q, u16 off);

/* Loads the track's .BLD file (named after the subtitle, or the track name and number); returns 0 if
 * the file is short. */
s32 Bld_Load(RaceSetup *setup) {
    char name[0x100];
    u8 *d;
    s32 size;
    s32 i;
    u16 *ids;

    gBldData = NULL;
    if (setup->flags & 0x100) {
        sprintf(name, sBldSubFmt, setup->sub);
    } else {
        sprintf(name, sBldTrackFmt, setup->name, setup->track);
    }
    size = svcFileGetSize(name);
    if (size == 0) {
        return 1;
    }
    gBldData = Memory_Alloc(size);
    if (svcFileLoad(name, gBldData) != size) {
        return 0;
    }
    d = gBldData;
    gBldHeader.magic = d[0] | (d[1] << 8);
    gBldHeader.lapLength = d[2] | (d[3] << 8) | (d[4] << 16) | (d[5] << 24);
    gBldHeader.nodeDataSize = d[6] | (d[7] << 8);
    gBldHeader.respawnDataSize = d[8] | (d[9] << 8);
    for (i = 0, ids = gBldHeader.startOffsets; i < 6; i++) {
        ids[i] = d[0xA + i * 2] | (d[0xB + i * 2] << 8);
    }
    if (gBldHeader.magic != 0xDF00) {
        Bld_Free();
        return 1;
    }
    gBldHeader.nodeData = gBldData + 0x16;
    gBldHeader.respawnData = gBldHeader.nodeData + gBldHeader.nodeDataSize;
    return 1;
}

s32 Bld_Free(void) {
    if (gBldData != NULL) {
        Memory_Free(gBldData);
    }
    gBldData = NULL;
    return 1;
}

u8 Bld_ReadNode(BldNode *q, u16 off) {
    u8 *p;
    u8 *o;
    u8 i;
    u8 j;
    u8 *d;
    s32 v;

    o = (u8 *)q;
    p = gBldHeader.nodeData + off;
    o[0] = *p++;
    switch (o[0]) {
    case 0:
        v = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
        *(f32 *)(o + 4) = v / 4096.0f;
        p += 4;
        v = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
        *(f32 *)(o + 8) = v / 4096.0f;
        p += 4;
        v = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
        *(f32 *)(o + 0xC) = v / 4096.0f;
        p += 4;
        *(f32 *)(o + 0x10) = *p++;
        *(f32 *)(o + 0x14) = *p++;
        *(u16 *)(o + 0x18) = p[0] | (p[1] << 8);
        p += 2;
        *(u16 *)(o + 0x1A) = p[0] | (p[1] << 8);
        return 19;
    case 1:
        *(f32 *)(o + 4) = (s16)(p[0] | (p[1] << 8)) / 32.0f;
        p += 2;
        *(f32 *)(o + 8) = (s16)(p[0] | (p[1] << 8)) / 32.0f;
        p += 2;
        *(f32 *)(o + 0xC) = (s16)(p[0] | (p[1] << 8)) / 32.0f;
        p += 2;
        *(f32 *)(o + 0x10) = p[0];
        *(f32 *)(o + 0x14) = p[1];
        return 9;
    case 2:
        *(u16 *)(o + 4) = p[0] | (p[1] << 8);
        return 3;
    case 3:
        o[4] = *p++;
        for (i = 0; i < o[4]; i++) {
            ((s32 *)(o + 8))[i] = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
            p += 4;
        }
        for (i = 0; i < o[4]; i++) {
            ((u16 *)(o + 0x10))[i] = p[0] | (p[1] << 8);
            p += 2;
        }
        for (i = 0; i < o[4]; i++) {
            for (j = 0; j < 16; j++) {
                /* TODO(match-debt): integer address math keeps GCC's operand order (i * 16 + o). */
                d = (u8 *)(i * 16 + (s32)o) + 0x14;
                d[j] = *p++;
            }
        }
        return o[4] * 4 + 2 + o[4] * 2 + o[4] * 16;
    case 4:
        o[4] = *p;
        return 2;
    }
    return 0;
}

s32 Bld_InitRacer(AiPath *t, u8 i) {
    BldNode q;
    u8 n;

    if (gBldData == NULL) {
        return 0;
    }
    memset(t, 0, sizeof(AiPath));
    t->nodeOff = gBldHeader.startOffsets[i];
    t->branchSel = -1;
    n = Bld_ReadNode(&q, t->nodeOff);
    if (n == 0) {
        return 0;
    }
    if (q.op != 0) {
        return 0;
    }
    t->pos = q.wp.pos;
    t->rightWidth = q.wp.rightWidth;
    t->leftWidth = q.wp.leftWidth;
    t->flags = q.wp.flags;
    t->lapRemDist = q.wp.remTime * 0.1f;
    t->nodeOff += n;
    t->segStart = t->pos;
    t->segEnd = t->pos;
    t->rightWidth0 = t->rightWidth;
    t->leftWidth0 = t->leftWidth;
    t->rightWidth1 = t->rightWidth;
    t->leftWidth1 = t->leftWidth;
    return 1;
}

s32 Bld_StepRacer(AiPath *a, f32 dt, u8 flag, Vec3f n) {
    BldNode rec;
    Vec3f old;
    Vec3f d;
    Vec3f e;
    Vec3f t;
    Vec3f v;
    u8 k;
    u8 i;
    u8 j;
    f32 l1;
    f32 l2;
    f32 c;
    f32 f;
    f32 s;
    f32 s2;
    f32 dts;
    f32 i1;
    f32 i2;

    if (gBldData == NULL) {
        return 0;
    }
    if (a->segDur < a->segTime + dt) {
        do {
            k = Bld_ReadNode(&rec, a->nodeOff);
            switch (rec.op) {
            case 2:
                a->nodeOff = rec.jmp.target;
                break;
            case 3:
                if (a->branchSel == -1) {
                    a->branchCount = rec.branch.count;
                    for (i = 0; i < rec.branch.count; i++) {
                        a->branchFlags[i] = rec.branch.flags[i];
                        for (j = 0; j < 16; j++) {
                            a->branchWeights[i][j] = rec.branch.weights[i][j];
                        }
                    }
                    return 0;
                }
                a->nodeOff = rec.branch.targets[a->branchSel];
                a->branchSel = -1;
                break;
            case 0:
                a->nodeOff += k;
                break;
            case 1:
                a->nodeOff += k;
                break;
            case 4:
                a->nodeOff += k;
                a->jumpRemTime = rec.branch.count * (a->segDur / 1000.0f);
                a->jumpRemTime = a->jumpRemTime - (a->segTime - a->segDur) / 1000.0f;
                break;
            }
        } while (rec.op >= 2);
        a->segTime -= a->segDur;
        a->segDur = 100.0f;
        old = a->segStart;
        a->segStart = a->segEnd;
        if (rec.op == 0) {
            a->segEnd = rec.wp.pos;
            a->flags = rec.wp.flags;
            a->lapRemDist = rec.wp.remTime * (a->segDur / 1000.0f);
            a->lapRemDist = a->lapRemDist - a->segTime / 1000.0f;
            a->rightWidth0 = a->rightWidth1;
            a->leftWidth0 = a->leftWidth1;
        } else {
            a->segEnd.x = a->segStart.x + rec.wp.pos.x;
            a->segEnd.y = a->segStart.y + rec.wp.pos.y;
            a->segEnd.z = a->segStart.z + rec.wp.pos.z;
            a->rightWidth0 = a->rightWidth1;
            a->leftWidth0 = a->leftWidth1;
        }
        if (rec.op == 0) {
            a->rightWidth1 = rec.wp.rightWidth;
            a->leftWidth1 = rec.wp.leftWidth;
        } else {
            a->rightWidth1 = rec.wp.rightWidth;
            a->leftWidth1 = rec.wp.leftWidth;
        }
        a->turnRate = 0.0f;
        if (flag) {
            d.x = a->segStart.x - old.x;
            d.y = a->segStart.y - old.y;
            d.z = a->segStart.z - old.z;
            e.x = a->segEnd.x - a->segStart.x;
            e.y = a->segEnd.y - a->segStart.y;
            e.z = a->segEnd.z - a->segStart.z;
            s = d.x * n.x + d.y * n.y + d.z * n.z;
            t.x = n.x * s;
            t.y = n.y * s;
            t.z = n.z * s;
            d.x = d.x - t.x;
            d.y = d.y - t.y;
            d.z = d.z - t.z;
            s2 = e.x * n.x + e.y * n.y + e.z * n.z;
            t.x = n.x * s2;
            t.y = n.y * s2;
            t.z = n.z * s2;
            e.x = e.x - t.x;
            e.y = e.y - t.y;
            e.z = e.z - t.z;
            l1 = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
            l2 = sqrtf(e.x * e.x + e.y * e.y + e.z * e.z);
            if ((l1 > 1.0f) & (l2 > 1.0f)) {
                i1 = 1.0f / l1;
                i2 = 1.0f / l2;
                d.x *= i1;
                d.y *= i1;
                d.z *= i1;
                e.x *= i2;
                e.y *= i2;
                e.z *= i2;
                c = d.x * e.x + d.y * e.y + d.z * e.z;
                a->turnRate = Math_Acos((((c > -1.0f) ? c : -1.0f) < 1.0f) ? ((c > -1.0f) ? c : -1.0f) : 1.0f);
                t.x = d.y * e.z - e.y * d.z;
                t.y = e.x * d.z - d.x * e.z;
                t.z = d.x * e.y - e.x * d.y;
                if (t.x * n.x + t.y * n.y + t.z * n.z < 0.0f) {
                    a->turnRate = -a->turnRate;
                }
                a->turnRate = a->turnRate / 0.1f;
            }
        }
    }
    a->segTime += dt;
    f = a->segTime / a->segDur;
    v = Vec3_Lerp(f, a->segStart, a->segEnd);
    a->pos = v;
    a->rightWidth = a->rightWidth0 * (1.0f - f) + a->rightWidth1 * f;
    a->leftWidth = a->leftWidth0 * (1.0f - f) + a->leftWidth1 * f;
    dts = dt / 1000.0f;
    a->lapRemDist -= dts;
    if (a->flags & 2) {
        a->jumpRemTime -= dts;
    }
    if (gBldMirrorX != 0) {
        a->pos.x = -a->pos.x;
    }
    return 1;
}

#define ABS(x) ((x) < 0.0f ? -(x) : (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define RD16(p) ((p)[0] | ((p)[1] << 8))

/* Picks the record for the given time: binary-searches the table by key (time / 10), then steps
 * forward (wrapping) past every record lying within 120 units of one of the n positions. */
u8 Bld_FindRecord(u32 time, u32 n, Vec3f *pts, BldRespawn *out) {
    u32 i = 0;
    u32 lo;
    u32 hi;
    u32 j;
    u8 *r;
    u8 found;
    u32 key;
    f32 d[3];
    f32 m;

    if (gBldData == NULL || gBldHeader.respawnDataSize == 0) {
        return 0;
    }
    lo = 0;
    time /= 10;
    hi = (gBldHeader.respawnDataSize - 1) / 16;
    while (lo < hi) {
        i = (lo + hi) >> 1;
        r = gBldHeader.respawnData + i * 16;
        key = RD16(r + 2);
        if (key < time) {
            lo = i + 1;
        } else if (time < key) {
            hi = i;
        } else {
            lo = hi = i;
        }
    }
    i = lo;
    r = gBldHeader.respawnData + i * 16;
    key = RD16(r + 2);
    if (key < time) {
        i = 0;
    }
    do {
        r = gBldHeader.respawnData + i * 16;
        out->room = RD16(r);
        r += 2;
        out->key = RD16(r);
        r += 2;
        out->pos.x = (s16)RD16(r);
        r += 2;
        out->pos.y = (s16)RD16(r);
        r += 2;
        out->pos.z = (s16)RD16(r);
        r += 2;
        out->dir.x = (s16)RD16(r) / 4096.0f;
        r += 2;
        out->dir.y = (s16)RD16(r) / 4096.0f;
        r += 2;
        out->dir.z = (s16)RD16(r) / 4096.0f;
        found = 0;
        for (j = 0; j < n; j++) {
            d[0] = out->pos.x - pts[j].x;
            d[1] = out->pos.y - pts[j].y;
            d[2] = out->pos.z - pts[j].z;
            m = MAX(MAX(ABS(d[0]), ABS(d[1])), ABS(d[2]));
            if (m < 120.0f) {
                i++;
                found = 1;
                if (i == gBldHeader.respawnDataSize >> 4) {
                    i = 0;
                }
                break;
            }
        }
    } while (found);
    return 1;
}

s32 Bld_GetStartPos(u8 i, Vec3f *out) {
    BldNode q;

    if (gBldData == NULL) {
        return 0;
    }
    if (Bld_ReadNode(&q, gBldHeader.startOffsets[i]) == 0) {
        return 0;
    }
    if (q.op != 0) {
        return 0;
    }
    *out = q.wp.pos;
    return 1;
}

s32 Bld_GetLapLength(void) {
    return gBldHeader.lapLength;
}
