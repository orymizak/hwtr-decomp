#include "common.h"
#include "ultra64.h"
#include "gfx.h"
#include "world.h"
#include "math.h"
#include "include_asm.h"

extern void *gParticleTexBuf;
extern Particle *gParticlesBuf;
extern Particle *gParticlesAltBuf;
extern Particle *gParticlesSparksBuf;
extern char sEffectsTexName[];
extern ParticleAnimFrame *gParticleAnims[];
extern Vtx gParticleQuad32Vtx[4];
extern Gfx gParticleQuad16DrawDL[];
extern Gfx gParticleQuad32DrawDL[];
extern Gfx gParticleQuadDrawDL[];
extern Gfx gParticleSkidSetupDL[];
extern Gfx gParticleTriDrawDL[];
extern Gfx gParticleSparkSetupDL[];
extern Gfx gParticleChipDrawDL[];
extern Gfx gParticleChipSetupDL[];
extern u8 gSurfaceSkidKind[];

s32 File_GetSize(char *name);
s32 File_Load(char *name, void *dst);
void *Memory_Alloc(s32 size);
void Memory_Free(void *ptr);
void Texture_Relocate(void *tex);
void GfxPools_ReserveVtx(s32 count);
s32 Mtx_New(f32 (*m)[4]);
u8 Frustum_TestSphere(f32 (*cam)[4], f32 (*obj)[4], f32 radius);
void Mtx34_Mul(f32 (*a)[4], f32 (*b)[4], f32 (*out)[4]);
Gfx *Gfx_LoadTexture(Gfx *dl, Texture *tex);
void Quat_FromAxisAngle(Quat *out, f32 angle, Vec3f axis);
void Quat_ToMtx3(Quat q, f32 (*out)[3]);
void Quat_FromMtx3(Quat *out, f32 (*m)[3]);
s32 rand(void);
int abs(int);

void ParticlePool_Init(ParticlePool *pool, Particle *buf, u32 cap);

/* Loads the particle textures (30, packed and 8-byte aligned) and allocates the three particle pools. */
void Particles_Init(void) {
    Texture *t;
    u32 i;

    t = Memory_Alloc(File_GetSize(sEffectsTexName));
    gParticleTexBuf = t;
    File_Load(sEffectsTexName, t);
    gParticleTextures[0] = NULL;
    for (i = 1; i < 31; i++) {
        Texture_Relocate(t);
        gParticleTextures[i] = t;
        if (t->format == 3) {
            t = (Texture *)((u8 *)t->data + t->width * t->height * 4);
        } else if (t->format == 0) {
            t = (Texture *)((u8 *)t->data + t->width * t->height * 2);
        } else if (t->format == 1) {
            t = (Texture *)((u8 *)t->data + t->width * t->height);
        }
        t = (Texture *)(((u32)t + 7) & ~7);
    }
    /* TODO(match-debt): the loop counter is reused for the first pool buffer; with a separate variable
       the counter and the texture slot pointer swap registers. */
    i = (u32)Memory_Alloc(0x2A00);
    gParticlesBuf = (Particle *)i;
    gParticlesAltBuf = Memory_Alloc(0x5400);
    gParticlesSparksBuf = Memory_Alloc(0x1500);
    ParticlePool_Init(&gParticles, gParticlesBuf, 0x60);
    ParticlePool_Init(&gParticlesAlt, gParticlesAltBuf, 0xC0);
    ParticlePool_Init(&gParticlesSparks, gParticlesSparksBuf, 0x30);
}

void Particles_FreeAll(void) {
    if (gParticlesBuf != NULL) {
        Memory_Free(gParticlesBuf);
    }
    if (gParticlesAltBuf != NULL) {
        Memory_Free(gParticlesAltBuf);
    }
    if (gParticlesSparksBuf != NULL) {
        Memory_Free(gParticlesSparksBuf);
    }
    if (gParticleTexBuf != NULL) {
        Memory_Free(gParticleTexBuf);
    }
    gParticlesBuf = NULL;
    gParticlesAltBuf = NULL;
    gParticlesSparksBuf = NULL;
    gParticleTexBuf = NULL;
}

void ParticlePool_Init(ParticlePool *pool, Particle *buf, u32 cap) {
    pool->tail = 0;
    pool->head = 0;
    pool->buf = buf;
    pool->cap = cap;
}

