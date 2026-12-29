#include "AudioManager.h"
#include "../audio/SoundMixer.h"
#include "../audio/Voice.h"
#include "../common/AbyssConfiguration.h"
#include "../common/FileManager.h"
#include "../common/Logging.h"
#include "../managers/VideoManager.h"

typedef struct Sound {
    char    *path;
    int16_t *samples; // In the format of the audio device, NULL if the sound could not be loaded
    size_t   count;
} Sound;

typedef struct AudioManager {
    bool                audio_available;
    bool                audio_mute;
    SDL_AudioStream    *output; // NULL if nothing can be heard
    SDL_AudioSpec       audio_spec;
    enum AVSampleFormat out_sample_format;
    AVChannelLayout     channel_layout;
    struct AudioStream *background_music;
    char               *background_music_path;
    SoundMixer          mixer;
    VoiceMixer          voices;
    int32_t             voice_sample; // The same for all channels
    int                 voice_channel;
    float               quiet; // How loud everything else is, changes slowly
    bool                talking;
    SDL_AudioStream    *microphone; // NULL while it is closed
    Sound              *sounds;     // Everything that was played so far
    size_t              sound_count;
    Sound               speech; // The last one, these are too long to keep them all
    float               volume[AUDIO_SET_VOLUME_TYPE_MAX];
    float               volume_actual[AUDIO_SET_VOLUME_TYPE_MAX];
} AudioManager;

#define CHANNELS       2
#define BUFFER_SAMPLES 256 // For each channel
#define TALKING_VOLUME 0.15F
#define HEARING_VOLUME 0.45F
#define VOLUME_STEP    0.0005F // Of the way in each sample
#define VOICE_GAIN     2

AudioManager *audio_manager;

// Voices are more important than the rest
static int32_t AudioManager__AddVoices(AudioManager *manager, int32_t sample) {
    if (manager->voice_channel == 0) {
        bool heard = false;
        for (int i = 0; i < VOICE_SPEAKERS; i++) {
            heard |= VoiceMixer_IsPlaying(&manager->voices, i);
        }
        const float wanted     = manager->talking ? TALKING_VOLUME : (heard ? HEARING_VOLUME : 1);
        manager->quiet        += (wanted - manager->quiet) * VOLUME_STEP;
        manager->voice_sample  = VoiceMixer_GetSample(&manager->voices, manager->audio_spec.freq);
    }
    manager->voice_channel = (manager->voice_channel + 1) % manager->audio_spec.channels;
    return (int32_t)((float)sample * manager->quiet) + (manager->talking ? 0 : manager->voice_sample * VOICE_GAIN);
}

static void AudioManager__FillBuffer(void *userdata, Uint8 *stream, int len) {
    memset(stream, 0, len);

    AudioManager *manager = (AudioManager *)userdata;

    if (audio_manager->audio_mute) {
        return;
    }

    float volume_bgm    = audio_manager->volume_actual[AUDIO_SET_VOLUME_TYPE_MUSIC];
    float volume_sfx    = audio_manager->volume_actual[AUDIO_SET_VOLUME_TYPE_SFX];
    float volume_master = audio_manager->volume_actual[AUDIO_SET_VOLUME_TYPE_MASTER];

    for (int i = 0; i < len; i += 2) {
        int32_t sample = 0;

        if (VideoManager_IsPlayingVideo()) {
            sample = VideoManager_GetAudioSample();
        } else {
            if (manager->background_music != NULL) {
                sample += (int32_t)((double)AudioStream_GetSample(manager->background_music) * volume_bgm);
            }
            sample += (int32_t)((float)SoundMixer_GetSample(&manager->mixer) * volume_sfx);
            sample  = AudioManager__AddVoices(manager, sample);
        }

        if (sample < -32768) {
            sample = -32768;
        } else if (sample > 32767) {
            sample = 32767;
        }

        *(int16_t *)&stream[i] = (int16_t)((float)sample * volume_master);
    }
}

// SDL asks for more, from another thread
static void SDLCALL AudioManager__OnWanted(void *userdata, SDL_AudioStream *stream, int wanted, int total) {
    static int16_t buffer[BUFFER_SAMPLES * CHANNELS];
    (void)total;
    while (wanted > 0) {
        AudioManager__FillBuffer(userdata, (Uint8 *)buffer, (int)sizeof(buffer));
        SDL_PutAudioStreamData(stream, buffer, (int)sizeof(buffer));
        wanted -= (int)sizeof(buffer);
    }
}

