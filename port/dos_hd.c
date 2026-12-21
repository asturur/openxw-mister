// Fixed-function DOS flight. Keep the engine's object poses, lighting,
// visibility, palette, cockpit masks and sprite pass. Reproject mesh vertices
// from eye space before integer VGA rounding and draw them at output resolution.
#include "gl98.h"
#include "effects.h"
#include "xw_remaster/dos_mesh_internal.h"
#include "xw_remaster/render_math.h"
#include "xw/render/flight_view.h"
#include "xw_dos94/render/display.h"
#include "xw_dos94/render/trace2.h"
#include "xw_runtime/storage/dos94_assets.h"
#include <pinedra_gl.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

typedef struct { float position[4]; AeronPaletteEntry color; } Point;
typedef struct { uint8_t material; bool smooth; } Face;
enum { CAP = 49152 };
static Point points[CAP];
static uint8_t indices[CAP];
static Face faces[128][256];
static uint8_t covered[64000], original[64000];
static unsigned used;
static int collecting, ready;
static uint8_t background;
static Dos94Display *owner;
static XwLayoutTransform layout;

void __real_Dos94_Xw_updatescreen(void);
void __wrap_Dos94_Xw_updatescreen(void)
{
    owner = Dos94_display;
    ready = used = 0;
    collecting = gl98_modern && owner && owner->ready;
    if (collecting) {
        XwRenderMath_Layout(320,200,960,720,&layout);
        memset(faces, 0, sizeof faces);
        memset(covered, 0, sizeof covered);
    }
    __real_Dos94_Xw_updatescreen();
    collecting = 0;
}

void __real_Dos94_TRACE2_drawface(Dos94MeshProjection *, Dos94Lighting *, const Dos94FaceView *,
                                  Dos94RasterObject *, uint8_t);
void __wrap_Dos94_TRACE2_drawface(Dos94MeshProjection *p, Dos94Lighting *light, const Dos94FaceView *face,
                                  Dos94RasterObject *obj, uint8_t id)
{
    __real_Dos94_TRACE2_drawface(p, light, face, obj, id);
    if (!collecting || p->failed) return;
    unsigned n = face->vertexCount;
    const uint8_t *stream = Dos94Assets_Data(face->stream);
    if (!stream || n < 3 || n > 128 || face->stream.size < 2*n+2 || used+3*(n-2)>CAP) return;
    unsigned slot = obj-owner->raster.objects;
    if (slot>=128) return;
    uint8_t material = obj->material[id];
    bool smooth = obj->gouraud[id];
    if (!material || (smooth && material>39)) return;
    Point poly[128];
    uint8_t colors[128];
    float uv[128][2];
    for (unsigned i=0; i<n; ++i) {
        unsigned v = stream[1+2*i];
        if (v>=p->mesh.vertexCount) return;
        Dos94EyePoint eye = p->eyeVertices[v];
        // Near-plane crossings are retained by the clipped legacy pass.
        if (eye.z<=0) return;
        float z = eye.z, focal = 256.f/z;
        float x = g_flightVpX+g_flightVpCenterX + eye.x*focal;
        float y = g_flightVpY+g_flightVpCenterY+g_projOffsetY + eye.y*(focal*(0xE8BA/65536.f));
        if (fabsf(x)>2048 || fabsf(y)>2048) return;
        XwRenderMath_LayoutPoint(&layout,.5f,.5f,x,y,&uv[i][0],&uv[i][1]);
        poly[i] = (Point){{uv[i][0],uv[i][1],z/(z+32768.f),1.f},{0}};
        colors[i] = material;
        if (smooth) {
            unsigned shade = 15-(((uint16_t)light->vertexLight[v]>>11)&15);
            colors[i] = owner->raster.materialColors[16*(material-1)+shade];
        }
    }
    // OpenXW Modern preserves concavities and winding. The largest DOS
    // vertex list fits entirely in this scratch array, with no heap traffic.
    uint32_t tri[3*(128-2)];
    XwDosMeshBuild build={.indices=tri,.index_capacity=sizeof tri/sizeof tri[0]};
    if (!XwDosMesh_Triangulate(uv,n,0,&build) || !build.index_count) return;
    if(fx_enabled(FX_EXHAUST) && colors[0]>=244 && colors[0]<=246) {
        float x=0,y=0,z=0;
        for(unsigned i=0;i<n;i++) {
            x+=uv[i][0]; y+=uv[i][1]; z+=poly[i].position[2];
        }
        x/=n; y/=n;
        fx_exhaust(x,y,z/n,hypotf(uv[0][0]-x,uv[0][1]-y)*2.5f,colors[0]);
    }
    faces[slot][id]=(Face){material,smooth};
    for (unsigned j=0; j<build.index_count; ++j) {
        points[used] = poly[tri[j]];
        indices[used++] = colors[tri[j]];
    }
}

