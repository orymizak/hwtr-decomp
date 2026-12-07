#ifndef PHYSICS_H
#define PHYSICS_H

#include "math.h"

/* Gravity in inches/s^2 (32.17 ft/s^2): mass = weight / GRAVITY. */
#define GRAVITY 386.0f

/* Rigid body (0x118). Inertia tensors are in body space; iw is the world-space inverse. */
typedef struct {
    /* 0x000 */ Mtx3f inertia;
    /* 0x024 */ Mtx3f invInertia;
    /* 0x048 */ f32 mass;
    /* 0x04C */ f32 im;        /* 1 / mass */
    /* 0x050 */ f32 gravityMag;
    /* 0x054 */ Vec3f g;       /* gravity */
    /* 0x060 */ Vec3f centerOffset;
    /* 0x06C */ Vec3f pos;
    /* 0x078 */ Vec3f mom;     /* linear momentum */
    /* 0x084 */ Vec3f vel;
    /* 0x090 */ f32 speed;
    /* 0x094 */ Mtx3f r;       /* orientation */
    /* 0x0B8 */ Vec3f am;      /* angular momentum */
    /* 0x0C4 */ Mtx3f iw;      /* world inverse inertia */
    /* 0x0E8 */ Vec3f w;       /* angular velocity */
    /* 0x0F4 */ f32 wlen;
    /* 0x0F8 */ Vec3f f;       /* accumulated force */
    /* 0x104 */ Vec3f t;       /* accumulated torque */
    /* 0x110 */ u8 frozen;
    /* 0x111 */ u8 pad111[3];
    /* 0x114 */ s32 sleepFrames;
} RigidBody;
/* Doubly-linked reference-counted list node (0x10) used by collision lists and rooms. */
typedef struct CollNode {
    /* 0x0 */ s32 key;
    /* 0x4 */ struct CollNode *prev;
    /* 0x8 */ struct CollNode *next;
    /* 0xC */ u16 cnt;
    /* 0xE */ u8 pad0E[2];
} CollNode; /* size = 0x10 */

/* Oriented bounding box and room-tracked vertices (0x50, embedded at Collider + 0x0C). */
typedef struct {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f half;
    /* 0x18 */ f32 rot[3][3];
    /* 0x3C */ u8 nVerts;
    /* 0x3D */ u8 pad3D[3];
    /* 0x40 */ Vec3f *localVerts;
    /* 0x44 */ Vec3f *worldVerts;
    /* 0x48 */ u16 *vertRooms;
    /* 0x4C */ f32 radius;
} CollShape; /* size = 0x50 */

/* Collision object (0x88): track objects, cars, pickups, debris (registered with Coll_Register). */
typedef struct {
    /* 0x00 */ s32 id;
    /* 0x04 */ s32 flags;
    /* 0x08 */ u8 state;          /* copy of body->frozen */
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ Vec3i pos;         /* start of the collision shape (CollShape) */
    /* 0x18 */ Vec3f half;
    /* 0x24 */ f32 m[9];
    /* 0x48 */ u8 nVerts;
    /* 0x49 */ u8 pad49[3];
    /* 0x4C */ Vec3f *localVerts;
    /* 0x50 */ Vec3f *worldVerts;
    /* 0x54 */ u16 *vertRooms;
    /* 0x58 */ f32 radius;
    /* 0x5C */ s32 kind;
    /* 0x60 */ RigidBody *body;
    /* 0x64 */ void *owner;       /* the car or object this collider belongs to */
    /* 0x68 */ void *pickup;      /* pickup spawn entry for kind == 5 */
    /* 0x6C */ s32 broadFrame;    /* last broad-phase frame stamp */
    /* 0x70 */ CollNode *rooms;   /* room list membership */
    /* 0x74 */ s32 contactFrame;  /* last world-contact frame stamp */
    /* 0x78 */ Vec3f contactNorm; /* last world-contact normal */
    /* 0x84 */ u32 weight;        /* 0 = immovable */
} Collider; /* size = 0x88 */

