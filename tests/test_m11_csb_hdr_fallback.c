#include "render_sdl_m11.h"
#include <math.h>
#include "../src/engine/m11_dm1_hdr_display.h"
#include "../src/engine/m11_csb_hdr_display.h"
#include "../src/engine/m11_csb_pq.h"
#include "../src/engine/m11_dm1_pq.h"
#include "../src/engine/m11_dm1_pq_gpu.h"
#include "../src/engine/m11_csb_pq_threads.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if SDL_VERSION_ATLEAST(3, 4, 0)
static int check_upload_pitch(void)
{
    enum { W=65, H=3, ALIGNED=128 };
    uint16_t src[W*H*4];
    uint32_t tight[W*H], padded[ALIGNED*H];
    static M11_PQTable table;
    if (m11_pq_upload_pitch("metal",W)!=W ||
        m11_pq_upload_pitch("direct3d12",W)!=ALIGNED ||
        m11_pq_upload_pitch(NULL,3840)!=3840) return 0;
    for (int i=0;i<W*H;++i) {
        src[4*i]=(uint16_t)(0x3000+i);
        src[4*i+1]=0x3c00;
        src[4*i+2]=0x3800;
        src[4*i+3]=0x3c00;
    }
    memset(padded,0,sizeof(padded));
    m11_pq_prepare(&table,203.0f);
    m11_pq_pack(&table,src,tight,W,H,m11_pq_upload_pitch("metal",W));
    m11_pq_pack(&table,src,padded,W,H,m11_pq_upload_pitch("direct3d12",W));
    for (int y=0;y<H;++y) {
        if (memcmp(tight+y*W,padded+y*ALIGNED,W*sizeof(*tight))) return 0;
        for (int x=W;x<ALIGNED;++x) if (padded[y*ALIGNED+x]) return 0;
    }
    return 1;
}
#endif

static int check_pq_staging(void)
{
    uint8_t page[4*4*4];
    float view[2*2*4];
    uint16_t output[4*4*4], converted[2*2*4];
    static M11_PQTable table;
    enum { W=7680, PITCH=W+64 };
    uint16_t *wide=calloc((size_t)W*2*4,sizeof(*wide));
    uint32_t *packed=calloc((size_t)PITCH*2,sizeof(*packed));
    uint32_t *dispatched=calloc((size_t)PITCH*2,sizeof(*dispatched));
    int ok=0;
    if (!wide || !packed || !dispatched) goto done;
    memset(page,128,sizeof(page));
    for (int i=0;i<16;++i) view[i]=(i%4==0)?2.0f:(i%4==3?1.0f:0.25f);
    if (!m11_csb_pq_page(page,4,4,view,2,2,1,1,output,16) ||
        m11_csb_pq_page(page,4,4,view,2,2,3,1,output,16) ||
        m11_csb_pq_page(page,4,4,view,2,2,1,1,output,15)) goto done;
    m11_csb_pq_float_to_half(view,converted,4);
    if (output[0]!=csb_v22_float_to_half(dm1_modern_srgb8_linear(128)) ||
        output[(1*4+1)*4]!=converted[0] || output[(1*4+1)*4+3]!=0x3c00)
        goto done;
    for (int i=0;i<W*2;++i) {
        wide[4*i]=0x4000;
        wide[4*i+1]=wide[4*i+2]=0x3c00;
        wide[4*i+3]=0x3c00;
    }
    m11_pq_prepare(&table,203.0f);
    /* Exercise 32:9 widths at 1440p and 2160p without allocating a
     * full-height frame. The transport must preserve row padding. */
    const int widths[]={5120,7680};
    for (unsigned i=0;i<sizeof(widths)/sizeof(widths[0]);++i) {
        int width=widths[i], pitch=width+64;
        size_t bytes=(size_t)pitch*2u*sizeof(*packed);
        memset(packed,0,bytes);
        memset(dispatched,0,bytes);
        m11_pq_pack(&table,wide,packed,width,2,pitch);
        m11_csb_pq_pack(&table,wide,dispatched,width,2,pitch);
        if (memcmp(packed,dispatched,bytes) ||
            packed[width-1]!=m11_pq_pixel(&table,wide) ||
            packed[pitch+width-1]!=packed[0] || packed[width]!=0) goto done;
    }
    ok=1;
done:
    free(wide);
    free(packed);
    free(dispatched);
    return ok;
}

