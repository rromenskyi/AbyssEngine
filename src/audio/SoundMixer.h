#ifndef ABYSS_SOUND_MIXER_H
#define ABYSS_SOUND_MIXER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SOUND_MIXER_VOICES 16

// Plays short sounds on top of each other. Start with an empty (zeroed) one. It does no locking.
typedef struct SoundVoice {
    const int16_t *samples; // NULL if the voice is free
    size_t         count;
    size_t         position;
    float          volume;
    bool           loops;
} SoundVoice;

typedef struct SoundMixer {
    SoundVoice voices[SOUND_MIXER_VOICES];
} SoundMixer;

// The samples are not copied. A sound that has only just started is not started again, because several at once would
// just be louder. If all voices are busy, the one closest to its end has to go, but none
// that loops.
void SoundMixer_Play(SoundMixer *mixer, const int16_t *samples, size_t count, float volume);
void SoundMixer_Loop(SoundMixer *mixer, const int16_t *samples, size_t count, float volume); // Goes on until it stops
void SoundMixer_Stop(SoundMixer *mixer, const int16_t *samples); // They are not used anymore
int32_t SoundMixer_GetSample(SoundMixer *mixer);                 // The sum of all voices, it may exceed 16 bits

#endif // ABYSS_SOUND_MIXER_H
