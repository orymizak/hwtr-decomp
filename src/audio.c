#include "common.h"
#include "ultra64.h"
#include "car.h"
#include "race.h"
#include "world.h"
#include "snd.h"

/* Positional 3D track sound source node (0x1C). */
typedef struct SndSrcNode_s {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ f32 vol;
    /* 0x10 */ s32 handle;
    /* 0x14 */ struct SndSrcNode_s *next;
    /* 0x18 */ u8 loop;
    /* 0x19 */ u8 active;
    /* 0x1A */ u8 id;
    /* 0x1B */ u8 sfx;
} SndSrcNode; /* size = 0x1C */

/* Per-car 3D audio channels and state (0x4C). */
typedef struct {
    /* 0x00 */ s32 h[6];         /* 0: engine1, 1: engine2, 2: loopA, 3: loopB, 4: oneShot, 5: loopC */
    /* 0x18 */ f32 rpm;
    /* 0x1C */ f32 throttle;
    /* 0x20 */ f32 loopAVol;
    /* 0x24 */ f32 loopBVol;
    /* 0x28 */ f32 loopCVol;
    /* 0x2C */ Vec3f pos;
    /* 0x38 */ Vec3f vel;
    /* 0x44 */ u8 engineSnd1;
    /* 0x45 */ u8 engineSnd2;
    /* 0x46 */ u8 loopASnd;
    /* 0x47 */ u8 loopBSnd;
    /* 0x48 */ u8 engineActive;
    /* 0x49 */ u8 pad49[3];
} CarSndSlot; /* size = 0x4C */

/* Game audio manager state (0x800EFC64, size 0x4A4). */
typedef struct {
    /* 0x000 */ s32 sndSrcCount;
    /* 0x004 */ s32 musicHandle;
    /* 0x008 */ f32 musicVolume;
    /* 0x00C */ f32 sfxVolume;
    /* 0x010 */ f32 voiceVolume;
    /* 0x014 */ s32 songTable[7];
    /* 0x030 */ s32 sfxTable[61];
    /* 0x124 */ s32 trackSndTable[12][8]; /* 4 cups x 3 tracks x 8 positional track sounds */
    /* 0x2A4 */ Vec3f listenerPos;
    /* 0x2B0 */ Vec3f listenerVel;
    /* 0x2BC */ Vec3f listenerFwd;
    /* 0x2C8 */ Vec3f listenerUp;
    /* 0x2D4 */ CarSndSlot car[6];
    /* 0x49C */ SndSrcNode *sndSrcList;
    /* 0x4A0 */ u8 trackSndIndex;
    /* 0x4A1 */ u8 musicTrack;
    /* 0x4A2 */ u8 pad4A2[2];
} AudioState; /* size = 0x4A4 */

extern AudioState gAudio;
extern s32 gVoiceCrashSfx[6];
extern s32 gVoiceCrashCount;
extern s32 gVoiceTrickBSfx[6];
extern s32 gVoiceTrickBCount;
extern s32 gVoiceTrickASfx[6];
extern s32 gVoiceTrickACount;
extern SndConfig gSndConfig;
extern s32 gSfxHandle01;
extern s32 gSfxHandle0D;
extern s32 gSfxHandle37;
extern s32 gSfxHandle36;
extern u8 gReverbOn;
extern f32 gCarSndPrevThrottle[6];
extern void *gWaveTblBuffer;

extern u8 rom_files_CCCSND_PTR_ROM_START[];
extern u8 rom_files_CCCSND_PTR_ROM_END[];
extern u8 rom_files_CCCSND_WBK_ROM_START[];
extern u8 rom_files_CCCSND_BFX_ROM_START[];
extern u8 rom_files_CCCSND_BFX_ROM_END[];

/* Audio driver API table (installed by Audio_InstallApi). */
extern s32 audSfxPlay;
extern s32 audMusicPlayTrack;
extern s32 audMusicStop;
extern s32 audMusicGetTrack;
extern s32 audCarSndUpdate;
extern s32 audListenerSetPosition;
extern s32 audListenerSetOrientation;
extern s32 audListenerSetVelocity;
extern s32 audCarSndSetPosition;
extern s32 audCarSndSetVelocity;
extern s32 audSetReverb;
extern s32 audCarSndStartEngine;
extern s32 audCarSndStopEngine;
extern s32 audCarSndSetRpm;
extern s32 audCarSndSetThrottle;
extern s32 audCarSndStartLoopA;
extern s32 audCarSndStopLoopA;
extern s32 audCarSndSetLoopAVolume;
extern s32 audCarSndStartLoopB;
extern s32 audCarSndStopLoopB;
extern s32 audCarSndSetLoopBVolume;
extern s32 audCarSndPlayOneShot2;
extern s32 audCarSndStopOneShot2;
extern s32 audCarSndPlayOneShot;
extern s32 audCarSndStopOneShot;
extern s32 audCarSndPlayLoopC;
extern s32 audCarSndStopLoopC;
extern s32 audCarSndSetLoopCVolume;
extern s32 audSndSrcCreate;
extern s32 audSndSrcSetPosition;
extern s32 audSndSrcDestroy;
extern s32 audSndSrcPlay;
extern s32 audSndSrcStop;
extern s32 audSndSrcSetVolume;
extern s32 audCarSndInit;
extern s32 audCarSndShutdown;
extern s32 audCarSndUpdateSplit;
extern s32 audVoicePlayRandom;

/* Game service table (installed by Svc_Install). */
extern s32 sysScreenBeginFrame;
extern void *svcTimeGetMillis;
extern void *svcRandRange;
extern void *svcScreenBeginFrame;
extern void *svcScreenEndFrame;
extern void *svcScreenGetWidth;
extern void *svcScreenGetHeight;
extern void *svcScreenSetViewport;
extern void *svcCameraApply;
extern void *svcCameraSetPerspective;
extern void *svcCameraUnused; /* unused slot after svcCameraSetPerspective; only cleared in Svc_Uninstall */
extern void *svcFontLoad;
extern void *svcFontFree;
extern void *svcFontGetCharWidth;
extern void *svcFontDrawChar;
extern void *svcDraw2DSetColor;
extern void *svcTrackLoad;
extern void *svcTrackUnload;
extern void *svcWorldUpdate;
extern void *svcWorldDraw;
extern void *svcWorldSetCollLevel;
extern void *svcTrackGetLinkCount;
extern void *svcTrackGetLink;
extern void *svcTrackSetLinkTransform;
extern void *svcTrackSmashObject;
extern void *svcTrackGetCameraCount;
extern void *svcTrackGetCamera;
extern void *svcTrackGetPathCount;
extern void *svcTrackGetPath;
extern void *svcTrackGetPathKey;
extern void *svcTrackSetPathTransform;
extern void *svcTrackGetMarkerCount;
extern void *svcTrackGetMarker;
extern void *svcTrackLoadDup;
extern void *svcTrackGetEntity;
extern void *svcTrackGetEntityCount;
extern void *svcTrackSetEntityVisible;
extern void *svcModelLoadDefault;
extern void *svcModelUnload;
extern void *svcModelGetColor;
extern void *svcCarInfoLoadEx;
extern void *svcModelWreck;
extern void *svcModelRepair;
extern void *svcModelSetPartTransform;
extern void *svcModelSetTransform;
extern void *svcModelSetWheel;
extern void *svcModelSetEngineShake;
extern void *svcModelSetShadowPlane;
extern void *svcModelApplyFlags;
extern void *svcModelFlashOn;
extern void *svcModelFlashOff;
extern void *svcModelSetVisible;
extern void *svcModelSetAlpha;
extern s32 svcModelSetStealth;
extern void *svcFxCarScrape;
extern void *svcGamePauseBegin;
extern void *svcGamePauseEnd;
extern void *svcGamePauseUpdate;
extern void *svcDraw2DBeginPrim;
extern void *svcRacePreLoad;
extern void *svcRacePostLoad;
extern void *svcRacePreUnload;
extern void *svcRacePostUnload;
extern void *svcFileGetSize;
extern void *svcFileLoad;

void *Memory_Alloc(s32);
void Memory_Free(void *);
s32 Rand_Range(s32);
void nuPiReadRom(u32 devAddr, void *dram, u32 size);
void Input_MirrorSteering(void);
void Input_RumbleStopAll(void);
void Input_RumbleResume(void);
void Video_EnterRaceMode(void);
void Video_LeaveRaceMode(void);
void Particles_Init(void);
void Particles_FreeAll(void);
void World_SetupLod(s32, u8);
void Screen_SetColorShift(s32);
u8 Race_Init(RaceSetup *);
u8 Race_Shutdown(s32);
s32 Game_RunState(void);
void Pause_Init(void);
void Pause_End(s32);
void Pause_Update(void);
s32 Font_DrawChar(s32, s32, s32, s32, s32);

void AudioTask_Init(SndConfig *);
void AudioTask_SetCallback(void (*)(s16, s32));
void AudioTask_HandleEvent(s16, s32);
void Snd_AllocGlobal(s32);
void Snd_LoadWaveBank(void *, s32);
void Snd_LoadSfxBank(void *);
s32 Snd_Play(s32, s32, s32, s32, s32);
s32 Snd_Stop(s32, s32);
s32 Snd_IsPlaying(s32);
void Snd_SetVolume(s32, s32);
void Snd_SetPan(s32, s32);
s32 Snd_SetPitch(s32, f32);
void Snd_SelectFx(s32);
s32 Snd_FadeOutAll(s32, s32);
s32 Snd_SetMasterVolume(s32, s32);

