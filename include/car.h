#ifndef CAR_H
#define CAR_H

/* Car state (one per player/AI, array of 0x77C-byte entries, gCars).
 * Merged from the partial per-unit car types; fields named kXXX/vXXX/bXXX/wXXX are still
 * provisional. Every offset is fixed by the matching build. */

#include "math.h"

/* Wheel/contact point (0x70). */
typedef struct {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ f32 h;
    /* 0x14 */ u8 flags;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ Vec3f dir;
    /* 0x24 */ Vec3f world;
    /* 0x30 */ u8 contact;
    /* 0x31 */ u8 surface;
    /* 0x32 */ u8 pad32[2];
    /* 0x34 */ Vec3f n;
    /* 0x40 */ Vec3f pt;
    /* 0x4C */ Vec3f vel;
    /* 0x58 */ f32 gripScale;
    /* 0x5C */ f32 springForce;
    /* 0x60 */ u8 skidding;
    /* 0x61 */ u8 pad61[3];
    /* 0x64 */ f32 suspLen;
    /* 0x68 */ f32 ang;
    /* 0x6C */ f32 rate;
} CarPoint; /* size = 0x70 */

/* Room-system node and the object that links the car into rooms (see collision.c). */
typedef struct CarRoomNode {
    /* 0x0 */ s32 key;
    /* 0x4 */ struct CarRoomNode *prev;
    /* 0x8 */ struct CarRoomNode *next;
    /* 0xC */ u16 cnt;
} CarRoomNode;
typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ s32 flags; /* bit 0 cleared when the car's respawnTimer runs out */
    /* 0x08 */ u8 pad8[0x4C];
    /* 0x54 */ u16 *rooms;
    /* 0x58 */ u8 pad58[0x18];
    /* 0x70 */ CarRoomNode *list;
} CarRoomObj;

/* Engine state and loaded specification (0x54, at Car + 0x3EC). */
typedef struct {
    /* 0x00 */ f32 rpm;
    /* 0x04 */ f32 wheelRpm;        /* wheel spin uses wheelRpm * 2pi / 60 */
    /* 0x08 */ u8 reverse;
    /* 0x09 */ u8 gear;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ f32 totalRatio;      /* finalDrive * active gear ratio (negated in reverse) */
    /* 0x10 */ f32 driveForce;
    /* 0x14 */ f32 maxRpm;          /* start of 0x40-byte spec loaded by CarInfo_LoadEx */
    /* 0x18 */ f32 minRpm;
    /* 0x1C */ u32 numGears;
    /* 0x20 */ f32 finalDrive;
    /* 0x24 */ f32 gearRatios[6];
    /* 0x3C */ f32 reverseGear;
    /* 0x40 */ f32 peakTorque;
    /* 0x44 */ u8 torqueCurve[16];
} CarEngine; /* size = 0x54 */