void dos_hd_span(unsigned row, unsigned start, unsigned end, unsigned current, unsigned id)
{
    if (!collecting || start>=end || end>g_flightVpWidth || row>=g_flightVpHeight || current>=128) return;
    unsigned offset=g_flightVpBaseOffset+row*320+start;
    if (offset+end-start>sizeof covered) return;
    if (current) {
        Dos94RasterObject *obj=owner->raster.objectById[current];
        if (!obj || id>=256) return;
        Face *f=&faces[obj-owner->raster.objects][id];
        // Markings temporarily substitute a material during the sweep.
        if (!f->material || f->material!=obj->material[id] || f->smooth!=obj->gouraud[id]) return;
    }
    memset(covered+offset, current ? 2 : 1, end-start);
}

void __real_Dos94_XTRANS2_drawxtrans(void);
void __wrap_Dos94_XTRANS2_drawxtrans(void)
{
    __real_Dos94_XTRANS2_drawxtrans();
    if (!collecting || (!used && !fx_enabled(FX_STARS) && !fx_enabled(FX_HYPER) &&
                         !fx_enabled(FX_SMOOTH))) return;
    background=owner->raster.backgroundColor;
    // Preserve the swept color under later star, laser, bracket and HUD writes.
    memcpy(original,owner->screen,sizeof original);
    ready=1;
}

int dos_hd_draw(const AeronPixelFrameView *frame, uint32_t *overlay, unsigned *triangles)
{
    if (!gl98_modern || !ready || !Dos94_display || owner!=Dos94_display ||
        frame->pixels!=owner->published) return 0;
    const uint8_t *src=frame->pixels;
    const AeronPaletteEntry *palette=frame->palette;
    // Build the static filter once per cockpit. Apply it in the existing
    // palette expansion, leaving live instruments and the sky untouched.
    static uint32_t base[64000],filtered[64000],revision;
    static const Dos94Display *view;
    int smooth=fx_enabled(FX_SMOOTH);
    if(!smooth) view=NULL;
    if(smooth && (view!=owner || revision!=owner->viewportGeneration)) {
        view=owner;
        revision=owner->viewportGeneration;
        for(unsigned i=0;i<64000;i++) {
            if(covered[i]) base[i]=0;
            else memcpy(base+i,palette+src[i],4);
        }
        memcpy(filtered,base,sizeof base);
        fx_smooth(filtered,320,200);
    }
    for (unsigned i=0; i<64000; ++i) {
        uint8_t c=src[i];
        if ((covered[i]==1 && c==background) || (covered[i]==2 && c==original[i])) overlay[i]=0;
        else {
            memcpy(overlay+i,palette+c,4);
            if(smooth && !covered[i] && overlay[i]==base[i]) overlay[i]=filtered[i];
        }
    }
    if(fx_enabled(FX_STARS)) {
        const Dos94Sky *sky=&owner->sky;
        for(unsigned i=0;i<sky->previousCount;i++) {
            unsigned at=sky->previous[i];
            if(at>=64000 || !covered[at] || src[at]<248) continue;
            fx_star((at%320+.5f)*3,(at/320+.5f)*3.6f,palette[src[at]].g);
        }
    }
    for (unsigned i=0; i<used; ++i) points[i].color=palette[indices[i]];
    if(fx_enabled(FX_LIGHTS) || fx_enabled(FX_SPECULAR)) {
        for(unsigned i=0;i<used;i+=3) {
            Point *a=points+i;
            fx_shade(a[0].position,a[1].position,a[2].position,
                (uint8_t *)&a[0].color,(uint8_t *)&a[1].color,(uint8_t *)&a[2].color,1);
        }
    }
    AeronPaletteEntry bg=palette[background];
    glClearColor(bg.r/255.f,bg.g/255.f,bg.b/255.f,1.f);
    glDepthMask(GL_TRUE);
    glClearDepthf(1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    fx_sky();
    glDepthMask(GL_TRUE);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(4, GL_FLOAT, sizeof(Point), points->position);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(Point), &points->color);
    if(used) glDrawArrays(GL_TRIANGLES, 0, used);
    fx_draw_glows(1);
    glEnable(GL_TEXTURE_2D);
    *triangles=used/3;
    return 1;
}