/* Use distinct channels and an offset viewport to catch channel swaps,
 * row-stride errors and writes outside the requested destination. */
static int check_pq_page_layout(void)
{
    enum { W=5, H=3, VW=2, VH=2, OX=3, OY=1 };
    uint8_t page[W*H*4];
    float view[VW*VH*4];
    uint16_t output[W*H*4+4];
    for (int i=0;i<W*H;++i) {
        page[4*i]=(uint8_t)(i*13);
        page[4*i+1]=(uint8_t)(255-i*11);
        page[4*i+2]=(uint8_t)(i*7);
        page[4*i+3]=0;
    }
    for (int i=0;i<VW*VH;++i) {
        view[4*i]=0.125f*(i+1);
        view[4*i+1]=1.25f+i;
        view[4*i+2]=0.0625f*i;
        view[4*i+3]=0.25f;
    }
    for (size_t i=0;i<sizeof(output)/sizeof(output[0]);++i) output[i]=0x1234;
    if (m11_csb_pq_page(page,W,H,view,VW,VH,OX+1,OY,output,W*H) ||
        m11_csb_pq_page(page,W,H,view,VW,VH,OX,OY,output,W*H-1)) return 0;
    for (size_t i=0;i<sizeof(output)/sizeof(output[0]);++i)
        if (output[i]!=0x1234) return 0;
    if (!m11_csb_pq_page(page,W,H,view,VW,VH,OX,OY,output,W*H)) return 0;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        int pixel=y*W+x;
        for (int c=0;c<3;++c) {
            uint16_t expected;
            if (x>=OX && y>=OY) {
                int v=((y-OY)*VW+x-OX)*4;
                expected=csb_v22_float_to_half(view[v+c]);
            } else {
                expected=csb_v22_float_to_half(dm1_modern_srgb8_linear(page[4*pixel+c]));
            }
            if (output[4*pixel+c]!=expected) return 0;
        }
        if (output[4*pixel+3]!=0x3c00) return 0;
    }
    for (int i=W*H*4;i<W*H*4+4;++i) if (output[i]!=0x1234) return 0;
    return 1;
}

static int check_display_properties(void)
{
    SDL_PropertiesID props=SDL_CreateProperties();
    SDL_PropertiesID window=SDL_CreateProperties();
    int ok=0;
    if (!props || !window) goto done;
    if (!SDL_SetBooleanProperty(window, SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN, true)) goto done;
    if (!SDL_SetNumberProperty(props,SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER,
                                SDL_COLORSPACE_SRGB_LINEAR) ||
        !SDL_SetBooleanProperty(props,SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN,true) ||
        !SDL_SetFloatProperty(props,SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT,4.0f) ||
        !SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,1.0f)) goto done;
    if (m11_hdr_headroom(window,props)!=4.0f || m11_csb_hdr_renderer_supported(props)) goto done;
    static const SDL_PixelFormat no_float[] = {SDL_PIXELFORMAT_RGBA32, SDL_PIXELFORMAT_UNKNOWN};
    static const SDL_PixelFormat float_formats[] = {SDL_PIXELFORMAT_RGBA64_FLOAT, SDL_PIXELFORMAT_UNKNOWN};
    if (!SDL_SetPointerProperty(props, SDL_PROP_RENDERER_TEXTURE_FORMATS_POINTER, (void *)no_float) ||
        m11_csb_hdr_renderer_supported(props) ||
        !SDL_SetPointerProperty(props, SDL_PROP_RENDERER_TEXTURE_FORMATS_POINTER, (void *)float_formats) ||
        !m11_csb_hdr_renderer_supported(props) ||
        !SDL_SetBooleanProperty(window, SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN, false) ||
        m11_hdr_headroom(window,props)!=0.0f ||
        !SDL_SetBooleanProperty(window, SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN, true)) goto done;
    /* An SDR display may later become HDR without recreating the renderer. */
    if (!SDL_SetBooleanProperty(props, SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN, false) ||
        !m11_csb_hdr_renderer_supported(props) || m11_hdr_headroom(window,props)!=0.0f ||
        !SDL_SetBooleanProperty(props, SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN, true)) goto done;
    if (!SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,0.0f) ||
        m11_hdr_headroom(window,props)!=0.0f) goto done;
    if (!SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,NAN) ||
        m11_hdr_headroom(window,props)!=0.0f) goto done;
    if (!SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,1.0f) ||
        !SDL_SetBooleanProperty(props,SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN,false) ||
        m11_hdr_headroom(window,props)!=0.0f) goto done;
    if (!SDL_SetBooleanProperty(props,SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN,true) ||
        !SDL_SetNumberProperty(props,SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER,
                               SDL_COLORSPACE_SRGB) ||
        m11_hdr_headroom(window,props)!=0.0f || m11_csb_hdr_renderer_supported(props)) goto done;
    ok=1;