inline void ParticlePool_FadeOldest(ParticlePool *pool) {
    u32 i;
    Particle *p;

    if (pool != NULL) {
        i = pool->head + 15;
        if (i >= pool->cap) {
            i -= pool->cap;
        }
        p = &pool->buf[i];
        if (p->flags & 4) {
            p->alphaVel = -0xE00;
        }
    }
}

inline void ParticlePool_Push(ParticlePool *pool, Particle *p) {
    if (pool != NULL) {
        if (!(p->flags & 0x80)) {
            p->anim = gParticleAnims[p->kind];
            p->kind = p->anim->texIdx;
            p->frames = p->anim->frames;
        } else {
            p->frames = 0;
        }
        pool->buf[pool->head] = *p;
        if (++pool->head == pool->cap) {
            pool->head = 0;
        }
        if (pool->head == pool->tail) {
            if (++pool->tail == pool->cap) {
                pool->tail = 0;
            }
        }
        ParticlePool_FadeOldest(pool);
    }
}

void Particles_Draw(ParticlePool *pool, Mtx34f *cam) {
    f32 (*m)[4] = cam->m;
    f32 a[3][4];
    f32 b[3][4];
    f32 r[3][3];
    f32 ma[3][3];
    f32 mb[3][3];
    Quat q;
    Gfx *last;
    s32 i;
    Particle *p;
    Texture *cur;
    Texture *tex;
    s32 k;
    s32 changed;
    s32 mtx;
    Gfx *dl;
    Gfx *dl2;
    f32 c;
    f32 s;
    f32 u;
    f32 v;
    f32 sc;

    if (pool != NULL) {
        GFX_RESERVE(1);
        cur = NULL;
        changed = 0;
        last = NULL;
        gDPPipeSync(gDisplayListHead++);
        for (i = pool->tail; ; i++) {
            if (i == pool->cap) {
                i = 0;
            }
            if (i == pool->head) {
                break;
            }
            p = &pool->buf[i];
            if (p->life == 0) {
                continue;
            }
            r[0][0] = r[0][1] = r[0][2] = r[1][0] = r[1][1] = r[1][2] = r[2][0] = r[2][1] = r[2][2] = 0.0f;
            r[0][0] = r[1][1] = r[2][2] = 1.0f;
            a[0][0] = 1.0f;
            a[0][1] = 0.0f;
            a[0][2] = 0.0f;
            a[0][3] = p->pos.x;
            a[1][0] = 0.0f;
            a[1][1] = 1.0f;
            a[1][2] = 0.0f;
            a[1][3] = p->pos.y;
            a[2][0] = 0.0f;
            a[2][1] = 0.0f;
            a[2][2] = 1.0f;
            a[2][3] = p->pos.z;
            if (Frustum_TestSphere(m, a, p->radius) != 1) {
                continue;
            }
            if (p->flags & 1) {
                b[0][1] = b[0][2] = b[1][0] = b[1][2] = b[2][0] = b[2][1] = 0.0f;
                b[0][0] = b[1][1] = b[2][2] = p->q.x / 256.0f * p->anim->scale;
                b[0][3] = m[0][0] * a[0][3] + m[0][1] * a[1][3] + m[0][2] * a[2][3] + m[0][3];
                b[1][3] = m[1][0] * a[0][3] + m[1][1] * a[1][3] + m[1][2] * a[2][3] + m[1][3];
                b[2][3] = m[2][0] * a[0][3] + m[2][1] * a[1][3] + m[2][2] * a[2][3] + m[2][3];
                c = cosf(p->q.z);
                s = sinf(p->q.z);
                u = b[0][0] * c + b[0][1] * s; v = b[0][1] * c - b[0][0] * s; b[0][0] = u; b[0][1] = v;
                u = b[1][0] * c + b[1][1] * s; v = b[1][1] * c - b[1][0] * s; b[1][0] = u; b[1][1] = v;
                u = b[2][0] * c + b[2][1] * s; v = b[2][1] * c - b[2][0] * s; b[2][0] = u; b[2][1] = v;
            } else if (p->flags & 8) {
                Quat_FromAxisAngle(&q, p->angle, p->axis);
                Quat_ToMtx3(q, mb);
                Quat_ToMtx3(p->q, ma);
                r[0][0] = mb[0][0] * ma[0][0] + mb[0][1] * ma[1][0] + mb[0][2] * ma[2][0];
                r[0][1] = mb[0][0] * ma[0][1] + mb[0][1] * ma[1][1] + mb[0][2] * ma[2][1];
                r[0][2] = mb[0][0] * ma[0][2] + mb[0][1] * ma[1][2] + mb[0][2] * ma[2][2];
                r[1][0] = mb[1][0] * ma[0][0] + mb[1][1] * ma[1][0] + mb[1][2] * ma[2][0];
                r[1][1] = mb[1][0] * ma[0][1] + mb[1][1] * ma[1][1] + mb[1][2] * ma[2][1];
                r[1][2] = mb[1][0] * ma[0][2] + mb[1][1] * ma[1][2] + mb[1][2] * ma[2][2];
                r[2][0] = mb[2][0] * ma[0][0] + mb[2][1] * ma[1][0] + mb[2][2] * ma[2][0];
                r[2][1] = mb[2][0] * ma[0][1] + mb[2][1] * ma[1][1] + mb[2][2] * ma[2][1];
                r[2][2] = mb[2][0] * ma[0][2] + mb[2][1] * ma[1][2] + mb[2][2] * ma[2][2];
                a[0][0] = r[0][0];
                a[0][1] = r[0][1];
                a[0][2] = r[0][2];
                a[0][3] = p->pos.x;
                a[1][0] = r[1][0];
                a[1][1] = r[1][1];
                a[1][2] = r[1][2];
                a[1][3] = p->pos.y;
                a[2][0] = r[2][0];
                a[2][1] = r[2][1];
                a[2][2] = r[2][2];
                a[2][3] = p->pos.z;
                sc = p->radius / 256.0f;
                a[0][0] *= sc;
                a[0][1] *= sc;
                a[0][2] *= sc;
                a[1][0] *= sc;
                a[1][1] *= sc;
                a[1][2] *= sc;
                a[2][0] *= sc;
                a[2][1] *= sc;
                a[2][2] *= sc;
                Mtx34_Mul(m, a, b);
            } else {
                b[0][0] = m[0][0];
                b[0][1] = m[0][1];
                b[0][2] = m[0][2];
                b[1][0] = m[1][0];
                b[1][1] = m[1][1];
                b[1][2] = m[1][2];
                b[2][0] = m[2][0];
                b[2][1] = m[2][1];
                b[2][2] = m[2][2];
                b[0][3] = m[0][0] * a[0][3] + m[0][1] * a[1][3] + m[0][2] * a[2][3] + m[0][3];
                b[1][3] = m[1][0] * a[0][3] + m[1][1] * a[1][3] + m[1][2] * a[2][3] + m[1][3];
                b[2][3] = m[2][0] * a[0][3] + m[2][1] * a[1][3] + m[2][2] * a[2][3] + m[2][3];
            }
            mtx = Mtx_New(b);
            GFX_RESERVE(14);
            gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(mtx), G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
            gDPPipeSync(gDisplayListHead++);
            if (!(p->flags & 0x80)) {
                k = p->kind;
                tex = gParticleTextures[k];
                if (cur != tex && k != 0) {
                    cur = tex;
                    changed = 1;
                }
            } else if (cur != (Texture *)p->anim) {
                cur = (Texture *)p->anim;
                changed = 1;
            }
            if (changed == 1) {
                gDisplayListHead = Gfx_LoadTexture(gDisplayListHead, cur);
                changed = 0;
            }
            if (p->flags & 2) {
                dl = gParticleSkidSetupDL;
                dl2 = gParticleQuadDrawDL;
            } else if (p->flags & 0x20) {
                dl = gParticleSparkSetupDL;
                dl2 = gParticleTriDrawDL;
            } else if (p->flags & 0x40) {
                dl = gParticleChipSetupDL;
                dl2 = gParticleChipDrawDL;
            } else {
                dl = gParticleBillboardSetupDL;
                dl2 = gParticleQuad32DrawDL;
                /* TODO (Bug potential):
                Si en la primera partícula activa flags no tiene el bit 0x80 y kind es 0, cur no se inicializa (permanece NULL), provocando una desreferencia de puntero nulo al evaluar cur->kind.
                */
                if (cur->width == 16) {
                    dl2 = gParticleQuad16DrawDL;
                }
            }
            if (last != dl) {
                last = dl;
                gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(last));
            }
            gDPPipeSync(gDisplayListHead++);
            gDPSetPrimColor(gDisplayListHead++, 0, 0, p->r, p->g, p->b, p->alpha >> 8);
            if (p->flags & 2) {
                GfxPools_ReserveVtx(4);
                memcpy(gVtxHead, p, 4 * sizeof(Vtx));
                gSPVertex(gDisplayListHead++, OS_K0_TO_PHYSICAL(gVtxHead), 4, 0);
                gVtxHead += 4;
            } else if (p->flags & 0x20) {
                GfxPools_ReserveVtx(3);
                memcpy(gVtxHead, gParticleQuad32Vtx, 3 * sizeof(Vtx));
                gVtxHead[1].v.ob[0] = 1;
                gVtxHead[0].v.ob[0] = 0;
                gVtxHead[0].v.ob[1] = 0;
                gVtxHead[0].v.ob[2] = 0;
                gVtxHead[1].v.ob[1] = 1;
                gVtxHead[1].v.ob[2] = 1;
                gVtxHead[2].v.ob[0] = p->vel.x * p->q.x;
                gVtxHead[2].v.ob[1] = p->vel.y * p->q.x;
                gVtxHead[2].v.ob[2] = p->vel.z * p->q.x;
                gVtxHead[1].v.cn[0] = gVtxHead[0].v.cn[0] = p->r;
                gVtxHead[1].v.cn[1] = gVtxHead[0].v.cn[1] = p->g;
                gVtxHead[1].v.cn[2] = gVtxHead[0].v.cn[2] = p->b;
                gVtxHead[1].v.cn[3] = gVtxHead[0].v.cn[3] = p->alpha >> 8;
                gVtxHead[2].v.cn[0] = p->r;
                gVtxHead[2].v.cn[1] = 0;
                gVtxHead[2].v.cn[2] = 0;
                gVtxHead[2].v.cn[3] = p->alpha >> 8;
                gSPVertex(gDisplayListHead++, OS_K0_TO_PHYSICAL(gVtxHead), 3, 0);
                gVtxHead += 3;
            }
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(dl2));
        }
        GFX_RESERVE(1);
        gDPPipeSync(gDisplayListHead++);
    }
}