/* Contact against the static world (body + contact point + normal + surface). */
typedef struct {
    /* 0x00 */ Collider *o;
    /* 0x04 */ Vec3f p;
    /* 0x10 */ Vec3f n;
    /* 0x1C */ u8 surface;
    /* 0x1D */ u8 pad1D[3];
} Contact; /* size = 0x20 */

/* Contact between two colliders. */
typedef struct {
    /* 0x00 */ Collider *o0;
    /* 0x04 */ Collider *o1;
    /* 0x08 */ Vec3f p;
    /* 0x14 */ Vec3f n;
} ContactPair; /* size = 0x20 */

/* Global tuning table loaded from Tuning.prm (0x100 bytes). */
extern u8 gTuning[0x100];

enum {
    TUNING_AI_SPEED_MIN         = 0x00,
    TUNING_AI_SPEED_MAX         = 0x01,
    TUNING_AI_RUBBER_MIN_LO     = 0x02,
    TUNING_AI_RUBBER_MIN_HI     = 0x03,
    TUNING_AI_RUBBER_LEAD_MIN   = 0x04,
    TUNING_AI_RUBBER_LEAD_MAX   = 0x05,
    TUNING_AI_STUNT_CRASH_MIN   = 0x06,
    TUNING_AI_STUNT_CRASH_MAX   = 0x07,
    TUNING_STEER_SPEED_MIN      = 0x08,
    TUNING_STEER_SCALE_MAX      = 0x09,
    TUNING_AERO_SPEED_BONUS     = 0x0A,
    TUNING_CAM_FOLLOW_SPEED     = 0x0B,
    TUNING_AI_RUBBER_MAX_LO     = 0x0C,
    TUNING_AI_RUBBER_MAX_HI     = 0x0D,
    TUNING_AI_CRASH_MIN         = 0x0E,
    TUNING_AI_CRASH_MAX         = 0x0F,
    TUNING_PLAYER_CRASH_MIN     = 0x10,
    TUNING_PLAYER_CRASH_MAX     = 0x11,
    TUNING_AI_HIT_STEER         = 0x12,
    TUNING_AI_HIT_THROTTLE_MAX  = 0x13,
    TUNING_AI_HIT_THROTTLE_MIN  = 0x14,
    TUNING_AI_HIT_FWD_BOOST     = 0x15,
    TUNING_AI_HIT_BACK_BRAKE    = 0x16,
    TUNING_AI_HIT_DOWN_BOOST    = 0x17,
    TUNING_AI_HIT_UP_BRAKE      = 0x18,
    TUNING_AI_WALL_MARGIN       = 0x19,
    TUNING_AI_CENTER_DEADZONE   = 0x1A,
    TUNING_AI_RUBBER_INTERVAL   = 0x1B,
    TUNING_AI_RUBBER_SLOW       = 0x1C,
    TUNING_AI_RUBBER_RECOVER_UP = 0x1D,
    TUNING_AI_RUBBER_RECOVER_DN = 0x1E,
    TUNING_AI_RUBBER_FAST       = 0x1F,
    TUNING_RESTIT_CAR_CAR       = 0x2A,
    TUNING_RESTIT_AI_AI         = 0x2B,
    TUNING_RESTIT_CAR_AI        = 0x2C,
    TUNING_RESTIT_OTHER         = 0x2D,
    TUNING_AI_RUBBER_MARGIN_MIN = 0x2E,
    TUNING_AI_RUBBER_MARGIN_MAX = 0x2F,
    TUNING_RUMBLE_SMASH         = 0x30,
    TUNING_RUMBLE_HAZARD        = 0x31,
    TUNING_RUMBLE_CRASH         = 0x32,
    TUNING_OFFROAD_DRAG         = 0x33,
    TUNING_AI_LAST_LAP_BIAS     = 0x34,
    TUNING_SIDE_RIGHT_TIME      = 0x35,
    TUNING_PITCH_RIGHT_TIME     = 0x36,
    TUNING_FLIP_RIGHT_TIME      = 0x37,
    TUNING_FLIP_CRASH_CHANCE    = 0x38,
    TUNING_FLIP_CRASH_DELAY     = 0x39,
    TUNING_STEER_SCALE_MIN      = 0x3A
};

#endif