void AudioManager_InitSingleton(void) {
    LOG_INFO("Initializing audio...");

    audio_manager = malloc(sizeof(AudioManager));
    memset(audio_manager, 0, sizeof(AudioManager));

    audio_manager->audio_mute = false;
    audio_manager->quiet      = 1;

    // Always the same, SDL turns it into what the device needs
    audio_manager->audio_spec        = (SDL_AudioSpec){.format = SDL_AUDIO_S16, .channels = CHANNELS, .freq = 48000};
    audio_manager->out_sample_format = AV_SAMPLE_FMT_S16;
    av_channel_layout_default(&audio_manager->channel_layout, audio_manager->audio_spec.channels);

    AudioManager_SetVolume(AUDIO_SET_VOLUME_TYPE_MASTER, AbyssConfiguration_GetMasterVolume());
    AudioManager_SetVolume(AUDIO_SET_VOLUME_TYPE_MUSIC, AbyssConfiguration_GetMusicVolume());
    AudioManager_SetVolume(AUDIO_SET_VOLUME_TYPE_SFX, AbyssConfiguration_GetSfxVolume());
    AudioManager_SetVolume(AUDIO_SET_VOLUME_TYPE_UI, AbyssConfiguration_GetUiVolume());

    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512"); // Sounds have to fit to what is seen
    audio_manager->output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_manager->audio_spec,
                                                      AudioManager__OnWanted, audio_manager);
    if (audio_manager->output == NULL) {
        LOG_WARN("Failed to open audio: %s", SDL_GetError());
        return;
    }
    audio_manager->audio_available = true;
    SDL_ResumeAudioStreamDevice(audio_manager->output);
}

void AudioManager_DestroySingleton(void) {
    LOG_INFO("Finalizing audio...");

    AudioManager_SetTalking(false);
    if (audio_manager->audio_available) {
        SDL_DestroyAudioStream(audio_manager->output); // Closes the device as well
    }

    if (audio_manager->background_music != NULL) {
        AudioStream_Destroy(&audio_manager->background_music);
    }

    for (size_t i = 0; i < audio_manager->sound_count; i++) {
        free(audio_manager->sounds[i].path);
        SDL_free(audio_manager->sounds[i].samples);
    }
    free(audio_manager->sounds);
    SDL_free(audio_manager->speech.samples);
    free(audio_manager->background_music_path);
    free(audio_manager);
    audio_manager = NULL;
}

void AudioManager_Update(void) {}

void AudioManager_PlayMusic(const char *path, const bool loop) {
    // Keep looping music going when it is requested again (e.g. when returning to the main menu)
    if (loop && audio_manager->background_music_path != NULL &&
        strcmp(audio_manager->background_music_path, path) == 0) {
        AudioStream_SetLoop(audio_manager->background_music, true);
        return;
    }

    struct AudioStream *old_music = audio_manager->background_music;
    struct AudioStream *new_music = AudioStream_Create(path);
    AudioStream_SetLoop(new_music, loop);
    AudioStream_Play(new_music);

    // The audio callback reads background_music from another thread
    SDL_LockAudioStream(audio_manager->output);
    audio_manager->background_music = new_music;
    SDL_UnlockAudioStream(audio_manager->output);

    if (old_music != NULL) {
        AudioStream_Destroy(&old_music);
    }

    free(audio_manager->background_music_path);
    audio_manager->background_music_path = loop ? strdup(path) : NULL;
}

// Decodes a WAV file and converts it to the format of the audio device
static bool AudioManager__DecodeSound(Sound *sound, const uint8_t *data, size_t size) {
    SDL_AudioSpec spec;
    Uint8        *wav    = NULL;
    Uint32        length = 0;
    Uint8        *result = NULL;
    int           size_of_result;
    if (!SDL_LoadWAV_IO(SDL_IOFromConstMem(data, size), true, &spec, &wav, &length)) {
        return false;
    }
    const bool converted =
        length > 0 && length <= INT32_MAX &&
        SDL_ConvertAudioSamples(&spec, wav, (int)length, &audio_manager->audio_spec, &result, &size_of_result);
    SDL_free(wav);
    if (!converted) {
        return false;
    }
    sound->samples  = (int16_t *)result;
    sound->count    = (size_t)size_of_result / sizeof(int16_t);
    sound->count   -= sound->count % CHANNELS; // Keep left and right in their places
    return true;
}

static void AudioManager__LoadSound(Sound *sound, const char *path) {
    bool loaded = false;
    if (FileManager_FileExists(path)) {
        size_t   size;
        uint8_t *data = FileManager_ReadFile(path, &size);
        loaded        = AudioManager__DecodeSound(sound, data, size);
        free(data);
    }
    if (!loaded) {
        LOG_WARN("The sound '%s' could not be loaded", path);
    }
}

// Sounds are loaded when they are needed for the first time
static const Sound *AudioManager__GetSound(const char *path) {
    for (size_t i = 0; i < audio_manager->sound_count; i++) {
        if (strcmp(audio_manager->sounds[i].path, path) == 0) {
            return &audio_manager->sounds[i];
        }
    }
    Sound sound = {.path = strdup(path)};
    FAIL_IF_NULL(sound.path);
    AudioManager__LoadSound(&sound, path);
    Sound *sounds = realloc(audio_manager->sounds, (audio_manager->sound_count + 1) * sizeof(Sound));
    FAIL_IF_NULL(sounds);
    audio_manager->sounds                               = sounds;
    audio_manager->sounds[audio_manager->sound_count++] = sound;
    return &audio_manager->sounds[audio_manager->sound_count - 1];
}

