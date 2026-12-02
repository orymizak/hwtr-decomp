#include "common.h"
#include "snd.h"
#include "include_asm.h"

/* Asynchronous command queued from the game thread to Snd_Update. */
typedef struct {
    /* 0x00 */ u8 type; /* 0 = pause, 1 = resume, 2 = select FX preset */
    /* 0x01 */ u8 pad[3];
    /* 0x04 */ s32 arg;
} SndMsg; /* size = 0x8 */

/* Header fields of each reverb preset table in gSndFxPresets. */
typedef struct {
    /* 0x00 */ s32 sections;
    /* 0x04 */ s32 length;
} SndFxPreset;

/* Scratch allocations shared across reverb preset switches (0x18). */
typedef struct {
    /* 0x00 */ ALDelay *delay;
    /* 0x04 */ s16 *base;
    /* 0x08 */ ALResampler *resampler;
    /* 0x0C */ RESAMPLE_STATE *resampleState;
    /* 0x10 */ ALLowPass *lowpass;
    /* 0x14 */ POLEF_STATE *lowpassState;
} SndFxPool; /* size = 0x18 */

typedef u8 *(*SndSeqCmdFunc)(SndVoice *, u8 *);

extern s32 osTvType;
extern N_ALSynth *n_alGlobals;
extern N_ALSynth *gSndFxSyn;
extern SndFxPool gSndFxPool;
extern s32 gSndFxBigRoomParams[];
extern s32 gSndFxPresetCount;
extern SndFxPreset *gSndFxPresets[];
extern SndSeqCmdFunc gSndSeqCmds[];

extern ALPlayer gSndPlayer;
extern s32 gSndNumVoices;
extern N_ALVoice *gSndPVoices;
extern SndVoice *gSndVoices;
extern SndVoice *gSndSfxVoices;
extern s32 gSndFrameRate;
extern s32 gSndTickUsec;
extern s16 gSndMasterSfxVol;
extern s16 gSndMasterSongVol;
extern s32 gSndNextHandle;
extern s32 gSndRandSeed;
extern SndWaveBank *gSndCurWaveBank;
extern SndWaveBank *gSndDefWaveBank;
extern s32 gSndSeqFxControl;
extern s32 gSndFxPreset;
extern SndBank *gSndSfxBank;
extern SndBank *gSndSfxBankOnce;
extern void (*gSndMarkerCallback)(s32, u8);
extern s32 gSndMsgRead;
extern s32 gSndMsgWrite;
extern s32 gSndMsgCount;
extern SndMsg *gSndMsgQueue;
extern void *gSndTaskHooks;
extern void *gSndDiskRomHandle;
extern u32 gSndControlFlag;

/* External sound manager / heap / libultra helpers */
void SndHeap_Init(u8 *heap, s32 len);
void *SndHeap_Alloc(s32 size);
void SndHeap_GetUsed(void);
void Snd_SetScheduler(void *sched);
void Snd_CreateManager(SndConfig *c, s32 rate, s32 fx);
void Snd_MemMove(void *dst, void *src, s32 n);
void osWritebackDCacheAll(void);
f32 sinf(f32 x);

/* Forward declarations */
void Snd_SetMasterVolume(s32 flags, s16 vol);
void Snd_LoadWaveBank(SndWaveBank *wb, s32 table);
void Snd_LoadSfxBank(u8 *base);
void Snd_Resume(s32 handle);
void SndMsg_InitQueue(s32 n);
s32 SndMsg_Post(SndMsg *msg);
s32 Snd_Update(void);
void SndVoice_ProcessEvents(SndVoice *s, s32 idx);
void SndVoice_KeyOn(SndVoice *c, s32 i);
void SndVoice_UpdateVolPan(SndVoice *v, s32 i);
void SndVoice_UpdatePitch(SndVoice *v, s32 i, f32 bend);
void SndEnv_Start(SndVoice *s);
void SndEnv_Update(SndVoice *s);
void SndAutoPan_Reset(SndVoice *c);
void SndAutoPan_Update(SndVoice *s);
f32 SndTrill_Update(SndVoice *c);
f32 SndVibrato_Update(SndVoice *c);
void SndVolCurve_Update(SndVoice *s);
void SndPitchCurve_Update(SndVoice *s);
f32 Snd_Exp2(f32 x);
void SndWave_Relocate(u8 *base, s32 table);
s32 Snd_Random(s32 range);
void SndVoice_Reset(SndVoice *voice);
s32 SndVoice_Alloc(SndSeq *seq, s32 idx);
void Snd_RelocatePtrs(void *ptr, void *base, s32 count);
s32 SndVoice_Setup(SndVoice *v, SndBank *b, s32 idx, s32 vol, s32 pan, s32 prio);
s32 SndVoice_PlaySfx(SndBank *b, s32 idx, s32 vol, s32 pan, s32 prio);
s32 SndSong_Start(SndSeq *song);
void SndVoice_SetFlags(s32 id, s32 mask, s32 bits);
void SndSyn_New(ALSynConfig *c);
ALFx *SndFx_Create(s16 bus, ALSynConfig *c, ALHeap *hp);
void SndFx_Alloc(ALFx **rp, ALSynConfig *c, ALHeap *hp);
void SndFx_SetParams(s32 *param);
void SndFx_UseCustomConfig(ALSynConfig *c);
s32 SndFx_MaxSections(void);
s32 SndFx_MaxLength(void);
s32 SndFx_SelectPreset(s32 preset);

/* Sets ADSR envelope preset parameters */
u8 *SndCmd_SetEnvelopePreset(SndVoice *s, u8 *p) {
    s32 n;
    u8 *e;
    u8 c;
    s32 r;

    n = *p++;
    if (n & 0x80) {
        n &= 0x7F;
        n <<= 8;
        n |= (r = *p++);
    }
    r = n * 7;
    if ((n = *(u8 *)(r + (s32)s->song->envelopes)) != 0) {
        e = (u8 *)(r + (s32)s->song->envelopes);
    } else {
        e = (u8 *)(r + (s32)s->song->envelopes);
        n = 1;
    }
    s->envSpeed = n;
    s->envSpeedCalc = 1024 / n;
    s->envInitVol = e[1];
    n = e[2];
    s->envAttackSpeed = n;
    c = e[3];
    s->envAttackCalc = (1.0 / (f32)n) * (f32)(c - s->envInitVol);
    s->envMaxVol = c;
    n = e[4];
    s->envDecaySpeed = n;
    c = e[5];
    s->envDecayCalc = (1.0 / (f32)n) * (f32)(c - s->envMaxVol);
    s->envSustainVol = c;
    n = e[6];
    s->envReleaseSpeed = n;
    s->envReleaseCalc = 1.0 / (f32)n;
    return p;
}

/* Starts the sound driver: voices (4 music + c->channels sfx), message queue, banks and the
 * synthesizer player; ticks at the TV frame rate. */
void Snd_Init(SndConfig *c) {
    s32 i;
    ALVoiceConfig vc;
    ALPlayer *q;

    gSndDiskRomHandle = c->diskromHandle;
    gSndControlFlag = c->controlFlag;
    gSndNumVoices = c->channels + SND_MUSIC_VOICES;
    if (osTvType == OS_TV_PAL) {
        gSndFrameRate = 50;
    } else {
        gSndFrameRate = 60;
    }
    gSndTickUsec = 1000000 / gSndFrameRate; /* microseconds per audio tick */
    SndHeap_Init(c->heap, c->heapLength);
    Snd_SetScheduler(c->sched);
    gSndPVoices = (N_ALVoice *)SndHeap_Alloc((gSndNumVoices - SND_MUSIC_VOICES) * sizeof(N_ALVoice));
    gSndVoices = (SndVoice *)SndHeap_Alloc(gSndNumVoices * sizeof(SndVoice));
    gSndSfxVoices = &gSndVoices[SND_MUSIC_VOICES];
    SndMsg_InitQueue(c->fifoLength);
    gSndCurWaveBank = NULL;
    gSndDefWaveBank = NULL;
    if (c->ptr != NULL && c->wbk != NULL) {
        Snd_LoadWaveBank((SndWaveBank *)c->ptr, (s32)c->wbk);
    }
    gSndSfxBankOnce = NULL;
    gSndSfxBank = NULL;
    if (c->defaultFxbank != NULL) {
        Snd_LoadSfxBank((u8 *)c->defaultFxbank);
    }
    gSndMarkerCallback = NULL;
    gSndFxPreset = 2;
    Snd_CreateManager(c, gSndFrameRate, 2);
    Snd_SetMasterVolume(SND_GROUP_SFX | SND_GROUP_SEQ, 0x7FFF);
    gSndNextHandle = 1;
    gSndRandSeed = 0x12345678;
    q = &gSndPlayer;
    q->next = NULL;
    gSndPlayer.handler = (ALVoiceHandler)Snd_Update;
    gSndPlayer.clientData = q;
    n_alSynAddPlayer(q);
    for (i = 0; i < gSndNumVoices; i++) {
        gSndVoices[i].playing = 0;
        SndVoice_Reset(&gSndVoices[i]);
        vc.unityPitch = 0;
        vc.priority = c->threadPriority;
        vc.fxBus = 0;
        if (i >= SND_MUSIC_VOICES) {
            n_alSynAllocVoice(&gSndPVoices[i - SND_MUSIC_VOICES], &vc);
        }
    }
    SndHeap_GetUsed();
}

