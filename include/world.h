#ifndef WORLD_H
#define WORLD_H

#include "gfx.h"
#include "math.h"

struct TrackWorld;
struct TrackModel;

/* Wheel ground-contact history used for skid-mark quad strips (0x30). */
typedef struct {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f n;
    /* 0x18 */ Vec3f lastPos;
    /* 0x24 */ Vec3f lastN;
} WheelContact; /* size = 0x30 */

/* Global track world, car model slots, wheel-effect state and cheat flags (gWorld at 0x8013816C). */
typedef struct {
    /* 0x000 */ struct TrackWorld *trackWorld;
    /* 0x004 */ struct TrackWorld *trackSky;
    /* 0x008 */ struct TrackModel *models[6];
    /* 0x020 */ void *collLevel;
    /* 0x024 */ s8 wheelState[6][6];          /* 0 none, 1 first frame, 2 held */
    /* 0x048 */ s8 wheelFrames[6][6];         /* frames in contact, 0-80 */
    /* 0x06C */ s8 wheelSurface[6][6];        /* surface under each wheel */
    /* 0x090 */ WheelContact wheelContact[6][6];
    /* 0x750 */ Vec3f wheelTouchPos[6][6];    /* where current contact started */
    /* 0x900 */ u8 wrecked[6];
    /* 0x906 */ u8 paletteMode[6];
    /* 0x90C */ s32 lightCur[6];              /* current per-car light level (0..100) */
    /* 0x924 */ s32 lightTgt[6];              /* target per-car light level (20 or 100) */
    /* 0x93C */ s32 dt;                       /* last World_Update dt (0 when paused) */
    /* 0x940 */ u8 anyWheelContact;           /* set when any wheel has ground contact */
    /* 0x941 */ u8 unusedFlag;                /* cleared in World_Init */
    /* 0x942 */ u8 flatTextures;              /* cheat 0x08: flat-shaded textures */
    /* 0x943 */ u8 translucentWorld;          /* cheat 0x01: translucent track */
    /* 0x944 */ u8 mirroredTrack;             /* race flag 0x40: mirror X */
    /* 0x945 */ u8 bigWheels;                 /* cheat 0x20: scale parts by bigWheelsScale */
    /* 0x946 */ u8 pad946[2];
    /* 0x948 */ f32 bigWheelsScale;           /* 2.0f */
} WorldState; /* size = 0x94C */

/* One keyframe in a particle animation table (gParticleAnims): texture index, duration and scale. */
typedef struct {
    /* 0x00 */ u8 texIdx;
    /* 0x01 */ u8 frames;
    /* 0x02 */ u8 pad02[2];
    /* 0x04 */ f32 scale;
} ParticleAnimFrame; /* size = 0x8 */

/* With flag 2 the first 0x40 bytes hold the particle's own quad (Vtx[4]), copied as is. */
typedef struct {
    /* 0x00 */ Quat q;          /* billboard: size, sizeVel, rot, rotVel; 3D: orientation quat */
    /* 0x10 */ Vec3f axis;      /* spin axis */
    /* 0x1C */ f32 angle;
    /* 0x20 */ f32 spin;        /* added to angle over time */
    /* 0x24 */ u8 pad24[0x1C];
    /* 0x40 */ Vec3f pos;
    /* 0x4C */ Vec3f vel;
    /* 0x58 */ f32 gravity;     /* added to vel.z each frame */
    /* 0x5C */ f32 radius;      /* frustum cull radius / 3D scale */
    /* 0x60 */ ParticleAnimFrame *anim; /* or Texture * when flags & 0x80 */
    /* 0x64 */ u16 life;
    /* 0x66 */ u8 flags;        /* 1 billboard, 2 skid quad, 4 fade-oldest, 8 3D, 0x10 spin, 0x20 spark, 0x40 chip, 0x80 raw Texture* */
    /* 0x67 */ u8 r;
    /* 0x68 */ u8 g;
    /* 0x69 */ u8 b;
    /* 0x6A */ u8 kind;         /* animation index on push, then texture index */
    /* 0x6B */ u8 frames;
    /* 0x6C */ u16 alpha;       /* 8.8 fixed point */
    /* 0x6E */ s16 alphaVel;    /* fade speed */
} Particle; /* size = 0x70 */

/* Ring buffer of particles: head is the next free slot, tail the oldest live one. */
typedef struct {
    /* 0x00 */ u32 cap;
    /* 0x04 */ s32 tail;
    /* 0x08 */ s32 head;
    /* 0x0C */ Particle *buf;
} ParticlePool; /* size = 0x10 */

extern WorldState gWorld;
extern ParticlePool gParticles;
extern ParticlePool gParticlesAlt;
extern ParticlePool gParticlesSparks;
extern Texture *gParticleTextures[31];
extern Gfx gParticleBillboardSetupDL[];

void ParticlePool_Push(ParticlePool *pool, Particle *p);
void ParticlePool_Update(ParticlePool *pool);
void Particles_Draw(ParticlePool *pool, Mtx34f *cam);
void SkidMark_AddQuad(Vec3f p0, Vec3f p1, Vec3f p2, Vec3f p3, Vec3f center, s32 alpha, s32 surf);
void Particle_SpawnColored(Vec3f pos, u32 size, s32 kind, s32 r, s32 g, s32 b);
void Particle_SpawnJittered(Vec3f pos, u32 size, s32 kind);
void Particle_SpawnBurst(Vec3f pos, u32 size, Texture *tex, Vec3f vel);
void Particle_SpawnJitteredVel(Vec3f pos, Vec3f vel);
void Particle_SpawnWithVel(Vec3f pos, Vec3f vel);

#endif