/* Rotate the 3x3 part of m by angle a about the matrix's own Z, Y and X axes (post-multiply). */
static inline void Mtx34_RotateZ(Mtx34f *m, f32 a) {
    f32 c, s, u, v;

    c = cosf(a);
    s = sinf(a);
    u = m->m[0][0] * c + m->m[0][1] * s; v = m->m[0][1] * c - m->m[0][0] * s; m->m[0][0] = u; m->m[0][1] = v;
    u = m->m[1][0] * c + m->m[1][1] * s; v = m->m[1][1] * c - m->m[1][0] * s; m->m[1][0] = u; m->m[1][1] = v;
    u = m->m[2][0] * c + m->m[2][1] * s; v = m->m[2][1] * c - m->m[2][0] * s; m->m[2][0] = u; m->m[2][1] = v;
}

static inline void Mtx34_RotateY(Mtx34f *m, f32 a) {
    f32 c, s, u, v;

    c = cosf(a);
    s = sinf(a);
    u = m->m[0][0] * c - m->m[0][2] * s; v = m->m[0][2] * c + m->m[0][0] * s; m->m[0][0] = u; m->m[0][2] = v;
    u = m->m[1][0] * c - m->m[1][2] * s; v = m->m[1][2] * c + m->m[1][0] * s; m->m[1][0] = u; m->m[1][2] = v;
    u = m->m[2][0] * c - m->m[2][2] * s; v = m->m[2][2] * c + m->m[2][0] * s; m->m[2][0] = u; m->m[2][2] = v;
}

