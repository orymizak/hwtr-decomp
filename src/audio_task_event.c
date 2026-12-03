#include "common.h"
#include "nusys.h"
#include "snd.h"

s32 Snd_FadeOutAll(s32, s32);
void nuScRemoveClient(NUScClient *);
extern s8 gAudioTaskEnabled;
extern NUScClient gAudioTaskClient;

/* Audio task scheduler callback: PRENMI fades out all voices over 25 frames;
 * on the 28th post-PRENMI retrace, audio RSP submission stops and the client unregisters. */
void AudioTask_HandleEvent(s16 msgType, s32 frame) {
    switch (msgType) {
    case NU_SC_PRENMI_MSG:
        Snd_FadeOutAll(SND_GROUP_SEQ, 25);
        Snd_FadeOutAll(SND_GROUP_SFX, 25);
        return;
    case NU_SC_RETRACE_MSG:
        if (frame == 28) {
            gAudioTaskEnabled = 0;
            nuScRemoveClient(&gAudioTaskClient);
        }
        return;
    }
}