void AudioManager_PlaySound(const char *path, float volume) {
    if (!audio_manager->audio_available) {
        return;
    }
    const Sound *sound = AudioManager__GetSound(path);
    // The audio callback uses the mixer from another thread
    SDL_LockAudioStream(audio_manager->output);
    SoundMixer_Play(&audio_manager->mixer, sound->samples, sound->count, volume);
    SDL_UnlockAudioStream(audio_manager->output);
}

void AudioManager_LoopSound(const char *path, float volume) {
    if (audio_manager == NULL || !audio_manager->audio_available || path[0] == '\0') {
        return;
    }
    const Sound *sound = AudioManager__GetSound(path);
    if (sound->samples == NULL) {
        return;
    }
    SDL_LockAudioStream(audio_manager->output);
    if (volume > 0) {
        SoundMixer_Loop(&audio_manager->mixer, sound->samples, sound->count, volume);
    } else {
        SoundMixer_Stop(&audio_manager->mixer, sound->samples);
    }
    SDL_UnlockAudioStream(audio_manager->output);
}

void AudioManager_StopSpeech(void) {
    if (audio_manager == NULL || audio_manager->speech.samples == NULL) {
        return; // Scenes are destroyed after the sound
    }
    Sound *speech = &audio_manager->speech;
    SDL_LockAudioStream(audio_manager->output);
    SoundMixer_Stop(&audio_manager->mixer, speech->samples);
    SDL_UnlockAudioStream(audio_manager->output);
    SDL_free(speech->samples);
    *speech = (Sound){0};
}

uint32_t AudioManager_PlaySpeech(const char *path, float volume) {
    AudioManager_StopSpeech();
    if (!audio_manager->audio_available) {
        return 0;
    }
    Sound *speech = &audio_manager->speech;
    AudioManager__LoadSound(speech, path);
    SDL_LockAudioStream(audio_manager->output);
    SoundMixer_Play(&audio_manager->mixer, speech->samples, speech->count, volume);
    SDL_UnlockAudioStream(audio_manager->output);
    const uint64_t rate = (uint64_t)audio_manager->audio_spec.freq * audio_manager->audio_spec.channels;
    return (uint32_t)(speech->count * 1000 / rate);
}

bool AudioManager_SetTalking(bool talking) {
    if (audio_manager == NULL) {
        return false; // Scenes are destroyed after the sound
    }
    if (talking && audio_manager->microphone == NULL) {
        const SDL_AudioSpec want  = {.format = SDL_AUDIO_S16, .channels = 1, .freq = VOICE_RATE};
        audio_manager->microphone = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_RECORDING, &want, NULL, NULL);
        if (audio_manager->microphone == NULL) {
            LOG_WARN("The microphone cannot be used: %s", SDL_GetError());
            return false;
        }
        SDL_ResumeAudioStreamDevice(audio_manager->microphone);
    } else if (!talking && audio_manager->microphone != NULL) {
        SDL_DestroyAudioStream(audio_manager->microphone);
        audio_manager->microphone = NULL;
    }
    audio_manager->talking = talking;
    return true;
}

size_t AudioManager_TakeVoice(int16_t *samples, size_t max) {
    if (audio_manager->microphone == NULL) {
        return 0;
    }
    const int bytes = SDL_GetAudioStreamData(audio_manager->microphone, samples, (int)(max * sizeof(int16_t)));
    return bytes > 0 ? (size_t)bytes / sizeof(int16_t) : 0;
}

void AudioManager_PlayVoice(int speaker, const int16_t *samples, size_t count) {
    if (audio_manager->audio_available && speaker >= 0 && speaker < VOICE_SPEAKERS) {
        SDL_LockAudioStream(audio_manager->output);
        VoiceMixer_Add(&audio_manager->voices, speaker, samples, count);
        SDL_UnlockAudioStream(audio_manager->output);
    }
}

bool AudioManager_IsSpeaking(int speaker) { return VoiceMixer_IsPlaying(&audio_manager->voices, speaker); }

void AudioManager_SetVolume(enum AudioSetVolumeType audio_set_volume_type, float volume) {
    audio_manager->volume[audio_set_volume_type]        = volume;
    audio_manager->volume_actual[audio_set_volume_type] = powf(volume, 2.0f);

    if (audio_manager->volume[audio_set_volume_type] > 1.0f) {
        audio_manager->volume[audio_set_volume_type] = 1.0f;
    } else if (audio_manager->volume[audio_set_volume_type] < 0.0f) {
        audio_manager->volume[audio_set_volume_type] = 0.0f;
    }

    if (audio_manager->volume_actual[audio_set_volume_type] > 1.0f) {
        audio_manager->volume_actual[audio_set_volume_type] = 1.0f;
    } else if (audio_manager->volume_actual[audio_set_volume_type] < 0.0f) {
        audio_manager->volume_actual[audio_set_volume_type] = 0.0f;
    }
}

SDL_AudioSpec AudioManager_GetAudioSpec(void) { return audio_manager->audio_spec; }

AVChannelLayout AudioManager_GetChannelLayout(void) { return audio_manager->channel_layout; }

enum AVSampleFormat AudioManager_GetSampleFormat(void) { return audio_manager->out_sample_format; }