static inline void Mtx34_RotateX(Mtx34f *m, f32 a) {
    f32 c, s, u, v;

    c = cosf(a);
    s = sinf(a);
    u = m->m[0][1] * c + m->m[0][2] * s; v = m->m[0][2] * c - m->m[0][1] * s; m->m[0][1] = u; m->m[0][2] = v;
    u = m->m[1][1] * c + m->m[1][2] * s; v = m->m[1][2] * c - m->m[1][1] * s; m->m[1][1] = u; m->m[1][2] = v;
    u = m->m[2][1] * c + m->m[2][2] * s; v = m->m[2][2] * c - m->m[2][1] * s; m->m[2][1] = u; m->m[2][2] = v;
}

void ParticlePool_Update(ParticlePool *pool) {
    u32 i;
    u32 prev;
    Particle *p;

    if (pool == NULL) {
        return;
    }
    i = pool->tail;
    while (1) {
        if (i == pool->cap) {
            i = 0;
        }
        if (i == (u32)pool->head) {
            break;
        }
        p = &pool->buf[i];
        if (p->life != 0) {
            p->life--;
            p->pos.x += p->vel.x;
            p->pos.y += p->vel.y;
            p->pos.z += p->vel.z;
            p->vel.z += p->gravity;
            if (p->flags & 0x10) {
                p->angle += p->spin;
            }
            {
                u32 a = p->flags & 1;
                if (p->flags & 0x20) {
                    goto L_ok;
                }
                if (a) {
L_ok:
                    p->q.x += p->q.y;
                    p->q.z += p->q.w;
                    if (p->q.x <= 0.5) {
                        p->life = 0;
                    }
                }
            }
            if (abs(p->alphaVel) >= p->alpha) {
                p->life = 0;
            } else {
                p->alpha += p->alphaVel;
            }
            if (p->frames != 0) {
                p->frames--;
                if (p->frames == 0) {
                    p->anim++;
                    p->kind = p->anim->texIdx;
                    p->frames = p->anim->frames;
                }
            }
        } else {
            if (i != (u32)pool->tail) {
                prev = i;
                if (prev == 0) {
                    prev = pool->cap;
                }
                prev--;
                *p = pool->buf[prev];
                pool->buf[prev].life = 0;
            } else {
                pool->tail = i + 1;
                if (pool->tail == (s32)pool->cap) {
                    pool->tail = 0;
                }
            }
        }
        i++;
    }
}

