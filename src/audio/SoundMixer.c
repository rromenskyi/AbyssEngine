#include "SoundMixer.h"

#define JUST_STARTED 4096 // Samples, about 40 milliseconds in stereo

void SoundMixer_Play(SoundMixer *mixer, const int16_t *samples, size_t count, float volume) {
    if (samples == NULL || count == 0) {
        return;
    }
    SoundVoice *chosen = &mixer->voices[0];
    for (int i = 0; i < SOUND_MIXER_VOICES; i++) {
        SoundVoice *voice = &mixer->voices[i];
        if (voice->samples == samples && voice->position < JUST_STARTED) {
            voice->volume = volume > voice->volume ? volume : voice->volume;
            return;
        }
        if (chosen->samples != NULL &&
            (voice->samples == NULL || voice->count - voice->position < chosen->count - chosen->position)) {
            chosen = voice;
        }
    }
    *chosen = (SoundVoice){.samples = samples, .count = count, .position = 0, .volume = volume};
}

void SoundMixer_Stop(SoundMixer *mixer, const int16_t *samples) {
    for (int i = 0; i < SOUND_MIXER_VOICES; i++) {
        if (mixer->voices[i].samples == samples) {
            mixer->voices[i].samples = NULL;
        }
    }
}

int32_t SoundMixer_GetSample(SoundMixer *mixer) {
    int32_t result = 0;
    for (int i = 0; i < SOUND_MIXER_VOICES; i++) {
        SoundVoice *voice = &mixer->voices[i];
        if (voice->samples == NULL) {
            continue;
        }
        result += (int32_t)((float)voice->samples[voice->position++] * voice->volume);
        if (voice->position == voice->count) {
            voice->samples = NULL;
        }
    }
    return result;
}