void Snd_SetMasterVolume(s32 flags, s16 vol) {
    if (flags & SND_GROUP_SFX) {
        gSndMasterSfxVol = vol;
    }
    if (flags & SND_GROUP_SEQ) {
        gSndMasterSongVol = vol;
    }
}

s32 Snd_PlaySong(SndSeq *song) {
    s32 h;

    h = SndSong_Start(song);
    Snd_Resume(h);
    return h;
}

/* Starts a song and fast-forwards each of its voices to the marker event (0xAB id), running the
 * commands and adding up note times on the way; the following note's time is left pending. */
s32 Snd_PlaySongAtMarker(SndSeq *song, s32 marker) {
    s32 h;
    SndVoice *v;
    s32 i;
    u8 *p;
    u8 *q;
    u8 c;
    u8 b;
    s32 n;

    h = SndSong_Start(song);
    v = gSndVoices;
    for (i = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == h && v->song == song && v->pdata != NULL) {
            /* TODO(match-debt): goto loop; as a while/do-while, gcc reorders the command branch and hoists gSndSeqCmds. */
        next:
            p = v->pdata;
            c = *p;
            if (c >= 0x80) {
                if (c == 0xAB && p[1] == marker) {
                    goto found;
                }
                v->pdata = gSndSeqCmds[c & 0x7F](v, p + 1);
            } else {
                v->pdata = p + 1;
                if (v->velocityOn) {
                    v->pdata = p + 2;
                    b = p[1];
                    v->velocity = b;
                    if (b >= 0x80) {
                        v->velocity = b & 0x7F;
                        v->velocityOn = 0;
                        v->defaultVelocity = v->velocity;
                    }
                } else {
                    v->velocity = v->defaultVelocity;
                }
                if (v->fixedLength == 0 || v->ignore != 0) {
                    v->ignore = 0;
                    q = v->pdata;
                    v->pdata = q + 1;
                    c = *q;
                    if (c < 0x80) {
                        v->length = c;
                    } else {
                        v->pdata = q + 2;
                        v->length = ((c & 0x7F) << 8) + q[1];
                    }
                } else {
                    v->length = v->fixedLength;
                }
                v->channelFrame += v->length << 8;
            }
            if (v->pdata != NULL) {
                goto next;
            }
        found:
            v->noteEndFrame = v->channelFrame;
            if (v->pdata != NULL) {
                q = v->pdata;
                n = q[2];
                p = q + 3;
                if (n >= 0x80) {
                    n &= 0x7F;
                    n <<= 8;
                    n |= q[3];
                    p = q + 4;
                }
                v->count = 0;
                v->length = n;
                v->pdata = p;
                v->channelFrame -= n << 8;
            }
            v->noteStartFrame = v->channelFrame;
            if (v->pvolume != NULL) {
                SndVolCurve_Update(v);
            }
            if (v->ppitchbend != NULL) {
                SndPitchCurve_Update(v);
            }
        }
    }
    Snd_Resume(h);
    return h;
}

s32 Snd_PlaySfxDefault(s32 id) {
    SndBank *bank;
    s32 h;

    bank = gSndSfxBankOnce;
    if (bank == NULL) {
        bank = gSndSfxBank;
        if (bank == NULL) {
            gSndCurWaveBank = NULL;
            return 0;
        }
    } else {
        gSndSfxBankOnce = NULL;
    }
    if (gSndCurWaveBank == NULL) {
        gSndCurWaveBank = (SndWaveBank *)bank->waveBank;
    }
    h = SndVoice_PlaySfx(bank, id, 0x80, 0x80, -1);
    gSndCurWaveBank = NULL;
    return h;
}

s32 Snd_StartSound(s32 id, s32 vol, s32 pan, s32 retrig, s32 prio) {
    SndBank *bank;
    s32 i;
    SndVoice *v;
    s32 h;

    if (gSndSfxBankOnce != NULL) {
        bank = gSndSfxBankOnce;
        gSndSfxBankOnce = NULL;
    } else {
        bank = gSndSfxBank;
        if (bank == NULL) {
            gSndCurWaveBank = NULL;
            return 0;
        }
    }
    if (gSndCurWaveBank == NULL) {
        gSndCurWaveBank = (SndWaveBank *)bank->waveBank;
    }
    if (retrig != 0) {
        for (i = SND_MUSIC_VOICES, v = gSndSfxVoices; i < gSndNumVoices; i++, v++) {
            if ((u16)v->fxNumber == id && v->sfxBank == bank) {
                if (prio == -1) {
                    prio = bank->entries[id].priority;
                }
                h = SndVoice_Setup(v, bank, id, vol, pan, prio);
                gSndCurWaveBank = NULL;
                return h;
            }
        }
    }
    h = SndVoice_PlaySfx(bank, id, vol, pan, prio);
    gSndCurWaveBank = NULL;
    return h;
}

/* Fades out (or releases) every voice of the groups in flags (SND_GROUP_*). */
void Snd_FadeOutAll(s32 flags, s32 val) {
    s32 i;
    s32 rate;
    SndVoice *v;

    rate = val;
    if (val == 0) {
        rate = 1;
    }
    v = gSndVoices;
    for (i = 0; i < gSndNumVoices; i++, v++) {
        if (!((v->sfxBank != NULL) ? (flags & SND_GROUP_SFX) : (flags & SND_GROUP_SEQ))) {
            continue;
        }
        if (v->pdata == NULL) {
            continue;
        }
        if (v->stopping != -1) {
            continue;
        }
        if (v->flags & 1) {
            v->stoppingSpeed = 1;
            v->stopping = 0;
            v->flags &= ~1;
        } else {
            v->stoppingSpeed = rate;
            v->stopping = val;
        }
    }
}

s32 Snd_CountActive(s32 flags) {
    s32 i;
    s32 n;
    SndVoice *v;

    n = 0;
    v = gSndVoices;
    for (i = 0; i < gSndNumVoices; i++, v++) {
        if (v->pdata == NULL) {
            continue;
        }
        if ((v->sfxBank != NULL) ? (flags & SND_GROUP_SFX) : (flags & SND_GROUP_SEQ)) {
            n++;
        }
    }
    return n;
}

s32 Snd_Stop(s32 id, s32 val) {
    s32 i;
    s32 n;
    s32 rate;
    SndVoice *v;

    if (id == 0) {
        return 0;
    }
    rate = val;
    if (val == 0) {
        rate = 1;
    }
    i = 0;
    v = gSndVoices;
    for (n = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id && v->stopping == -1) {
            if (v->flags & 1) {
                v->stoppingSpeed = 1;
                v->stopping = 0;
                v->flags &= ~1;
            } else {
                v->stoppingSpeed = rate;
                v->stopping = val;
            }
            n++;
        }
    }
    return n;
}

s32 Snd_IsPlaying(s32 id) {
    s32 i;
    SndVoice *v;
    s32 n;

    if (id == 0) {
        return 0;
    }
    i = 0;
    v = gSndVoices;
    for (n = 0; i < gSndNumVoices; i++, v++) {
        n += (v->handle == id);
    }
    return n;
}

s32 Snd_SetVolume(s32 id, s16 val) {
    s32 i;
    s32 n;
    SndVoice *v;

    if (id == 0) {
        return 0;
    }
    i = 0;
    v = gSndVoices;
    for (n = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            v->volscale = val;
            n++;
        }
    }
    return n;
}

s32 Snd_SetPan(s32 id, s16 val) {
    s32 i;
    s32 n;
    SndVoice *v;

    if (id == 0) {
        return 0;
    }
    i = 0;
    v = gSndVoices;
    for (n = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            n++;
            v->panscale = val;
            v->oldPan = 0xFF;
        }
    }
    return n;
}

s32 Snd_SetPitch(s32 id, f32 val) {
    s32 i;
    s32 n;
    SndVoice *v;

    if (id == 0) {
        return 0;
    }
    i = 0;
    v = gSndVoices;
    for (n = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            v->freqOffset = val + v->distort;
            n++;
        }
    }
    return n;
}

