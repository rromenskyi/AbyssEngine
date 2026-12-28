#ifndef ABYSS_VOICE_H
#define ABYSS_VOICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// What players say to each other: 16000 samples per second, one byte each on the way. The byte keeps the size of the
// sample, so that quiet voices do not get lost (mu-law, ITU-T G.711).
#define VOICE_RATE     16000
#define VOICE_PACKET   640 // Samples that are sent together, 40 milliseconds
#define VOICE_SPEAKERS 8
#define VOICE_BUFFER   16000 // A second for each of them

uint8_t Voice_Encode(int16_t sample);
int16_t Voice_Decode(uint8_t code);

typedef struct VoiceSpeaker {
    int16_t  samples[VOICE_BUFFER];
    size_t   start;
    size_t   count;
    double   position; // Between two samples
    bool     playing;  // Waits until there is enough for a smooth start
    uint32_t silence;  // Asked for so many samples in vain
} VoiceSpeaker;

// Plays several voices. Start with an empty (zeroed) one. It does no locking.
typedef struct VoiceMixer {
    VoiceSpeaker speakers[VOICE_SPEAKERS];
} VoiceMixer;

void    VoiceMixer_Add(VoiceMixer *mixer, int speaker, const int16_t *samples, size_t count);
int32_t VoiceMixer_GetSample(VoiceMixer *mixer, int rate); // The next one for a device with that rate, for all channels
bool    VoiceMixer_IsPlaying(const VoiceMixer *mixer, int speaker);

#endif // ABYSS_VOICE_H
