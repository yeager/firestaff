#include "theron_v1_native_cdda.h"
#include "theron_v1_adpcm_dma.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* PCD runs at 9216900 Hz, with 122892 clocks per sector and 209
 * clocks per stereo sample. Project master ticks run at 236250000/11 Hz.
 * The ratio master-to-PCD is 16093/37500. */
#define SECTOR_DEN (UINT64_C(37500)*122892u)
#define SAMPLE_DEN (UINT64_C(37500)*209u)
static uint64_t units_at(uint64_t tick,uint64_t den)
{
    return (tick/den)*16093u+((tick%den)*16093u)/den;
}
static bool sector_tick(uint64_t sector,uint64_t *tick)
{
    uint64_t q=sector/16093u,r=sector%16093u;
    if (q>UINT64_MAX/SECTOR_DEN) return false;
    uint64_t a=q*SECTOR_DEN;
    uint64_t b=(r*SECTOR_DEN+16092u)/16093u;
    if (b>UINT64_MAX-a) return false;
    *tick=a+b; return true;
}
static bool event(TheronV1NativeCdda *c,TheronV1CddaEvent e)
{
    if (c->count) {
        unsigned last=(c->head+c->count-1u)%THERON_CDDA_EVENTS;
        if (e.tick<c->events[last].tick) return false;
        if (e.tick==c->events[last].tick) {
            c->events[last]=e; c->live=e; return true;
        }
    }
    if (c->count==THERON_CDDA_EVENTS) return false;
    c->events[(c->head+c->count++)%THERON_CDDA_EVENTS]=e;
    c->live=e; return true;
}
static bool seek(TheronV1NativeCdda *c,uint64_t tick,uint32_t start,uint32_t end,
    TheronV1CddaMode mode)
{
    uint32_t distance=c->head_lba>start ? c->head_lba-start : start-c->head_lba;
    /* Ares Drive::distance is a model of measured seek latency. */
    uint64_t latency=(uint64_t)(17.0+pow(sqrt((double)distance),0.99)*0.3);
    uint64_t sector=units_at(tick,SECTOR_DEN);
    if (latency>UINT64_MAX-sector) return false;
    TheronV1CddaEvent e={tick,sector+latency,start,end,mode};
    return event(c,e);
}
static uint8_t *load_audio(const Theron_CddaHandoff *h,const char *md5,size_t *size)
{
    FILE *f=fopen(h->audio_path,"rb");
    if (!f) return NULL;
    uint8_t *p=malloc(h->audio_file_bytes);
    bool ok=p && fread(p,1,h->audio_file_bytes,f)==h->audio_file_bytes &&
        fgetc(f)==EOF && !ferror(f);
    fclose(f);
    if (!ok || !theron_v1_track02_raw_bytes_match_md5(p,h->audio_file_bytes,md5) ||
        h->audio_start_byte>h->audio_file_bytes ||
        h->audio_data_bytes>h->audio_file_bytes-h->audio_start_byte) {
        free(p); return NULL;
    }
    memmove(p,p+h->audio_start_byte,h->audio_data_bytes);
    *size=h->audio_data_bytes;
    return p;
}
/* Bind the CUE's authenticated Track 02 to the immutable live drive. This
 * also admits the equivalent raw MODE1 transport only when all user sectors
 * match the CUE's ISO. */
