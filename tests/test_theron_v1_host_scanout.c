#include "theron_v1_host_scene_scan.h"
#include "theron_v1_palette.h"

#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static Theron_V1_Viewport viewport;
static TheronV1VdcDisplayClock clock_state;
static uint16_t background_y;
static uint8_t control;
static uint32_t staging[320u*200u];

typedef struct {
    FILE *lines;
    bool stop, change_timing;
    unsigned active;
} Producer;

static bool produce(void *opaque,TheronV1HostScanEvent event,unsigned line,int flags)
{
    Producer *p=opaque;
    (void)flags;
    if (p->stop && line==10u && event==THERON_HOST_SCAN_BEFORE_LINE) return false;
    if (event!=THERON_HOST_SCAN_BEFORE_LINE) return true;
    unsigned dc=clock_state.scan.display_counter;
    unsigned first=clock_state.scan.display_start_counter;
    if (dc<first || dc-first>=clock_state.scan.display_height) return true;
    unsigned row=dc-first;
    background_y=(uint16_t)row;
    if (p->lines) {
        if (fread(vdc.vram,1,sizeof vdc.vram,p->lines)!=sizeof vdc.vram) return false;
    } else {
        vdc.vram[128u+2u*row]=row?0x40:0x80;
        vce.colors[1]=row?0x38:7;
        if (p->change_timing && row==1) ++vdc.ports.registers[0x0b];
    }
    ++p->active;
    return true;
}

static uint32_t pixel(unsigned x,unsigned y)
{
    unsigned slot=viewport.fb.data[(size_t)y*viewport.fb.stride+x];
    assert(slot<viewport.host_palette_source_count);
    unsigned color=viewport.host_palette_source_indices[slot];
    assert(color<512);
    return viewport.palette.entries[color].rgba;
}

static TheronV1HostScanout input(unsigned w,unsigned h)
{
    return (TheronV1HostScanout){.viewport=&viewport,.vce=&vce,
        .vce_control=&control,.background_y=&background_y,.staging_rgba=staging,
        .stride=w,.capacity=320u*200u,.width=w,.height=h};
}

static void init(void)
{
    theron_v1_vdc_device_init(&vdc);
    theron_v1_vce_palette_init(&vce);
    memset(&clock_state,0,sizeof clock_state);
    memset(&viewport,0,sizeof viewport);
    viewport.initialized=1;
    viewport.fb.data=malloc(1);
    viewport.fb.w=viewport.fb.h=viewport.fb.stride=1;
    assert(viewport.fb.data);
}

static void unit(void)
{
    init();
    vdc.ports.registers[5]=0x80;
    vdc.ports.registers[0x0b]=1;
    vdc.ports.registers[0x0d]=1;
    vdc.ports.registers[0x0c]=0x2302;
    vdc.ports.registers[0x0e]=0xe2;
    vdc.vram[0]=4;
    TheronV1HostScanout s=input(16,2);
    TheronV1HostScenePublication publication;
    Producer p={0};
    assert(theron_v1_host_scanout_frame(&s,&clock_state,&vdc,produce,&p,&publication));
    assert(publication==THERON_HOST_SCENE_PUBLISHED && p.active==2);
    assert(pixel(0,0)==tqr_bgr333_to_rgba(7));
    assert(pixel(1,1)==tqr_bgr333_to_rgba(0x38));
    assert(pixel(0,1)==tqr_bgr333_to_rgba(0));
    uint8_t *saved=viewport.fb.data;
    memset(&clock_state,0,sizeof clock_state);
    p=(Producer){.change_timing=true};
    assert(!theron_v1_host_scanout_frame(&s,&clock_state,&vdc,produce,&p,&publication));
    assert(publication==THERON_HOST_SCENE_PUBLICATION_FAILED && viewport.fb.data==saved);
    vdc.ports.registers[0x0b]=1;
    memset(&clock_state,0,sizeof clock_state);
    p=(Producer){.stop=true};
    assert(!theron_v1_host_scanout_frame(&s,&clock_state,&vdc,produce,&p,&publication));
    assert(viewport.fb.data==saved);
    memset(&clock_state,0,sizeof clock_state);
    s.width=8; p=(Producer){0};
    assert(!theron_v1_host_scanout_frame(&s,&clock_state,&vdc,produce,&p,&publication));
    assert(!clock_state.scan.active && viewport.fb.data==saved);
    s.width=16; s.staging_rgba=(uint32_t *)viewport.fb.data;
    assert(!theron_v1_host_scanout_frame(&s,&clock_state,&vdc,produce,&p,&publication));
    assert(!clock_state.scan.active && viewport.fb.data==saved);
    free(viewport.fb.data);
}

static bool path_for(char out[4096],const char *prefix,const char *suffix)
{
    int n=snprintf(out,4096,"%s.%s",prefix,suffix);
    return n>=0 && n<4096;
}

static bool load(const char *path,void *data,size_t size)
{
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    bool ok=fread(data,1,size,f)==size && fgetc(f)==EOF;
    fclose(f);
    return ok;
}

static void reference(const char *prefix,const char *surface_path)
{
    init();
    char path[4096];
    assert(path_for(path,prefix,"sat") && load(path,vdc.sat,sizeof vdc.sat));
    assert(path_for(path,prefix,"vce") && load(path,vce.colors,sizeof vce.colors));
    assert(path_for(path,prefix,"vram-lines"));
    Producer p={.lines=fopen(path,"rb")};
    assert(p.lines);
    vdc.ports.registers[5]=0xc8; vdc.ports.registers[9]=0x5a;
    vdc.ports.registers[0x0a]=0x503; vdc.ports.registers[0x0b]=0x327;
    vdc.ports.registers[0x0c]=0x2302; vdc.ports.registers[0x0d]=0xc7;
    vdc.ports.registers[0x0e]=0xe2; control=5;
    TheronV1HostScanout s=input(320,200);
    TheronV1HostScenePublication publication;
    assert(theron_v1_host_scanout_frame(&s,&clock_state,&vdc,produce,&p,&publication));
    assert(publication==THERON_HOST_SCENE_PUBLISHED && p.active==200);
    assert(fgetc(p.lines)==EOF); fclose(p.lines);
    unsigned char *surface=malloc(512u*242u*4u);
    assert(surface && load(surface_path,surface,512u*242u*4u));
    unsigned mismatches=0;
    for (unsigned y=0;y<200;++y) for (unsigned x=0;x<320;++x) {
        const unsigned char *b=surface+4u*((y+23u)*512u+x+10u);
        uint32_t rgb=(uint32_t)b[0]|(uint32_t)b[1]<<8u|(uint32_t)b[2]<<16u;
        if ((pixel(x,y)&0xffffffu)!=rgb) ++mismatches;
    }
    printf("US frame 2951 host scanout mismatches: %u/64000\n",mismatches);
    assert(!mismatches);
    free(surface); free(viewport.fb.data);
}

int main(int argc,char **argv)
{
    if (argc==1) { unit(); puts("PASS: host scanout events"); return 0; }
    if (argc!=3) return 2;
    reference(argv[1],argv[2]);
    return 0;
}
