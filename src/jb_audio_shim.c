/* Audio output for bus::audio_play on desktop: plays mono 16 bit PCM through SDL. */
#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdio.h>

static SDL_AudioDeviceID device;
static int device_rate;

void jb_audio_shim_stop(void)
{
    if (device != 0) {
        SDL_ClearQueuedAudio(device);
        SDL_PauseAudioDevice(device, 1);
    }
}

/* Replaces whatever is playing. Returns 0 on success, -1 if SDL has no audio output. */
int jb_audio_shim_play(const int16_t *samples, uint32_t count, uint32_t sample_rate)
{
    if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "audio: SDL audio init failed: %s\n", SDL_GetError());
        return -1;
    }

    /* Files may differ in sample rate; the device is reopened only when it changes. */
    if (device != 0 && device_rate != (int)sample_rate) {
        SDL_CloseAudioDevice(device);
        device = 0;
    }
    if (device == 0) {
        SDL_AudioSpec want;

        SDL_zero(want);
        want.freq = (int)sample_rate;
        want.format = AUDIO_S16SYS;
        want.channels = 1;
        want.samples = 1024;
        device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
        if (device == 0) {
            fprintf(stderr, "audio: can't open the output device: %s\n", SDL_GetError());
            return -1;
        }
        device_rate = (int)sample_rate;
    }

    SDL_ClearQueuedAudio(device);
    if (SDL_QueueAudio(device, samples, count * sizeof(int16_t)) != 0) {
        fprintf(stderr, "audio: can't queue samples: %s\n", SDL_GetError());
        return -1;
    }
    SDL_PauseAudioDevice(device, 0);
    return 0;
}
