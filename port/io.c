// The board side of the host uses Pinedra SDL2 exclusively.
#include "io.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_GameController *pad;
static SDL_AudioDeviceID device;
static SDL_Texture *screen, *overlay;
static int ow, oh;

int io_init(void)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) < 0) goto fail;
    window = SDL_CreateWindow("OpenXW", 0, 0, 640, 480, 0);
    if (!window) goto fail;
    int dummy = !strcmp(SDL_GetCurrentVideoDriver(), "dummy");
    renderer = SDL_CreateRenderer(window, -1, dummy ? SDL_RENDERER_SOFTWARE :
                                  SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) goto fail;
    screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, 320, 200);
    if (!screen) goto fail;
    SDL_SetTextureScaleMode(screen, SDL_ScaleModeNearest);
    SDL_ShowCursor(SDL_DISABLE);
    SDL_StartTextInput();
    return 1;
fail:
    fprintf(stderr, "OpenXW SDL2: %s\n", SDL_GetError());
    io_shutdown();
    return 0;
}

void io_shutdown(void)
{
    if (pad) SDL_GameControllerClose(pad);
    SDL_DestroyTexture(overlay);
    SDL_DestroyTexture(screen);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

int io_audio(void (*callback)(void *, uint8_t *, int), void *data)
{
    SDL_AudioSpec want = {.freq = 48000, .format = AUDIO_S16SYS, .channels = 2,
                          .samples = 1024, .callback = callback, .userdata = data};
    device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (!device) fprintf(stderr, "OpenXW audio: %s\n", SDL_GetError());
    return device != 0;
}
void io_close_audio(void) { if (device) SDL_CloseAudioDevice(device); device = 0; }
int io_pause(int paused) { SDL_PauseAudioDevice(device, paused); return device != 0; }

int io_layer(const AeronPixelLayerDesc *layer)
{
    const AeronPixelFrameView *f = &layer->frame;
    AeronRectI r = layer->logical_rect;
    SDL_Rect dst = {r.x, r.y, r.width, r.height};
    if (f->format == AERON_PIXEL_FORMAT_INDEX8 && f->width == 320 && f->height == 200 && f->palette) {
        // Landru and DOS flight both present the same VGA mode. Expand at
        // source resolution and let the driver stretch it to 4:3.
        uint32_t colors[256];
        for (int i = 0; i < 256; ++i) {
            AeronPaletteEntry p = f->palette[i];
            colors[i] = 0xff000000u | (p.b << 16) | (p.g << 8) | p.r;
        }
        void *pixels;
        int pitch;
        if (SDL_LockTexture(screen, NULL, &pixels, &pitch)) return 0;
        for (int y = 0; y < 200; ++y) {
            uint32_t *out = (uint32_t *)((uint8_t *)pixels + y * pitch);
            const uint8_t *in = (const uint8_t *)f->pixels + y * f->pitch;
            for (int x = 0; x < 320; ++x) out[x] = colors[in[x]];
        }
        SDL_UnlockTexture(screen);
        return SDL_RenderCopy(renderer, screen, NULL, &dst) == 0;
    }
    if (f->format != AERON_PIXEL_FORMAT_RGBA8888) {
        fprintf(stderr, "Unsupported layer %d (%dx%d)\n", f->format, f->width, f->height);
        return 0;
    }
    if (!overlay || ow != f->width || oh != f->height) {
        SDL_DestroyTexture(overlay);
        ow = f->width;
        oh = f->height;
        overlay = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, ow, oh);
        if (!overlay) return 0;
    }
    SDL_SetTextureBlendMode(overlay, layer->blend_mode == AERON_LAYER_BLEND_OPAQUE ?
                            SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
    return !SDL_UpdateTexture(overlay, NULL, f->pixels, f->pitch) && !SDL_RenderCopy(renderer, overlay, NULL, &dst);
}

int io_present(void)
{
    SDL_RenderPresent(renderer);
    return SDL_RenderClear(renderer) == 0;
}
int io_warp(int x, int y) { SDL_WarpMouseInWindow(window, x, y); return 1; }
int io_relative(int on) { return !SDL_SetRelativeMouseMode(on ? SDL_TRUE : SDL_FALSE); }

static void controller(AeronControllerSnapshot *p)
{
    if (pad && !SDL_GameControllerGetAttached(pad)) {
        SDL_GameControllerClose(pad);
        pad = NULL;
        memset(p, 0, sizeof *p);
    }
    // Pinedra assigns player one to slot zero.
    if (!pad && SDL_NumJoysticks() > 0 && SDL_IsGameController(0)) {
        pad = SDL_GameControllerOpen(0);
        if (!pad) return;
        p->connected = 1;
        p->kind = AERON_CONTROLLER_KIND_GAMEPAD;
        p->instance_id = 1;
        strcpy(p->name, "MiSTer player 1");
        SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(SDL_GameControllerGetJoystick(pad)), p->guid, sizeof p->guid);
        p->gamepad_available_axes = (1u << 6) - 1;
        p->gamepad_available_buttons = (1u << 15) - 1;
    }
    if (!pad) return;
    uint32_t buttons = 0;
    for (int i = 0; i < 15; ++i) buttons |= (uint32_t)SDL_GameControllerGetButton(pad, i) << i;
    p->gamepad_pressed_buttons = buttons & ~p->gamepad_buttons;
    p->gamepad_released_buttons = p->gamepad_buttons & ~buttons;
    p->gamepad_buttons = buttons;
    for (int i = 0; i < 6; ++i) p->gamepad_axes[i] = SDL_GameControllerGetAxis(pad, i);
}