s32 Snd_SetTempoScale(s32 id, s32 val) {
    s32 i;
    s32 n;
    SndVoice *v;

    if (id == 0) {
        return 0;
    }
    if (val <= 0) {
        val = 1;
    } else if (val > 256) {
        val = 256;
    }
    i = 0;
    v = gSndVoices;
    for (n = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            n++;
            v->temposcale = val;
            v->channelTempo = (v->channelTempoSave * val) >> 7;
        }
    }
    return n;
}

s32 Snd_SetFxMix(s32 id, s32 val) {
    s32 i;
    s32 n;
    SndVoice *v;

    if (id == 0) {
        return 0;
    }
    if (val < 0) {
        val = 0;
    } else if (val >= 128) {
        val = 127;
    }
    i = 0;
    v = gSndVoices;
    for (n = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            n++;
            v->reverbBase = val;
            v->oldReverb = 0xFF;
        }
    }
    return n;
}

void Snd_LoadWaveBank(SndWaveBank *wb, s32 table) {
    SndWave_Relocate((u8 *)wb, table);
    if (gSndDefWaveBank == NULL) {
        gSndDefWaveBank = wb;
    }
}

SndWaveBank *Snd_UseWaveBank(SndWaveBank *wb) {
    if (wb != NULL && (s32)wb->flags < 0) {
        gSndCurWaveBank = wb;
    }
    return gSndCurWaveBank;
}

void Snd_SetDefaultWaveBank(SndWaveBank *wb) {
    if (wb != NULL && (s32)wb->flags < 0) {
        gSndDefWaveBank = wb;
    }
}

SndWaveBank *Snd_GetDefaultWaveBank(void) {
    return gSndDefWaveBank;
}

SndWaveBank *Snd_GetTag(s32 id) {
    s32 i;
    SndVoice *v;

    if (id == 0) {
        return NULL;
    }
    v = gSndVoices;
    for (i = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            return v->waveBank;
        }
    }
    return NULL;
}

void Snd_Pause(s32 arg) {
    SndMsg msg;

    msg.type = 0;
    msg.arg = arg;
    SndMsg_Post(&msg);
}

void Snd_Resume(s32 arg) {
    SndMsg msg;

    msg.type = 1;
    msg.arg = arg;
    SndMsg_Post(&msg);
}

void Snd_SelectFx(s32 arg) {
    SndMsg msg;

    msg.type = 2;
    msg.arg = arg;
    gSndFxPreset = arg;
    SndMsg_Post(&msg);
}

s32 Snd_SetSeqFxControl(s32 a) {
    SndMsg msg;
    s32 r;

    r = 1;
    if (a == 0) {
        msg.type = 2;
        msg.arg = gSndFxPreset;
        gSndFxPreset = msg.arg;
        r = SndMsg_Post(&msg);
    }
    if (r != 0) {
        gSndSeqFxControl = a;
    }
    return r;
}

void Snd_LoadSfxBank(u8 *base) {
    s32 i;
    SndBank *b;

    b = (SndBank *)base;
    if (b->flags & 1) {
        return;
    }
    if (gSndSfxBank == NULL) {
        gSndSfxBank = b;
    }
    b->flags = 1;
    b->waveBank = NULL;
    b->waveTable = (u16 *)(base + (s32)b->waveTable);
    for (i = 0; i < b->numEntries; i++) {
        b->entries[i].data = base + (s32)b->entries[i].data;
    }
}

s32 SndBank_GetCount(SndBank *bank) {
    return bank->numEffects;
}

void Snd_SetSfxBank(SndBank *bank) {
    gSndSfxBank = bank;
}

void Snd_SetSfxBankOnce(SndBank *bank) {
    gSndSfxBankOnce = bank;
}

SndBank *Snd_GetSfxBank(void) {
    return gSndSfxBank;
}

void SndBank_SetWaveBank(SndBank *bank, void *wb) {
    bank->waveBank = wb;
}

void *SndBank_GetWaveBank(SndBank *bank) {
    return bank->waveBank;
}

void Snd_SetTaskHooks(void *hooks) {
    gSndTaskHooks = hooks;
}

s32 Snd_GetWaveCount(s32 id) {
    s32 i;
    SndVoice *v;

    if (id == 0) {
        return 0;
    }
    v = gSndVoices;
    for (i = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            if (v->song != NULL) {
                return v->song->numWaves;
            }
            return v->sfxBank->numWaves;
        }
    }
    return 0;
}

u16 *Snd_GetWaveTable(s32 id) {
    s32 i;
    SndVoice *v;

    if (id == 0) {
        return NULL;
    }
    v = gSndVoices;
    for (i = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            if (v->song != NULL) {
                return v->song->waveTable;
            }
            return v->sfxBank->waveTable;
        }
    }
    return NULL;
}

void Snd_SetMarkerCallback(void (*cb)(s32, u8)) {
    gSndMarkerCallback = cb;
}

void SndMsg_InitQueue(s32 n) {
    if (n < 0x40) {
        n = 0x40;
    } else if (n > 0x400) {
        n = 0x400;
    }
    gSndMsgQueue = (SndMsg *)SndHeap_Alloc(n * sizeof(SndMsg));
    gSndMsgCount = n;
    gSndMsgWrite = 0;
    gSndMsgRead = 0;
}

void SndMsg_Dispatch(SndMsg *msg) {
    switch (msg->type) {
    case 0:
        SndVoice_SetFlags(msg->arg, -2, 1);
        return;
    case 1:
        SndVoice_SetFlags(msg->arg, -2, 0);
        return;
    case 2:
        SndFx_SelectPreset(msg->arg);
        return;
    }
}

s32 SndMsg_Post(SndMsg *msg) {
    s32 next = (gSndMsgWrite + 1) % gSndMsgCount;

    if (next == gSndMsgRead) {
        return 0;
    }
    Snd_MemMove(&gSndMsgQueue[gSndMsgWrite], msg, sizeof(SndMsg));
    gSndMsgWrite = next;
    return 1;
}

s32 Snd_Update(void) {
    s32 i;
    SndVoice *v;
    f32 f;

    while (gSndMsgRead != gSndMsgWrite) {
        SndMsg_Dispatch(&gSndMsgQueue[gSndMsgRead]);
        gSndMsgRead++;
        if (gSndMsgRead == gSndMsgCount) {
            gSndMsgRead = 0;
        }
    }
    for (i = -SND_MUSIC_VOICES, v = gSndVoices; i < gSndNumVoices - SND_MUSIC_VOICES; i++, v++) {
        if (v->pdata == NULL) {
            continue;
        }
        if (v->flags & 1) {
            continue;
        }
        if (v->pendingWave != NULL) {
            SndVoice_KeyOn(v, i);
        }
        v->channelFrame += v->channelTempo;
        if (v->length != 0x7FFF) {
            while ((s32)(v->noteEndFrame - v->channelFrame) < 0) {
                if (v->pdata == NULL) {
                    break;
                }
                SndVoice_ProcessEvents(v, i);
            }
            if (v->pdata == NULL) {
                continue;
            }
        }
        if (v->pvolume != NULL && (s32)(v->volumeFrame - v->channelFrame) < 0) {
            SndVolCurve_Update(v);
        }
        if (v->ppitchbend != NULL && (s32)(v->pitchbendFrame - v->channelFrame) < 0) {
            SndPitchCurve_Update(v);
        }
        if (v->stopping != -1 && --v->stopping == -1) {
            v->pvolume = NULL;
            v->ppitchbend = NULL;
            v->song = NULL;
            v->sfxBank = NULL;
            v->handle = 0;
            v->pendingWave = NULL;
            v->pdata = NULL;
            if (v->playing != 0) {
                v->playing = 0;
                n_alSynStopVoice(&gSndPVoices[i]);
            }
        }
        if (v->playing != 0) {
            if (v->envPhase != 0) {
                SndEnv_Update(v);
            }
            if (v->sweepSpeed != 0 && (s32)(v->sweepFrame - v->channelFrame) < 0) {
                SndAutoPan_Update(v);
            }
            f = v->freqOffset;
            if (v->vibSpeed != 0) {
                f += SndVibrato_Update(v);
            }
            if (v->wobbleOnSpeed != 0) {
                f += SndTrill_Update(v);
            }
            if (v->pendingWave == NULL) {
                SndVoice_UpdatePitch(v, i, f);
                SndVoice_UpdateVolPan(v, i);
            }
        }
        v->count = (v->channelFrame - v->noteStartFrame) >> 8;
    }
    return gSndTickUsec;
}

