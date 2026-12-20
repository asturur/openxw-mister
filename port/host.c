#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "io.h"
#include <stdio.h>
#include <aeron/dialog.h>
#include "xw_app/installation.h"
#include "xw_runtime/config/config.h"
#include "xw_runtime/runtime/port.h"
#include "xw_runtime/runtime/presentation.h"
#include "xw_runtime/snapshot/render_snapshot.h"

int Aeron_SetLogicalSize(int w, int h) { return w == 640 && h == 480; }
int Aeron_GetLogicalSize(int *w, int *h)
{
    if (w) *w = 640;
    if (h) *h = 480;
    return 1;
}
int Aeron_GetWindowSize(int *w, int *h) { return Aeron_GetLogicalSize(w, h); }
int Aeron_GetPresentationPixelSize(int *w, int *h) { return Aeron_GetLogicalSize(w, h); }
int Aeron_WarpMouseLogical(int x, int y) { return io_warp(x, y); }
int Aeron_SetRelativeMouseMode(int on)
{
    if (!io_relative(on)) return 0;
    g_aeron.relative_mouse_enabled = on;
    return 1;
}
int Aeron_RelativeMouseMode(void) { return g_aeron.relative_mouse_enabled; }
int Aeron_SetHostCursorVisible(int visible) { return !visible; }
void Aeron_RaiseWindow(void) {}
int Aeron_ShowMessageBox(const AeronMessageBoxOptions *opt, int *selected)
{
    fprintf(stderr, "%s: %s\n", opt->title, opt->message);
    if (opt->button_count != 1) return 0;
    if (selected) *selected = opt->buttons[0].id;
    return 1;
}
AeronRenderSubmission Aeron_SubmitPixelLayer(const AeronPixelLayerDesc *layer)
{
    return io_layer(layer);
}

static int play(int skip)
{
    AeronInputSnapshot *input = &g_aeron.input;
    *input = (AeronInputSnapshot){.window_width = 640, .window_height = 480, .has_focus = 1};
    if (!io_init()) return 1;
    if (!Aeron_AudioInit()) fprintf(stderr, "Audio unavailable\n");
    XwRenderSnapshot_Init();
    XwPort_SetSkipIntro(skip || XwConfig_Settings()->skip_intro);
    int status = 1;
    if (XwPort_Init(0)) {
        g_aeron.last_frame_us = Aeron_NowUs();
        while (!XwPort_ShouldQuit()) {
            Aeron_BeginInputFrame(input);
            if (!io_events(input)) break;
            XwPresentation_MapHostPointer(input);
            uint64_t now = Aeron_NowUs(), elapsed = now - g_aeron.last_frame_us;
            g_aeron.last_frame_us = now;
            XwPort_Tick(elapsed > 250000 ? 250000 : (int32_t)elapsed);
            XwPort_ConsumeSettingsRequest();
            if (XwPort_ShouldQuit()) break;
            XwPresentation_SubmitCursor();
            if (!io_present()) {
                XwPort_Fail("Could not present frame");
                break;
            }
        }
        status = XwPort_GetExitCode();
    }
    XwPort_Shutdown();
    XwRenderSnapshot_Shutdown();
    Aeron_AudioShutdown();
    io_shutdown();
    return status;
}

static int self_test(void)
{
    if (!io_init()) return 1;
    int ok = io_test();
    if (ok) puts("Indexed frame and keyboard edges passed");
    if (Aeron_AudioInit()) {
        int16_t samples[512] = {0};
        AeronAudioStream stream = Aeron_AudioStreamOpen(48000, 2, AERON_PCM_S16, 1024, 1.0f);
        ok = ok && stream && Aeron_AudioStreamWrite(stream, samples, 256) == 256;
        Aeron_AudioStreamPlay(stream);
        for (int i = 0; i < 100 && !Aeron_AudioStreamConsumedFrames(stream); ++i) SDL_Delay(10);
        ok = ok && Aeron_AudioStreamConsumedFrames(stream) == 256;
        Aeron_AudioStreamClose(stream);
        Aeron_AudioShutdown();
        if (ok) puts("Audio callback passed");
    } else ok = 0;
    io_shutdown();
    return !ok;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--self-test")) {
        if (!SDL_Init(0)) return 1;
        int result = self_test();
        SDL_Quit();
        return result;
    }
    const char *data = getenv("XW_DATA"), *user = getenv("XW_USER");
    int check = argc == 2 && !strcmp(argv[1], "--check-installation");
    int skip = argc == 2 && !strcmp(argv[1], "--skip-intro");
    if (!data || !user || (argc > 1 && !check && !skip)) {
        fprintf(stderr, "Set XW_DATA and XW_USER. Usage: openxw [--check-installation|--skip-intro]\n");
        return 2;
    }
    if (!SDL_Init(0)) return 1;
    char error[1024] = {0};
    XwInstallation cd = {0};
    AeronVfs *vfs = AeronVfs_Create(&(AeronVfsConfig){
        .resource_root = "resources", .user_root = user, .asset_root = data });
    XwStorage_Bind(vfs);
    int status = 1;
    if (vfs && XwConfig_Load(vfs, error, sizeof error) &&
        XwInstallation_Open(&cd, XW_GAME_VERSION_94, data, error, sizeof error)) {
        XwStorage_BindInstallations(NULL, cd.vfs, NULL);
        printf("OpenXW: validated 1994 installation at %s\n", cd.root);
        status = check ? 0 : play(skip);
        XwStorage_BindInstallations(NULL, NULL, NULL);
    } else {
        fprintf(stderr, "OpenXW: %s\n", *error ? error : SDL_GetError());
    }
    XwInstallation_Close(&cd);
    XwConfig_Shutdown();
    XwStorage_Bind(NULL);
    AeronVfs_Destroy(vfs);
    SDL_Quit();
    return status;
}