static inline f32 maxf_sm_(f32 a, f32 b) {
    return a > b ? a : b;
}

void SkidMark_AddQuad(Vec3f p0, Vec3f p1, Vec3f p2, Vec3f p3, Vec3f center, s32 alpha, s32 surf) {
    Particle p;

    surf = gSurfaceSkidKind[surf];
    p.pos = center;
    p.flags = 6;
    p.life = 0xFFFF;
    p.vel.x = p.vel.y = p.vel.z = 0.0f;
    p.gravity = 0.0f;
    p.alpha = (alpha + 0x5A) << 8;
    p.alphaVel = -0x40;
    p.r = p.g = p.b = 0xFF;
    p.kind = surf;

    memcpy(&p, gParticleQuad32Vtx, 4 * sizeof(Vtx));

    p0.x -= center.x; p0.y -= center.y; p0.z -= center.z;
    p1.x -= center.x; p1.y -= center.y; p1.z -= center.z;
    p2.x -= center.x; p2.y -= center.y; p2.z -= center.z;
    p3.x -= center.x; p3.y -= center.y; p3.z -= center.z;

    p0.z += 3.5;
    p1.z += 3.5;
    p2.z += 3.5;
    p3.z += 3.5;

    ((Vtx *)&p)[0].v.ob[0] = p0.x;
    ((Vtx *)&p)[0].v.ob[1] = p0.y;
    ((Vtx *)&p)[0].v.ob[2] = p0.z;

    ((Vtx *)&p)[1].v.ob[0] = p1.x;
    ((Vtx *)&p)[1].v.ob[1] = p1.y;
    ((Vtx *)&p)[1].v.ob[2] = p1.z;

    ((Vtx *)&p)[2].v.ob[0] = p3.x;
    ((Vtx *)&p)[2].v.ob[1] = p3.y;
    ((Vtx *)&p)[2].v.ob[2] = p3.z;

    ((Vtx *)&p)[3].v.ob[0] = p2.x;
    ((Vtx *)&p)[3].v.ob[1] = p2.y;
    ((Vtx *)&p)[3].v.ob[2] = p2.z;

    p.radius = maxf_sm_(p0.x * p0.x + p0.y * p0.y + p0.z * p0.z, p1.x * p1.x + p1.y * p1.y + p1.z * p1.z);
    p.radius = maxf_sm_(p2.x * p2.x + p2.y * p2.y + p2.z * p2.z, p.radius);
    p.radius = maxf_sm_(p3.x * p3.x + p3.y * p3.y + p3.z * p3.z, p.radius);
    p.radius = maxf_sm_(p.radius, 0.0f);
    p.radius = sqrtf(p.radius);

    ParticlePool_Push(&gParticlesAlt, &p);
}