void Track_Load();
void Track_Unload();
void World_Update();
void World_Draw();
void World_SetCollLevel();
void Track_GetLinkCount();
void Track_GetLink();
void Track_SetLinkTransform();
void Track_SmashObject();
void Track_GetCameraCount();
void Track_GetCamera();
void Track_GetMarkerCount();
void Track_GetMarker();
void Track_GetPathCount();
void Track_GetPath();
void Track_GetPathKey();
void Track_SetPathTransform();
void Track_LoadDup();
void Track_GetEntity();
void Track_GetEntityCount();
void Track_SetEntityVisible();
void Model_LoadDefault();
void Model_Unload();
void Model_GetColor();
void CarInfo_LoadEx();
void Model_Wreck();
void Model_Repair();
void Model_SetPartTransform();
void Model_SetTransform();
void Model_SetWheel();
void Model_SetShadowPlane();
void Model_SetEngineShake();
void Model_ApplyFlags();
void Model_FlashOn();
void Model_FlashOff();
void Model_SetVisible();
void Model_SetAlpha();
void Font_Load();
void Font_Free();
void Font_GetCharWidth();
s32 Font_DrawCharSvc(s32, s32, s32, s32);
void Draw2D_SetColor();
void Draw2D_BeginPrim();
void Screen_BeginFrame();
void Screen_EndFrame();
void Screen_GetWidth();
void Screen_GetHeight();
void Screen_SetViewport();
void Camera_Apply();
void Camera_SetPerspectiveRace();
void Time_GetMillis();
void Game_PauseBegin(void);
void Game_PauseEnd(s32);
void Game_PauseUpdate(void);
void Fx_CarScrape();
void File_GetSize();
void File_Load();

s32 Svc_RacePreLoadNop(void);
s32 Svc_RacePostLoadNop(void);
s32 Svc_RacePreUnloadNop(void);
s32 Race_PostUnload(void);
s32 Music_Stop(void);
s32 Audio_FadeOutAll(void);
void Audio_LoadWaveBank(u32 devAddr, u32 size, s32 wbkAddr);
void Audio_LoadSfxBank(u32 devAddr, u32 size);
f32 Snd3D_GetVolume(Vec3f *pos);
f32 Snd3D_GetDoppler(Vec3f *pos, Vec3f *vel);
s32 Snd3D_GetPan(Vec3f *pos);
f32 Snd3D_ApproachDistance(Vec3f *a, Vec3f *off, Vec3f *b);
f32 Vec3_DistSq(Vec3f *a, Vec3f *b);

void CarSnd_Init(s32 unused, u8 count, RaceSetup *info);
s32 CarSnd_Shutdown(void);
s32 Sfx_Play(u32 id, s32 mode, f32 vol, f32 pitch);
s32 Music_PlayTrack(u32 track);
u8 Music_GetTrack(void);
s32 CarSnd_Update(void);
s32 CarSnd_UpdateSplit(void);
s32 Listener_SetPosition(Vec3f v);
s32 Listener_SetOrientation(Vec3f fwd, Vec3f up);
s32 Listener_SetVelocity(Vec3f v);
s32 CarSnd_SetPosition(u8 i, Vec3f v);
s32 CarSnd_SetVelocity(u8 i, Vec3f v);
s32 Audio_SetReverb(s32 unused, f32 v);
s32 CarSnd_StartEngine(s32 i);
s32 CarSnd_StopEngine(u8 i);
s32 CarSnd_SetRpm(u8 car, f32 rpm);
s32 CarSnd_SetThrottle(u8 car, f32 v);
s32 CarSnd_StartLoopA(u8 i, s32 k);
s32 CarSnd_StopLoopA(u8 car);
s32 CarSnd_SetLoopAVolume(u8 car, f32 vol);
s32 CarSnd_StartLoopB(u8 i, s32 k);
s32 CarSnd_StopLoopB(u8 car);
s32 CarSnd_SetLoopBVolume(u8 car, f32 vol);
s32 CarSnd_PlayOneShot(u8 i, s32 k, f32 lvl);
s32 CarSnd_StopOneShot(u8 car);
s32 CarSnd_PlayLoopC(u8 i, s32 k);
s32 CarSnd_StopLoopC(u8 car);
s32 CarSnd_SetLoopCVolume(u8 car, f32 vol);
u8 SndSrc_Create(void);
s32 SndSrc_Destroy(u8 id);
s32 SndSrc_Play(u8 id, u32 sndType, s32 unused, u8 loop);
s32 SndSrc_Stop(u8 id);
s32 SndSrc_SetVolume(u8 id, f32 v);
s32 SndSrc_SetPosition(u8 id, Vec3f v);
s32 Voice_PlayRandom(s32 kind);

s32 Svc_StubTrue(void) {
    return 1;
}

/* Fills the service table at svcTimeGetMillis..svcRacePostUnload (font, file, timer and game callbacks);
 * Svc_Uninstall clears it again. */
s32 Svc_Install(void) {
    svcTrackLoad = &Track_Load;
    svcTrackUnload = &Track_Unload;
    svcWorldUpdate = &World_Update;
    svcWorldDraw = &World_Draw;
    svcWorldSetCollLevel = &World_SetCollLevel;
    svcTrackGetLinkCount = &Track_GetLinkCount;
    svcTrackGetLink = &Track_GetLink;
    svcTrackSetLinkTransform = &Track_SetLinkTransform;
    svcTrackSmashObject = &Track_SmashObject;
    svcTrackGetCameraCount = &Track_GetCameraCount;
    svcTrackGetCamera = &Track_GetCamera;
    svcTrackGetMarkerCount = &Track_GetMarkerCount;
    svcTrackGetMarker = &Track_GetMarker;
    svcModelLoadDefault = &Model_LoadDefault;
    svcModelUnload = &Model_Unload;
    svcModelGetColor = &Model_GetColor;
    svcCarInfoLoadEx = &CarInfo_LoadEx;
    svcModelWreck = &Model_Wreck;
    svcModelRepair = &Model_Repair;
    svcModelSetPartTransform = &Model_SetPartTransform;
    svcModelSetTransform = &Model_SetTransform;
    svcModelSetWheel = &Model_SetWheel;
    svcModelSetShadowPlane = &Model_SetShadowPlane;
    svcModelSetEngineShake = &Model_SetEngineShake;
    svcModelApplyFlags = &Model_ApplyFlags;
    svcModelFlashOn = &Model_FlashOn;
    svcModelFlashOff = &Model_FlashOff;
    svcModelSetVisible = &Model_SetVisible;
    svcModelSetAlpha = &Model_SetAlpha;
    svcFontLoad = &Font_Load;
    svcFontFree = &Font_Free;
    svcFontGetCharWidth = &Font_GetCharWidth;
    svcFontDrawChar = &Font_DrawCharSvc;
    svcDraw2DSetColor = &Draw2D_SetColor;
    svcScreenBeginFrame = &Screen_BeginFrame;
    svcScreenEndFrame = &Screen_EndFrame;
    svcScreenGetWidth = &Screen_GetWidth;
    svcScreenGetHeight = &Screen_GetHeight;
    svcScreenSetViewport = &Screen_SetViewport;
    svcCameraApply = &Camera_Apply;
    svcCameraSetPerspective = &Camera_SetPerspectiveRace;
    svcTimeGetMillis = &Time_GetMillis;
    svcRandRange = &Rand_Range;
    svcGamePauseBegin = &Game_PauseBegin;
    svcGamePauseEnd = &Game_PauseEnd;
    svcGamePauseUpdate = &Game_PauseUpdate;
    svcFxCarScrape = &Fx_CarScrape;
    svcTrackGetPathCount = &Track_GetPathCount;
    svcTrackGetPath = &Track_GetPath;
    svcTrackGetPathKey = &Track_GetPathKey;
    svcTrackSetPathTransform = &Track_SetPathTransform;
    svcTrackLoadDup = &Track_LoadDup;
    svcTrackGetEntity = &Track_GetEntity;
    svcTrackGetEntityCount = &Track_GetEntityCount;
    svcTrackSetEntityVisible = &Track_SetEntityVisible;
    svcRacePreLoad = &Svc_RacePreLoadNop;
    svcRacePostLoad = &Svc_RacePostLoadNop;
    svcRacePreUnload = &Svc_RacePreUnloadNop;
    svcRacePostUnload = &Race_PostUnload;
    svcFileGetSize = &File_GetSize;
    svcFileLoad = &File_Load;
    svcDraw2DBeginPrim = &Draw2D_BeginPrim;
    return 1;
}

s32 Svc_Uninstall(void) {
    svcTrackLoad = 0;
    svcTrackUnload = 0;
    svcWorldDraw = 0;
    svcTrackGetLinkCount = 0;
    svcTrackGetLink = 0;
    svcTrackSetLinkTransform = 0;
    svcTrackGetCameraCount = 0;
    svcTrackGetCamera = 0;
    svcTrackGetMarkerCount = 0;
    svcTrackGetMarker = 0;
    svcModelLoadDefault = 0;
    svcModelUnload = 0;
    svcCarInfoLoadEx = 0;
    svcModelSetTransform = 0;
    svcModelSetWheel = 0;
    svcModelSetShadowPlane = 0;
    svcModelSetEngineShake = 0;
    svcModelSetStealth = 0;
    sysScreenBeginFrame = 0;
    svcScreenEndFrame = 0;
    svcScreenGetWidth = 0;
    svcScreenGetHeight = 0;
    svcScreenSetViewport = 0;
    svcCameraApply = 0;
    svcCameraSetPerspective = 0;
    svcCameraUnused = 0;
    svcTimeGetMillis = 0;
    svcRandRange = 0;
    svcRacePreLoad = 0;
    svcRacePostLoad = 0;
    svcRacePreUnload = 0;
    svcRacePostUnload = 0;
    svcFxCarScrape = 0;
    svcGamePauseBegin = 0;
    svcGamePauseEnd = 0;
    svcGamePauseUpdate = 0;
    svcTrackGetPathCount = 0;
    svcTrackGetPath = 0;
    svcTrackGetPathKey = 0;
    svcTrackSetPathTransform = 0;
    svcDraw2DBeginPrim = 0;
    return 1;
}

