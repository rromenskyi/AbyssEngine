#include "Voice.h"

#define BIAS       132
#define MAX_SAMPLE 32635
#define START      (VOICE_PACKET * 3) // The network does not deliver evenly
#define PATIENCE   (VOICE_RATE / 5)   // A voice that waits longer for the rest plays it anyway

uint8_t Voice_Encode(int16_t sample) {
    const uint8_t sign     = sample < 0 ? 0x80 : 0;
    int           size     = sample < 0 ? -(int)sample : sample;
    int           exponent = 7;
    size                   = (size > MAX_SAMPLE ? MAX_SAMPLE : size) + BIAS;
    for (int mask = 0x4000; exponent > 0 && (size & mask) == 0; mask >>= 1) {
        exponent--;
    }
    return (uint8_t)~(sign | (exponent << 4) | ((size >> (exponent + 3)) & 0x0F));
}

int16_t Voice_Decode(uint8_t code) {
    const int bits     = (uint8_t)~code;
    const int exponent = (bits >> 4) & 7;
    const int size     = ((((bits & 0x0F) << 3) + BIAS) << exponent) - BIAS;
    return (int16_t)((bits & 0x80) != 0 ? -size : size);
}

void VoiceMixer_Add(VoiceMixer *mixer, int speaker, const int16_t *samples, size_t count) {
    VoiceSpeaker *voice = &mixer->speakers[speaker];
    for (size_t i = 0; i < count; i++) {
        if (voice->count == VOICE_BUFFER) { // Too late already, so leave out the oldest
            voice->start = (voice->start + 1) % VOICE_BUFFER;
            voice->count--;
        }
        voice->samples[(voice->start + voice->count) % VOICE_BUFFER] = samples[i];
        voice->count++;
    }
    voice->playing = voice->playing || voice->count >= START;
    voice->silence = 0;
}

static int32_t VoiceMixer__GetNext(VoiceSpeaker *voice, int rate) {
    if (!voice->playing) {
        voice->silence += voice->count > 0;
        voice->playing  = voice->silence > (uint32_t)((double)PATIENCE * rate / VOICE_RATE);
        return 0;
    }
    if (voice->count < 2) {
        voice->playing  = false;
        voice->count    = 0;
        voice->position = 0;
        voice->silence  = 0;
        return 0;
    }
    const int16_t left    = voice->samples[voice->start];
    const int16_t right   = voice->samples[(voice->start + 1) % VOICE_BUFFER];
    const int32_t result  = (int32_t)(left + ((right - left) * voice->position));
    voice->position      += (double)VOICE_RATE / rate;
    while (voice->position >= 1 && voice->count > 0) {
        voice->position -= 1;
        voice->start     = (voice->start + 1) % VOICE_BUFFER;
        voice->count--;
    }
    return result;
}

int32_t VoiceMixer_GetSample(VoiceMixer *mixer, int rate) {
    int32_t result = 0;
    for (int i = 0; i < VOICE_SPEAKERS; i++) {
        result += VoiceMixer__GetNext(&mixer->speakers[i], rate);
    }
    return result;
}

bool VoiceMixer_IsPlaying(const VoiceMixer *mixer, int speaker) { return mixer->speakers[speaker].playing; }
