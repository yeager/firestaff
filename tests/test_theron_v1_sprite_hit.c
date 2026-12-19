/* Hardware vectors use unmodified original Track 02 bytes as VRAM patterns.
 * SAT positions and control bits are deliberately constructed. */
#include "theron_v1_vdc_display_clock.h"
#include "theron_v1_vdc_sprites.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void sprite(Theron_V1_VdcDevice *d, unsigned i, unsigned x, unsigned pat)
{
    uint8_t *s=d->sat+8u*i;
    unsigned words[4]={64u,x,pat*2u,0u};
    for (unsigned j=0;j<4;++j) {
        s[2*j]=(uint8_t)words[j]; s[2*j+1]=(uint8_t)(words[j]>>8);
    }
}
static void run(const char *path, long offset)
{
    Theron_V1_VdcDevice *d=calloc(1,sizeof *d);
    assert(d);
    theron_v1_vdc_device_init(d);
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,offset,SEEK_SET));
    assert(fread(d->vram,1,sizeof d->vram,f)==sizeof d->vram);
    fclose(f);
    unsigned pattern=0;
    for (;pattern<1024;++pattern) {
        unsigned base=pattern*64u;
        /* Require the leftmost pixel in row zero to be nontransparent. */
        bool found=false;
        for (unsigned p=0;p<4;++p) found|=(d->vram[2*(base+16*p)+1]&0x80u)!=0;
        if (found) break;
    }
    assert(pattern<1024);
    sprite(d,0,37,pattern); sprite(d,1,37,pattern);
    bool hit=false;
    assert(theron_v1_vdc_sprite_collision_checked(d->vram,d->sat,0,0,8,NULL,&hit) && hit);
    assert(theron_v1_vdc_sprite_collision_checked(d->vram,d->sat,0,0,5,NULL,&hit) && !hit);
    d->ports.registers[5]=0x41;
    d->ports.registers[10]=0x2900; /* HDS=41: start 336, clipped to 5 at dot clock 0. */
    d->ports.registers[11]=0;
    d->ports.registers[13]=1;
    d->ports.registers[14]=8;
    TheronV1VdcDisplayClock c={0};
    assert(theron_v1_vdc_display_frame_begin(&c,d));
    assert(theron_v1_vdc_display_line_begin_control(&c,0)>=0);
    assert(!(c.status&1) && !c.irq_asserted);
    assert(theron_v1_vdc_display_line_end(&c,0)>=0);
    /* Each frame begins at display row zero in this synthetic timing setup. */
    c=(TheronV1VdcDisplayClock){0};
    assert(theron_v1_vdc_display_frame_begin(&c,d));
    assert(theron_v1_vdc_display_line_begin_control(&c,1)>=0);
    assert((c.status&1) && c.irq_asserted);
    uint8_t status=0;
    assert(theron_v1_vdc_display_status_read(&c,&status) && (status&1) && !c.irq_asserted);
    c=(TheronV1VdcDisplayClock){0};
    d->ports.registers[5]=0x40; /* Collision IRQ disabled. */
    assert(theron_v1_vdc_display_frame_begin(&c,d));
    assert(theron_v1_vdc_display_line_begin_control(&c,1)>=0);
    assert(!(c.status&1) && !c.irq_asserted);
    c=(TheronV1VdcDisplayClock){0};
    d->ports.registers[5]=0x41;
    assert(theron_v1_vdc_device_mark_unavailable(d,pattern*64u,1));
    /* Mark a word known to be fetched by this pattern. */
    assert(theron_v1_vdc_display_frame_begin(&c,d));
    assert(theron_v1_vdc_display_line_begin_control(&c,1)==THERON_V1_SCAN_INVALID);
    free(d);
}
int main(int argc,char **argv)
{
    assert(argc==3);
    run(argv[1],0x25f800L); run(argv[2],0x260000L);
    puts("PASS: sprite-zero collision from JP/US original pattern bytes");
    return 0;
}
