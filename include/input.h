#ifndef INPUT_H
#define INPUT_H

/* Logical keys polled with Input_IsKeyHeld/Input_PressedOnce (sysInputIsKeyHeld). Keys 0-13
   are the bindable actions (InputPad.bindings); 14 and up are fixed pad buttons. The directions
   also accept the stick past +/-0x28. */
#define KEY_UP 14
#define KEY_DOWN 15
#define KEY_LEFT 16
#define KEY_RIGHT 17
#define KEY_A 18
#define KEY_B 19
#define KEY_C_UP 20
#define KEY_C_DOWN 21
#define KEY_Z 22
#define KEY_R 23
#define KEY_C_LEFT 24
#define KEY_C_RIGHT 25
#define KEY_START 26
#define KEY_A_OR_START 27

/* Binding values for the stick directions (pad buttons bind as their CONT_* mask). */
#define INPUT_STICK_RIGHT 0x10000
#define INPUT_STICK_LEFT  0x20000
#define INPUT_STICK_DOWN  0x40000
#define INPUT_STICK_UP    0x80000

/* Pak found in a controller (InputPad.pak). */
enum {
    INPUT_PAK_NONE       = 0,
    INPUT_PAK_CONTROLLER = 1,
    INPUT_PAK_RUMBLE     = 2
};

/* Per-controller input state (0x54). */
typedef struct {
    /* 0x00 */ s32 pak;          /* INPUT_PAK_* */
    /* 0x04 */ u32 time;         /* osGetCount() at the last Input_Update */
    /* 0x08 */ s32 layout;
    /* 0x0C */ u32 bindings[14]; /* per action: a button mask or INPUT_STICK_* */
    /* 0x44 */ u8 actions[14];   /* per action: 0-255 for the analog actions 0-7, else 0 or 1 */
    /* 0x52 */ u8 pad52[2];
} InputPad; /* size = 0x54 */

/* Controller block, addressed as a whole by Input_Init. */
typedef struct {
    /* 0x00 */ s32 layoutCount;
    /* 0x04 */ u8 pad04[8];
    /* 0x0C */ u8 pattern; /* nuContInit: bit mask of the connected pads */
    /* 0x0D */ u8 pad0D[3];
    /* 0x10 */ InputPad pads[4];
} InputState; /* size = 0x160 */

extern InputState gInput;

#endif
