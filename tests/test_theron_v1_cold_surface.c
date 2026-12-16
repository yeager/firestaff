#include "theron_v1_vdc_device.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The Python driver authenticates the complete capture before invoking
 * this test. All multibyte capture fields are little endian. */
static unsigned char *read_capture(const char *prefix, const char *suffix, size_t size)
{
    char path[2048];
    if (snprintf(path,sizeof path,"%s.%s",prefix,suffix)<0 ||
        strlen(prefix)+strlen(suffix)+2>sizeof path) return NULL;
    FILE *f=fopen(path,"rb");
    unsigned char *bytes=malloc(size);
    if (!f || !bytes || fread(bytes,1,size,f)!=size || fgetc(f)!=EOF) {
        if (f) fclose(f);
        free(bytes);
        return NULL;
    }
    fclose(f);
    return bytes;
}

static unsigned word(const unsigned char *p)
{
    return (unsigned)p[0] | (unsigned)p[1]<<8;
}

int main(int argc,char **argv)
{
    if (argc!=2) return 2;
    const char *prefix=argv[1];
    unsigned char *vram=read_capture(prefix,"vram",65536);
    unsigned char *sat=read_capture(prefix,"sat",512);
    unsigned char *vce=read_capture(prefix,"vce",1024);
    unsigned char *surface=read_capture(prefix,"surface",512u*242u*4u);
    unsigned char *state=read_capture(prefix,"vdc-state",
        sizeof("FIRESTAFF_THERON_VDC_STATE_V1\nvdc=0 bxr=0000 byr=0000 mwr=005a hsr=0503 hdr=0327 vsr=2302 vdr=00c7 vcr=00e2 cr=00c8\n")-1);
    static const char expected_state[]=
        "FIRESTAFF_THERON_VDC_STATE_V1\nvdc=0 bxr=0000 byr=0000 mwr=005a hsr=0503 hdr=0327 vsr=2302 vdr=00c7 vcr=00e2 cr=00c8\n";
    Theron_V1_VdcDevice *vdc=malloc(sizeof *vdc);
    uint16_t *pixels=malloc(320u*200u*sizeof *pixels);
    int result=1;
    if (!vram || !sat || !vce || !surface || !state || !vdc || !pixels ||
        memcmp(state,expected_state,sizeof expected_state-1)) goto done;
    theron_v1_vdc_device_init(vdc);
    memcpy(vdc->vram,vram,65536);
    memcpy(vdc->sat,sat,512);
    vdc->ports.registers[5]=0x00c8;
    vdc->ports.registers[7]=0;
    vdc->ports.registers[8]=0;
    vdc->ports.registers[9]=0x005a;
    if (!theron_v1_vdc_device_render_frame(vdc,0,0,320,200,pixels,320,320u*200u))
        goto done;
    size_t mismatches=0;
    for (unsigned y=0;y<200;++y) for (unsigned x=0;x<320;++x) {
        if (pixels[y*320u+x]>=512u) goto done;
        unsigned color=word(vce+2u*pixels[y*320u+x]);
        unsigned rgb=((((color>>3)&7u)*36u)<<16) |
                     ((((color>>6)&7u)*36u)<<8) | ((color&7u)*36u);
        const unsigned char *p=surface+4u*((y+23u)*512u+x+10u);
        unsigned observed=(unsigned)p[0] | (unsigned)p[1]<<8 | (unsigned)p[2]<<16;
        if (rgb!=observed) ++mismatches;
    }
    if (mismatches) fprintf(stderr,"FAIL: %zu of 64000 active pixels differ\n",mismatches);
    else { puts("PASS: all 64000 cold JP active pixels match the captured surface"); result=0; }
done:
    free(pixels); free(vdc); free(state); free(surface); free(vce); free(sat); free(vram);
    return result;
}
