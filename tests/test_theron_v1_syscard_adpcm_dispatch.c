#include "theron_v1_syscard_adpcm_dispatch.h"
#include "theron_v1_track02.h"
#include "theron_v1_adpcm_media.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_AdpcmDevice d;
static TheronV1AdpcmHost h;
static TheronV1AdpcmStatRegisters regs;
static TheronV1AdDispatchResult play(const uint8_t zp[8], uint32_t rate)
{
    return theron_v1_syscard_adpcm_dispatch(THERON_V1_AUDIO_AD_PLAY,zp,
        &d,&h,rate,NULL,NULL);
}
static void status_test(void)
{
    for (unsigned first=0; first<256; ++first)
      for (unsigned irq=0; irq<256; ++irq)
       for (unsigned control=0; control<256; control+=17) {
        TheronV1AdpcmStatReads reads={(uint8_t)first,(uint8_t)irq,
                                      (uint8_t)control,(uint8_t)(first^irq)};
        assert(theron_v1_syscard_adpcm_dispatch(THERON_V1_AUDIO_AD_STAT,
          NULL,NULL,NULL,0,&reads,&regs)==THERON_V1_AD_DISPATCH_OK);
        assert(regs.x==((first&1)?1:(irq&4)));
        assert(regs.a==((control&32)?32:((first^irq)&8)));
    }
    assert(theron_v1_syscard_adpcm_dispatch(THERON_V1_AUDIO_AD_STAT,
        NULL,NULL,NULL,0,NULL,&regs)==THERON_V1_AD_DISPATCH_UNSUPPORTED);
}
static int region(const char *path, bool jp)
{
    if (!path) return 77;
    size_t size=jp?8102640u:8104992u;
    FILE *f=fopen(path,"rb"); if(!f) return 1;
    uint8_t *raw=malloc(size); assert(raw);
    assert(fread(raw,1,size,f)==size && fgetc(f)==EOF); fclose(f);
    Theron_V1_AdpcmMedia *media=theron_v1_adpcm_media_open(raw,size,
        jp?THERON_TRACK02_MD5_JP_BIN:THERON_TRACK02_MD5_US_BIN);
    free(raw); assert(media);
    theron_v1_adpcm_init(&d); theron_v1_adpcm_host_reset(&h);
    uint8_t zp[8]={8,0,0,0,0,0,0,0};
    assert(play(zp,48000)==THERON_V1_AD_DISPATCH_UNLOADED);
    assert(!d.busy && !h.active);
    zp[6]=1;
    assert(play(zp,48000)==THERON_V1_AD_DISPATCH_NO_PARAMETERS);
    zp[6]=0;
    assert(theron_v1_adpcm_media_load(media,&d,(jp?3590u:3234u)+1626u,32,0,8));
    assert(play(zp,0)==THERON_V1_AD_DISPATCH_UNSUPPORTED && !d.busy);
    assert(play(zp,48000)==THERON_V1_AD_DISPATCH_OK && d.busy && h.active);
    int16_t pcm[32]={0};
    assert(theron_v1_adpcm_host_mix(&h,pcm,8)==8);
    uint32_t pos=d.position; uint64_t phase=h.phase;
    assert(play(zp,48000)==THERON_V1_AD_DISPATCH_BUSY);
    assert(d.position==pos && h.phase==phase);
    assert(theron_v1_syscard_adpcm_dispatch(THERON_V1_AUDIO_AD_STOP,NULL,
        &d,&h,0,NULL,NULL)==THERON_V1_AD_DISPATCH_OK);
    assert(!d.busy && !h.active && !h.device);
    zp[6]=0x81;
    assert(play(zp,44100)==THERON_V1_AD_DISPATCH_OK && d.repeat && h.active);
    assert(h.host_rate==44100);
    assert(theron_v1_syscard_adpcm_dispatch(THERON_V1_AUDIO_AD_STOP,NULL,
        &d,&h,0,NULL,NULL)==THERON_V1_AD_DISPATCH_OK);
    zp[6]=2;
    assert(play(zp,48000)==THERON_V1_AD_DISPATCH_UNSUPPORTED && !d.busy);
    theron_v1_adpcm_media_close(media);
    return 0;
}
int main(void)
{
    status_test();
    int jp=region(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),true);
    int us=region(getenv("FIRESTAFF_THERON_TRACK02_RAW"),false);
    if(jp==1 || us==1) return 1;
    if(jp==77 && us==77) return 77;
    puts("System Card ADPCM dispatch passed"); return 0;
}
