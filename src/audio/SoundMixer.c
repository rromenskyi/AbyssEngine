#include "SoundMixer.h"

#define JUST_STARTED 4096 // Samples, about 40 milliseconds in stereo

// Whether a voice should rather be used than the one that was chosen so far
static bool SoundMixer__IsBetter(const SoundVoice *voice, const SoundVoice *chosen) {
    if (chosen != NULL && chosen->samples == NULL) {
        return false;
    }
    if (voice->samples == NULL || chosen == NULL) {
        return voice->samples == NULL || !voice->loops;
    }
    return !voice->loops && voice->count - voice->position < chosen->count - chosen->position;
}

void SoundMixer_Play(SoundMixer *mixer, const int16_t *samples, size_t count, float volume) {
    if (samples == NULL || count == 0) {
        return;
    }
    SoundVoice *chosen = NULL;
    for (int i = 0; i < SOUND_MIXER_VOICES; i++) {
        SoundVoice *voice = &mixer->voices[i];
        if (voice->samples == samples && voice->position < JUST_STARTED) {
            voice->volume = volume > voice->volume ? volume : voice->volume;
            return;
        }
        if (SoundMixer__IsBetter(voice, chosen)) {
            chosen = voice;
        }
    }
    if (chosen != NULL) {
        *chosen = (SoundVoice){.samples = samples, .count = count, .position = 0, .volume = volume};
    }
}

void SoundMixer_Loop(SoundMixer *mixer, const int16_t *samples, size_t count, float volume) {
    SoundVoice *free = NULL;
    for (int i = 0; i < SOUND_MIXER_VOICES; i++) {
        SoundVoice *voice = &mixer->voices[i];
        if (voice->samples == samples && voice->loops) {
            voice->volume = volume;
            return;
        }
        free = voice->samples == NULL ? voice : free;
    }
    if (free != NULL && samples != NULL && count > 0) {
        *free = (SoundVoice){.samples = samples, .count = count, .volume = volume, .loops = true};
    }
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
            voice->position = 0;
            voice->samples  = voice->loops ? voice->samples : NULL;
        }
    }
    return result;
}