/* Spawns a coloured particle of the given kind at pos, sized by size. */
void Particle_SpawnColored(Vec3f pos, u32 size, s32 kind, s32 r, s32 g, s32 b) {
    Particle p;

    p.pos = pos;
    p.vel.x = (rand() & 3) + 3;
    p.vel.y = (rand() & 3) + 5;
    p.vel.z = rand() & 1;
    p.gravity = 0.0f;
    p.flags = 1;
    p.q.x = (rand() & 7) + 12 + size / 5;
    p.q.y = -1.0f;
    p.q.z = rand();
    p.q.w = ((rand() & 0xFF) - 128.0f) / 1000.0f;
    p.life = 1000;
    p.kind = kind;
    p.alpha = ((rand() & 0xF) + (size / 2 + 100)) << 8;
    p.alphaVel = -((rand() & 3) + 6) << 8;
    p.r = r;
    p.g = g;
    p.b = b;
    p.radius = 100.0f;
    ParticlePool_Push(&gParticles, &p);
}

/* Spawns a particle of the given kind near pos (jittered by up to 64 units), sized by size. */
void Particle_SpawnJittered(Vec3f pos, u32 size, s32 kind) {
    Particle p;

    p.pos = pos;
    p.pos.x += (rand() & 0x7F) - 0x3F;
    p.pos.y += (rand() & 0x7F) - 0x3F;
    p.pos.z += (rand() & 0x7F) - 0x3F;
    p.vel.x = 0.0f;
    p.vel.y = 0.0f;
    p.vel.z = rand() & 1;
    p.gravity = 0.0f;
    p.flags = 1;
    p.q.x = (rand() & 0xF) + 42 + size / 5;
    p.q.y = -1.0f;
    p.q.z = rand();
    p.q.w = ((rand() & 0xFF) - 128.0f) / 1000.0f;
    p.life = 1200;
    p.kind = kind;
    p.alpha = ((rand() & 0xF) + (size / 2 + 120)) << 8;
    p.alphaVel = -((rand() & 3) + 5) << 8;
    p.r = (rand() & 0xF) + 90;
    p.g = (rand() & 0xF) + 90;
    p.b = (rand() & 0x1F) + 100;
    p.radius = 100.0f;
    ParticlePool_Push(&gParticlesAlt, &p);
}