s32 Svc_RacePreLoadNop(void) {
    return 1;
}

s32 Svc_RacePostLoadNop(void) {
    return 1;
}

s32 Svc_RacePreUnloadNop(void) {
    return 1;
}

s32 Race_PostUnload(void) {
    Video_LeaveRaceMode();
    return 1;
}

u8 Game_StartRace(RaceSetup *c) {
    s32 n = 0;
    s32 i;

    Video_EnterRaceMode();
    Particles_Init();
    for (i = 0; i < c->count; i++) {
        if (c->p[i].kind == 1) {
            n++;
        }
    }
    if (c->cheats & 8) {
        gWorld.flatTextures = 1;
    } else {
        gWorld.flatTextures = 0;
    }
    if (c->cheats & 1) {
        gWorld.translucentWorld = 1;
    } else {
        gWorld.translucentWorld = 0;
    }
    if (c->cheats & 0x20) {
        gWorld.bigWheels = 1;
    } else {
        gWorld.bigWheels = 0;
    }
    if (c->flags & 0x40) {
        gWorld.mirroredTrack = 1;
        Input_MirrorSteering();
    } else {
        gWorld.mirroredTrack = 0;
    }
    World_SetupLod(n, c->count);
    if (!(c->flags & 0x10)) {
        Screen_SetColorShift(0);
    } else {
        Screen_SetColorShift(1);
    }
    return Race_Init(c);
}

u8 Game_EndRace(s32 a) {
    u8 *p = &gWorld.mirroredTrack;
    u8 r;

    Input_RumbleStopAll();
    Music_Stop();
    if (*p != 0) {
        Input_MirrorSteering();
    }
    *p = 0;
    r = Race_Shutdown(a);
    Particles_FreeAll();
    Screen_SetColorShift(0);
    return r;
}

s32 Game_Update(void) {
    return Game_RunState() & 0xFF;
}

void Game_PauseBegin(void) {
    Input_RumbleStopAll();
    Audio_FadeOutAll();
    Pause_Init();
}

void Game_PauseEnd(s32 arg0) {
    Input_RumbleResume();
    Pause_End(arg0);
}

void Game_PauseUpdate(void) {
    Pause_Update();
}

s32 Font_DrawCharSvc(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    return Font_DrawChar(arg0 & 0xFF, arg1 & 0xFF, arg2 & 0xFFFF, arg3 & 0xFFFF, 0) & 0xFFFF;
}

void Audio_InitDriver(void) {
    AudioTask_Init(&gSndConfig);
}

s32 Audio_Init(void) {
    s32 i;

    Snd_AllocGlobal(0x4000);
    AudioTask_SetCallback(AudioTask_HandleEvent);
    gAudio.musicHandle = 0;
    gAudio.sfxVolume = 1.0f;
    gAudio.musicVolume = 1.0f;
    for (i = 6; i >= 0; i--) {
        gAudio.songTable[i] = 0;
    }
    gAudio.songTable[0] = 0x35;
    gAudio.songTable[1] = 0x31;
    gAudio.songTable[2] = 0x33;
    gAudio.songTable[3] = 0x32;
    gAudio.songTable[4] = 0x30;
    gAudio.songTable[5] = 0x2F;
    gAudio.songTable[6] = 0x2D;
    for (i = 60; i >= 0; i--) {
        gAudio.sfxTable[i] = 0;
    }
    gAudio.sfxTable[0] = 0;
    gAudio.sfxTable[1] = 0x22;
    gAudio.sfxTable[2] = 0x51;
    gAudio.sfxTable[3] = 0x53;
    gAudio.sfxTable[4] = 0x55;
    gAudio.sfxTable[5] = 0x37;
    gAudio.sfxTable[6] = 0x73;
    gAudio.sfxTable[7] = 0x74;
    gAudio.sfxTable[8] = 0x75;
    gAudio.sfxTable[9] = 0x76;
    gAudio.sfxTable[11] = 0x83;
    gAudio.sfxTable[10] = 0x1C;
    gAudio.sfxTable[12] = 0x3A;
    gAudio.sfxTable[13] = 0x49;
    gAudio.sfxTable[14] = 0x25;
    gAudio.sfxTable[16] = 0x29;
    gAudio.sfxTable[18] = 0x27;
    gAudio.sfxTable[19] = 0x28;
    gAudio.sfxTable[21] = 0x26;
    gAudio.sfxTable[23] = 0x2A;
    gAudio.sfxTable[24] = 0x57;
    gAudio.sfxTable[29] = 0x39;
    gAudio.sfxTable[31] = 0x42;
    gAudio.sfxTable[32] = 0x46;
    gAudio.sfxTable[33] = 0x45;
    gAudio.sfxTable[34] = 0x47;
    gAudio.sfxTable[46] = 0x60;
    gAudio.sfxTable[47] = 0x5F;
    gAudio.sfxTable[48] = 0x81;
    gAudio.sfxTable[49] = 0x82;
    gAudio.sfxTable[50] = 0x5D;
    gAudio.sfxTable[51] = 0x58;
    gAudio.sfxTable[52] = 0x5B;
    gAudio.sfxTable[53] = 0x5A;
    gAudio.sfxTable[54] = 0x84;
    gAudio.sfxTable[55] = 0x78;
    gAudio.sfxTable[35] = 0x17;
    gAudio.sfxTable[36] = 0x18;
    gAudio.sfxTable[37] = 0x19;
    gAudio.sfxTable[38] = 0x1A;
    gAudio.sfxTable[39] = 0x1B;
    gAudio.sfxTable[40] = 0x1D;
    gAudio.sfxTable[41] = 0x1E;
    gAudio.sfxTable[42] = 0x1F;
    gAudio.sfxTable[43] = 0x20;
    gAudio.sfxTable[44] = 0x80;
    gAudio.sfxTable[28] = 0x23;
    gAudio.sfxTable[45] = 0x23;
    gAudio.sfxTable[57] = 0x77;
    gAudio.sfxTable[58] = 0x79;
    gAudio.sfxTable[59] = 0x7A;
    gAudio.sfxTable[56] = 0x84;
    gAudio.sfxTable[60] = 0x7B;
    /* TODO(match-debt): empty loop acts as a GCC 2.7.2 scheduling barrier before trackSndTable/Audio_LoadWaveBank. */
    for (i = 0; i < 0; i++) {
    }

    {
        u32 ptrStart = (u32)rom_files_CCCSND_PTR_ROM_START;
        u32 ptrEnd = (u32)rom_files_CCCSND_PTR_ROM_END;

        gAudio.trackSndTable[0][0] = 0x4D;
        gAudio.trackSndTable[0][1] = 0x4A;
        gAudio.trackSndTable[0][2] = 0x50;
        gAudio.trackSndTable[0][3] = 0x4F;

        gAudio.trackSndTable[1][0] = 0x3F;
        gAudio.trackSndTable[1][1] = 0x4A;
        gAudio.trackSndTable[1][2] = 0x4B;

        gAudio.trackSndTable[2][0] = 0x3D;
        gAudio.trackSndTable[2][1] = 0x50;
        gAudio.trackSndTable[2][2] = 0x4B;

        gAudio.trackSndTable[3][0] = 0x3E;
        gAudio.trackSndTable[3][1] = 0x40;

        gAudio.trackSndTable[4][0] = 0x36;
        gAudio.trackSndTable[4][1] = 0x3E;
        gAudio.trackSndTable[4][2] = 0x3C;
        gAudio.trackSndTable[4][3] = 0x48;

        gAudio.trackSndTable[5][0] = 0x41;
        gAudio.trackSndTable[5][1] = 0x3E;
        gAudio.trackSndTable[5][2] = 0x48;
        gAudio.trackSndTable[5][3] = 0x36;

        gAudio.trackSndTable[7][0] = 0x7C;
        gAudio.trackSndTable[7][1] = 0x4A;
        gAudio.trackSndTable[7][2] = 0x4E;

        gAudio.trackSndTable[8][0] = 0x7D;

        Audio_LoadWaveBank(ptrStart, ptrEnd - ptrStart, (s32)rom_files_CCCSND_WBK_ROM_START);
    }
    Audio_LoadSfxBank((u32)rom_files_CCCSND_BFX_ROM_START,
                      (u32)(rom_files_CCCSND_BFX_ROM_END - rom_files_CCCSND_BFX_ROM_START));
    Snd_SetMasterVolume(SND_GROUP_SFX | SND_GROUP_SEQ, 0x5FFF);
    return 1;
}

