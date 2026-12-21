// The original composite locks the whole back buffer, reads it back and writes
// it back every frame. Decode the same cockpit spans as coverage for DirectDraw.
#include "xw/render/flight_view.h"
#include "xw/flight/fediskio.h"
#include "xw/flight/flight_display.h"
#include "xw/flight/hud/panel.h"
#include "xw_runtime/snapshot/render_capture.h"
#include <aeron/compat/host.h>
#include <string.h>
#include "hud.h"

HRESULT __real_FlightView_CompositeMaskedSoftwareSurface(void);

HRESULT __wrap_FlightView_CompositeMaskedSoftwareSurface(void)
{
    static uint8_t coverage[640 * 480];
    int w = g_surfaceWidth, h = g_surfaceHeight;
    if (!g_flightAuxBuffer || w <= 0 || h <= 0 || w > 640 || h > 480 ||
        g_flightVpX > w || g_flightVpWidth > w - g_flightVpX ||
        g_flightVpY > h || g_flightVpHeight > h - g_flightVpY)
        return __real_FlightView_CompositeMaskedSoftwareSurface();

    static unsigned revision;
    static int cached_w, cached_h;
    if (revision != hud_revision || w != cached_w || h != cached_h) {
        revision = hud_revision;
        cached_w = w;
        cached_h = h;
        const uint8_t *mask = (const uint8_t *)g_flightAuxBuffer + (uint16_t)g_viewportSpanMaskOffset;
        memset(coverage, 255, w * h);
        for (unsigned y = 0; y < g_flightVpHeight; ++y) {
            uint8_t *row = coverage + (g_flightVpY + y) * w + g_flightVpX;
            int flag = (int8_t)*mask++;
            for (int x = 0; x < g_flightVpWidth; flag = -flag) {
                int length = *mask++;
                if (!length) {
                    length = *mask++;
                    if (!length) length = *mask++ + FLIGHT_VIEW_MASK_LONG_BASE;
                    length += FLIGHT_VIEW_MASK_EXTENDED_BASE;
                }
                if (length > g_flightVpWidth - x) length = g_flightVpWidth - x;
                if (flag >= 0) memset(row + x, 0, length);
                x += length;
            }
        }
    }
    if (!AeronDx5_ComposeSurfaceOverRenderTarget(g_flightBackBuffer,
            (g_flightDisplayWidth - w) / 2, (g_flightDisplayHeight - h) / 2,
            g_flightOffscreenSurface, coverage, w))
        return __real_FlightView_CompositeMaskedSoftwareSurface();
    XwRenderCapture_CompleteHudComposite(1);
    return DX_DD_OK;
}
