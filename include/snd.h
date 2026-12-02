#ifndef SND_H
#define SND_H

/* N64 Sound Tools (libmus) player and FX driver types and public API. */

#include "common.h"
#include "n_audio.h"

/* Voice group bitmasks for Snd_SetMasterVolume, Snd_FadeOutAll, Snd_CountActive. */
#define SND_GROUP_SFX 1    /* voices playing a bank sound effect (sfxBank != NULL) */
#define SND_GROUP_SEQ 2    /* voices owned by the music sequencer */
#define SND_MUSIC_VOICES 4 /* voices 0-3 are reserved for music master tracks */

/* N64 Sound Tools (libmus) musConfig layout (0x44). */
typedef struct {
    /* 0x00 */ u32 controlFlag;
    /* 0x04 */ s32 channels;
    /* 0x08 */ void *sched;
    /* 0x0C */ s32 threadPriority;
    /* 0x10 */ u8 *heap;
    /* 0x14 */ s32 heapLength;
    /* 0x18 */ u8 *ptr;
    /* 0x1C */ u8 *wbk;
    /* 0x20 */ void *defaultFxbank;
    /* 0x24 */ s32 fifoLength;
    /* 0x28 */ s32 synUpdates;
    /* 0x2C */ s32 synOutputRate;
    /* 0x30 */ s32 synRspCmds;
    /* 0x34 */ s32 synRetraceCount;
    /* 0x38 */ s32 synNumDmaBufs;
    /* 0x3C */ s32 synDmaBufSize;
    /* 0x40 */ void *diskromHandle;
} SndConfig; /* size = 0x44 */

/* Sound effect entry inside a SndBank. */
typedef struct {
    /* 0x00 */ u8 *data;
    /* 0x04 */ s32 priority;
} SndBankEntry;

/* Sound effect bank (libmus fx_header_t), loaded with Snd_LoadSfxBank. */
typedef struct {
    /* 0x00 */ s32 numEntries; /* total entries (including sub-effects) */
    /* 0x04 */ s32 numEffects; /* public effect count */
    /* 0x08 */ s32 numWaves;
    /* 0x0C */ u32 flags;      /* bit 0 = relocated */
    /* 0x10 */ void *waveBank; /* associated wave bank (.ptr) */
    /* 0x14 */ u16 *waveTable; /* wave index lookup table */
    /* 0x18 */ SndBankEntry entries[1];
} SndBank;

/* Music sequence header (libmus song_t). */
typedef struct {
    /* 0x00 */ u32 version;
    /* 0x04 */ s32 numTracks;
    /* 0x08 */ s32 numWaves;
    /* 0x0C */ u8 **tracks;      /* first of 7 relocated offsets */
    /* 0x10 */ u8 **volCurves;
    /* 0x14 */ u8 **pitchCurves;
    /* 0x18 */ u8 *envelopes;    /* 7-byte ADSR presets */
    /* 0x1C */ u8 *drums;        /* 6-byte drum map entries */
    /* 0x20 */ u16 *waveTable;   /* wave index lookup table */
    /* 0x24 */ u8 *masterTrack;  /* master (tempo/marker) stream */
    /* 0x28 */ s32 relocated;
} SndSeq;

/* Wave bank header (libmus ptr_bank_t, .ptr file). */
typedef struct {
    /* 0x00 */ u8 id[0x10];
    /* 0x10 */ u32 flags;        /* bit 31 = relocated */
    /* 0x14 */ u8 pad14[0xC];
    /* 0x20 */ s32 count;
    /* 0x24 */ u8 *tune;         /* base root note per wave */
    /* 0x28 */ f32 *pitch;       /* float pitch offset per wave (relocated in place) */
    /* 0x2C */ ALWaveTable **waves;
} SndWaveBank;