/* Installs the sound driver entry points used by the rest of the game. */
s32 Audio_InstallApi(void) {
    audCarSndInit = (s32)CarSnd_Init;
    audCarSndShutdown = (s32)CarSnd_Shutdown;
    audSfxPlay = (s32)Sfx_Play;
    audMusicPlayTrack = (s32)Music_PlayTrack;
    audMusicStop = (s32)Music_Stop;
    audMusicGetTrack = (s32)Music_GetTrack;
    audCarSndUpdate = (s32)CarSnd_Update;
    audCarSndUpdateSplit = (s32)CarSnd_UpdateSplit;
    audListenerSetPosition = (s32)Listener_SetPosition;
    audListenerSetOrientation = (s32)Listener_SetOrientation;
    audListenerSetVelocity = (s32)Listener_SetVelocity;
    audCarSndSetPosition = (s32)CarSnd_SetPosition;
    audCarSndSetVelocity = (s32)CarSnd_SetVelocity;
    audSetReverb = (s32)Audio_SetReverb;
    audCarSndStartEngine = (s32)CarSnd_StartEngine;
    audCarSndStopEngine = (s32)CarSnd_StopEngine;
    audCarSndSetRpm = (s32)CarSnd_SetRpm;
    audCarSndSetThrottle = (s32)CarSnd_SetThrottle;
    audCarSndStartLoopA = (s32)CarSnd_StartLoopA;
    audCarSndStopLoopA = (s32)CarSnd_StopLoopA;
    audCarSndSetLoopAVolume = (s32)CarSnd_SetLoopAVolume;
    audCarSndStartLoopB = (s32)CarSnd_StartLoopB;
    audCarSndStopLoopB = (s32)CarSnd_StopLoopB;
    audCarSndSetLoopBVolume = (s32)CarSnd_SetLoopBVolume;
    audCarSndPlayOneShot = (s32)CarSnd_PlayOneShot;
    audCarSndStopOneShot = (s32)CarSnd_StopOneShot;
    audCarSndPlayOneShot2 = (s32)CarSnd_PlayOneShot;
    audCarSndStopOneShot2 = (s32)CarSnd_StopOneShot;
    audCarSndPlayLoopC = (s32)CarSnd_PlayLoopC;
    audCarSndStopLoopC = (s32)CarSnd_StopLoopC;
    audCarSndSetLoopCVolume = (s32)CarSnd_SetLoopCVolume;
    audSndSrcCreate = (s32)SndSrc_Create;
    audSndSrcDestroy = (s32)SndSrc_Destroy;
    audSndSrcPlay = (s32)SndSrc_Play;
    audSndSrcStop = (s32)SndSrc_Stop;
    audSndSrcSetVolume = (s32)SndSrc_SetVolume;
    audSndSrcSetPosition = (s32)SndSrc_SetPosition;
    audVoicePlayRandom = (s32)Voice_PlayRandom;
    return 1;
}

s32 Audio_UninstallApi(void) {
    s32 *p = &audCarSndUpdate;

    *p = 0;
    audCarSndUpdateSplit = 0;
    audSfxPlay = 0;
    audMusicPlayTrack = 0;
    audMusicGetTrack = 0;
    *p = 0;
    audListenerSetPosition = 0;
    audListenerSetOrientation = 0;
    audListenerSetVelocity = 0;
    audCarSndSetPosition = 0;
    audCarSndSetVelocity = 0;
    audSetReverb = 0;
    audCarSndStartEngine = 0;
    audCarSndStopEngine = 0;
    audCarSndSetRpm = 0;
    audCarSndSetThrottle = 0;
    audCarSndStartLoopA = 0;
    audCarSndStopLoopA = 0;
    audCarSndSetLoopAVolume = 0;
    audCarSndStartLoopB = 0;
    audCarSndStopLoopB = 0;
    audCarSndSetLoopBVolume = 0;
    audCarSndPlayOneShot = 0;
    audCarSndStopOneShot = 0;
    audCarSndPlayOneShot2 = 0;
    audCarSndStopOneShot2 = 0;
    audCarSndPlayLoopC = 0;
    audCarSndStopLoopC = 0;
    audCarSndSetLoopCVolume = 0;
    audSndSrcCreate = 0;
    audSndSrcPlay = 0;
    audSndSrcStop = 0;
    audCarSndSetLoopCVolume = 0;
    audSndSrcSetPosition = 0;
    audVoicePlayRandom = 0;
    return 1;
}

void CarSnd_Init(s32 unused, u8 count, RaceSetup *info) {
    s32 i;
    u32 type;

    for (i = 0; i < count; i++) {
        gAudio.car[i].engineActive = 0;
        type = Car_Get(i)->w540 & 0xFF000000;
        switch (type) {
        case 0x00000000:
            gAudio.car[i].engineSnd1 = 4;
            gAudio.car[i].engineSnd2 = 3;
            break;
        case 0x01000000:
            gAudio.car[i].engineSnd1 = 6;
            gAudio.car[i].engineSnd2 = 5;
            break;
        case 0x02000000:
            gAudio.car[i].engineSnd1 = 8;
            gAudio.car[i].engineSnd2 = 7;
            break;
        case 0x03000000:
            gAudio.car[i].engineSnd1 = 10;
            gAudio.car[i].engineSnd2 = 9;
            break;
        case 0x04000000:
            gAudio.car[i].engineSnd1 = 12;
            gAudio.car[i].engineSnd2 = 11;
            break;
        case 0x05000000:
            gAudio.car[i].engineSnd1 = 14;
            gAudio.car[i].engineSnd2 = 13;
            break;
        case 0x06000000:
            gAudio.car[i].engineSnd1 = 16;
            gAudio.car[i].engineSnd2 = 15;
            break;
        case 0x07000000:
            gAudio.car[i].engineSnd1 = 18;
            gAudio.car[i].engineSnd2 = 17;
            break;
        case 0x08000000:
            gAudio.car[i].engineSnd1 = 20;
            gAudio.car[i].engineSnd2 = 19;
            break;
        case 0x09000000:
            gAudio.car[i].engineSnd1 = 2;
            gAudio.car[i].engineSnd2 = 1;
            break;
        case 0x0A000000:
            gAudio.car[i].engineSnd1 = 21;
            gAudio.car[i].engineSnd2 = 22;
            break;
        default:
            gAudio.car[i].engineSnd1 = 10;
            gAudio.car[i].engineSnd2 = 9;
            break;
        }
    }
    gAudio.trackSndIndex = info->cup * 3 + (info->track - 1);
    gAudio.musicTrack = 0;
}

/* Stops the sound on handle h, if any, and clears it. */
#define SND_STOP_HANDLE(h)          \
    if (Snd_IsPlaying(h) != 0) {    \
        Snd_Stop(h, 0);             \
        h = 0;                      \
    }

/* Stops every car sound and frees the positional sound sources. */
s32 CarSnd_Shutdown(void) {
    SndSrcNode *n;
    SndSrcNode *dead;
    s32 i;

    n = gAudio.sndSrcList;
    for (i = 0; i < 6; i++) {
        SND_STOP_HANDLE(gAudio.car[i].h[0]);
        SND_STOP_HANDLE(gAudio.car[i].h[1]);
        SND_STOP_HANDLE(gAudio.car[i].h[2]);
        SND_STOP_HANDLE(gAudio.car[i].h[3]);
        SND_STOP_HANDLE(gAudio.car[i].h[4]);
        SND_STOP_HANDLE(gAudio.car[i].h[5]);
    }
    while (n != NULL) {
        dead = n;
        SND_STOP_HANDLE(n->handle);
        n = n->next;
        Memory_Free(dead);
        gAudio.sndSrcCount--;
    }
    gAudio.sndSrcList = NULL;
    return 1;
}

s32 Sfx_Play(u32 id, s32 mode, f32 vol, f32 pitch) {
    s32 snd;
    s32 v;
    s32 pri;
    s32 h;

    snd = gAudio.sfxTable[id];
    v = gAudio.sfxVolume * 128.0f * vol;
    if (snd == 0) {
        return 0;
    }
    if (mode == 0) {
        pri = 0x30;
    } else if (mode == 1) {
        pri = 0x60;
    } else {
        return 0;
    }
    if (pitch > 12.0) {
        pitch = 12.0f;
    }
    if (v == 0) {
        v = 1;
    }
    switch (id) {
        case 0x1:
            if (Snd_IsPlaying(gSfxHandle01) == 0) {
                h = Snd_Play(snd, v, 0x80, 0, pri);
                Snd_SetPitch(h, pitch);
                gSfxHandle01 = h;
            }
            return 1;
        case 0xD:
            if (Snd_IsPlaying(gSfxHandle0D) == 0) {
                h = Snd_Play(snd, v, 0x80, 0, pri);
                Snd_SetPitch(h, pitch);
                gSfxHandle0D = h;
            }
            return 1;
        case 0x36:
        case 0x38:
            gSfxHandle36 = Snd_Play(snd, v, 0x80, 1, pri);
            return 1;
        case 0x37:
            gSfxHandle37 = Snd_Play(snd, v, 0x80, 1, pri);
            return 1;
        default:
            Snd_SetPitch(Snd_Play(snd, v, 0x80, 0, pri), pitch);
            return 1;
    }
}

s32 Music_PlayTrack(u32 track) {
    register s32 song;
    register s32 vol;

    song = gAudio.songTable[track];
    vol = 128.0f * gAudio.musicVolume;
    if (Snd_IsPlaying(gAudio.musicHandle) != 0) {
        Snd_Stop(gAudio.musicHandle, 0);
        gAudio.musicHandle = 0;
    }
    gAudio.musicHandle = Snd_Play(song, vol, 0x80, 0, 0xFF);
    gAudio.musicTrack = track;
    return 1;
}

s32 Music_Stop(void) {
    if (Snd_IsPlaying(gAudio.musicHandle) != 0) {
        Snd_Stop(gAudio.musicHandle, 0);
        gAudio.musicHandle = 0;
    }
    return 1;
}

