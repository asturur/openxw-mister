#pragma once
#include <aeron/render.h>

extern unsigned gl98_stars;
int gl98_draw_stars(AeronRenderTarget *rt, const AeronPixelLayerDesc *l, const float rgb[3]);
int gl98_layer(const AeronPixelLayerDesc *layer);
void gl98_shutdown(void);
#ifdef XW_CAPTURE
int capture_init(void);
int capture_present(unsigned triangles, int indexed);
void capture_shutdown(void);
#endif
unsigned gl98_take_triangles(void);
int gl98_take_indexed(void);
extern uint64_t gl98_times[5];
extern unsigned gl98_pixels, gl98_updates, gl98_cockpits;
void gl98_panel(const uint32_t *rgba);

// Coordinates exposed to Landru and DirectDraw remain 640x480.
extern int gl98_modern;
extern float gl98_scale;
void gl98_set_modern(int enabled);
int dos_hd_draw(const AeronPixelFrameView *frame, uint32_t *overlay, unsigned *triangles);
void gl98_begin_sky(AeronRenderTarget *rt);