/* Driver voice / sequencer channel (libmus channel_t, 0x13C). */
typedef struct {
    /* 0x00 */ u32 flags;        /* bit 0: paused, bit 1: master track */
    /* 0x04 */ u8 *pdata;        /* current command/note stream */
    /* 0x08 */ ALWaveTable *pendingWave;
    /* 0x0C */ u32 channelFrame; /* 24.8 fixed-point frame counter */
    /* 0x10 */ s32 stopping;     /* fade-out countdown (-1 = active) */
    /* 0x14 */ s32 volumeFrame;
    /* 0x18 */ s32 pitchbendFrame;
    /* 0x1C */ s32 stoppingSpeed;
    /* 0x20 */ f32 vibAmount;
    /* 0x24 */ f32 pitchbend;
    /* 0x28 */ f32 oldFrequency;
    /* 0x2C */ f32 baseNote;
    /* 0x30 */ f32 freqOffset;
    /* 0x34 */ u8 *ppitchbend;   /* pitch-bend curve stream */
    /* 0x38 */ u8 *pvolume;      /* volume curve stream */
    /* 0x3C */ u32 noteEndFrame;
    /* 0x40 */ u32 noteStartFrame;
    /* 0x44 */ s32 handle;       /* playback handle returned to game */
    /* 0x48 */ s32 priority;
    /* 0x4C */ f32 lastNote;
    /* 0x50 */ f32 portBase;
    /* 0x54 */ u32 releaseFrame;
    /* 0x58 */ f32 envAttackCalc;
    /* 0x5C */ f32 envDecayCalc;
    /* 0x60 */ f32 envReleaseCalc;
    /* 0x64 */ u32 envSpeedCalc;
    /* 0x68 */ f32 vibrato;
    /* 0x6C */ f32 bendrange;
    /* 0x70 */ f32 pitchbendPrecalc;
    /* 0x74 */ SndSeq *song;
    /* 0x78 */ SndBank *sfxBank;
    /* 0x7C */ SndWaveBank *waveBank;
    /* 0x80 */ u8 *pbase;
    /* 0x84 */ u8 *pdrums;
    /* 0x88 */ u8 *ppitchbendBase;
    /* 0x8C */ u8 *pvolumeBase;
    /* 0x90 */ f32 distort;
    /* 0x94 */ s32 sweepFrame;
    /* 0x98 */ s16 temposcale;
    /* 0x9A */ u16 length;
    /* 0x9C */ u16 channelTempo;
    /* 0x9E */ s16 volscale;
    /* 0xA0 */ u16 oldVolume;
    /* 0xA2 */ u16 contVolRepeatCount;
    /* 0xA4 */ u16 contPbRepeatCount;
    /* 0xA6 */ s16 fxNumber;
    /* 0xA8 */ u16 channelTempoSave;
    /* 0xAA */ u16 count;
    /* 0xAC */ u16 fixedLength;
    /* 0xAE */ u16 wave;
    /* 0xB0 */ s16 panscale;
    /* 0xB2 */ u16 cutoff;
    /* 0xB4 */ u16 endit;
    /* 0xB6 */ u8 vibDelay;
    /* 0xB7 */ u8 ignore;
    /* 0xB8 */ u8 port;
    /* 0xB9 */ u8 transpose;
    /* 0xBA */ u8 ignoreTranspose;
    /* 0xBB */ u8 velocity;
    /* 0xBC */ u8 volume;
    /* 0xBD */ u8 pan;
    /* 0xBE */ u8 oldPan;
    /* 0xBF */ u8 envSpeed;
    /* 0xC0 */ u8 envInitVol;
    /* 0xC1 */ u8 envMaxVol;
    /* 0xC2 */ u8 envSustainVol;
    /* 0xC3 */ u8 envPhase;
    /* 0xC4 */ u8 envCurrentVol;
    /* 0xC5 */ u8 envCount;
    /* 0xC6 */ u8 envAttackSpeed;
    /* 0xC7 */ u8 envDecaySpeed;
    /* 0xC8 */ u8 envReleaseSpeed;
    /* 0xC9 */ u8 playing;
    /* 0xCA */ u8 reverb;
    /* 0xCB */ u8 reverbBase;
    /* 0xCC */ u8 oldReverb;
    /* 0xCD */ u8 releaseStartVol;
    /* 0xCE */ u8 wobbleOnSpeed;
    /* 0xCF */ u8 wobbleOffSpeed;
    /* 0xD0 */ u8 wobbleCount;
    /* 0xD1 */ s8 wobbleCurrent;
    /* 0xD2 */ u8 velocityOn;
    /* 0xD3 */ u8 defaultVelocity;
    /* 0xD4 */ u8 sweepSpeed;
    /* 0xD5 */ u8 vibSpeed;
    /* 0xD6 */ u8 envTriggerOff;
    /* 0xD7 */ u8 triggerOff;
    /* 0xD8 */ u8 wobbleAmount;
    /* 0xD9 */ u8 sweepTimer;
    /* 0xDA */ u8 sweepDir;
    /* 0xDB */ u8 forStackCount;
    /* 0xDC */ f32 vibPrecalc;
    /* 0xE0 */ u8 *forStack[4];
    /* 0xF0 */ u8 *forVolume[4];
    /* 0x100 */ u8 *forPitchbend[4];
    /* 0x110 */ u16 forVolCount[4];
    /* 0x118 */ u16 forPbCount[4];
    /* 0x120 */ u8 forCount[4];
    /* 0x124 */ u8 forVolumeVal[4];
    /* 0x128 */ f32 forPitchbendVal[4];
    /* 0x138 */ u8 pad138[4];
} SndVoice; /* size = 0x13C */

#endif
