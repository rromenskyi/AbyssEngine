#ifndef ABYSS_AUDIOMAN_H
#define ABYSS_AUDIOMAN_H

#include "../audio/AudioStream.h"
#include <SDL3/SDL.h>
#include <stdbool.h>

enum AudioSetVolumeType {
    AUDIO_SET_VOLUME_TYPE_MASTER,
    AUDIO_SET_VOLUME_TYPE_MUSIC,
    AUDIO_SET_VOLUME_TYPE_SFX,
    AUDIO_SET_VOLUME_TYPE_UI,
    AUDIO_SET_VOLUME_TYPE_MAX
};

void     AudioManager_InitSingleton(void);
void     AudioManager_DestroySingleton(void);
void     AudioManager_Update(void);
void     AudioManager_PlayMusic(const char *path, bool loop);
void     AudioManager_PlaySound(const char *path, float volume);  // Volume from 0 to 1
void     AudioManager_LoopSound(const char *path, float volume);  // Goes on until the volume is zero
uint32_t AudioManager_PlaySpeech(const char *path, float volume); // Interrupts the last one. Returns its length
void     AudioManager_StopSpeech(void);                           // in milliseconds, or 0

// Talking to others. The microphone is only open while the hero talks, and everything else is quiet then, so that it
// does not get into it. Returns false if there is none, or it may not be used.
bool   AudioManager_SetTalking(bool talking);
size_t AudioManager_TakeVoice(int16_t *samples, size_t max); // What was recorded since the last time, at VOICE_RATE
void   AudioManager_PlayVoice(int speaker, const int16_t *samples, size_t count);
bool   AudioManager_IsSpeaking(int speaker);
void   AudioManager_SetVolume(enum AudioSetVolumeType audio_set_volume_type, float volume);
SDL_AudioSpec       AudioManager_GetAudioSpec(void);
AVChannelLayout     AudioManager_GetChannelLayout(void);
enum AVSampleFormat AudioManager_GetSampleFormat(void);

#endif // ABYSS_AUDIOMAN_H