u8 Music_GetTrack(void) {
    return gAudio.musicTrack;
}

s32 Voice_PlayRandom(s32 kind) {
    s32 vol = gAudio.voiceVolume * 255.0f;
    s32 snd = 0;

    switch ((u32)kind) {
    case 0:
        snd = gVoiceCrashSfx[Rand_Range(gVoiceCrashCount)];
        break;
    case 1:
        snd = gVoiceTrickASfx[Rand_Range(gVoiceTrickACount)];
        break;
    case 2:
        snd = gVoiceTrickBSfx[Rand_Range(gVoiceTrickBCount)];
        break;
    }
    if (snd != 0) {
        return Snd_Play(snd, vol, 0x80, 0, 0x70);
    }
}

s32 CarSnd_Update(void) {
    s32 p0;
    s32 p1;
    s32 p2;
    s32 p3;
    s32 p4;
    s32 p5;
    s32 i;
    s32 v;
    s32 pan;
    f32 vol;
    f32 x;
    f32 doppler;
    s32 type;
    f32 pitch;
    SndSrcNode *n = gAudio.sndSrcList;
    Vec3f zeroVel = { 0.0f, 0.0f, 0.0f };

    i = 0;
    if (Vec3_DistSq(&gAudio.car[0].pos, &gAudio.listenerPos) < 5760000.0) {
        p1 = Snd_IsPlaying(gAudio.car[0].h[1]);
        p0 = Snd_IsPlaying(gAudio.car[0].h[0]);
        p2 = Snd_IsPlaying(gAudio.car[0].h[2]);
        p3 = Snd_IsPlaying(gAudio.car[0].h[3]);
        p4 = Snd_IsPlaying(gAudio.car[0].h[4]);
        p5 = Snd_IsPlaying(gAudio.car[0].h[5]);
        if (p0 || p2 || p3 || p4 || p5 || p1) {
            vol = Snd3D_GetVolume(&gAudio.car[i].pos) * gAudio.sfxVolume;
            pan = Snd3D_GetPan(&gAudio.car[i].pos);
            doppler = Snd3D_GetDoppler(&gAudio.car[i].pos, &gAudio.car[i].vel);
            x = gAudio.car[i].throttle;
            if (doppler > 12.0) {
                doppler = 12.0f;
            }
            if (p1) {
                type = gAudio.car[i].engineSnd2;
                pitch = (type == 13) ? 0.0f : (gAudio.car[i].rpm - 1000.0f) * 0.0021818182f + -17.0f;
                pitch = pitch + doppler;
                if (pitch > 12.0) {
                    pitch = 12.0f;
                }
                v = vol * 128.0f * (1.0 - x);
                if (v == 0) {
                    v = 1;
                }
                Snd_SetVolume(gAudio.car[i].h[1], v);
                Snd_SetPan(gAudio.car[i].h[1], pan);
                Snd_SetPitch(gAudio.car[i].h[1], pitch);
            }
            if (p0) {
                type = gAudio.car[i].engineSnd1;
                pitch = (type != 14) ? (gAudio.car[i].rpm - 1000.0f) * 0.0021818182f + -17.0f : 0.0f;
                pitch = pitch + doppler;
                if (pitch > 12.0) {
                    pitch = 12.0f;
                }
                v = vol * 128.0f * x;
                if (v == 0) {
                    v = 1;
                }
                Snd_SetVolume(gAudio.car[i].h[0], v);
                Snd_SetPan(gAudio.car[i].h[0], pan);
                Snd_SetPitch(gAudio.car[i].h[0], pitch);
            }
            if (p2) {
                v = gAudio.car[i].loopAVol * 128.0f * vol;
                if (v == 0) {
                    v = 1;
                }
                Snd_SetVolume(gAudio.car[i].h[2], v);
                Snd_SetPan(gAudio.car[i].h[2], pan);
                Snd_SetPitch(gAudio.car[i].h[2], doppler);
            }
            if (p3) {
                v = gAudio.car[i].loopBVol * 128.0f * vol;
                if (v == 0) {
                    v = 1;
                }
                Snd_SetVolume(gAudio.car[i].h[3], v);
                Snd_SetPan(gAudio.car[i].h[3], pan);
                Snd_SetPitch(gAudio.car[i].h[3], doppler);
            }
            if (p4) {
                v = vol * 128.0f;
                if (v == 0) {
                    v = 1;
                }
                Snd_SetVolume(gAudio.car[i].h[4], v);
                Snd_SetPan(gAudio.car[i].h[4], pan);
                Snd_SetPitch(gAudio.car[i].h[4], doppler);
            }
            if (p5) {
                v = gAudio.car[i].loopCVol * 128.0f * vol;
                if (v == 0) {
                    v = 1;
                }
                Snd_SetVolume(gAudio.car[i].h[5], v);
                Snd_SetPan(gAudio.car[i].h[5], pan);
                Snd_SetPitch(gAudio.car[i].h[5], doppler);
            }
        }
    } else {
        if (gAudio.car[0].h[1] != 0) {
            Snd_SetVolume(gAudio.car[0].h[1], 1);
        }
        if (gAudio.car[0].h[0] != 0) {
            Snd_SetVolume(gAudio.car[0].h[0], 1);
        }
        if (gAudio.car[0].h[2] != 0) {
            Snd_SetVolume(gAudio.car[0].h[2], 1);
        }
        if (gAudio.car[0].h[3] != 0) {
            Snd_SetVolume(gAudio.car[0].h[3], 1);
        }
        if (gAudio.car[0].h[4] != 0) {
            Snd_SetVolume(gAudio.car[0].h[4], 1);
        }
        if (gAudio.car[0].h[5] != 0) {
            Snd_SetVolume(gAudio.car[0].h[5], 1);
        }
    }

    for (i = 1; i < 6; i++) {
        if (Vec3_DistSq(&gAudio.car[i].pos, &gAudio.listenerPos) < 5760000.0) {
            p1 = Snd_IsPlaying(gAudio.car[i].h[1]);
            p0 = Snd_IsPlaying(gAudio.car[i].h[0]);
            p3 = Snd_IsPlaying(gAudio.car[i].h[3]);
            p4 = Snd_IsPlaying(gAudio.car[i].h[4]);
            if (p0 || p3 || p4 || p1 || gAudio.car[i].engineActive) {
                vol = Snd3D_GetVolume(&gAudio.car[i].pos) * gAudio.sfxVolume;
                pan = Snd3D_GetPan(&gAudio.car[i].pos);
                doppler = Snd3D_GetDoppler(&gAudio.car[i].pos, &gAudio.car[i].vel);
                x = gAudio.car[i].throttle;
                if (doppler > 12.0) {
                    doppler = 12.0f;
                }
                if (p1) {
                    pitch = (gAudio.car[i].engineSnd2 != 13) ? (gAudio.car[i].rpm - 1000.0f) * 0.0021818182f + -17.0f : 0.0f;
                    pitch = pitch + doppler;
                    if (pitch > 12.0) {
                        pitch = 12.0f;
                    }
                    v = vol * 128.0f * (1.0 - x);
                    if (v == 0) {
                        v = 1;
                    }
                    Snd_SetVolume(gAudio.car[i].h[1], v);
                    Snd_SetPan(gAudio.car[i].h[1], pan);
                    Snd_SetPitch(gAudio.car[i].h[1], pitch);
                }
                if (p0) {
                    pitch = (gAudio.car[i].engineSnd1 != 14) ? (gAudio.car[i].rpm - 1000.0f) * 0.0021818182f + -17.0f : 0.0f;
                    pitch = pitch + doppler;
                    if (pitch > 12.0) {
                        pitch = 12.0f;
                    }
                    v = vol * 128.0f * x;
                    if (v == 0) {
                        v = 1;
                    }
                    Snd_SetVolume(gAudio.car[i].h[0], v);
                    Snd_SetPan(gAudio.car[i].h[0], pan);
                    Snd_SetPitch(gAudio.car[i].h[0], pitch);
                }
                if (gAudio.car[i].engineActive && !p1 && !p0) {
                    gAudio.car[i].h[1] = Snd_Play(gAudio.car[i].engineSnd2, 1, 0x80, 0, 0x80);
                    gAudio.car[i].h[0] = Snd_Play(gAudio.car[i].engineSnd1, 1, 0x80, 0, 0x80);
                }
                if (p3) {
                    v = gAudio.car[i].loopBVol * 128.0f * vol;
                    if (v == 0) {
                        v = 1;
                    }
                    Snd_SetVolume(gAudio.car[i].h[3], v);
                    Snd_SetPan(gAudio.car[i].h[3], pan);
                    Snd_SetPitch(gAudio.car[i].h[3], doppler);
                }
                if (p4) {
                    v = vol * 128.0f;
                    if (v == 0) {
                        v = 1;
                    }
                    Snd_SetVolume(gAudio.car[i].h[4], v);
                    Snd_SetPan(gAudio.car[i].h[4], pan);
                    Snd_SetPitch(gAudio.car[i].h[4], doppler);
                }
            }
        } else {
            if (gAudio.car[i].h[1] != 0) {
                Snd_Stop(gAudio.car[i].h[1], 1);
                gAudio.car[i].h[1] = 0;
            }
            if (gAudio.car[i].h[0] != 0) {
                Snd_Stop(gAudio.car[i].h[0], 1);
                gAudio.car[i].h[0] = 0;
            }
            if (gAudio.car[i].h[3] != 0) {
                Snd_SetVolume(gAudio.car[i].h[3], 1);
            }
            if (gAudio.car[i].h[4] != 0) {
                Snd_SetVolume(gAudio.car[i].h[4], 1);
            }
        }
    }

    if (n != NULL) {
        do {
            if (Vec3_DistSq(&n->pos, &gAudio.listenerPos) < 5760000.0) {
                if (n->active) {
                    vol = Snd3D_GetVolume(&n->pos) * gAudio.sfxVolume;
                    pan = Snd3D_GetPan(&n->pos);
                    doppler = Snd3D_GetDoppler(&n->pos, &zeroVel);
                    if (doppler > 12.0) {
                        doppler = 12.0f;
                    }
                    v = n->vol * 128.0f * vol;
                    if (v != 0) {
                        if (Snd_IsPlaying(n->handle)) {
                            Snd_SetVolume(n->handle, v);
                            Snd_SetPan(n->handle, pan);
                            Snd_SetPitch(n->handle, doppler);
                        } else if (n->loop) {
                            n->handle = Snd_Play(n->sfx, 1, pan, 0, 0x50);
                            Snd_SetPitch(n->handle, doppler);
                        } else {
                            n->active = 0;
                        }
                    } else {
                        if (n->handle != 0) {
                            Snd_Stop(n->handle, 1);
                            n->handle = 0;
                        }
                    }
                }
            } else if (n->active) {
                if (n->handle != 0) {
                    Snd_Stop(n->handle, 1);
                    n->handle = 0;
                }
            }
            n = n->next;
        } while (n != NULL);
    }
    return 1;
}

