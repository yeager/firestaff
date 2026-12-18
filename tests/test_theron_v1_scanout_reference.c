#include "theron_v1_vdc_vce_frame.h"
#include "theron_v1_viewport_native_frame.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The Python driver authenticates the private capture before this runs. */
static bool read_exact(const char *path, void *data, size_t size)
{
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    bool ok=fread(data,1,size,f)==size && fgetc(f)==EOF;
    fclose(f);
    return ok;
}

static bool path_for(char out[4096],const char *prefix,const char *suffix)
{
    int n=snprintf(out,4096,"%s.%s",prefix,suffix);
    return n>=0 && n<4096;
}

static bool check_viewport(const uint32_t *pixels)
{
    Theron_V1_Viewport *vp=calloc(1,sizeof *vp);
    if (!vp) return false;
    vp->fb.data=malloc(1);
    if (!vp->fb.data) { free(vp); return false; }
    vp->initialized=1;
    bool ok=theron_vp_publish_native_scanout(vp,pixels,320,64000,320,200);
    if (ok) {
        for (unsigned i=0;i<64000;++i) {
            unsigned slot=vp->fb.data[i];
            if (slot>=vp->host_palette_source_count ||
                vp->palette.entries[vp->host_palette_source_indices[slot]].rgba!=pixels[i]) {
                ok=false; break;
            }
        }
    }
    /* Reject invalid input and a valid-color set too large for the host.
     * The previously published frame must remain intact. */
    uint8_t *previous=vp->fb.data;
    uint32_t invalid=0, colors[257];
    for (unsigned i=0;i<257;++i) colors[i]=tqr_bgr333_to_rgba((uint16_t)i);
    if (theron_vp_publish_native_scanout(vp,&invalid,1,1,1,1) ||
        theron_vp_publish_native_scanout(vp,colors,257,257,257,1) ||
        theron_vp_publish_native_scanout(vp,pixels,320,63999,320,200) ||
        vp->fb.data!=previous) ok=false;
    free(vp->fb.data); free(vp);
    return ok;
}

int main(int argc,char **argv)
{
    if (argc!=3) return 2;
    static Theron_V1_VdcDevice vdc;
    TheronV1VcePalettePorts vce;
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    char path[4096];
    if (!path_for(path,argv[1],"sat") || !read_exact(path,vdc.sat,sizeof vdc.sat) ||
        !path_for(path,argv[1],"vce") || !read_exact(path,vce.colors,sizeof vce.colors) ||
        !path_for(path,argv[1],"vram-lines")) return 1;
    FILE *lines=fopen(path,"rb");
    unsigned char *surface=malloc(512u*242u*4u);
    uint32_t *staging=malloc(320u*200u*sizeof *staging);
    uint32_t *published=malloc(320u*200u*sizeof *published);
    int result=1;
    if (!lines || !surface || !staging || !published ||
        !read_exact(argv[2],surface,512u*242u*4u)) goto done;
    vdc.ports.registers[5]=0xc8;
    vdc.ports.registers[9]=0x5a;
    TheronV1VceScanFrame scan={0};
    if (!theron_v1_vce_scan_begin(&scan,staging,320,64000,320,200)) goto done;
    for (unsigned y=0;y<200;++y) {
        if (fread(vdc.vram,1,sizeof vdc.vram,lines)!=sizeof vdc.vram ||
            !theron_v1_vce_scan_line(&scan,&vdc,&vce,0,(uint16_t)y)) goto done;
    }
    if (fgetc(lines)!=EOF || !theron_v1_vce_scan_finish(&scan) ||
        !theron_v1_vce_scan_publish(&scan,published,320,64000))
        goto done;
    /* The authentic frame also renders with an unrelated VRAM word unknown.
     * This exercises the fetch guard against each captured scanline. */
    if (!theron_v1_vdc_device_mark_unavailable(&vdc,0x7fff,1)) goto done;
    rewind(lines);
    TheronV1VceScanFrame guarded={0};
    uint32_t *guard_pixels=malloc(64000u*sizeof *guard_pixels);
    if (!guard_pixels) goto done;
    bool guard_ok=theron_v1_vce_scan_begin(&guarded,guard_pixels,320,64000,320,200);
    for (unsigned y=0;guard_ok && y<200;++y)
        guard_ok=fread(vdc.vram,1,sizeof vdc.vram,lines)==sizeof vdc.vram &&
            theron_v1_vce_scan_line(&guarded,&vdc,&vce,0,(uint16_t)y);
    guard_ok=guard_ok && theron_v1_vce_scan_finish(&guarded) &&
        !memcmp(guard_pixels,published,64000u*sizeof *published);
    free(guard_pixels);
    if (!guard_ok) goto done;
    unsigned mismatches=0;
    for (unsigned y=0;y<200;++y) for (unsigned x=0;x<320;++x) {
        const unsigned char *s=surface+4u*((y+23u)*512u+x+10u);
        unsigned rgb=s[0]|(unsigned)s[1]<<8u|(unsigned)s[2]<<16u;
        if ((published[y*320u+x]&0xffffffu)!=rgb) ++mismatches;
    }
    printf("US frame 2951 scanline mismatches: %u/64000\n",mismatches);
    result=(mismatches || !check_viewport(published))?1:0;
done:
    if (lines) fclose(lines);
    free(published);free(staging);free(surface);
    return result;
}