static bool matching_data(const Theron_CddaHandoff *h,const TheronV1CdMedia *m)
{
    FILE *f=fopen(h->track02_path,"rb");
    const size_t size=6596608u;
    if (!f) return false;
    uint8_t *p=malloc(size);
    bool ok=p && fread(p,1,size,f)==size && fgetc(f)==EOF && !ferror(f);
    fclose(f);
    if (!ok || !theron_v1_track02_raw_bytes_match_md5(p,size,THERON_TRACK02_MD5_JP_ISO) ||
        theron_v1_cd_media_sector_count(m)!=size/2048u) {
        free(p); return false;
    }
    uint8_t sector[2048];
    for (size_t i=0;i<size/2048u;i++) {
        if (!theron_v1_cd_media_read_sector(m,i,sector) ||
            memcmp(sector,p+i*2048u,2048u)) { free(p); return false; }
    }
    free(p); return true;
}
bool theron_v1_native_cdda_bind(TheronV1NativeCdda *c,TheronV1CdDrive *d,
    TheronV1AdpcmDma *dma,const char *cue,const char *md5)
{
    static const unsigned tracks[2]={13u,17u};
    static const char *hashes[2]={
        "66282bfef04330e0a273e2f4ff15ec01","57c003822ea247a7ca7b1e614585c8de"};
    if (!c || !d || !d->bound || d->cdda || !dma || !dma->bound || dma->cdda ||
        !cue || !md5 || strcmp(md5,THERON_TRACK02_MD5_JP_ISO) ||
        theron_v1_cd_media_region(d->media)!=1u || d->toc.count<18u) return false;
    FILE *cf=fopen(cue,"rb");
    uint8_t cue_bytes[65536];
    if (!cf) return false;
    size_t cue_size=fread(cue_bytes,1,sizeof cue_bytes,cf);
    bool cue_ok=!ferror(cf) && fgetc(cf)==EOF &&
        theron_v1_track02_raw_bytes_match_md5(cue_bytes,cue_size,
            "72aeb5deb8410c34af802ea73aa88f38");
    fclose(cf);
    if (!cue_ok) return false;
    TheronV1NativeCdda tmp={.play_mode=1u};
    for (unsigned i=0;i<2;i++) {
        unsigned t=tracks[i];
        Theron_CddaHandoff h;
        if (theron_v1_cdda_handoff_from_verified_media(cue,md5,t,&h)!=
                THERON_TRACK01_CDDA_AVAILABLE || h.audio_is_vorbis ||
            d->toc.tracks[t-1u].control&4u || d->toc.tracks[t].control&4u ||
            (i==0 && !matching_data(&h,d->media)))
            goto fail;
        tmp.start[i]=d->toc.tracks[t-1u].start_lba;
        tmp.end[i]=d->toc.tracks[t].start_lba;
        if ((uint64_t)(tmp.end[i]-tmp.start[i])*2352u < h.audio_data_bytes ||
            (uint64_t)(tmp.end[i]-tmp.start[i])*2352u-h.audio_data_bytes>=2352u)
            goto fail;
        tmp.audio[i]=load_audio(&h,hashes[i],&tmp.bytes[i]);
        if (!tmp.audio[i]) goto fail;
    }
    tmp.bound=true; tmp.drive=d; tmp.dma=dma;
    *c=tmp; d->cdda=c; dma->cdda=c; return true;
fail:
    free(tmp.audio[0]); free(tmp.audio[1]); return false;
}
/* The US CloneCD image has interleaved raw 2352-byte sectors. These
 * positions come from the pinned CCD's Point/PLBA entries. Each consumed
 * span is authenticated independently before it becomes live. */
