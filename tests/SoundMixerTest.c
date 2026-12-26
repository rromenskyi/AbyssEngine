#undef NDEBUG
#include "../src/audio/SoundMixer.h"
#include <assert.h>

static int16_t sounds[SOUND_MIXER_VOICES + 1][10000];

int main(void) {
    // Silence
    SoundMixer mixer = {0};
    assert(SoundMixer_GetSample(&mixer) == 0);
    SoundMixer_Play(&mixer, NULL, 5, 1);
    SoundMixer_Play(&mixer, sounds[0], 0, 1);
    assert(mixer.voices[0].samples == NULL);

    // Sounds are added up, each with its volume, and end on their own
    const int16_t loud[]  = {30000, -30000, 100};
    const int16_t quiet[] = {20000, -20000};
    SoundMixer_Play(&mixer, loud, 3, 1);
    SoundMixer_Play(&mixer, quiet, 2, 0.5F);
    assert(SoundMixer_GetSample(&mixer) == 40000);
    assert(SoundMixer_GetSample(&mixer) == -40000);
    assert(SoundMixer_GetSample(&mixer) == 100);
    assert(SoundMixer_GetSample(&mixer) == 0);

    // The same sound is not doubled at once, but it is later
    for (int i = 0; i < 10000; i++) {
        sounds[0][i] = 10;
    }
    SoundMixer_Play(&mixer, sounds[0], 10000, 1);
    SoundMixer_Play(&mixer, sounds[0], 10000, 1);
    for (int i = 0; i < 5000; i++) {
        assert(SoundMixer_GetSample(&mixer) == 10);
    }
    SoundMixer_Play(&mixer, sounds[0], 10000, 1);
    assert(SoundMixer_GetSample(&mixer) == 20);

    // The voice closest to its end is replaced if there are too many
    mixer = (SoundMixer){0};
    for (int i = 0; i < SOUND_MIXER_VOICES; i++) {
        SoundMixer_Play(&mixer, sounds[i], i == 5 ? 100 : 10000, 1);
    }
    SoundMixer_Play(&mixer, sounds[SOUND_MIXER_VOICES], 10000, 1);
    for (int i = 0; i < SOUND_MIXER_VOICES; i++) {
        assert(mixer.voices[i].samples == sounds[i == 5 ? SOUND_MIXER_VOICES : i]);
    }
    // Only the given sound is stopped
    SoundMixer_Stop(&mixer, sounds[3]);
    for (int i = 0; i < SOUND_MIXER_VOICES; i++) {
        assert((mixer.voices[i].samples == NULL) == (i == 3));
    }
    return 0;
}
