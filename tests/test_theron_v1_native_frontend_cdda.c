/* Test-only access to the live frontend bus and mixer without a public debug API.
 * No firmware, save state or injected CPU/RAM state is used. */
#include "../src/theron/theron_v1_native_frontend.c"
#include "theron_v1_native_cdda.h"
#include "theron_v1_cd_toc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int16_t probe_clip(int64_t n)
{ return n>32767?32767:n< -32768?-32768:(int16_t)n; }
static bool rd(void *ctx,uint32_t a,uint8_t *v)
{ (void)ctx; if(a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool wr(void *ctx,uint32_t a,uint8_t v)
{ (void)ctx; (void)v; return a>=0x1fe000u && a<=0x1fffffu; }
static uint8_t *load(const char *p,size_t *sz)
{
    FILE *f=fopen(p,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *b=malloc((size_t)n); assert(b && fread(b,1,(size_t)n,f)==(size_t)n);
    fclose(f); *sz=(size_t)n; return b;
}
/* At 48 kHz the first host frame is at master tick 447.443... .
 * A DDA write at tick 448 belongs to the second frame, not the first.
 * The DMA mixer and its frame_at() use the same rational sampling clock. */
static void check_psg_sample_boundary(void)
{
    TheronV1NativeFrontend s={0};
    PsgEvent events[1]={{448u,6u,0u}};
    s.psg_events=events;
    s.psg_count=1u;
    theron_v1_psg_init(&s.psg);
    assert(theron_v1_psg_write(&s.psg,0u,0u));
    assert(theron_v1_psg_write(&s.psg,1u,0xffu));
    assert(theron_v1_psg_write(&s.psg,5u,0xffu));
    assert(theron_v1_psg_write(&s.psg,4u,0xdfu));
    assert(theron_v1_psg_write(&s.psg,6u,31u));
    assert(theron_v1_adpcm_schedule_init(&s.audio,48000u));
    assert(theron_v1_adpcm_schedule_advance(&s.audio,1000u)==THERON_V1_ADPCM_ADVANCE_OK);
    int16_t out[4]={0};
    assert(theron_v1_native_frontend_mix(&s,out,2u)==2u);
    assert(out[0]>0 && out[1]>0 && out[2]<0 && out[3]<0);
    assert(s.psg_count==0u);
}
int main(int argc,char **argv)
{
    check_psg_sample_boundary();
    /* Arguments from run_theron_v1_cd_drive_test.py --kind handoff[-us]. */
    assert(argc==6);
    bool jp=!strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN);
    if (jp ? !getenv("FIRESTAFF_THERON_JP_CUE") :
        (!getenv("FIRESTAFF_THERON_US_CCD") || !getenv("FIRESTAFF_THERON_US_IMG"))) return 77;
    size_t n2,n19;
    uint8_t *t2=load(argv[1],&n2),*t19=load(argv[3],&n19);
    TheronV1CdToc toc={0}; FILE *f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for(unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    if (!jp) assert(theron_v1_cd_toc_resolve_us_clonecd(getenv("FIRESTAFF_THERON_US_CCD"),&toc));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    Theron_V1_Viewport vp={0}; vp.initialized=1; vp.fb.data=malloc(1);
    assert(vp.fb.data); vp.fb.w=vp.fb.h=vp.fb.stride=1;
    TheronV1NativeFrontendConfig c={
        .track02=t2,.track19=t19,.size02=n2,.size19=n19,
        .md5_02=argv[2],.md5_19=argv[4],.toc=&toc,
        .storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,rd,wr,NULL},
        .viewport=&vp,.audio_rate=44100,.direct_start=true,.mouse=false,
        .cue=jp?getenv("FIRESTAFF_THERON_JP_CUE"):NULL,.ccd=jp?NULL:getenv("FIRESTAFF_THERON_US_CCD"),
        .img=jp?NULL:getenv("FIRESTAFF_THERON_US_IMG")
    };
    TheronV1NativeFrontend *s=theron_v1_native_frontend_open(&c); assert(s);

    unsigned step=0;
    TheronV1NativeFrontendResult r=THERON_FRONTEND_STEP;
    while(!s->bridge && step++<20000000u && r==THERON_FRONTEND_STEP) {
        r=theron_v1_native_frontend_step(s,200);
        if(r==THERON_FRONTEND_AUDIO || r==THERON_FRONTEND_FRAME) {
            int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
            do {
                memset(samples,0,sizeof samples);
            } while(theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX));
            if(r==THERON_FRONTEND_FRAME) {
                assert(theron_v1_native_frontend_pad(s,0,true));
                assert(theron_v1_native_frontend_next_frame(s));
            }
            r=THERON_FRONTEND_STEP;
        }
    }
    assert(s->bridge && r==THERON_FRONTEND_STEP && s->cd.cdda);
    /* Controlled device-level commands on the real frontend after its genuine
     * cold handoff. This tests routing, not retail game command selection. */
    for(unsigned track_index=0;track_index<2;track_index++) {
        unsigned track=track_index?17u:13u;
        uint8_t cmd[10]={0xd8,0,(uint8_t)(track==17?0x17:0x13),0,0,0,0,0,0,0x80};
        for(unsigned pass=0;pass<2;pass++) {
            if(pass) { cmd[0]=0xd9; cmd[1]=3; cmd[2]=track==17?0x18:0x14; }
            assert(theron_v1_cd_drive_write(&s->cd,0x1ff800u,0));
            for(unsigned i=0;i<10;i++) {
                uint8_t v;
                assert(theron_v1_cd_drive_read(&s->cd,0x1ff800u,&v) && v==0xd0);
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff801u,cmd[i]));
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff802u,0xe0));
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff802u,0x60));
            }
            uint8_t v;
            assert(theron_v1_cd_drive_read(&s->cd,0x1ff801u,&v) && v==0);
            for(unsigned i=0;i<2;i++) {
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff802u,0xe0));
                assert(theron_v1_cd_drive_write(&s->cd,0x1ff802u,0x60));
            }
        }
        TheronV1NativeCdda *cd=s->cd.cdda;
        assert(cd->live.mode==THERON_CDDA_SEEK_PLAY);
        unsigned checked=0,nonzero=0;
        for(unsigned chunk=0;chunk<2000;chunk++) {
            const uint64_t ticks=50000u;
            assert(theron_v1_cd_drive_advance(&s->cd,ticks));
            assert(theron_v1_adpcm_schedule_advance(&s->audio,ticks)==THERON_V1_ADPCM_ADVANCE_OK);
            int16_t out[2];
            while((out[0]=0,out[1]=0,theron_v1_native_frontend_mix(s,out,1))) {
                TheronV1AdpcmDma *dma=s->audio.clocked;
                assert(dma && dma->mix_sample==0);
                if(cd->mix.mode!=THERON_CDDA_PLAYING) continue;
                uint64_t tick=dma->mix_tick;
                uint64_t sample=tick*16093u/(UINT64_C(37500)*209u);
                assert(sample>=cd->mix.sector*588u);
                uint64_t offset=(sample-cd->mix.sector*588u)*4u;
                assert(offset+4u<=cd->bytes[track_index]);
                const uint8_t *p=cd->audio[track_index]+offset;
                int16_t l=(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
                int16_t rr=(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8));
                int16_t pl,pr; theron_v1_psg_sample(&s->psg,&pl,&pr);
                unsigned gain=(dma->fade_mix.control&0x0au)==0x08u ?
                    theron_v1_adpcm_fade_gain(dma,tick,true) : 30000u;
                int16_t cl=probe_clip((int64_t)l*gain/30000);
                int16_t cr=probe_clip((int64_t)rr*gain/30000);
                assert(out[0]==mix_sample(cl,pl) && out[1]==mix_sample(cr,pr));
                checked++; if(l || rr) nonzero++;
            }
        }
        fprintf(stderr,"track %u checked=%u nonzero=%u\n",track,checked,nonzero);
        assert(checked>1000 && nonzero>0);
    }
    theron_v1_native_frontend_close(s);
    free(vp.fb.data); free(ram); free(cd); free(t2); free(t19);
    return 0;
}
