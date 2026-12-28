#undef NDEBUG
#include "../src/audio/Voice.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>

int main(void) {
    // One byte is enough for loud and quiet ones
    assert(Voice_Decode(Voice_Encode(0)) == 0);
    for (int i = -32768; i < 32768; i += 7) {
        const int back = Voice_Decode(Voice_Encode((int16_t)i));
        assert(abs(back - i) <= 8 + (abs(i) / 24));
        assert((i < -8 && back < 0) || (i > 8 && back > 0) || abs(i) <= 8);
    }

    // Waits for enough, plays at the speed of the device, and ends on its own
    static VoiceMixer mixer;
    int16_t           tone[VOICE_PACKET];
    for (int i = 0; i < VOICE_PACKET; i++) {
        tone[i] = (int16_t)(10000 * sin(i * 2 * 3.14159265358979 / 64)); // 250 Hz
    }
    VoiceMixer_Add(&mixer, 3, tone, VOICE_PACKET);
    assert(VoiceMixer_GetSample(&mixer, 48000) == 0 && !VoiceMixer_IsPlaying(&mixer, 3));
    for (int i = 0; i < 4; i++) {
        VoiceMixer_Add(&mixer, 3, tone, VOICE_PACKET);
    }
    assert(VoiceMixer_IsPlaying(&mixer, 3) && !VoiceMixer_IsPlaying(&mixer, 2));
    int count     = 0;
    int crossings = 0;
    int last      = 0;
    int loudest   = 0;
    while (VoiceMixer_IsPlaying(&mixer, 3)) {
        const int sample  = VoiceMixer_GetSample(&mixer, 48000);
        crossings        += last < 0 && sample >= 0;
        loudest           = sample > loudest ? sample : loudest;
        last              = sample;
        count++;
        assert(count < 100000);
    }
    assert(abs(count - (5 * VOICE_PACKET * 3)) < 20);
    assert(abs(crossings - (5 * VOICE_PACKET / 64)) <= 1 && loudest > 9500 && loudest <= 10000);

    // Even a single word is played after a moment
    VoiceMixer_Add(&mixer, 0, tone, VOICE_PACKET);
    for (count = 0; !VoiceMixer_IsPlaying(&mixer, 0) && count < 48000; count++) {
        VoiceMixer_GetSample(&mixer, 48000);
    }
    assert(count > 1000 && count < 12000);

    // Too much at once keeps the newest second
    for (int i = 0; i < 100; i++) {
        VoiceMixer_Add(&mixer, 0, tone, VOICE_PACKET);
    }
    assert(mixer.speakers[0].count == VOICE_BUFFER);
    return 0;
}