done:
    SDL_DestroyProperties(props);
    SDL_DestroyProperties(window);
    return ok;
}

static int check_pq_parallel(void)
{
    enum { W=2051, H=1027, PITCH=2113 };
    size_t count=(size_t)W*H, packed_count=(size_t)PITCH*H;
    uint16_t *src=malloc(count*8u);
    uint32_t *serial=malloc(packed_count*sizeof(*serial));
    uint32_t *parallel=malloc(packed_count*sizeof(*parallel));
    static M11_PQTable table;
    int ok=0;
    if (!src || !serial || !parallel) goto done;
    for (size_t i=0;i<count;++i) {
        /* Repeated rows straddle a worker boundary. Include signed and
         * non-finite half values as well as ordinary linear colors. */
        size_t y=i/W, x=i%W;
        if (y>=H/2-2 && y<=H/2+2) y=H/2;
        src[4*i]=(uint16_t)(x*31u+y*101u);
        src[4*i+1]=(uint16_t)(0x3100u+((y+1u)%1024u));
        src[4*i+2]=(uint16_t)(0x3400u+((x*7u+y)%1024u));
        src[4*i+3]=0x3c00;
    }
    for (int pass=0;pass<2;pass++) {
        memset(serial,0xa5,packed_count*sizeof(*serial));
        memset(parallel,0xa5,packed_count*sizeof(*parallel));
        m11_pq_prepare(&table,pass?80.0f:203.0f);
        /* A sub-two-megapixel image uses the single-worker dispatch.
         * Compare its entire padded output before testing multiple workers. */
        m11_pq_pack(&table,src,serial,W,H/2,PITCH);
        m11_csb_pq_pack(&table,src,parallel,W,H/2,PITCH);
        if (memcmp(serial,parallel,packed_count*sizeof(*serial))) goto done;
        m11_pq_pack(&table,src,serial,W,H,PITCH);
        m11_csb_pq_pack(&table,src,parallel,W,H,PITCH);
        if (memcmp(serial,parallel,packed_count*sizeof(*serial))) goto done;
        for (int y=0;y<H;y++) for (int x=W;x<PITCH;x++)
            if (parallel[(size_t)y*PITCH+x]!=0xa5a5a5a5u) goto done;
    }
    ok=1;
done:
    free(src); free(serial); free(parallel);
    return ok;
}