static uint8_t *image_span(FILE *f,uint32_t first,uint32_t count,const char *md5)
{
    size_t size=(size_t)count*2352u;
    if (fseek(f,(long)((uint64_t)first*2352u),SEEK_SET)) return NULL;
    uint8_t *p=malloc(size);
    if (!p || fread(p,1,size,f)!=size ||
        !theron_v1_track02_raw_bytes_match_md5(p,size,md5)) {
        free(p); return NULL;
    }
    return p;
}
bool theron_v1_native_cdda_bind_us_clonecd(TheronV1NativeCdda *c,
    TheronV1CdDrive *d,TheronV1AdpcmDma *dma,const char *ccd,const char *img)
{
    static const uint32_t lba[19]={0,3234,6605,19416,26174,31664,34339,
        48056,60895,67827,76424,87661,101454,109138,111639,125620,
        136090,168602,174637};
    static const char *hashes[2]={
        "6e9a05c80a62e57b31262dfadaa2aa02","ab9e3d95b9913de6390af91f78732ca7"};
    if (!c || !d || !d->bound || d->cdda || !dma || !dma->bound || dma->cdda ||
        !ccd || !img || theron_v1_cd_media_region(d->media)!=2u ||
        d->toc.count!=19u || d->toc.leadout!=177709u ||
        theron_v1_cd_media_sector_count(d->media)!=3221u) return false;
    for (unsigned i=0;i<19u;i++) {
        unsigned control=(i==1u || i==18u) ? 4u : 0u;
        if (d->toc.tracks[i].number!=i+1u || d->toc.tracks[i].start_lba!=lba[i] ||
            d->toc.tracks[i].control!=control) return false;
    }
    FILE *f=fopen(ccd,"rb");
    uint8_t cue[65536];
    if (!f) return false;
    size_t n=fread(cue,1,sizeof cue,f);
    bool ok=!ferror(f) && fgetc(f)==EOF &&
        theron_v1_track02_raw_bytes_match_md5(cue,n,"e0f4423bae78518365e0760057ad4640");
    fclose(f);
    if (!ok || !(f=fopen(img,"rb"))) return false;
    if (fseek(f,0,SEEK_END) || ftell(f)!=417971568L) { fclose(f); return false; }
    TheronV1NativeCdda tmp={.play_mode=1u};
    uint8_t *data=image_span(f,3234u,3371u,"168bd6a63784e91885df8c47be62ab5a");
    if (!data) goto fail;
    uint8_t sector[2048];
    for (size_t i=0;i<3221u;i++) {
        if (!theron_v1_cd_media_read_sector(d->media,i,sector) ||
            memcmp(sector,data+i*2352u+16u,2048u)) {
            free(data); goto fail;
        }
    }
    free(data);
    for (unsigned i=0;i<2u;i++) {
        unsigned track=i ? 17u : 13u;
        tmp.start[i]=lba[track-1u]; tmp.end[i]=lba[track];
        tmp.bytes[i]=(size_t)(tmp.end[i]-tmp.start[i])*2352u;
        tmp.audio[i]=image_span(f,tmp.start[i],tmp.end[i]-tmp.start[i],hashes[i]);
        if (!tmp.audio[i]) goto fail;
    }
    fclose(f); tmp.bound=true; tmp.drive=d; tmp.dma=dma;
    *c=tmp; d->cdda=c; dma->cdda=c; return true;
fail:
    fclose(f); free(tmp.audio[0]); free(tmp.audio[1]); return false;
}
bool theron_v1_native_cdda_bind_us_clonecd_bytes(TheronV1NativeCdda *c,
    TheronV1CdDrive *d,TheronV1AdpcmDma *dma,const uint8_t *ccd,size_t ccd_size,
    const uint8_t *img,size_t img_size)
{
    static const uint32_t lba[19]={0,3234,6605,19416,26174,31664,34339,
        48056,60895,67827,76424,87661,101454,109138,111639,125620,
        136090,168602,174637};
    static const char *hashes[2]={
        "6e9a05c80a62e57b31262dfadaa2aa02","ab9e3d95b9913de6390af91f78732ca7"};
    if (!c || !d || !d->bound || d->cdda || !dma || !dma->bound || dma->cdda ||
        !ccd || !img || theron_v1_cd_media_region(d->media)!=2u ||
        d->toc.count!=19u || d->toc.leadout!=177709u ||
        theron_v1_cd_media_sector_count(d->media)!=3221u) return false;
    for (unsigned i=0;i<19u;i++) {
        unsigned control=(i==1u || i==18u) ? 4u : 0u;
        if (d->toc.tracks[i].number!=i+1u || d->toc.tracks[i].start_lba!=lba[i] ||
            d->toc.tracks[i].control!=control) return false;
    }
    if (!img || img_size!=417971568u ||
        !theron_v1_track02_raw_bytes_match_md5(img,img_size,"45d0593e3574ac92bd5a2d0170eb5383") ||
        !ccd || ccd_size>65536u ||
        !theron_v1_track02_raw_bytes_match_md5(ccd,ccd_size,"e0f4423bae78518365e0760057ad4640"))
        return false;
    TheronV1NativeCdda tmp={.play_mode=1u};
    const uint8_t *data=img+3234u*2352u;
    if (!theron_v1_track02_raw_bytes_match_md5(data,3371u*2352u,
            "168bd6a63784e91885df8c47be62ab5a")) goto fail;
    uint8_t sector[2048];
    for (size_t i=0;i<3221u;i++) {
        if (!theron_v1_cd_media_read_sector(d->media,i,sector) ||
            memcmp(sector,data+i*2352u+16u,2048u)) {
            goto fail;
        }
    }
    for (unsigned i=0;i<2u;i++) {
        unsigned track=i ? 17u : 13u;
        tmp.start[i]=lba[track-1u]; tmp.end[i]=lba[track];
        tmp.bytes[i]=(size_t)(tmp.end[i]-tmp.start[i])*2352u;
        size_t off=(size_t)tmp.start[i]*2352u;
        if (off>img_size || tmp.bytes[i]>img_size-off ||
            !theron_v1_track02_raw_bytes_match_md5(img+off,tmp.bytes[i],hashes[i])) goto fail;
        tmp.audio[i]=malloc(tmp.bytes[i]);
        if (!tmp.audio[i]) goto fail;
        memcpy(tmp.audio[i],img+off,tmp.bytes[i]);
    }
    tmp.bound=true; tmp.drive=d; tmp.dma=dma;
    *c=tmp; d->cdda=c; dma->cdda=c; return true;
fail:
    free(tmp.audio[0]); free(tmp.audio[1]); return false;
}
void theron_v1_native_cdda_close(TheronV1NativeCdda *c)
{
    if (!c) return;
    if (c->bound) {
        if (c->drive && c->drive->cdda==c) c->drive->cdda=NULL;
        if (c->dma && c->dma->cdda==c) c->dma->cdda=NULL;
        free(c->audio[0]); free(c->audio[1]);
    }
    memset(c,0,sizeof *c);
}
static bool address(const TheronV1CdToc *toc,const uint8_t cmd[10],uint32_t *lba)
{
    /* The Theron BIOS source uses BCD track addresses. Reject other address
     * modes until their caller and boundary behavior are independently bound. */
    if ((cmd[9]>>6)!=2u || (cmd[2]>>4)>9u || (cmd[2]&15u)>9u) return false;
    unsigned t=(cmd[2]>>4)*10u+(cmd[2]&15u);
    if (!t || t>toc->count) return false;
    *lba=toc->tracks[t-1u].start_lba; return true;
}
bool theron_v1_native_cdda_command(TheronV1NativeCdda *c,const TheronV1CdToc *toc,
    uint64_t tick,const uint8_t cmd[10],uint8_t *status,bool *completed)
{
    uint32_t lba=0;
    if (!c || !c->bound || !toc || !cmd || !status || !completed) return false;
    *status=1u; *completed=false; /* Check Condition until accepted. */
    TheronV1CddaEvent e=c->live;
    if (cmd[0]==0xdau) {
        if (!c->cd_active) return true;
        e.tick=tick; e.mode=THERON_CDDA_PAUSED;
        if (!event(c,e)) return false;
    } else {
        if (!address(toc,cmd,&lba)) return false;
        if (cmd[0]==0xd8u) {
            unsigned i=0;
            while (i<2 && c->start[i]!=lba) ++i;
            if (i==2) return false;
            c->cd_active=true;
            if (!seek(c,tick,lba,c->end[i],(cmd[1]&1u) ?
                THERON_CDDA_SEEK_PLAY : THERON_CDDA_SEEK_PAUSE)) return false;
        } else if (cmd[0]==0xd9u) {
            unsigned mode=cmd[1]&3u;
            if (!c->cd_active) return false;
            if (!mode) {
                e.tick=tick; e.mode=THERON_CDDA_STOPPED; e.end=lba;
                if (!event(c,e)) return false;
            } else {
                if (lba!=e.end || lba<=e.start)
                    return false;
                c->play_mode=mode;
                if (!seek(c,tick,e.start,lba,THERON_CDDA_SEEK_PLAY)) return false;
            }
        } else return false;
        *completed=true;
    }
    *status=0u; return true;
}
bool theron_v1_native_cdda_advance(TheronV1NativeCdda *c,uint64_t tick,bool *completed)
{
    if (!c || !c->bound || !completed) return false;
    *completed=false;
    for (;;) {
        TheronV1CddaEvent e=c->live;
        if (e.mode!=THERON_CDDA_SEEK_PLAY && e.mode!=THERON_CDDA_SEEK_PAUSE &&
            e.mode!=THERON_CDDA_PLAYING) return true;
        uint64_t at;
        uint64_t target=e.sector;
        if (e.mode==THERON_CDDA_PLAYING) {
            if (e.end<=e.start) return false;
            /* Drive::read makes the drive inactive on reading end-1. */
            if ((uint64_t)(e.end-e.start-1u)>UINT64_MAX-target) return false;
            target+=e.end-e.start-1u;
        }
        if (!sector_tick(target,&at)) return false;
        if (at>tick) {
            if (e.mode==THERON_CDDA_PLAYING) {
                uint64_t n=units_at(tick,SECTOR_DEN);
                if (n>=e.sector && n-e.sector<e.end-e.start)
                {
                    c->head_lba=e.start+(uint32_t)(n-e.sector)+1u;
                    theron_v1_cd_subchannel_observe(c->drive ? c->drive->subchannel : NULL,e.start,c->head_lba-1u);
                }
            }
            return true;
        }
        if (e.mode==THERON_CDDA_PLAYING) {
            theron_v1_cd_subchannel_observe(c->drive ? c->drive->subchannel : NULL,e.start,e.end-1u);
            c->head_lba=e.end;
            if (c->play_mode==1u) {
                if (!seek(c,at,e.start,e.end,THERON_CDDA_SEEK_PLAY)) return false;
            } else {
                e.tick=at; e.mode=THERON_CDDA_STOPPED;
                if (!event(c,e)) return false;
                if (c->play_mode==2u) *completed=true;
            }
        } else {
            c->head_lba=e.start+1u;
            e.tick=at;
            if (e.mode==THERON_CDDA_SEEK_PAUSE) e.mode=THERON_CDDA_PAUSED;
            else e.mode=THERON_CDDA_PLAYING;
            if (!event(c,e)) return false;
        }
    }
}
bool theron_v1_native_cdda_stop(TheronV1NativeCdda *c,uint64_t tick)
{
    if (!c || !c->bound) return false;
    TheronV1CddaEvent e=c->live;
    e.tick=tick; e.mode=THERON_CDDA_STOPPED;
    c->cd_active=false;
    return event(c,e);
}
void theron_v1_native_cdda_data_head(TheronV1NativeCdda *c,uint32_t lba)
{
    if (c && c->bound) c->head_lba=lba;
}
void theron_v1_native_cdda_sample(TheronV1NativeCdda *c,uint64_t tick,
    int16_t *left,int16_t *right)
{
    *left=*right=0;
    if (!c || !c->bound) return;
    while (c->count && c->events[c->head].tick<=tick) {
        c->mix=c->events[c->head];
        c->head=(c->head+1u)%THERON_CDDA_EVENTS; --c->count;
    }
    TheronV1CddaEvent e=c->mix;
    if (e.mode!=THERON_CDDA_PLAYING) return;
    uint64_t sample=units_at(tick,SAMPLE_DEN);
    if (e.sector>UINT64_MAX/588u || sample<e.sector*588u) return;
    uint64_t offset=sample-e.sector*588u;
    uint64_t lba=(uint64_t)e.start+offset/588u;
    if (lba>=e.end-1u) return;
    for (unsigned i=0;i<2;i++) if (lba>=c->start[i] && lba<c->end[i]) {
        uint64_t pos=(lba-c->start[i])*2352u+(offset%588u)*4u;
        if (pos+4u>c->bytes[i]) return;
        const uint8_t *p=c->audio[i]+pos;
        *left=(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
        *right=(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8));
        return;
    }
}