void SndVoice_ProcessEvents(SndVoice *s, s32 idx) {
    u8 *p;
    u8 c;
    u32 note;
    SndWaveBank *wave;
    u32 inst;

    p = s->pdata;
    if (p != NULL) {
    cmd_loop:
        c = *p;
        if (c >= 0x80) {
            p = gSndSeqCmds[c & 0x7F](s, p + 1);
            if (p != NULL) {
                goto cmd_loop;
            }
        }
    }
    s->pdata = p;
    if (p != NULL) {
        s->lastNote = s->portBase;
        note = *s->pdata++;
        if (s->velocityOn != 0) {
            u8 vel = *s->pdata++;
            if (vel >= 0x80) {
                vel &= 0x7F;
                s->velocityOn = 0;
                s->defaultVelocity = vel;
            }
            if (note != 0x60) {
                s->velocity = vel;
            }
        } else {
            s->velocity = s->defaultVelocity;
        }

        if (s->fixedLength != 0) {
            if (s->ignore == 0) {
                s->length = s->fixedLength;
            } else {
                s->ignore = 0;
                c = *s->pdata++;
                if (c < 0x80) {
                    s->length = c;
                } else {
                    s->length = ((c & 0x7F) << 8) + *s->pdata++;
                }
            }
        } else {
            c = *s->pdata++;
            if (c < 0x80) {
                s->length = c;
            } else {
                s->length = ((c & 0x7F) << 8) + *s->pdata++;
            }
        }

        s->noteStartFrame = s->noteEndFrame;
        s->noteEndFrame += s->length << 8;
        s->count = 0;
        s->wobbleCurrent = 0;
        s->wobbleCount = s->wobbleOffSpeed;

        if (s->song != NULL && s->pdrums == NULL && s->song->waveTable[s->wave] == 0xFFFF) {
            note = 0x60;
        }
        if (note != 0x60) {
            wave = s->waveBank;
            if (s->pdrums != NULL) {
                s32 off = note * 6;
                s32 n;
                u8 *e;
                u8 v;

                s->wave = *(u16 *)(off + (s32)s->pdrums);
                s->pan = ((u8 *)(off + (s32)s->pdrums))[4] >> 1;
                if ((n = *(s->song->envelopes + *(u16 *)(off + (s32)s->pdrums + 2) * 7)) != 0) {
                    e = s->song->envelopes + *(u16 *)(off + (s32)s->pdrums + 2) * 7;
                } else {
                    e = s->song->envelopes + *(u16 *)(off + (s32)s->pdrums + 2) * 7;
                    n = 1;
                }
                s->envSpeed = n;
                s->envSpeedCalc = 1024 / n;
                s->envInitVol = e[1];
                n = e[2];
                s->envAttackSpeed = n;
                v = e[3];
                s->envAttackCalc = (1.0 / (f32)n) * (f32)(v - s->envInitVol);
                s->envMaxVol = v;
                n = e[4];
                s->envDecaySpeed = n;
                v = e[5];
                s->envDecayCalc = (1.0 / (f32)n) * (f32)(v - s->envMaxVol);
                s->envSustainVol = v;
                n = e[6];
                s->envReleaseSpeed = n;
                s->envReleaseCalc = 1.0 / (f32)n;
                note = ((u8 *)(off + (s32)s->pdrums))[5];
            }

            if (s->envTriggerOff == 0) {
                SndEnv_Start(s);
            }
            if (s->sweepSpeed != 0) {
                SndAutoPan_Reset(s);
            }

            inst = s->wave;
            if (s->song != NULL) {
                inst = s->song->waveTable[inst];
            } else {
                inst = s->sfxBank->waveTable[inst];
            }

            if (s->triggerOff == 0) {
                s->pendingWave = wave->waves[inst];
                if (s->playing != 0 && s->oldVolume != 0) {
                    s->oldVolume = 0;
                    n_alSynSetVol(&gSndPVoices[idx], 0, gSndTickUsec);
                } else {
                    SndVoice_KeyOn(s, idx);
                }
            }

            s->baseNote = (f32)(s32)note + wave->pitch[inst];
            c = s->transpose * (1 - s->ignoreTranspose);
            if (c & 0x80) {
                s->baseNote += (f32)((s32)c - 0x100);
            } else {
                s->baseNote += (f32)(s32)c;
            }

            c = s->reverb;
            if (c != s->oldReverb) {
                s->oldReverb = c;
                n_alSynSetFXMix(&gSndPVoices[idx], (s->reverbBase + (((0x80 - s->reverbBase) * c) >> 7)) & 0xFF);
            }
        } else {
            if (s->envPhase < 4) {
                s->envPhase = 4;
                s->envCount = 1;
                s->releaseFrame = s->channelFrame;
                s->releaseStartVol = s->envCurrentVol;
            }
        }
    } else {
        if (s->playing != 0) {
            s->playing = 0;
            n_alSynSetVol(&gSndPVoices[idx], 0, gSndTickUsec);
            n_alSynStopVoice(&gSndPVoices[idx]);
        }
    }
}

void SndVoice_KeyOn(SndVoice *c, s32 i) {
    if (c->playing != 0) {
        n_alSynStopVoice(&gSndPVoices[i]);
    }
    c->playing = 1;
    n_alSynStartVoice(&gSndPVoices[i], c->pendingWave);
    c->pendingWave = NULL;
}

void SndVoice_UpdateVolPan(SndVoice *v, s32 i) {
    u32 vol;

    vol = (u32)(v->volume * v->envCurrentVol * v->velocity * v->volscale) >> 13;
    if (vol > 0x7FFF) {
        vol = 0x7FFF;
    }
    vol *= (u16)(v->sfxBank != NULL ? gSndMasterSfxVol : gSndMasterSongVol);
    vol >>= 15;
    if (v->stopping != -1) {
        vol = vol * v->stopping / (u32)v->stoppingSpeed;
    }
    if (vol != v->oldVolume) {
        v->oldVolume = vol;
        n_alSynSetVol(&gSndPVoices[i], vol, gSndTickUsec);
    }
    vol = (v->pan * v->panscale >> 7) & 0x7F;
    if (vol != v->oldPan) {
        v->oldPan = vol;
        n_alSynSetPan(&gSndPVoices[i], vol);
    }
}

void SndVoice_UpdatePitch(SndVoice *v, s32 i, f32 bend) {
    f32 pitch = v->baseNote;
    u8 n = v->port;

    if (n != 0) {
        if (n >= v->count) {
            pitch = v->lastNote + (pitch - v->lastNote) / n * v->count;
        }
        v->portBase = pitch;
    }
    pitch += bend + v->pitchbend;
    if (pitch != v->oldFrequency) {
        v->oldFrequency = pitch;
        pitch = Snd_Exp2(pitch * (1.0 / 12.0));
        if (pitch > 2.0) {
            pitch = 2.0f;
            v->velocity = 0;
        }
        n_alSynSetPitch(&gSndPVoices[i], pitch);
    }
}

void SndEnv_Start(SndVoice *s) {
    if (s->length != 0x7FFF) {
        if (s->cutoff != 0) {
            s->releaseFrame = s->noteStartFrame + (s->cutoff << 8);
        } else {
            s->releaseFrame = s->noteEndFrame - (s->endit << 8);
        }
    } else {
        s->releaseFrame = s->noteStartFrame + 0x7FFFFFFF;
    }
    s->envPhase = 1;
    s->envCurrentVol = s->envInitVol;
    s->envCount = s->envSpeed;
}

void SndEnv_Update(SndVoice *s) {
    s32 t;

    if ((s32)(s->releaseFrame - s->channelFrame) < 0 && s->envPhase < 4) {
        s->envPhase = 4;
        s->envCount = 1;
        s->releaseStartVol = s->envCurrentVol;
    }
    s->envCount = s->envSpeed;
    switch (s->envPhase) {
    case 1:
        t = (((s->channelFrame - s->noteStartFrame) >> 8) * s->envSpeedCalc) >> 10;
        if (t < s->envAttackSpeed) {
            s->envCurrentVol = s->envInitVol + (s32)(s->envAttackCalc * t);
        } else {
            s->envPhase++;
            s->envCurrentVol = s->envMaxVol;
        }
        break;
    case 2:
        t = ((((s->channelFrame - s->noteStartFrame) >> 8) - s->envAttackSpeed) * s->envSpeedCalc) >> 10;
        if (t < s->envDecaySpeed) {
            s->envCurrentVol = s->envMaxVol + (s32)(s->envDecayCalc * t);
        } else {
            s->envPhase++;
            s->envCurrentVol = s->envSustainVol;
        }
        break;
    case 3:
        break;
    case 4:
        t = (((s->channelFrame - s->releaseFrame) >> 8) * s->envSpeedCalc) >> 10;
        if (t < s->envReleaseSpeed) {
            s->envCurrentVol = s->releaseStartVol - (s32)(s->envReleaseCalc * t * s->releaseStartVol);
        } else {
            s->envPhase++;
            s->envCurrentVol = 0;
        }
        break;
    }
}