s32 CarSnd_UpdateSplit(void) {
    s32 p0;
    s32 p1;
    s32 p2;
    s32 p3;
    s32 p4;
    s32 p5;
    s32 i;
    s32 v;
    s32 pan;
    f32 vol;
    f32 x;
    f32 zero;
    f32 pitch;
    SndSrcNode *n;

    n = gAudio.sndSrcList;
    i = 0;
    p1 = Snd_IsPlaying(gAudio.car[i].h[1]);
    p0 = Snd_IsPlaying(gAudio.car[i].h[0]);
    p2 = Snd_IsPlaying(gAudio.car[i].h[2]);
    p3 = Snd_IsPlaying(gAudio.car[i].h[3]);
    p4 = Snd_IsPlaying(gAudio.car[i].h[4]);
    p5 = Snd_IsPlaying(gAudio.car[i].h[5]);
    if (p0 || p2 || p3 || p4 || p5 || p1) {
        vol = gAudio.sfxVolume;
        x = gAudio.car[i].throttle;
        zero = 0.0f;
        pan = 0x80;
        if (p1) {
            pitch = (gAudio.car[i].engineSnd2 != 13) ? (gAudio.car[i].rpm - 1000.0f) * 0.0021818182f + -17.0f : 0.0f;
            pitch = pitch + zero;
            if (pitch > 12.0) {
                pitch = 12.0f;
            }
            v = vol * 128.0f * (1.0 - x);
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[1], v);
            Snd_SetPan(gAudio.car[i].h[1], pan);
            Snd_SetPitch(gAudio.car[i].h[1], pitch);
        }
        if (p0) {
            pitch = (gAudio.car[i].rpm - 1000.0f) * 0.0021818182f + -17.0f;
            pitch = pitch + zero;
            if (pitch > 12.0) {
                pitch = 12.0f;
            }
            v = vol * 128.0f * x;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[0], v);
            Snd_SetPan(gAudio.car[i].h[0], pan);
            Snd_SetPitch(gAudio.car[i].h[0], pitch);
        }
        if (p2) {
            v = gAudio.car[i].loopAVol * 128.0f * vol;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[2], v);
            Snd_SetPan(gAudio.car[i].h[2], pan);
            Snd_SetPitch(gAudio.car[i].h[2], zero);
        }
        if (p3) {
            v = gAudio.car[i].loopBVol * 128.0f * vol;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[3], v);
            Snd_SetPan(gAudio.car[i].h[3], pan);
            Snd_SetPitch(gAudio.car[i].h[3], zero);
        }
        if (p4) {
            v = vol * 128.0f;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[4], v);
            Snd_SetPan(gAudio.car[i].h[4], pan);
            Snd_SetPitch(gAudio.car[i].h[4], zero);
        }
        if (p5) {
            v = gAudio.car[i].loopCVol * 128.0f * vol;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[5], v);
            Snd_SetPan(gAudio.car[i].h[5], pan);
            Snd_SetPitch(gAudio.car[i].h[5], zero);
        }
    }
    i++;
    p1 = Snd_IsPlaying(gAudio.car[i].h[1]);
    p0 = Snd_IsPlaying(gAudio.car[i].h[0]);
    p2 = Snd_IsPlaying(gAudio.car[i].h[2]);
    p3 = Snd_IsPlaying(gAudio.car[i].h[3]);
    p4 = Snd_IsPlaying(gAudio.car[i].h[4]);
    p5 = Snd_IsPlaying(gAudio.car[i].h[5]);
    if (p0 || p2 || p3 || p4 || p5 || p1) {
        vol = gAudio.sfxVolume;
        x = gAudio.car[i].throttle;
        zero = 0.0f;
        pan = 0x80;
        if (p1) {
            pitch = (gAudio.car[i].engineSnd2 != 13) ? (gAudio.car[i].rpm - 1000.0f) * 0.0021818182f + -17.0f : 0.0f;
            pitch = pitch + zero;
            if (pitch > 12.0) {
                pitch = 12.0f;
            }
            v = vol * 128.0f * (1.0 - x);
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[1], v);
            Snd_SetPan(gAudio.car[i].h[1], pan);
            Snd_SetPitch(gAudio.car[i].h[1], pitch);
        }
        if (p0) {
            if (gAudio.car[i].engineSnd1 != 14) {
                pitch = (gAudio.car[i].rpm - 1000.0f) * 0.0021818182f + -17.0f;
            } else {
                pitch = 0.0f;
            }
            pitch = pitch + zero;
            if (pitch > 12.0) {
                pitch = 12.0f;
            }
            v = vol * 128.0f;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[0], v);
            Snd_SetPan(gAudio.car[i].h[0], pan);
            Snd_SetPitch(gAudio.car[i].h[0], pitch);
        }
        if (p2) {
            v = gAudio.car[i].loopAVol * 128.0f * vol;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[2], v);
            Snd_SetPan(gAudio.car[i].h[2], pan);
            Snd_SetPitch(gAudio.car[i].h[2], zero);
        }
        if (p3) {
            v = gAudio.car[i].loopBVol * 128.0f * vol;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[3], v);
            Snd_SetPan(gAudio.car[i].h[3], pan);
            Snd_SetPitch(gAudio.car[i].h[3], zero);
        }
        if (p4) {
            v = vol * 128.0f;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[4], v);
            Snd_SetPan(gAudio.car[i].h[4], pan);
            Snd_SetPitch(gAudio.car[i].h[4], zero);
        }
        if (p5) {
            v = gAudio.car[i].loopCVol * 128.0f * vol;
            if (v == 0) {
                v = 1;
            }
            Snd_SetVolume(gAudio.car[i].h[5], v);
            Snd_SetPan(gAudio.car[i].h[5], pan);
            Snd_SetPitch(gAudio.car[i].h[5], zero);
        }
    }
    while (n != NULL) {
        if (n->handle != 0) {
            Snd_Stop(n->handle, 1);
            n->handle = 0;
        }
        n = n->next;
    }
    return 1;
}

s32 Listener_SetPosition(Vec3f v) {
    gAudio.listenerPos = v;
    return 1;
}

s32 Listener_SetOrientation(Vec3f fwd, Vec3f up) {
    gAudio.listenerFwd = fwd;
    gAudio.listenerUp = up;
    return 1;
}

s32 Listener_SetVelocity(Vec3f v) {
    gAudio.listenerVel = v;
    return 1;
}

s32 CarSnd_SetPosition(u8 i, Vec3f v) {
    gAudio.car[i].pos = v;
    return 1;
}

s32 CarSnd_SetVelocity(u8 i, Vec3f v) {
    gAudio.car[i].vel = v;
    return 1;
}

s32 Audio_SetReverb(s32 unused, f32 v) {
    u8 f = gReverbOn;
    s16 ok = 1;

    if ((v == 1.0) != f) {
        Snd_SelectFx(v == 1.0f ? 5 : 2);
        if ((u8)ok) {
            gReverbOn = gReverbOn == 0;
        }
    }
    return ok;
}

/* Starts car i's engine: both engine loops at the volume split given by throttle, panned and
 * Doppler-shifted from the car's position; returns 0 if a sound is missing or already playing. */