typedef struct Car {
    /* 0x000 */ u8 id;              /* player/car index */
    /* 0x001 */ u8 pad001[0x3];
    /* 0x004 */ u32 flags;
    /* 0x008 */ u32 flags2;
    /* 0x00C */ u8 playerIdx;       /* HUD / human player slot (from RaceSetup) */
    /* 0x00D */ u8 pad00D[0x3];
    /* 0x010 */ f32 yaw;            /* steering angle (radians) */
    /* 0x014 */ f32 throttle;       /* gas input [0..1] */
    /* 0x018 */ f32 brake;          /* brake / reverse input [0..1] */
    /* 0x01C */ f32 airSteer;       /* air roll/yaw input [-1..1] */
    /* 0x020 */ f32 airPitch;       /* air pitch input [-1..1] */
    /* 0x024 */ u8 handbrake;
    /* 0x025 */ u8 respawnBtn;
    /* 0x026 */ u8 actionBtn;       /* control 10 (secondary copy) */
    /* 0x027 */ u8 turboBtn;        /* control 10 (turbo trigger) */
    /* 0x028 */ u8 prevActionBtn;
    /* 0x029 */ u8 prevTurboBtn;
    /* 0x02A */ u8 pad02A[0x2];
    /* 0x02C..0x143: embedded RigidBody (passed to RigidBody_Init/Integrate/ConstrainSpin) */
    /* 0x02C */ Mtx3f inertia;      /* body-space inertia tensor; start of embedded RigidBody */
    /* 0x050 */ u8 pad050[0x24];    /* body-space inverse inertia tensor */
    /* 0x074 */ f32 scale;          /* rigid-body mass */
    /* 0x078 */ f32 invScale;       /* 1 / mass */
    /* 0x07C */ f32 topSpeed;       /* gravity magnitude (GRAVITY) */
    /* 0x080 */ Vec3f up;           /* gravity unit direction */
    /* 0x08C */ Vec3f centerOffset; /* rigid-body center offset */
    /* 0x098 */ Vec3f pos;
    /* 0x0A4 */ Vec3f impulse;      /* linear momentum */
    /* 0x0B0 */ Vec3f vel;
    /* 0x0BC */ f32 speed;
    /* 0x0C0 */ Mtx3f rot;
    /* 0x0E4 */ Vec3f angMom;       /* angular momentum */
    /* 0x0F0 */ u8 pad0F0[0x24];    /* world inverse inertia tensor */
    /* 0x114 */ Vec3f angVel;
    /* 0x120 */ u8 pad120[0x4];     /* angular speed */
    /* 0x124 */ Vec3f force;
    /* 0x130 */ Vec3f torque;
    /* 0x13C */ u8 frozen;          /* rigid-body frozen flag */
    /* 0x13D */ u8 pad13D[0x3];
    /* 0x140 */ s32 sleepFrames;
    /* 0x144 */ CarPoint points[6];
    /* 0x3E4 */ u8 nPoints;
    /* 0x3E5 */ u8 nFront;          /* wheels counted on the front axle */
    /* 0x3E6 */ u8 nRear;
    /* 0x3E7 */ u8 wheelsOnGround;  /* wheels currently in contact */
    /* 0x3E8 */ u8 wheelsUpright;   /* grounded wheels whose normal opposes gravity */
    /* 0x3E9 */ u8 pad3E9[0x3];
    /* 0x3EC */ CarEngine engine;
    /* 0x440 */ s32 raceStartTime;  /* race clock when this car started */
    /* 0x444 */ u8 checkpoints[12]; /* passed flags per checkpoint */
    /* 0x450 */ u32 lapStart[8];    /* race time at the start of each lap */
    /* 0x470 */ u32 bestLap;
    /* 0x474 */ u32 trackDist;      /* distance along the track for position sorting */
    /* 0x478 */ u8 lap;
    /* 0x479 */ u8 checkpoint;      /* next checkpoint index */
    /* 0x47A */ u8 position;        /* race position (0 = first), set by Cars_UpdatePositions */
    /* 0x47B */ u8 finished;        /* set when the last lap is completed */
    /* 0x47C */ Vec3f airPrevAngVel;
    /* 0x488 */ Vec3f airRotTotal;
    /* 0x494 */ Vec3f airRotPeak;
    /* 0x4A0 */ u32 airTime;
    /* 0x4A4 */ s32 totalAirTime;
    /* 0x4A8 */ s32 contactLast;
    /* 0x4AC */ u32 contactTime;
    /* 0x4B0 */ s32 score;
    /* 0x4B4 */ u8 airborne;
    /* 0x4B5 */ u8 pad4B5[0x3];
    /* 0x4B8 */ u8 crashed;
    /* 0x4B9 */ u8 crashAnnounce;   /* pending announcer call 500 ms after a player crash */
    /* 0x4BA */ u8 pad4BA[0x2];
    /* 0x4BC */ u32 crashTime;      /* ms elapsed while crashed */
    /* 0x4C0 */ u8 boosted;         /* flash/boost active flag */
    /* 0x4C1 */ u8 pad4C1[0x3];
    /* 0x4C4 */ f32 boostSpeed;     /* target speed set when boost started */
    /* 0x4C8 */ u8 col[4];          /* drivetrain/steering flags: [frontDrive, frontSteer, rearDrive, rearSteer] */
    /* 0x4CC */ f32 k4CC;           /* max steering angle (radians) */
    /* 0x4D0 */ f32 k[24];
    /* 0x530 */ f32 k530;           /* air roll authority */
    /* 0x534 */ f32 k534;
    /* 0x538 */ f32 k538;
    /* 0x53C */ f32 k53C;           /* crash resistance scale */
    /* 0x540 */ u32 w540;
    /* 0x544 */ u32 wheelCount;     /* low byte = number of wheels, also the mass divisor */
    /* 0x548 */ Vec3f centerRaw;    /* unscaled, copied to center by Car_ComputeMass */
    /* 0x554 */ Vec3f extentRaw;    /* unscaled, copied to extent by Car_ComputeMass */
    /* 0x560 */ Vec3f wheelPosRaw[6];
    /* 0x5A8 */ f32 wheelWRaw[6];
    /* 0x5C0 */ f32 wheelHRaw[6];
    /* 0x5D8 */ u8 pad5D8[0x4];
    /* 0x5DC */ Vec3f center;
    /* 0x5E8 */ Vec3f extent;       /* half sizes: x from the wheel track, y/z from the raw extent */
    /* 0x5F4 */ f32 f5F4;           /* static wheel load (weight / nWheels) */
    /* 0x5F8 */ f32 f5F8;
    /* 0x5FC */ f32 f5FC;
    /* 0x600 */ Vec3f savedPos;     /* respawn snapshot */
    /* 0x60C */ Mtx3f savedRot;
    /* 0x630 */ s32 savedRoom;
    /* 0x634 */ u8 savedState[0x88];
    /* 0x6BC */ u8 pickupFx[5];
    /* 0x6C1 */ u8 respawnPending;  /* set to trigger Car_Respawn on the next step */
    /* 0x6C2 */ u8 airCtrlActive;   /* set while Car_AirControl is applying torque */
    /* 0x6C3 */ u8 airCtrlReady;    /* stick-centered gate bits: 1 = pitch, 2 = roll/yaw */
    /* 0x6C4 */ u8 wrongWay;        /* set after driving the wrong way for 500 ms */
    /* 0x6C5 */ u8 pad6C5[0x3];
    /* 0x6C8 */ u32 wrongWayTime;
    /* 0x6CC */ u8 turbos;
    /* 0x6CD */ u8 turboAnnounced;  /* cleared until max-turbo callout or first turbo press */
    /* 0x6CE */ u8 pad6CE[0xA];
    /* 0x6D8 */ s32 state;
    /* 0x6DC */ s32 pickupIcon;     /* active pickup HUD glyph index */
    /* 0x6E0 */ u8 pad6E0[0x30];
    /* 0x710 */ u8 hasGroundPlane;
    /* 0x711 */ u8 pad711[0x3];
    /* 0x714 */ Vec3f planePt;
    /* 0x720 */ Vec3f planeN;
    /* 0x72C */ f32 planeDist;
    /* 0x730 */ u8 pad730[0x14];
    /* 0x744 */ u8 hasGroundNormal;
    /* 0x745 */ u8 pad745[0x3];
    /* 0x748 */ Vec3f groundNormal;
    /* 0x754 */ f32 groundDist;
    /* 0x758 */ CarRoomObj *roomObj;
    /* 0x75C */ u32 sideStuckTime;  /* ms spent resting on a side */
    /* 0x760 */ u32 pitchStuckTime; /* ms spent resting on nose/tail */
    /* 0x764 */ u32 upsideDownTime; /* ms spent resting upside down */
    /* 0x768 */ u8 flipSelfRight;   /* 1 = flip upright when upside down, 0 = crash */
    /* 0x769 */ u8 flipRightDir;    /* random roll direction for upside-down flip */
    /* 0x76A */ u8 pad76A[0x2];
    /* 0x76C */ u32 wallStuckTime;  /* ms spent pushing into a wall at low speed */
    /* 0x770 */ s32 lastHitTime;    /* RaceClock_Get() of last world collision */
    /* 0x774 */ s32 respawnTimer;   /* ms of post-respawn ghost/invulnerability */
    /* 0x778 */ u8 justRespawned;   /* suppresses skid marks for one frame after respawn */
    /* 0x779 */ u8 pad779[0x3];
} Car; /* size = 0x77C */

extern Car gCars[];

Car *Car_Get(u8 i);

#endif