void SndAutoPan_Reset(SndVoice *c) {
    c->sweepTimer = 0;
    c->sweepFrame = c->noteStartFrame;
    c->sweepDir = c->pan & 0x40;
}

void SndAutoPan_Update(SndVoice *s) {
    u32 t;

    do {
        s->sweepFrame += 0x100;
        t = s->sweepTimer + s->sweepSpeed;
        if (t < 0x40) {
            s->sweepTimer = t;
        } else {
            s->sweepTimer = t & 0x3F;
            t >>= 6;
            if (s->sweepDir == 0) {
                s->pan += t;
                if (s->pan >= 0x80) {
                    s->pan = 0x7F;
                    s->sweepDir = 1;
                }
            } else {
                s->pan -= t;
                if (s->pan >= 0x80 || s->pan == 0) {
                    s->pan = 0;
                    s->sweepDir = 0;
                }
            }
        }
    } while ((s32)(s->sweepFrame - s->channelFrame) < 0);
}

f32 SndTrill_Update(SndVoice *c) {
    if (--c->wobbleCount == 0) {
        if (c->wobbleCurrent == 0) {
            c->wobbleCurrent = c->wobbleAmount;
            c->wobbleCount = c->wobbleOnSpeed;
        } else {
            c->wobbleCurrent = 0;
            c->wobbleCount = c->wobbleOffSpeed;
        }
    }
    return c->wobbleCurrent;
}

    /* TODO (Clean version / Bug check): [evaluated 2026-11-18: an explicit return changes the ROM]
    The original code is missing an explicit return statement for the float return type.
    In the MIPS 'o32' ABI, the result of the float multiplication is computed directly into $f0,
    which happens to be the float return register, so $f0 was returned by caller convention:
        return c->unk68 = sinf(t * c->unkDC) * c->unk20;
    */
f32 SndVibrato_Update(SndVoice *c) {
    s32 t = c->count - c->vibDelay;

    if (t <= 0) {
        return 0.0f;
    }
    /* Original bug: no return here; the value is left in $f0 by the store below. */
    c->vibrato = sinf(t * c->vibPrecalc) * c->vibAmount;
}

void SndVolCurve_Update(SndVoice *s) {
    u8 b;
    u16 v;

    do {
        s->volumeFrame += 0x100;
        if (--s->contVolRepeatCount == 0) {
            b = *s->pvolume++;
            if (b >= 0x80) {
                s->volume = b & 0x7F;
                b = *s->pvolume++;
                if (b >= 0x80) {
                    v = (b & 0x7F) << 8;
                    s->contVolRepeatCount = v;
                    v += 2;
                    s->contVolRepeatCount = *s->pvolume++ + v;
                } else {
                    s->contVolRepeatCount = b + 2;
                }
            } else {
                s->volume = b;
                s->contVolRepeatCount = 1;
            }
        }
    } while ((s32)(s->volumeFrame - s->channelFrame) < 0);
}

void SndPitchCurve_Update(SndVoice *s) {
    u8 b;
    u16 v;
    f32 f;

    do {
        s->pitchbendFrame += 0x100;
        if (--s->contPbRepeatCount == 0) {
            b = *s->ppitchbend++;
            if (b >= 0x80) {
                f = (f32)(b & 0x7F) - 64.0;
                s->pitchbendPrecalc = f;
                s->pitchbend = f * s->bendrange;
                b = *s->ppitchbend++;
                if (b >= 0x80) {
                    v = (b & 0x7F) << 8;
                    s->contPbRepeatCount = v;
                    v += 2;
                    s->contPbRepeatCount = *s->ppitchbend++ + v;
                } else {
                    s->contPbRepeatCount = b + 2;
                }
            } else {
                f = (f32)b - 64.0;
                s->contPbRepeatCount = 1;
                s->pitchbendPrecalc = f;
                s->pitchbend = f * s->bendrange;
            }
        }
    } while ((s32)(s->pitchbendFrame - s->channelFrame) < 0);
}

    /* TODO (Clean version): [evaluated 2026-11-18: kept as documentation; the code is the
    original algorithm]
    Computes 2.0f^x (exp2f(x)) using degree-6 Taylor series polynomial expansion:
        2^x = exp(x * ln(2)) = 1 + c1*x + c2*x^2 + c3*x^3 + c4*x^4 + c5*x^5 + c6*x^6
    where c_k = (ln 2)^k / k!:
        c1 = 0.693147180559945   (ln 2)
        c2 = 0.240226506959101   ((ln 2)^2 / 2)
        c3 = 0.055504108664822   ((ln 2)^3 / 6)
        c4 = 0.009618129107628   ((ln 2)^4 / 24)
        c5 = 0.001333355814643   ((ln 2)^5 / 120)
        c6 = 0.000154035303934   ((ln 2)^6 / 720)
    Negative values evaluate 1.0 / exp2(abs(x)). Unused variables x3, x5, x6 can be removed.
    */
f32 Snd_Exp2(f32 x) {
    f32 x2;
    f32 x4;
    f32 x3;
    f32 x5;
    f32 x6;

    if (x == 0.0f) {
        return 1.0f;
    }
    if (x > 0.0f) {
        x2 = x * x;
        return 1.0 + x * 0.69314718055994495 + x2 * 0.240226506959101 + x2 * x * 0.055504108664821597
            + x2 * x2 * 0.0096181291076284803 + x2 * x2 * x * 0.00133335581464284 + x2 * x2 * x2 * 0.00015403530393381601;
    } else {
        x = -x;
        x2 = x * x;
        x4 = x2 * x2;
        return 1.0 / (1.0 + x * 0.69314718055994495 + x2 * 0.240226506959101 + (x2 * x) * 0.055504108664821597
            + x4 * 0.0096181291076284803 + (x4 * x) * 0.00133335581464284 + (x4 * x2) * 0.00015403530393381601);
    }
}

#define SND_S8(x) (((x) & 0x80) ? ((x) & 0xFF) - 0x100 : ((x) & 0xFF))

/* Relocates a wave bank once: pitch and tune tables to floats, wave pointers to the ROM table and the bank. */
void SndWave_Relocate(u8 *base, s32 table) {
    SndWaveBank *b = (SndWaveBank *)base;
    s32 i;
    u8 *p;
    s32 v;
    u8 t;
    f32 f;
    u32 a;

    if (!(b->flags & 0x80000000)) {
        b->flags |= 0x80000000;
        Snd_RelocatePtrs(&b->tune, b, 3);
        Snd_RelocatePtrs(b->waves, b, b->count);
        for (i = 0; i < b->count; i++) {
            p = (u8 *)&b->pitch[i];
            v = SND_S8(*p);
            f = v;
            *(f32 *)p = f / 100.0;
            t = b->tune[i] - 0x30;
            f = SND_S8(t);
            *(f32 *)p += f;
            if (b->waves[i]->flags == 0) {
                a = (u32)b->waves[i]->base;
                if ((a & 0xFF000000) != 0xFF000000) {
                    a += table;
                    b->waves[i]->base = (u8 *)a;
                }
                b->waves[i]->flags = 1;
                if (b->waves[i]->waveInfo.adpcmWave.loop != NULL) {
                    b->waves[i]->waveInfo.adpcmWave.loop =
                        (ALADPCMloop *)((s32)b->waves[i]->waveInfo.adpcmWave.loop + (s32)base);
                }
                if (b->waves[i]->type == AL_ADPCM_WAVE) {
                    b->waves[i]->waveInfo.adpcmWave.book =
                        (ALADPCMBook *)((s32)b->waves[i]->waveInfo.adpcmWave.book + (s32)base);
                }
            }
        }
        osWritebackDCacheAll();
    }
}

    /* TODO (Clean version): [evaluated 2026-11-18: kept as documentation; the code is the
    original algorithm]
    Implements a 32-bit Linear Feedback Shift Register (LFSR) pseudo-random number generator,
    stepped 8 iterations per sample with polynomial taps at bits 30 and 27 (mask 0x48000000),
    returning (rand / 2^32) * range:
        s32 audioRandRange(s32 range) {
            for (s32 i = 0; i < 8; i++) {
                s32 next = lfsrState * 2;
                s32 tap = lfsrState & 0x48000000;
                s32 feedback = (tap == 0x48000000) || (tap == 0x08000000);
                lfsrState = feedback ? (next | 1) : next;
            }
            return (s32)((f32)range * ((f32)(u32)lfsrState / 4294967296.0f));
        }
    */
