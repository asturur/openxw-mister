// DirectDraw synchronizes both copies on clear, then the original game
// locks the back buffer just to plot stars. Keep the CPU writes for reads
// and submit their coordinates instead of uploading the 640x480 surface.
#include "gl98.h"
#include "effects.h"
#include "compat/internal.h"
#include "xw/render/flight_starfield.h"
#include "xw/render/flight_view.h"
#include "xw/render/renderer.h"
#include "xw_runtime/platform/classic_surfaces.h"
#include <pinedra_gl.h>

typedef struct {
    float xyzw[4];
    uint8_t rgba[4];
} Star;
static Star points[FLIGHT_STARFIELD_STAR_COUNT];
static unsigned count;
static uint8_t sparkle[FLIGHT_STARFIELD_STAR_COUNT];
static AeronRenderTarget *destination;
static AeronPixelFrameView source;
unsigned gl98_stars;

void __real_FlightStarfield_Render(void);
void __wrap_FlightStarfield_Render(void)
{
    destination = NULL;
    count = 0;
    DDrawSurfaceShim *s = (DDrawSurfaceShim *)g_flightBackBuffer;
    if (g_useHardware3D && g_surfaceLockCount == 1 && g_flightVpWidth &&
        XwDisplay_RenderSurface() == XW_RENDER_SURFACE_BACK && s &&
        s->kind == DDSHIM_RENDER_TARGET && !s->cpu_dirty && !s->gpu_dirty &&
        (s->format == AERON_PIXEL_FORMAT_RGB565 || s->format == AERON_PIXEL_FORMAT_RGB555) &&
        AeronSurface_GetFrameView(s->cpu, &source) && source.pixels == g_flightSwFramebufferBase)
        destination = s->rt;
    __real_FlightStarfield_Render();
}

void gl98_star(int x, int y, unsigned c, unsigned id)
{
    if (!destination) return;
    if (count == FLIGHT_STARFIELD_STAR_COUNT) {
        destination = NULL;
        return;
    }
    int six = source.format == AERON_PIXEL_FORMAT_RGB565;
    unsigned r = (c >> (10+six)) & 31, g = (c >> 5) & (six ? 63 : 31);
    // A stable subset of stars gets a larger halo. The DX5 palette can
    // assign the same brightness to every point. Use the original star ID
    // so camera motion and clipping never change which ones stand out.
    unsigned rank=(id*2654435761u)>>24;
    sparkle[count]=rank<40 ? 88+rank*3 : 0;
    points[count++] = (Star){{x + .5f, y + .5f, 0, 1},
        {r*255/31, g*255/(six ? 63 : 31), (c & 31)*255/31, 255}};
}

int gl98_draw_stars(AeronRenderTarget *rt, const AeronPixelLayerDesc *l, const float rgb[3])
{
    if (!destination || rt != destination) return 0;
    destination = NULL;
    // Exactly one unlock must have occurred. Other CPU writers, partial
    // blits or a changed surface all use the ordinary full writeback.
    const AeronPixelFrameView *f = &l->frame;
    if (f->pixels != source.pixels || f->generation != (uint32_t)(source.generation + 1) ||
        f->width != source.width || f->height != source.height || f->format != source.format ||
        l->logical_rect.x || l->logical_rect.y || l->blend_mode != AERON_LAYER_BLEND_OPAQUE ||
        l->color_key_enabled || l->coverage) return 0;
    // Flight clears the next buffer before swapping. Repeat that clear
    // here so a discarded frame also starts with the original sky color.
    gl98_begin_sky(rt);
    glClearColor(rgb[0], rgb[1], rgb[2], 1);
    glClear(GL_COLOR_BUFFER_BIT);
    if (gl98_scale!=1) {
        if(fx_enabled(FX_STARS))
            for(unsigned i=0;i<count;i++)
                if(sparkle[i])
                    fx_star(points[i].xyzw[0]*gl98_scale,points[i].xyzw[1]*gl98_scale,sparkle[i]);
        fx_sky();
    }
    if (!count) return 1;
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_BLEND);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    if (gl98_scale != 1) for (unsigned i = 0; i < count; ++i) {
        points[i].xyzw[0] *= gl98_scale;
        points[i].xyzw[1] *= gl98_scale;
    }
    glVertexPointer(4, GL_FLOAT, sizeof(Star), points->xyzw);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(Star), points->rgba);
    glPointSize(1);
    glDrawArrays(GL_POINTS, 0, count);
    glEnable(GL_TEXTURE_2D);
    gl98_stars += count;
    return 1;
}