int io_events(AeronInputSnapshot *in)
{
    SDL_Event e;
    AeronMouseSnapshot *m = &in->mouse;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT: return 0;
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            unsigned k = e.key.keysym.scancode, mod = e.key.keysym.mod;
            int down = e.type == SDL_KEYDOWN;
            if (down && k == SDL_SCANCODE_F4 && (mod & KMOD_ALT)) return 0;
            if (k >= AERON_KEY_COUNT) break;
            if (down) {
                if (!in->key_down[k]) in->key_pressed[k] = 1;
                in->key_typed[k]++;
                if (mod & KMOD_ALT) in->key_alt_typed[k]++;
            } else in->key_released[k] = 1;
            in->key_down[k] = down;
            uint8_t mods = (mod & KMOD_SHIFT ? AERON_KEY_MOD_SHIFT : 0) | (mod & KMOD_CTRL ? AERON_KEY_MOD_CTRL : 0)
                         | (mod & KMOD_ALT ? AERON_KEY_MOD_ALT : 0) | (mod & KMOD_GUI ? AERON_KEY_MOD_GUI : 0);
            if (in->key_event_count < AERON_KEY_EVENT_CAPACITY)
                in->key_events[in->key_event_count++] = (AeronKeyEvent){{k, mods}, down, e.key.repeat};
            else in->key_events_overflow = 1;
            break;
        }
        case SDL_TEXTINPUT:
            SDL_strlcat(in->text, e.text.text, sizeof in->text);
            in->text_length = strlen(in->text);
            break;
        case SDL_MOUSEMOTION:
            m->raw_x = e.motion.x;
            m->raw_y = e.motion.y;
            m->relative_x += e.motion.xrel;
            m->relative_y += e.motion.yrel;
            m->buttons = e.motion.state;
            break;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: {
            if (!e.button.button || e.button.button > 32) break;
            uint32_t bit = 1u << (e.button.button - 1);
            m->raw_x = e.button.x;
            m->raw_y = e.button.y;
            if (e.type == SDL_MOUSEBUTTONDOWN) {
                m->buttons |= bit;
                m->pressed_buttons |= bit;
                if (e.button.clicks > 1) m->double_clicked_buttons |= bit;
            } else {
                m->buttons &= ~bit;
                m->released_buttons |= bit;
            }
            break;
        }
        case SDL_MOUSEWHEEL:
            m->wheel_x += e.wheel.x;
            m->wheel_y += e.wheel.y;
            break;
        }
    }
    controller(&in->controllers[0]);
    return 1;
}

// Exercise the actual streaming texture, scale and button edges on SDL's dummy driver.
int io_test(void)
{
    static uint8_t src[200][320];
    static uint32_t pixels[480][640];
    static AeronPaletteEntry palette[256];
    palette[1] = (AeronPaletteEntry){0x1a, 0x37, 0x60, 255};
    src[199][319] = 1;
    AeronPixelLayerDesc layer = {
        .frame = {.pixels = src, .palette = palette, .pitch = 320, .width = 320,
                  .height = 200, .bpp = 8, .format = AERON_PIXEL_FORMAT_INDEX8},
        .logical_rect = {0, 0, 640, 480}
    };
    if (!io_layer(&layer) || SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ABGR8888,
                                                 pixels, sizeof pixels[0])) return 0;
    SDL_Event event = {.type = SDL_KEYDOWN};
    event.key.keysym.scancode = SDL_SCANCODE_SPACE;
    SDL_PushEvent(&event);
    event.type = SDL_KEYUP;
    SDL_PushEvent(&event);
    AeronInputSnapshot input = {0};
    return pixels[479][639] == 0xff60371a && pixels[0][0] == 0xff000000 && io_present() &&
           io_events(&input) && input.key_pressed[AERON_KEY_SPACE] && input.key_released[AERON_KEY_SPACE] &&
           !input.key_down[AERON_KEY_SPACE];
}