s32 Snd_Random(s32 range) {
    s32 next;
    s32 tap;
    s32 feedback;
    s32 i;

    i = 0;
    do {
        next = gSndRandSeed * 2;
        tap = gSndRandSeed & 0x48000000;
        feedback = (tap == 0x48000000) | (tap == 0x08000000);
        gSndRandSeed = next;
        i++;
        if (feedback) {
            gSndRandSeed = next | 1;
        }
    } while (i < 8);
    return (f32)range * ((f32)gSndRandSeed / 65536.0f / 65536.0f);
}

void SndVoice_Reset(SndVoice *v) {
    u8 *p;
    u32 i;
    u8 playing;

    v->pdata = NULL;
    playing = v->playing;
    p = (u8 *)v;
    for (i = 0; i < sizeof(SndVoice); i++) {
        *p++ = 0;
    }

    v->oldVolume = 0xFFFF;
    v->oldReverb = 0xFF;
    v->oldPan = 0xFF;
    v->oldFrequency = 99.9f;
    v->length = 1;
    v->contVolRepeatCount = 1;
    v->contPbRepeatCount = 1;
    v->stopping = -1;
    v->volscale = 0x80;
    v->panscale = 0x80;
    v->temposcale = 0x80;
    v->channelTempo = v->channelTempoSave = (96 * 256) / gSndFrameRate;
    v->defaultVelocity = 0x7F;
    v->volume = 0x7F;
    v->pan = 0x40;
    v->bendrange = 2.0f / 64.0f;
    v->envSpeed = 1;
    v->envAttackSpeed = 1;
    v->envAttackCalc = 1.0f;
    v->envMaxVol = 0x7F;
    v->envDecaySpeed = 0xFF;
    v->envDecayCalc = 1.0f / 255.0f;
    v->envSustainVol = 0x7F;
    v->envReleaseSpeed = 0xF;
    v->envReleaseCalc = 1.0f / 15.0f;
    v->waveBank = gSndCurWaveBank != NULL ? gSndCurWaveBank : gSndDefWaveBank;
    v->playing = playing;
}

/* Picks a voice for a sound of sequence seq (slot idx; idx < 0 may use the music voices): a free voice,
 * else the idle one with the lowest priority, else one not playing seq, else one already playing this
 * slot; as a last resort voice 4 + idx % (sfx voices). */
s32 SndVoice_Alloc(SndSeq *seq, s32 idx) {
    SndVoice *v;
    s32 i;
    s32 best;
    s32 pick;

    if (idx < 0) {
        for (i = 0, v = gSndVoices; i < SND_MUSIC_VOICES; i++, v++) {
            if (v->pdata == NULL) {
                return i;
            }
        }
    }
    for (i = SND_MUSIC_VOICES, v = gSndSfxVoices; i < gSndNumVoices; i++, v++) {
        if (v->pdata == NULL) {
            return i;
        }
    }
    for (i = SND_MUSIC_VOICES, v = gSndSfxVoices, best = 0x7FFFFFFF, pick = SND_MUSIC_VOICES - 1; i < gSndNumVoices; i++, v++) {
        if (v->sfxBank != NULL && v->priority <= best) {
            best = v->priority;
            pick = i;
        }
    }
    if (pick >= SND_MUSIC_VOICES) {
        return pick;
    }
    /* Bug: v is never advanced, so this tests the first sfx voice gSndNumVoices - 4 times. */
    for (i = SND_MUSIC_VOICES, v = gSndSfxVoices; i < gSndNumVoices; i++) {
        if (v->sfxBank == NULL && v->song != seq) {
            return i;
        }
    }
    for (i = SND_MUSIC_VOICES, v = gSndSfxVoices; i < gSndNumVoices; i++, v++) {
        if (v->song == seq && seq->tracks[idx] == v->pbase) {
            return i;
        }
    }
    return idx % (gSndNumVoices - SND_MUSIC_VOICES) + SND_MUSIC_VOICES;
}

inline void Snd_RelocatePtrs(void *ptr, void *base, s32 count) {
    u32 *dest = ptr;
    u32 add = (u32)base;
    s32 i;

    for (i = 0; i < count; i++) {
        if (dest[i] != 0) {
            dest[i] += add;
        }
    }
}

inline s32 SndVoice_Setup(SndVoice *v, SndBank *b, s32 idx, s32 vol, s32 pan, s32 prio) {
    SndVoice_Reset(v);
    v->fxNumber = idx;
    v->sfxBank = b;
    v->volscale = vol;
    v->panscale = pan;
    v->handle = gSndNextHandle;
    v->priority = prio;
    gSndNextHandle++;
    if (b->waveBank != NULL) {
        v->waveBank = (SndWaveBank *)b->waveBank;
    }
    v->pdata = v->pbase = b->entries[idx].data;
    return v->handle;
}

s32 SndVoice_PlaySfx(SndBank *b, s32 idx, s32 vol, s32 pan, s32 prio) {
    s32 i;
    SndVoice *v;
    SndVoice *bv;
    s32 best;

    if (prio == -1) {
        prio = b->entries[idx].priority;
    }
    best = prio + 1;
    for (i = SND_MUSIC_VOICES, v = gSndSfxVoices; i < gSndNumVoices; i++, v++) {
        if (v->pdata == NULL) {
            return SndVoice_Setup(v, b, idx, vol, pan, prio);
        }
        if (v->sfxBank != NULL && v->priority < best) {
            best = v->priority;
            bv = v;
        }
    }
    if (best < prio) {
        return SndVoice_Setup(bv, b, idx, vol, pan, prio);
    }
    return 0;
}

/* Starts a song: relocates it on first use, then gives the master stream and each track a voice
 * (all with a new handle, which is returned). */
s32 SndSong_Start(SndSeq *song) {
    s32 n;
    s32 base;
    s32 h;
    s32 i;
    SndVoice *v;

    n = song->numTracks;
    base = (s32)song;
    if (!song->relocated) {
        song->relocated = 1;
        Snd_RelocatePtrs(&song->tracks, (void *)base, 7);
        Snd_RelocatePtrs(song->tracks, (void *)base, n);
        Snd_RelocatePtrs(song->volCurves, (void *)base, n);
        Snd_RelocatePtrs(song->pitchCurves, (void *)base, n);
    }
    h = gSndNextHandle++;
    v = &gSndVoices[SndVoice_Alloc(song, -1)];
    SndVoice_Reset(v);
    v->velocityOn = 1;
    v->song = song;
    v->flags |= 3;
    v->pdata = v->pbase = song->masterTrack;
    v->handle = h;
    for (i = 0; i < n; i++) {
        if (song->tracks[i] != NULL) {
            v = &gSndVoices[SndVoice_Alloc(song, i)];
            SndVoice_Reset(v);
            v->velocityOn = 1;
            v->song = song;
            v->flags |= 1;
            v->pvolume = v->pvolumeBase = song->volCurves[i];
            v->ppitchbend = v->ppitchbendBase = song->pitchCurves[i];
            v->pdata = v->pbase = song->tracks[i];
            v->handle = h;
        }
    }
    gSndCurWaveBank = NULL;
    return h;
}

void SndVoice_SetFlags(s32 id, s32 mask, s32 bits) {
    s32 i;
    SndVoice *v = gSndVoices;

    for (i = 0; i < gSndNumVoices; i++, v++) {
        if (v->handle == id) {
            v->flags = (v->flags & mask) | bits;
        }
    }
}

u8 *SndCmd_End(SndVoice *c, u8 *p) {
    c->pvolume = NULL;
    c->ppitchbend = NULL;
    c->song = NULL;
    c->sfxBank = NULL;
    c->handle = 0;
    c->pendingWave = NULL;
    return NULL;
}

u8 *SndCmd_SetWave(SndVoice *s, u8 *p) {
    s32 v = *p++;
    if (v & 0x80) {
        v = *p++ | ((v & 0x7F) << 8);
    }
    s->wave = v;
    return p;
}

u8 *SndCmd_PortamentoOn(SndVoice *s, u8 *p) {
    u8 v = *p++;
    s->port = v;
    if (v) {
        s->portBase = s->baseNote;
    }
    return p;
}

u8 *SndCmd_PortamentoOff(SndVoice *c, u8 *ptr) {
    c->port = 0;
    return ptr;
}

u8 *SndCmd_SetEnvelope(SndVoice *s, u8 *p) {
    u8 n;
    u8 c;

    n = *p++;
    if (n == 0) {
        n = 1;
    }
    s->envSpeed = n;
    s->envSpeedCalc = 1024 / n;
    s->envInitVol = *p++;
    n = *p++;
    s->envAttackSpeed = n;
    c = *p++;
    s->envAttackCalc = (1.0 / (f32)n) * (f32)(c - s->envInitVol);
    s->envMaxVol = c;
    n = *p++;
    s->envDecaySpeed = n;
    c = *p++;
    s->envDecayCalc = (1.0 / (f32)n) * (f32)(c - s->envMaxVol);
    s->envSustainVol = c;
    n = *p++;
    s->envReleaseSpeed = n;
    s->envReleaseCalc = 1.0 / (f32)n;
    return p;
}

