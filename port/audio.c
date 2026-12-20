// Aeron mixes 48 kHz stereo. Let SDL2 pull from an unbound SDL3 stream so
// the mixer keeps its own stream lock, callback and playback counters.
#include "internal.h"
#include "io.h"
#include <aeron/audio_decode.h>

static void pull(void *data, uint8_t *bytes, int length)
{
    int n = SDL_GetAudioStreamData(data, bytes, length);
    if (n < 0) n = 0;
    SDL_memset(bytes + n, 0, length - n);
}

static SDL_AudioStream *open_stream(const SDL_AudioSpec *spec, SDL_AudioStreamCallback callback)
{
    SDL_AudioStream *stream = SDL_CreateAudioStream(spec, spec);
    if (!stream) return NULL;
    if (!SDL_SetAudioStreamGetCallback(stream, callback, NULL) || !io_audio(pull, stream)) {
        SDL_DestroyAudioStream(stream);
        return NULL;
    }
    return stream;
}

#define SDL_OpenAudioDeviceStream(device, spec, callback, user) open_stream(spec, callback)
#define SDL_PauseAudioStreamDevice(stream) io_pause(1)
#define SDL_ResumeAudioStreamDevice(stream) io_pause(0)
#define SDL_DestroyAudioStream(stream) do { io_close_audio(); SDL_DestroyAudioStream(stream); } while (0)
#include <audio.c>

// Only the Windows edition streams external CD tracks through FFmpeg.
AeronAudioDecoder *Aeron_AudioDecoderOpen(AeronVfs *v, AeronVfsRoot r, const char *path) { return NULL; }
AeronAudioDecoder *Aeron_AudioDecoderOpenFile(AeronFile *file, const char *name)
{
    if (file) AeronVfs_Close(file);
    return NULL;
}
void Aeron_AudioDecoderClose(AeronAudioDecoder *d) {}
void Aeron_AudioDecoderGetInfo(const AeronAudioDecoder *d, AeronAudioDecoderInfo *info)
{
    *info = (AeronAudioDecoderInfo){0};
}
size_t Aeron_AudioDecoderRead(AeronAudioDecoder *d, int16_t *pcm, size_t frames) { return 0; }
int Aeron_AudioDecoderSeekUs(AeronAudioDecoder *d, int64_t pos) { return 0; }