s32 CarSnd_StartEngine(s32 i) {
    s32 snd1;
    s32 snd2;
    s32 pri;
    f32 mix;
    f32 vol;
    s32 pan;
    f32 pitch;
    f32 rpm;
    f32 v;
    s32 vol1;
    s32 vol2;

    snd1 = gAudio.car[(u8)i].engineSnd1;
    snd2 = gAudio.car[(u8)i].engineSnd2;
    if (snd1 == 0 || snd2 == 0) {
        return 0;
    }
    gAudio.car[(u8)i].engineActive = 1;
    pri = ((u8)i < 2 ? 0xF0 : 0) | 0x80;
    mix = gAudio.car[(u8)i].throttle;
    vol = Snd3D_GetVolume(&gAudio.car[(u8)i].pos) * gAudio.sfxVolume;
    pan = Snd3D_GetPan(&gAudio.car[(u8)i].pos);
    pitch = Snd3D_GetDoppler(&gAudio.car[(u8)i].pos, &gAudio.car[(u8)i].vel);
    if (snd1 != 14) {
        rpm = (gAudio.car[(u8)i].rpm - 1000.0f) * 0.0021818182f + -17.0f;
    } else {
        rpm = 0.0f;
    }
    v = vol * 128.0f;
    pitch += rpm;
    vol1 = v * mix;
    if (vol1 == 0) {
        vol1 = 1;
    }
    vol2 = v * (1.0 - mix);
    if (vol2 == 0) {
        vol2 = 1;
    }
    if (Snd_IsPlaying(gAudio.car[(u8)i].h[0]) == 0) {
        if (pitch > 12.0) {
            pitch = 12.0f;
        }
        gAudio.car[(u8)i].h[0] = Snd_Play(snd1, vol1, pan, 0, pri);
        Snd_SetPitch(gAudio.car[(u8)i].h[0], pitch);
    } else {
        return 0;
    }
    if (Snd_IsPlaying(gAudio.car[(u8)i].h[1]) == 0) {
        if (pitch > 12.0) {
            pitch = 12.0f;
        }
        gAudio.car[(u8)i].h[1] = Snd_Play(snd2, vol2, pan, 0, pri);
        Snd_SetPitch(gAudio.car[(u8)i].h[1], pitch);
    } else {
        return 0;
    }
    return 1;
}

s32 CarSnd_StopEngine(u8 i) {
    gAudio.car[i].engineActive = 0;
    if (Snd_IsPlaying(gAudio.car[i].h[0]) != 0) {
        Snd_Stop(gAudio.car[i].h[0], 0);
        gAudio.car[i].h[0] = 0;
    }
    if (Snd_IsPlaying(gAudio.car[i].h[1]) != 0) {
        Snd_Stop(gAudio.car[i].h[1], 0);
        gAudio.car[i].h[1] = 0;
    }
    return 1;
}

s32 CarSnd_SetRpm(u8 car, f32 rpm) {
    gAudio.car[car].rpm = rpm;
    return 1;
}

s32 CarSnd_SetThrottle(u8 car, f32 v) {
    if (gCarSndPrevThrottle[car] < v || v == 1.0) {
        gAudio.car[car].throttle = 1.0f;
    } else {
        gAudio.car[car].throttle = 0.0f;
    }
    gCarSndPrevThrottle[car] = v;
    return 1;
}

s32 CarSnd_StartLoopA(u8 i, s32 k) {
    s32 snd = gAudio.sfxTable[k];
    f32 vol;
    s32 pan;
    f32 pitch;
    s32 busy;
    s32 v;

    if (snd == 0 || i >= 2) {
        return 0;
    }
    gAudio.car[i].loopASnd = snd;
    vol = Snd3D_GetVolume(&gAudio.car[i].pos) * gAudio.sfxVolume;
    pan = Snd3D_GetPan(&gAudio.car[i].pos);
    pitch = Snd3D_GetDoppler(&gAudio.car[i].pos, &gAudio.car[i].vel);
    busy = Snd_IsPlaying(gAudio.car[i].h[2]);
    v = gAudio.car[i].loopAVol * 128.0f * vol;
    if (v == 0) {
        v = 1;
    }
    if (busy == 0) {
        gAudio.car[i].h[2] = Snd_Play(snd, v, pan, 0, 0x40);
        Snd_SetPitch(gAudio.car[i].h[2], pitch);
        return 1;
    }
    return 0;
}

s32 CarSnd_StopLoopA(u8 car) {
    if (Snd_IsPlaying(gAudio.car[car].h[2]) != 0) {
        Snd_Stop(gAudio.car[car].h[2], 0);
        gAudio.car[car].h[2] = 0;
    }
    return 1;
}

s32 CarSnd_SetLoopAVolume(u8 car, f32 vol) {
    gAudio.car[car].loopAVol = vol;
    return 1;
}

s32 CarSnd_StartLoopB(u8 i, s32 k) {
    s32 snd = gAudio.sfxTable[k];
    f32 vol;
    s32 pan;
    f32 pitch;
    s32 busy;
    s32 v;

    if (snd == 0 || i >= 2) {
        return 0;
    }
    gAudio.car[i].loopBSnd = snd;
    vol = Snd3D_GetVolume(&gAudio.car[i].pos) * gAudio.sfxVolume;
    pan = Snd3D_GetPan(&gAudio.car[i].pos);
    pitch = Snd3D_GetDoppler(&gAudio.car[i].pos, &gAudio.car[i].vel);
    busy = Snd_IsPlaying(gAudio.car[i].h[3]);
    v = gAudio.car[i].loopBVol * 128.0f * vol;
    if (v == 0) {
        v = 1;
    }
    if (busy == 0) {
        gAudio.car[i].h[3] = Snd_Play(snd, v, pan, 0, 0x40);
        Snd_SetPitch(gAudio.car[i].h[3], pitch);
        return 1;
    }
    return 0;
}

s32 CarSnd_StopLoopB(u8 car) {
    if (Snd_IsPlaying(gAudio.car[car].h[3]) != 0) {
        Snd_Stop(gAudio.car[car].h[3], 0);
        gAudio.car[car].h[3] = 0;
    }
    return 1;
}

s32 CarSnd_SetLoopBVolume(u8 car, f32 vol) {
    gAudio.car[car].loopBVol = vol;
    return 1;
}

s32 CarSnd_PlayOneShot(u8 i, s32 k, f32 lvl) {
    s32 snd = gAudio.sfxTable[k];
    f32 vol;
    s32 pan;
    f32 pitch;
    s32 busy;
    s32 v;

    if (snd == 0) {
        return 0;
    }
    vol = Snd3D_GetVolume(&gAudio.car[i].pos) * gAudio.sfxVolume;
    pan = Snd3D_GetPan(&gAudio.car[i].pos);
    pitch = Snd3D_GetDoppler(&gAudio.car[i].pos, &gAudio.car[i].vel);
    busy = Snd_IsPlaying(gAudio.car[i].h[4]);
    v = lvl * 128.0f * vol;
    if (v == 0) {
        v = 1;
    }
    if (busy == 0) {
        gAudio.car[i].h[4] = Snd_Play(snd, v, pan, 0, 0x40);
        Snd_SetPitch(gAudio.car[i].h[4], pitch);
        return 1;
    }
    return 0;
}

s32 CarSnd_StopOneShot(u8 car) {
    if (Snd_IsPlaying(gAudio.car[car].h[4]) != 0) {
        Snd_Stop(gAudio.car[car].h[4], 0);
        gAudio.car[car].h[4] = 0;
    }
    return 1;
}

s32 CarSnd_PlayLoopC(u8 i, s32 k) {
    s32 snd = gAudio.sfxTable[k];
    f32 vol;
    s32 pan;
    f32 pitch;
    s32 busy;
    s32 v;

    if (snd == 0) {
        return 0;
    }
    vol = Snd3D_GetVolume(&gAudio.car[i].pos) * gAudio.sfxVolume;
    pan = Snd3D_GetPan(&gAudio.car[i].pos);
    pitch = Snd3D_GetDoppler(&gAudio.car[i].pos, &gAudio.car[i].vel);
    busy = Snd_IsPlaying(gAudio.car[i].h[5]);
    v = gAudio.car[i].loopCVol * 128.0f * vol;
    if (v == 0) {
        v = 1;
    }
    if (busy == 0) {
        gAudio.car[i].h[5] = Snd_Play(snd, v, pan, 0, 0x40);
        Snd_SetPitch(gAudio.car[i].h[5], pitch);
        return 1;
    }
    return 0;
}

s32 CarSnd_StopLoopC(u8 car) {
    if (Snd_IsPlaying(gAudio.car[car].h[5]) != 0) {
        Snd_Stop(gAudio.car[car].h[5], 0);
        gAudio.car[car].h[5] = 0;
    }
    return 1;
}

s32 CarSnd_SetLoopCVolume(u8 car, f32 vol) {
    gAudio.car[car].loopCVol = vol;
    return 1;
}

u8 SndSrc_Create(void) {
    Vec3f v = { 0.0f, 0.0f, 0.0f };
    SndSrcNode *n = (SndSrcNode *)Memory_Alloc(sizeof(SndSrcNode));
    SndSrcNode *p;

    n->pos.x = v.x;
    n->pos.y = v.y;
    n->pos.z = v.z;
    n->vol = 1.0f;
    n->handle = 0;
    n->next = NULL;
    n->active = 0;
    n->sfx = 0;
    if (gAudio.sndSrcList == NULL) {
        gAudio.sndSrcList = n;
        n->id = 1;
    } else {
        p = gAudio.sndSrcList;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = n;
        n->id = p->id + 1;
    }
    gAudio.sndSrcCount++;
    return n->id;
}

s32 SndSrc_SetPosition(u8 id, Vec3f v) {
    SndSrcNode *p = gAudio.sndSrcList;

    while (p != NULL) {
        if (p->id == id) {
            p->pos.x = v.x;
            p->pos.y = v.y;
            p->pos.z = v.z;
            return 1;
        }
        p = p->next;
    }
    return 0;
}