u8 *SndCmd_SetTempo(SndVoice *s, u8 *p) {
    s32 tempo = ((*p * 0x6000) / 120) / gSndFrameRate;
    s32 scaled;
    s32 i;
    SndVoice *v;

    p++;
    scaled = (tempo * s->temposcale) >> 7;
    if (s->sfxBank != NULL) {
        s->channelTempo = tempo;
    } else {
        v = gSndVoices;
        for (i = 0; i < gSndNumVoices; i++, v++) {
            if (v->song == s->song) {
                v->channelTempoSave = tempo;
                v->channelTempo = scaled;
            }
        }
    }
    return p;
}

u8 *SndCmd_SetReleaseLead(SndVoice *c, u8 *ptr) {
    s16 v = *ptr;

    c->cutoff = 0;
    c->endit = v;
    return ptr + 1;
}

u8 *SndCmd_SetReleaseTime(SndVoice *s, u8 *p) {
    s32 hi = *p++;
    s32 lo = *p++;
    s->endit = 0;
    s->cutoff = lo | (hi << 8);
    return p;
}

u8 *SndCmd_VibratoOn(SndVoice *s, u8 *p) {
    s->vibDelay = *p++;
    s->vibSpeed = *p++;
    s->vibAmount = (f32)*p / 50.0;
    s->vibPrecalc = 6.2831852 / (f32)s->vibSpeed;
    return p + 1;
}

u8 *SndCmd_VibratoOnNeg(SndVoice *s, u8 *p) {
    f32 a;
    f32 b;

    s->vibDelay = *p++;
    s->vibSpeed = *p++;
    a = 6.2831852 / (f32)*(volatile u8 *)&s->vibSpeed;
    b = -(f32)*p++ / 50.0;
    s->vibPrecalc = a;
    s->vibAmount = b;
    return p;
}

u8 *SndCmd_VibratoOff(SndVoice *c, u8 *ptr) {
    c->vibSpeed = 0;
    c->vibrato = 0;
    return ptr;
}

u8 *SndCmd_SetFixedLength(SndVoice *s, u8 *p) {
    s32 v = *p++;
    if (v >= 0x80) {
        v &= 0x7F;
        v <<= 8;
        v |= *p++;
    }
    s->fixedLength = v;
    return p;
}

u8 *SndCmd_IgnoreLength(SndVoice *c, u8 *ptr) {
    c->ignore = 1;
    return ptr;
}

u8 *SndCmd_SetTranspose(SndVoice *c, u8 *ptr) {
    c->transpose = *ptr;
    return ptr + 1;
}

u8 *SndCmd_IgnoreTranspose(SndVoice *c, u8 *ptr) {
    c->ignoreTranspose = 1;
    return ptr;
}

u8 *SndCmd_SetFineTune(SndVoice *s, u8 *p) {
    s32 v = *p++;
    f32 f;

    if (v & 0x80) {
        v |= -0x100;
    }
    f = (f32)v / 100.0;
    s->freqOffset = s->freqOffset - s->distort + f;
    s->distort = f;
    return p;
}

u8 *SndCmd_EnvTriggerOff(SndVoice *c, u8 *ptr) {
    c->envTriggerOff = 1;
    return ptr;
}

u8 *SndCmd_EnvTriggerOn(SndVoice *c, u8 *ptr) {
    c->envTriggerOff = 0;
    return ptr;
}

u8 *SndCmd_KeyOnOff(SndVoice *c, u8 *ptr) {
    c->triggerOff = 1;
    return ptr;
}

u8 *SndCmd_KeyOnOn(SndVoice *c, u8 *ptr) {
    c->triggerOff = 0;
    return ptr;
}

u8 *SndCmd_LoopStart(SndVoice *s, u8 *p) {
    s32 i = s->forStackCount;

    s->forCount[i] = *p++;
    s->forStack[i] = p;
    s->forVolume[i] = s->pvolume;
    s->forPitchbend[i] = s->ppitchbend;
    s->forVolumeVal[i] = s->volume;
    s->forPitchbendVal[i] = s->pitchbendPrecalc;
    s->forVolCount[i] = s->contVolRepeatCount;
    s->forPbCount[i] = s->contPbRepeatCount;
    s->forStackCount++;
    return p;
}

u8 *SndCmd_LoopEnd(SndVoice *s, u8 *p) {
    s32 i = s->forStackCount - 1;

    if (s->forCount[i] != 0xFF) {
        if (--s->forCount[i] == 0) {
            s->forStackCount = i;
            i = -1;
        }
    }
    if (i >= 0) {
        p = s->forStack[i];
        s->pvolume = s->forVolume[i];
        s->ppitchbend = s->forPitchbend[i];
        s->volume = s->forVolumeVal[i];
        s->pitchbendPrecalc = s->forPitchbendVal[i];
        s->contVolRepeatCount = s->forVolCount[i];
        s->contPbRepeatCount = s->forPbCount[i];
        s->pitchbend = s->pitchbendPrecalc * s->bendrange;
    }
    return p;
}

u8 *SndCmd_TrillOn(SndVoice *s, u8 *p) {
    s->wobbleAmount = *p++;
    s->wobbleOnSpeed = *p++;
    s->wobbleOffSpeed = *p;
    return p + 1;
}

u8 *SndCmd_TrillOff(SndVoice *c, u8 *ptr) {
    c->wobbleOnSpeed = 0;
    return ptr;
}

u8 *SndCmd_VelocityOn(SndVoice *c, u8 *ptr) {
    c->velocityOn = 1;
    return ptr;
}

u8 *SndCmd_VelocityOff(SndVoice *c, u8 *ptr) {
    c->velocityOn = 0;
    return ptr;
}

u8 *SndCmd_SetDefaultVelocity(SndVoice *c, u8 *ptr) {
    u8 v = *ptr;

    c->velocityOn = 0;
    c->defaultVelocity = v;
    return ptr + 1;
}

u8 *SndCmd_SetPan(SndVoice *c, u8 *ptr) {
    c->pan = *ptr >> 1;
    return ptr + 1;
}

u8 *SndCmd_Skip2(SndVoice *c, u8 *ptr) {
    return ptr + 2;
}

u8 *SndCmd_SetPatch(SndVoice *s, u8 *p) {
    s32 v = *p++;
    if (v >= 0x80) {
        v &= 0x7F;
        v <<= 8;
        v |= *p++;
    }
    s->pdrums = s->song->drums + v * 6;
    return p;
}

u8 *SndCmd_ClearPatch(SndVoice *c, u8 *ptr) {
    c->pdrums = NULL;
    return ptr;
}

u8 *SndCmd_Skip1(SndVoice *c, u8 *ptr) {
    return ptr + 1;
}

/* Sets the event, volume-curve and pitch-curve offsets (16-bit big-endian each). */
u8 *SndCmd_SetCurves(SndVoice *s, u8 *p) {
    s32 off;
    s32 v;

    off = *p++ << 8;
    off += *p++;
    v = *p++ << 8;
    v += *p++;
    s->contVolRepeatCount = 1;
    s->pvolume = s->pvolumeBase + v;
    v = *p++ << 8;
    v += *p++;
    s->contPbRepeatCount = 1;
    s->ppitchbend = s->ppitchbendBase + v;
    return s->pbase + off;
}

u8 *SndCmd_SetFxMix(SndVoice *c, u8 *ptr) {
    c->reverb = *ptr;
    return ptr + 1;
}

u8 *SndCmd_RandomTranspose(SndVoice *s, u8 *p) {
    s->transpose = Snd_Random(*p++);
    s->transpose += *p++;
    return p;
}

u8 *SndCmd_RandomVolume(SndVoice *s, u8 *p) {
    s->volume = Snd_Random(*p++);
    s->volume += *p++;
    return p;
}

u8 *SndCmd_RandomPan(SndVoice *s, u8 *p) {
    s->pan = Snd_Random(*p++);
    s->pan += *p++;
    return p;
}

u8 *SndCmd_SetVolume(SndVoice *c, u8 *ptr) {
    c->volume = *ptr;
    return ptr + 1;
}

u8 *SndCmd_PlaySfx(SndVoice *s, u8 *p) {
    s32 v = *p++;
    s32 id;
    s32 i;
    SndVoice *vc;

    if (v >= 0x80) {
        v = ((v & 0x7F) << 8) + *p++;
    }
    s->priority++;
    id = SndVoice_PlaySfx(s->sfxBank, v, s->volscale, s->panscale, s->priority);
    s->priority--;
    if (id != 0) {
        vc = gSndVoices;
        for (i = 0; i < gSndNumVoices; i++, vc++) {
            if (vc->handle == id) {
                vc->handle = s->handle;
                vc->waveBank = s->waveBank;
            }
        }
    }
    return p;
}

