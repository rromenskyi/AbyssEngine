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
    SDL_AudioDeviceID   audio_device_id;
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
    SDL_AudioDeviceID   microphone; // Zero while it is closed
    Sound              *sounds;     // Everything that was played so far
    size_t              sound_count;
    Sound               speech; // The last one, these are too long to keep them all
    float               volume[AUDIO_SET_VOLUME_TYPE_MAX];
    float               volume_actual[AUDIO_SET_VOLUME_TYPE_MAX];
} AudioManager;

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

void AudioManager_FillBuffer(void *userdata, Uint8 *stream, int len) {
    memset(stream, 0, len);

    if (len & 1) {
        LOG_WARN("Audio buffer length is not even, dropping samples...");
        return;
    }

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

void AudioManager_InitSingleton(void) {
    LOG_INFO("Initializing audio...");

    audio_manager = malloc(sizeof(AudioManager));
    memset(audio_manager, 0, sizeof(AudioManager));

    audio_manager->audio_mute = false;
    audio_manager->quiet      = 1;

    SDL_AudioSpec want = {.freq     = 48000,
                          .format   = AUDIO_S16,
                          .channels = 2,
                          .samples  = 512,
                          .callback = AudioManager_FillBuffer,
                          .userdata = audio_manager};

    LOG_DEBUG("Requested audio spec: %d Hz, %d channels, %d samples", want.freq, want.channels, want.samples);

    if ((audio_manager->audio_device_id =
             SDL_OpenAudioDevice(NULL, 0, &want, &audio_manager->audio_spec,
                                 SDL_AUDIO_ALLOW_FREQUENCY_CHANGE | SDL_AUDIO_ALLOW_SAMPLES_CHANGE)) < 2) {
        LOG_WARN("Failed to open audio: %s", SDL_GetError());
        audio_manager->audio_available = false;
        return;
    }

    audio_manager->audio_available = true;

    LOG_DEBUG("Obtained audio spec: %d Hz, %d channels, %d samples", audio_manager->audio_spec.freq,
              audio_manager->audio_spec.channels, audio_manager->audio_spec.samples);

    switch (audio_manager->audio_spec.format) {
    case AUDIO_U8:
        audio_manager->out_sample_format = AV_SAMPLE_FMT_U8;
        break;
    case AUDIO_S16SYS:
        audio_manager->out_sample_format = AV_SAMPLE_FMT_S16;
        break;
    case AUDIO_S32SYS:
        audio_manager->out_sample_format = AV_SAMPLE_FMT_S32;
        break;
    case AUDIO_F32SYS:
        audio_manager->out_sample_format = AV_SAMPLE_FMT_FLT;
        break;
    default:
        LOG_FATAL("Invalid audio spec format: 0x%04X", audio_manager->audio_spec.format);
    }

    AudioManager_SetVolume(AUDIO_SET_VOLUME_TYPE_MASTER, AbyssConfiguration_GetMasterVolume());
    AudioManager_SetVolume(AUDIO_SET_VOLUME_TYPE_MUSIC, AbyssConfiguration_GetMusicVolume());
    AudioManager_SetVolume(AUDIO_SET_VOLUME_TYPE_SFX, AbyssConfiguration_GetSfxVolume());
    AudioManager_SetVolume(AUDIO_SET_VOLUME_TYPE_UI, AbyssConfiguration_GetUiVolume());

    av_channel_layout_default(&audio_manager->channel_layout, audio_manager->audio_spec.channels);
    SDL_PauseAudioDevice(audio_manager->audio_device_id, SDL_FALSE);
}

void AudioManager_DestroySingleton(void) {
    LOG_INFO("Finalizing audio...");

    AudioManager_SetTalking(false);
    if (audio_manager->audio_available) {
        SDL_PauseAudioDevice(audio_manager->audio_device_id, SDL_TRUE);
        SDL_CloseAudioDevice(audio_manager->audio_device_id);
    }

    if (audio_manager->background_music != NULL) {
        AudioStream_Destroy(&audio_manager->background_music);
    }

    for (size_t i = 0; i < audio_manager->sound_count; i++) {
        free(audio_manager->sounds[i].path);
        free(audio_manager->sounds[i].samples);
    }
    free(audio_manager->sounds);
    free(audio_manager->speech.samples);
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
    SDL_LockAudioDevice(audio_manager->audio_device_id);
    audio_manager->background_music = new_music;
    SDL_UnlockAudioDevice(audio_manager->audio_device_id);

    if (old_music != NULL) {
        AudioStream_Destroy(&old_music);
    }

    free(audio_manager->background_music_path);
    audio_manager->background_music_path = loop ? strdup(path) : NULL;
}

// Decodes a WAV file and converts it to the format of the audio device
static bool AudioManager__DecodeSound(Sound *sound, const uint8_t *data, size_t size) {
    const SDL_AudioSpec *out = &audio_manager->audio_spec;
    SDL_AudioSpec        spec;
    Uint8               *wav = NULL;
    Uint32               length;
    SDL_AudioCVT         convert;
    if (size > INT32_MAX || SDL_LoadWAV_RW(SDL_RWFromConstMem(data, (int)size), 1, &spec, &wav, &length) == NULL) {
        return false;
    }
    if (SDL_BuildAudioCVT(&convert, spec.format, spec.channels, spec.freq, AUDIO_S16SYS, out->channels, out->freq) <
            0 ||
        length == 0 || length > (Uint32)(INT32_MAX / convert.len_mult)) {
        SDL_FreeWAV(wav);
        return false;
    }
    convert.len = (int)length;
    convert.buf = malloc((size_t)length * (size_t)convert.len_mult);
    FAIL_IF_NULL(convert.buf);
    memcpy(convert.buf, wav, length);
    SDL_FreeWAV(wav);
    convert.len_cvt = convert.len; // Stays like this if there is nothing to convert
    if (convert.needed && SDL_ConvertAudio(&convert) < 0) {
        free(convert.buf);
        return false;
    }
    sound->samples  = (int16_t *)convert.buf;
    sound->count    = (size_t)convert.len_cvt / sizeof(int16_t);
    sound->count   -= sound->count % out->channels; // Keep left and right in their places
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
    SDL_LockAudioDevice(audio_manager->audio_device_id);
    SoundMixer_Play(&audio_manager->mixer, sound->samples, sound->count, volume);
    SDL_UnlockAudioDevice(audio_manager->audio_device_id);
}

void AudioManager_StopSpeech(void) {
    if (audio_manager == NULL || audio_manager->speech.samples == NULL) {
        return; // Scenes are destroyed after the sound
    }
    Sound *speech = &audio_manager->speech;
    SDL_LockAudioDevice(audio_manager->audio_device_id);
    SoundMixer_Stop(&audio_manager->mixer, speech->samples);
    SDL_UnlockAudioDevice(audio_manager->audio_device_id);
    free(speech->samples);
    *speech = (Sound){0};
}

uint32_t AudioManager_PlaySpeech(const char *path, float volume) {
    AudioManager_StopSpeech();
    if (!audio_manager->audio_available) {
        return 0;
    }
    Sound *speech = &audio_manager->speech;
    AudioManager__LoadSound(speech, path);
    SDL_LockAudioDevice(audio_manager->audio_device_id);
    SoundMixer_Play(&audio_manager->mixer, speech->samples, speech->count, volume);
    SDL_UnlockAudioDevice(audio_manager->audio_device_id);
    const uint64_t rate = (uint64_t)audio_manager->audio_spec.freq * audio_manager->audio_spec.channels;
    return (uint32_t)(speech->count * 1000 / rate);
}

bool AudioManager_SetTalking(bool talking) {
    if (audio_manager == NULL) {
        return false; // Scenes are destroyed after the sound
    }
    if (talking && audio_manager->microphone == 0) {
        const SDL_AudioSpec want  = {.freq = VOICE_RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 512};
        audio_manager->microphone = SDL_OpenAudioDevice(NULL, 1, &want, NULL, 0);
        if (audio_manager->microphone == 0) {
            LOG_WARN("The microphone cannot be used: %s", SDL_GetError());
            return false;
        }
        SDL_PauseAudioDevice(audio_manager->microphone, SDL_FALSE);
    } else if (!talking && audio_manager->microphone != 0) {
        SDL_CloseAudioDevice(audio_manager->microphone);
        audio_manager->microphone = 0;
    }
    audio_manager->talking = talking;
    return true;
}

size_t AudioManager_TakeVoice(int16_t *samples, size_t max) {
    if (audio_manager->microphone == 0) {
        return 0;
    }
    return SDL_DequeueAudio(audio_manager->microphone, samples, (Uint32)(max * sizeof(int16_t))) / sizeof(int16_t);
}

void AudioManager_PlayVoice(int speaker, const int16_t *samples, size_t count) {
    if (audio_manager->audio_available && speaker >= 0 && speaker < VOICE_SPEAKERS) {
        SDL_LockAudioDevice(audio_manager->audio_device_id);
        VoiceMixer_Add(&audio_manager->voices, speaker, samples, count);
        SDL_UnlockAudioDevice(audio_manager->audio_device_id);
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