s32 SndSrc_Destroy(u8 id) {
    SndSrcNode *p = gAudio.sndSrcList;
    SndSrcNode *dead;

    if (p == NULL) {
        return 0;
    }
    if (gAudio.sndSrcCount == 1) {
        if (p->id == id) {
            gAudio.sndSrcList = NULL;
            dead = p;
        } else {
            return 0;
        }
    } else {
        while (p->next->id != id) {
            p = p->next;
            if (p->next == NULL) {
                return 0;
            }
        }
        dead = p->next;
        p->next = dead->next;
    }
    Memory_Free(dead);
    gAudio.sndSrcCount--;
    return 1;
}

s32 SndSrc_Play(u8 id, u32 sndType, s32 unused, u8 loop) {
    SndSrcNode *s = gAudio.sndSrcList;
    Vec3f zero = { 0.0f, 0.0f, 0.0f };
    s32 sfx;
    f32 vol;
    s32 pan;
    f32 doppler;
    s32 busy;

    if (sndType < 10) {
        sfx = gAudio.trackSndTable[gAudio.trackSndIndex][sndType];
    } else {
        switch (sndType) {
            case 10:
                sfx = 0x21;
                break;
            case 11:
                sfx = 0x38;
                break;
            case 12:
                sfx = 0x37;
                break;
            case 14:
                sfx = 0x7E;
                break;
            case 15:
                sfx = 0x52;
                break;
            case 13:
            case 16:
                sfx = 0x7F;
                break;
            default:
                sfx = 0;
                break;
        }
    }

    if (sfx == 0) {
        return 0;
    }
    while (s != NULL && s->id != id) {
        s = s->next;
    }
    if (s != NULL) {
        s->active = 1;
        s->loop = loop;
        s->sfx = sfx;
        vol = Snd3D_GetVolume(&s->pos) * gAudio.sfxVolume;
        pan = Snd3D_GetPan(&s->pos);
        doppler = Snd3D_GetDoppler(&s->pos, &zero);
        busy = Snd_IsPlaying(s->handle);
        {
            s32 v = s->vol * 128.0f * vol;
            if (v == 0) {
                v = 1;
            }
        }
        if (busy != 0) {
            return 0;
        }
    } else {
        return 0;
    }
    s->handle = Snd_Play(sfx, 1, pan, 0, 0x50);
    Snd_SetPitch(s->handle, doppler);
    return 1;
}

s32 SndSrc_Stop(u8 id) {
    SndSrcNode *p = gAudio.sndSrcList;

    while (p != NULL) {
        if (p->id == id) {
            break;
        }
        p = p->next;
    }
    if (p == NULL) {
        return 0;
    }
    p->active = 0;
    if (Snd_IsPlaying(p->handle) != 0) {
        Snd_Stop(p->handle, 0);
        p->handle = 0;
    }
    return 1;
}

s32 SndSrc_SetVolume(u8 id, f32 v) {
    SndSrcNode *p = gAudio.sndSrcList;

    while (p != NULL) {
        if (p->id == id) {
            break;
        }
        p = p->next;
    }
    if (p == NULL) {
        return 0;
    }
    p->vol = v;
    return 1;
}

void Audio_SetMusicVolume(u8 v) {
    f32 *p = &gAudio.musicVolume;

    *p = v / 255.0;
    if (Snd_IsPlaying(gAudio.musicHandle) != 0) {
        Snd_SetVolume(gAudio.musicHandle, *p * 128.0f);
    }
}

u8 Audio_GetMusicVolume(void) {
    return gAudio.musicVolume * 255.0f;
}

void Audio_SetSfxVolume(u8 v) {
    gAudio.sfxVolume = v / 255.0;
}

u8 Audio_GetSfxVolume(void) {
    return gAudio.sfxVolume * 255.0f;
}

void Audio_SetVoiceVolume(u8 v) {
    gAudio.voiceVolume = v / 255.0;
}

u8 Audio_GetVoiceVolume(void) {
    return gAudio.voiceVolume * 255.0f;
}

void Audio_SetAmbientVolume(u8 vol) {
    Snd_SetMasterVolume(SND_GROUP_SFX, (f32)(vol / 255.0) * 32767.0f);
    if (vol == 0) {
        if (gSfxHandle37 != 0 && Snd_IsPlaying(gSfxHandle37) != 0) {
            Snd_Stop(gSfxHandle37, 0);
            gSfxHandle37 = 0;
        }
        if (gSfxHandle36 != 0 && Snd_IsPlaying(gSfxHandle36) != 0) {
            Snd_Stop(gSfxHandle36, 0);
            gSfxHandle36 = 0;
        }
    }
}

s32 Audio_FadeOutAll(void) {
    Snd_FadeOutAll(SND_GROUP_SFX, 1);
    return 1;
}

s32 Audio_StubTrue(void) {
    return 1;
}

f32 Snd3D_GetVolume(Vec3f *pos) {
    f32 d = Vec3_DistSq(pos, &gAudio.listenerPos);

    d = sqrtf(d);
    if (d >= 2400.0) {
        return 0.0f;
    }
    return (2400.0 - d) / 2400.0;
}

/* Doppler pitch offset (clamped to +-7) for a source at pos moving at vel. */
f32 Snd3D_GetDoppler(Vec3f *pos, Vec3f *vel) {
    f32 a;
    f32 b;
    f32 ratio;

    a = Snd3D_ApproachDistance(pos, &gAudio.listenerVel, &gAudio.listenerPos);
    b = Snd3D_ApproachDistance(&gAudio.listenerPos, vel, pos);
    if (b == 1.0f) {
        return 0.0f;
    }
    ratio = (a / 13500.0 + 1.0) / (1.0 - b / 13500.0);
    if (ratio < 1.0f) {
        ratio = 1.0f / ratio;
        if (ratio <= 2.0f) {
            return -(ratio - 1.0f) * 7.0f;
        }
        return -7.0f;
    }
    if (ratio > 1.0f) {
        if (ratio <= 2.0f) {
            return (ratio - 1.0f) * 7.0f;
        }
        return 7.0f;
    }
    return 0.0f;
}

s32 Snd3D_GetPan(Vec3f *pos) {
    Vec3f *lpos = &gAudio.listenerPos;
    struct {
        f32 m[3][3];
        Vec3f d;
        Vec3f v;
    } s;
    f32 x;

    s.d.x = pos->x - lpos->x;
    s.d.y = pos->y - lpos->y;
    s.d.z = pos->z - lpos->z;
    s.m[0][0] = gAudio.listenerFwd.y * gAudio.listenerUp.z - gAudio.listenerFwd.z * gAudio.listenerUp.y;
    s.m[1][0] = gAudio.listenerFwd.z * gAudio.listenerUp.x - gAudio.listenerFwd.x * gAudio.listenerUp.z;
    s.m[2][0] = gAudio.listenerFwd.x * gAudio.listenerUp.y - gAudio.listenerFwd.y * gAudio.listenerUp.x;
    s.m[0][2] = gAudio.listenerFwd.x;
    s.m[1][2] = gAudio.listenerFwd.y;
    s.m[2][2] = gAudio.listenerFwd.z;
    s.m[0][1] = gAudio.listenerUp.x;
    s.m[1][1] = gAudio.listenerUp.y;
    s.m[2][1] = gAudio.listenerUp.z;
    s.v.x = s.m[0][0] * s.d.x + s.m[1][0] * s.d.y + s.m[2][0] * s.d.z;
    s.v.y = s.m[0][1] * s.d.x + s.m[1][1] * s.d.y + s.m[2][1] * s.d.z;
    s.v.z = s.m[0][2] * s.d.x + s.m[1][2] * s.d.y + s.m[2][2] * s.d.z;
    if (s.v.z == 0.0f && s.v.x == 0.0f) {
        return 0x80;
    }
    x = sqrtf(s.v.x * s.v.x + s.v.z * s.v.z);
    x = s.v.x / x;
    x = (x + 1.0f) * 128.0f;
    return (s32)x;
}

f32 Snd3D_ApproachDistance(Vec3f *a, Vec3f *off, Vec3f *b) {
    f32 d[3];
    f32 len;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 da;

    d[0] = a->x - b->x;
    d[1] = a->y - b->y;
    d[2] = a->z - b->z;
    len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (len == 0.0f) {
        return 0.0f;
    }
    nx = d[0] / len;
    ny = d[1] / len;
    nz = d[2] / len;
    da = -(nx * a->x + ny * a->y + nz * a->z);
    return len + (nx * (b->x + off->x) + ny * (b->y + off->y) + nz * (b->z + off->z) + da);
}

f32 Vec3_DistSq(Vec3f *a, Vec3f *b) {
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;

    return dx * dx + dy * dy + dz * dz;
}

void Audio_LoadWaveBank(u32 devAddr, u32 size, s32 wbkAddr) {
    nuPiReadRom(devAddr, (void *)0x80010400, size);
    Snd_LoadWaveBank((void *)0x80010400, wbkAddr);
}

void Audio_LoadWaveBankEx(u32 ptrAddr, u32 ptrSize, u32 wbkAddr, u32 wbkSize) {
    nuPiReadRom(ptrAddr, (void *)0x80010400, ptrSize);
    gWaveTblBuffer = Memory_Alloc(wbkSize);
    nuPiReadRom(wbkAddr, gWaveTblBuffer, wbkSize);
    Snd_LoadWaveBank((void *)0x80010400, (s32)gWaveTblBuffer);
}

void Audio_LoadSongData(u32 devAddr, u32 size) {
    nuPiReadRom(devAddr, (void *)0x80020400, (size & 1) + size);
}

void Audio_LoadSfxBank(u32 devAddr, u32 size) {
    nuPiReadRom(devAddr, (void *)0x80000400, (size & 1) + size);
    Snd_LoadSfxBank((void *)0x80000400);
}