u8 *SndCmd_SetBendRange(SndVoice *c, u8 *ptr) {
    f32 v;

    v = (f32)*ptr * (1.0 / 64.0);
    c->bendrange = v;
    c->pitchbend = c->pitchbendPrecalc * v;
    return ptr + 1;
}

u8 *SndCmd_SetAutoPanRate(SndVoice *c, u8 *ptr) {
    c->sweepSpeed = *ptr;
    return ptr + 1;
}

u8 *SndCmd_SelectFx(SndVoice *c, u8 *ptr) {
    u8 v = *ptr++;

    if (gSndSeqFxControl == 1) {
        SndFx_SelectPreset(v);
    }
    return ptr;
}

u8 *SndCmd_Marker(SndVoice *s, u8 *p) {
    u8 a;
    s32 len; /* variable-length field, decoded but unused */

    a = *p++;
    len = *p++;
    if (len & 0x80) {
        len = ((len & 0x7F) << 8) | *p++;
    }
    if ((s->flags & 3) == 2) {
        if (gSndMarkerCallback != NULL) {
            gSndMarkerCallback(s->handle, a);
        }
    }
    return p;
}

u8 *SndCmd_ClearFixedLength(SndVoice *c, u8 *ptr) {
    c->fixedLength = 0;
    return ptr;
}

void SndSyn_Init(N_ALSynth *g, ALSynConfig *c) {
    if (n_alGlobals == NULL) {
        n_alGlobals = g;
        if (n_syn == NULL) {
            SndFx_UseCustomConfig(c);
            gSndFxSyn = n_alGlobals;
            n_syn = n_alGlobals;
            SndSyn_New(c);
        }
    }
}

/* The game's own copy of n_alSynNew (debug heap allocator), on n_audio.h types. */
void SndSyn_New(ALSynConfig *c) {
    ALHeap *hp = c->heap;
    s32 i;
    N_PVoice *pv;
    ALParam *q;

    n_syn->head = NULL;
    n_syn->numPVoices = c->maxPVoices;
    n_syn->curSamples = 0;
    n_syn->paramSamples = 0;
    n_syn->outputRate = c->outputRate;
    n_syn->maxOutSamples = 184;
    n_syn->dma = c->dmaproc;
    n_syn->sv_first = 1;
    n_syn->sv_dramout = NULL;
    n_syn->auxBus = (N_ALAuxBus *)alHeapDBAlloc(0, 0, hp, 1, sizeof(N_ALAuxBus));
    n_syn->auxBus->sourceCount = 0;
    n_syn->auxBus->maxSources = c->maxPVoices;
    n_syn->auxBus->sources = (N_PVoice **)alHeapDBAlloc(0, 0, hp, c->maxPVoices, sizeof(N_PVoice *));
    n_syn->mainBus = (N_ALMainBus *)alHeapDBAlloc(0, 0, hp, 1, sizeof(N_ALMainBus));
    if (c->fxType != AL_FX_NONE) {
        n_syn->auxBus->fx = SndFx_Create(0, c, hp);
        n_syn->mainBus->pull = n_alFxPull;
    } else {
        n_syn->mainBus->pull = n_alAuxBusPull;
    }
    n_syn->pFreeList.next = NULL;
    n_syn->pFreeList.prev = NULL;
    n_syn->pLameList.next = NULL;
    n_syn->pLameList.prev = NULL;
    n_syn->pAllocList.next = NULL;
    n_syn->pAllocList.prev = NULL;
    pv = (N_PVoice *)alHeapDBAlloc(0, 0, hp, c->maxPVoices, sizeof(N_PVoice));
    for (i = 0; i < c->maxPVoices; i++) {
        alLink(&pv[i].node, &n_syn->pFreeList);
        pv[i].vvoice = NULL;
        _n_initPVoice(&pv[i], n_syn->dma, hp);
        n_syn->auxBus->sources[n_syn->auxBus->sourceCount++] = &pv[i];
    }
    q = (ALParam *)alHeapDBAlloc(0, 0, hp, c->maxUpdates, sizeof(ALParam));
    n_syn->paramList = NULL;
    for (i = 0; i < c->maxUpdates; i++) {
        q[i].next = n_syn->paramList;
        n_syn->paramList = &q[i];
    }
    n_syn->heap = hp;
}

ALFx *SndFx_Create(s16 bus, ALSynConfig *c, ALHeap *hp) {
    SndFx_Alloc(&n_syn->auxBus->fxSlots[bus], c, hp);
    return n_syn->auxBus->fxSlots[bus];
}

void SndFx_Alloc(ALFx **rp, ALSynConfig *c, ALHeap *hp) {
    ALFx *r;

    r = (ALFx *)alHeapDBAlloc(0, 0, hp, 1, sizeof(ALFx));
    *rp = r;
    r->paramHdl = alFxParamHdl;
    gSndFxPool.delay = (ALDelay *)alHeapDBAlloc(0, 0, hp, SndFx_MaxSections(), sizeof(ALDelay));
    gSndFxPool.base = (s16 *)alHeapDBAlloc(0, 0, hp, SndFx_MaxLength(), sizeof(s16));
    gSndFxPool.resampler = (ALResampler *)alHeapDBAlloc(0, 0, hp, 1, sizeof(ALResampler));
    gSndFxPool.resampleState = (RESAMPLE_STATE *)alHeapDBAlloc(0, 0, hp, 1, sizeof(RESAMPLE_STATE));
    gSndFxPool.lowpass = (ALLowPass *)alHeapDBAlloc(0, 0, hp, 1, sizeof(ALLowPass));
    gSndFxPool.lowpassState = (POLEF_STATE *)alHeapDBAlloc(0, 0, hp, 1, sizeof(POLEF_STATE));
    SndFx_SetParams(c->params);
}

void SndFx_SetParams(s32 *param) {
    u16 i, j;
    ALDelay *d;
    ALFx *r;

    r = gSndFxSyn->auxBus->fxSlots[0];
    j = 0;
    r->section_count = param[j++];
    r->length = param[j++];
    r->delay = gSndFxPool.delay;
    r->base = gSndFxPool.base;
    r->input = r->base;
    for (i = 0; i < r->length; i++) {
        r->base[i] = 0;
    }
    i = 0;
    if (r->section_count != 0) {
        do {
            d = &r->delay[i];
            d->input = param[j++];
            d->output = param[j++];
            d->fbcoef = param[j++];
            d->ffcoef = param[j++];
            d->gain = param[j++];
            if (param[j]) {
                d->rsinc = ((((f32)param[j++]) / 1000) * 2.0) / gSndFxSyn->outputRate;
                d->rsgain = (((f32)param[j++]) / 173123.404906676) * (d->output - d->input);
                d->rsval = 1.0;
                d->rsdelta = 0.0;
                d->rs = gSndFxPool.resampler;
                d->rs->state = gSndFxPool.resampleState;
                d->rs->delta = 0.0;
                d->rs->first = 1;
            } else {
                d->rs = NULL;
                j++;
                j++;
            }
            if (param[j]) {
                d->lp = gSndFxPool.lowpass;
                d->lp->fstate = gSndFxPool.lowpassState;
                d->lp->fc = param[j++];
                _init_lpfilter(d->lp);
            } else {
                d->lp = NULL;
                j++;
            }
            i++;
        } while (i < r->section_count);
    }
}

void SndFx_UseCustomConfig(ALSynConfig *c) {
    c->fxType = AL_FX_CUSTOM;
    c->params = gSndFxBigRoomParams;
}

s32 SndFx_MaxSections(void) {
    s32 i;
    s32 max = 0;

    for (i = 0; gSndFxPresets[i] != NULL; i++) {
        if (max < gSndFxPresets[i]->sections) {
            max = gSndFxPresets[i]->sections;
        }
    }
    return max;
}

s32 SndFx_MaxLength(void) {
    s32 i;
    s32 max = 0;

    for (i = 0; gSndFxPresets[i] != NULL; i++) {
        if (max < gSndFxPresets[i]->length) {
            max = gSndFxPresets[i]->length;
        }
    }
    return max;
}

s32 SndFx_SelectPreset(s32 preset) {
    N_ALAuxBus *mb;

    if (preset >= gSndFxPresetCount) {
        return 1;
    } else {
        SndFx_SetParams((s32 *)gSndFxPresets[preset]);
        mb = gSndFxSyn->auxBus;
        alFxParam(mb->fx, AL_FILTER_SET_SOURCE, mb);
        return 0;
    }
}