void Particle_SpawnBurst(Vec3f pos, u32 n, Texture *tex, Vec3f vel) {
    Particle p;
    Mtx34f m;
    Vec3f t;
    f32 r[3][3];
    Quat q;
    s32 bits;
    f32 a;

    p.pos = pos;
    p.vel.x = vel.x;
    p.vel.y = vel.y;
    p.vel.z = vel.z;
    p.gravity = -5.0f;
    p.flags = 0x98;
    p.radius = n + (rand() & 0xF);
    p.kind = 0;
    bits = rand();
    m.m[0][0] = m.m[0][1] = m.m[0][2] = m.m[0][3] = m.m[1][0] = m.m[1][1] = m.m[1][2] = m.m[1][3] = m.m[2][0] = m.m[2][1] = m.m[2][2] = m.m[2][3] = 0.0f;
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 1.0f;
    a = (f32) (rand() & 0x3F) / 32.0f;
    if (bits & 1) {
        a = -a;
    }
    Mtx34_RotateZ(&m, a);
    a = (f32) (rand() & 0x3F) / 32.0f;
    if (bits & 2) {
        a = -a;
    }
    Mtx34_RotateY(&m, a);
    a = (f32) (rand() & 0x3F) / 32.0f;
    if (bits & 4) {
        a = -a;
    }
    Mtx34_RotateX(&m, a);
    r[0][0] = m.m[0][0];
    r[0][1] = m.m[0][1];
    r[0][2] = m.m[0][2];
    r[1][0] = m.m[1][0];
    r[1][1] = m.m[1][1];
    r[1][2] = m.m[1][2];
    r[2][0] = m.m[2][0];
    r[2][1] = m.m[2][1];
    r[2][2] = m.m[2][2];
    /* TODO (Clean version): [evaluated 2026-11-18: removing it changes the ROM]
    La variable local 't' almacena componentes de traslación de la matriz pero su valor nunca se vuelve a leer (código muerto original). Se mantiene para preservar la distribución de registros y stack frame para el match.
    */
    t.x = m.m[0][3];
    t.y = m.m[1][3];
    t.z = m.m[2][3];
    Quat_FromMtx3(&q, r);
    p.q = q;
    a = (f32) (rand() & 0x3F) / 16.0f;
    if (bits & 0x10) {
        a = -a;
    }
    Mtx34_RotateZ(&m, a);
    a = (f32) (rand() & 0x3F) / 16.0f;
    if (bits & 0x20) {
        a = -a;
    }
    Mtx34_RotateY(&m, a);
    a = (f32) (rand() & 0x3F) / 16.0f;
    if (bits & 0x40) {
        a = -a;
    }
    Mtx34_RotateX(&m, a);
    p.axis.x = m.m[0][0];
    p.axis.y = m.m[0][1];
    p.axis.z = m.m[0][2];
    a = (f32) (rand() & 0x3F) / 128.0f;
    if (bits & 8) {
        a = -a;
    }
    p.angle = a;
    a = (f32) (rand() & 0x3F) / 128.0f;
    if (bits & 0x10) {
        a = -a;
    }
    p.spin = a;
    p.life = 1000;
    p.alpha = 0xFFFF;
    /* TODO (Clean version): [evaluated 2026-11-18: -(x << 8) changes the ROM]
    Operación con desplazamiento a la izquierda de un número negativo (-((rand() & 3) + 8) << 8). En C limpio se escribiría explícitamente como -(((rand() & 3) + 8) << 8) para evitar depender de precedencia de operadores y comportamiento de shifts negativos. Se mantiene para el match.
    */
    p.alphaVel = -((rand() & 3) + 8) << 8;
    p.r = 0xDC;
    p.g = 0xDC;
    p.b = 0xDC;
    p.anim = (ParticleAnimFrame *)tex;
    ParticlePool_Push(&gParticles, &p);
}

/* Spawns a kind-11 particle at pos with a velocity jittered around vel. */
void Particle_SpawnJitteredVel(Vec3f pos, Vec3f vel) {
    Particle p;

    p.pos = pos;
    p.vel.x = vel.x + (rand() & 3) - 1.0f;
    p.vel.y = vel.y + (rand() & 3) - 2.0f;
    p.vel.z = vel.z + (rand() & 3) - 1.0f;
    p.gravity = -3.0f;
    p.flags = 1;
    p.q.x = (rand() & 3) + 14;
    p.q.y = 1.0f;
    p.q.z = rand();
    p.q.w = ((rand() & 0xFF) - 128.0f) / 1000.0f;
    p.life = 1000;
    p.kind = 11;
    p.alpha = ((rand() & 0xF) + 150) << 8;
    p.alphaVel = -((rand() & 3) + 3) << 8;
    p.r = 200;
    p.g = 200;
    p.b = 200;
    p.radius = 100.0f;
    ParticlePool_Push(&gParticles, &p);
}

/* Spawns a kind-12 particle at pos moving with vel. */
void Particle_SpawnWithVel(Vec3f pos, Vec3f vel) {
    Particle p;

    p.pos = pos;
    p.vel.x = vel.x;
    p.vel.y = vel.y;
    p.vel.z = vel.z;
    p.gravity = -1.0f;
    p.flags = 1;
    p.q.x = (rand() & 0xF) + 24;
    p.q.y = 2.0f;
    p.q.z = rand();
    p.q.w = ((rand() & 0xFF) - 128.0f) / 1000.0f;
    p.life = 1000;
    p.kind = 12;
    p.alpha = ((rand() & 0xF) + 150) << 8;
    p.alphaVel = -((rand() & 3) + 2) << 8;
    p.r = 200;
    p.g = 200;
    p.b = 200;
    p.radius = 100.0f;
    ParticlePool_Push(&gParticles, &p);
}
