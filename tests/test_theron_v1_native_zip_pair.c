/* Optional original archive integration probe. The archive members stay in
 * anonymous memory. Controlled CD commands verify device routing and mixing
 * after a genuine native cold handoff; they do not prove retail selection. */
#include "../src/theron/theron_v1_native_frontend.c"
#include "theron_v1_native_jp_zip.h"
#include "theron_v1_native_zip.h"
#include "theron_v1_native_cdda.h"
#include "theron_v1_cd_subchannel.h"
#include "theron_v1_track02.h"
#include "theron_v1_track19_inventory.h"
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
int main(int argc,char **argv)
{
    if(argc!=2 && argc!=3) return 2;
    bool jp=!strcmp(argv[1],"jp");
    if(!jp && strcmp(argv[1],"us")) return 2;
    const char *archive=argc==3 ? argv[2] :
        getenv(jp ? "FIRESTAFF_THERON_JP_ZIP" : "FIRESTAFF_THERON_US_ZIP");
    if(!archive || !archive[0]) return 77;
    TheronV1NativeJpZip j={0};
    TheronV1NativeZip u={0};
    assert(jp ? theron_v1_native_jp_zip_open(archive,&j) :
                theron_v1_native_zip_open_us(archive,&u));
    const TheronV1CdToc *toc=jp ? &j.toc : &u.toc;
    assert(toc->count==19 && toc->leadout==(jp ? 178271u : 177709u));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    Theron_V1_Viewport vp={0}; vp.initialized=1; vp.fb.data=malloc(1);
    assert(vp.fb.data); vp.fb.w=vp.fb.h=vp.fb.stride=1;
    TheronV1NativeFrontendConfig c={
        .track02=jp ? j.track02 : u.track02,.track19=jp ? j.track19 : u.track19,
        .size02=jp ? j.size02 : u.size02,.size19=jp ? j.size19 : u.size19,
        .md5_02=jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_ISO,
        .md5_19=jp ? THERON_V1_TRACK19_JP_REV1_RAW_MD5 : "51b40a17b92a30339957ba564aa0015c",
        .toc=toc,.storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,rd,wr,NULL},
        .viewport=&vp,.audio_rate=44100,.direct_start=true,.mouse=false,
        .jp_audio13=j.audio13,.jp_size13=j.size13,.jp_audio17=j.audio17,.jp_size17=j.size17,
        .jp_zip_path=jp ? archive : NULL,
        .ccd_bytes=u.ccd,.ccd_size=u.ccd_size,.img_bytes=u.img,.img_size=u.img_size,
        .subchannel=u.sub,.subchannel_size=u.sub_size
    };
    TheronV1NativeFrontend *s=theron_v1_native_frontend_open(&c); assert(s);
    assert(s->subchannel);
    assert(theron_v1_cd_subchannel_is_us_original(s->subchannel)==!jp);
    assert(theron_v1_cd_subchannel_matches_jp_original(s->subchannel,toc)==jp);
    unsigned step=0;
    TheronV1NativeFrontendResult r=THERON_FRONTEND_STEP;
    while(!s->bridge && step++<20000000u && r==THERON_FRONTEND_STEP) {
        r=theron_v1_native_frontend_step(s,200);
        if(r==THERON_FRONTEND_AUDIO || r==THERON_FRONTEND_FRAME) {
            int16_t samples[THERON_V1_ADPCM_MIX_MAX*2];
            do { memset(samples,0,sizeof samples); }
            while(theron_v1_native_frontend_mix(s,samples,THERON_V1_ADPCM_MIX_MAX));
            if(r==THERON_FRONTEND_FRAME) {
                assert(theron_v1_native_frontend_pad(s,0,true));
                assert(theron_v1_native_frontend_next_frame(s));
            }
            r=THERON_FRONTEND_STEP;
        }
    }
    assert(s->bridge && r==THERON_FRONTEND_STEP && s->cd.cdda);
    assert(s->cd.cdda->bound && s->cd.cdda->drive==&s->cd);
    assert(s->cd.cdda->dma==s->audio.clocked);
    /* Observe a real TOC boundary and check the returned Q track number.
     * JP Q is generated from the authenticated CUE. US Q comes from SUB. */
    uint8_t q[10];
    uint32_t lba=toc->tracks[12].start_lba;
    theron_v1_cd_subchannel_observe(s->subchannel,lba,lba);
    theron_v1_cd_subchannel_reply(s->subchannel,3,q);
    assert(q[0]==3 && q[2]==0x13 && q[3]==0x01);
    fprintf(stderr,"%s: native handoff, TOC leadout %u, Q track %02x, CDDA bound\n",
            jp ? "jp" : "us",toc->leadout,q[2]);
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
    free(vp.fb.data); free(ram); free(cd);
    theron_v1_native_jp_zip_close(&j); theron_v1_native_zip_close(&u);
    return 0;
}