static int check_pq_avx2(void)
{
#if CSB_PQ_HAS_AVX2
    enum { W=1027, H=71, PITCH=1041 };
    static M11_PQTable table;
    uint16_t *src;
    uint32_t *serial, *vector;
    int ok=0;
    if (!SDL_HasAVX2()) return 1;
    src=malloc((size_t)W*H*8u);
    serial=malloc((size_t)PITCH*H*4u);
    vector=malloc((size_t)PITCH*H*4u);
    if (!src || !serial || !vector) goto done;
    for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
        size_t i=(size_t)y*W+x;
        /* Cover every binary16 bit pattern in each color channel, including
         * negative, nonfinite and subnormal values. Include flat blocks,
         * repeated rows and a width with a scalar tail. */
        unsigned v=(unsigned)((y>=66 && y<=68 ? 67 : y)*W+x);
        if (y>=64 && x%32<8) v=0x3400u;
        src[4*i]=(uint16_t)v;
        src[4*i+1]=(uint16_t)(v*40503u+17u);
        src[4*i+2]=(uint16_t)(v*25173u+91u);
        src[4*i+3]=0x3c00;
    }
    for (int white=0;white<3;++white) {
        m11_pq_prepare(&table,white==0?80.0f:white==1?203.0f:1000.0f);
        for (int width=1;width<=W;width=width<17?width+1:W) {
            memset(serial,0xa5,(size_t)PITCH*H*4u);
            memset(vector,0xa5,(size_t)PITCH*H*4u);
            /* A packed input has the selected width as its row stride. */
            m11_pq_pack(&table,src,serial,width,H,PITCH);
            m11_csb_pq_pack_avx2(&table,src,vector,width,H,PITCH);
            if (memcmp(serial,vector,(size_t)PITCH*H*4u)) goto done;
            if (width==W) break;
        }
    }
    ok=1;
done:
    free(src); free(serial); free(vector);
    return ok;
#else
    return 1;
#endif
}

int main(int argc, char **argv)
{
    unsigned char page[4 * 4 * 4];
    float viewport[2 * 2 * 4] = {0};
    uint16_t half[2 * 2 * 4] = {0};
    int w = 0, h = 0, result = 1;
    if (
#if SDL_VERSION_ATLEAST(3, 4, 0)
        !check_upload_pitch() ||
#endif
        !check_display_properties() || !check_pq_staging() || !check_pq_page_layout() ||
        !check_pq_parallel() || !check_pq_avx2()) return 1;
    memset(page, 127, sizeof(page));
    int fallback=argc==2 && !strcmp(argv[1],"--native-fallback");
    int native=fallback || (argc==2 && !strcmp(argv[1],"--native"));
    SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "FIRESTAFF_CSB_HDR10",
                               native?"pq":"1", true);
    M11_Render_SetBackendPreference(native?0:1);
    if (M11_Render_InitWithWindowMode(320, 200, M11_SCALE_STRETCH,
                                      M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK)
        return 1;
    if (native) {
        float range=M11_Render_CsbHdrHeadroom();
        /* The dummy video driver cannot advertise a physical HDR display.
         * An explicit PQ request must still leave SDR presentation usable. */
        if (fallback && range!=0.0f) goto done;
        if (range>1.0f && !M11_Render_PresentCsbHdrFullHalf(half,2,2)) goto done;
        if (M11_Render_PresentRGBA(page,4,4)!=M11_RENDER_OK) goto done;
        result=0;
        goto done;
    }
    if (M11_Render_CsbHdrHeadroom() != 0.0f ||
        M11_Render_PresentCsbHdr(page, 4, 4, viewport, 2, 2, 1, 1) ||
        M11_Render_PresentCsbHdr(NULL, 4, 4, viewport, 2, 2, 1, 1) ||
        M11_Render_PresentCsbHdrFull(viewport, 2, 2) ||
        M11_Render_PresentCsbHdrFull(NULL, 2, 2) ||
        M11_Render_PresentCsbHdrFullHalf(half, 2, 2) ||
        M11_Render_PresentCsbHdrFullHalf(NULL, 2, 2) ||
        M11_Render_PresentRGBA(page, 4, 4) != M11_RENDER_OK)
        goto done;
    if (!M11_Render_GetPresentedRGBA(&w, &h) || w != 4 || h != 4) goto done;
    result = 0;
done:
    M11_Render_Shutdown();
    if (!result) puts(native ? "CSB HDR requested; SDR presentation restored" :
        "CSB HDR unavailable on software renderer; SDR presentation retained");
    return result;
}
