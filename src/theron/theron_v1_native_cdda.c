#include "theron_v1_native_cdda.h"
#include "theron_v1_adpcm_dma.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track02.h"
#include "theron_v1_jp_original_disc.h"
#include "firestaff_zip_extract.h"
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
static bool playback_sector_tick(TheronV1CddaEvent e,uint64_t sector,uint64_t *tick)
{
    uint64_t base;
    if (!sector_tick(sector,&base) || e.paused_ticks>UINT64_MAX-base) return false;
    *tick=base+e.paused_ticks;
    return true;
}
static bool event(TheronV1NativeCdda *c,TheronV1CddaEvent e)
{
    if (e.mode!=THERON_CDDA_PLAYING) c->subcode_active=false;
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
    TheronV1CddaEvent e={.tick=tick,.sector=sector+latency,
        .start=start,.end=end,.mode=mode};
    return event(c,e);
}
static char *copy_path(const char *path)
{
    if (!path) return NULL;
    size_t n=strlen(path);
    if (!n || n>=4096u) return NULL;
    char *copy=malloc(n+1u);
    if (copy) memcpy(copy,path,n+1u);
    return copy;
}
static uint8_t *load_audio(const Theron_CddaHandoff *h,const char *md5,size_t *size)
{
    /* All admitted original BIN and legacy WAVE members fit this bound.
     * Reject a replaced oversized file before allocating its contents. */
    if (!h || !size || !h->audio_file_bytes || h->audio_file_bytes>80u*1024u*1024u ||
        h->audio_start_byte>h->audio_file_bytes ||
        h->audio_data_bytes>h->audio_file_bytes-h->audio_start_byte) return NULL;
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
    if (!f) return false;
    uint8_t *p=NULL;
    TheronV1CdMedia *cue_media=NULL;
    bool ok=false;
    if (fseek(f,0,SEEK_END)) goto done;
    long n=ftell(f);
    if ((n!=6596608L && n!=8102640L) || fseek(f,0,SEEK_SET)) goto done;
    p=malloc((size_t)n);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n || fgetc(f)!=EOF || ferror(f)) goto done;
    const char *md5=n==6596608L ? THERON_TRACK02_MD5_JP_ISO : THERON_TRACK02_MD5_JP_BIN;
    cue_media=theron_v1_cd_media_open(p,(size_t)n,md5);
    size_t sectors=theron_v1_cd_media_sector_count(m);
    if (!cue_media || theron_v1_cd_media_sector_count(cue_media)!=sectors) goto done;
    for (size_t i=0;i<sectors;i++) {
        uint8_t a[2048],b[2048];
        if (!theron_v1_cd_media_read_sector(cue_media,i,a) ||
            !theron_v1_cd_media_read_sector(m,i,b) || memcmp(a,b,sizeof a)) goto done;
    }
    ok=true;
done:
    theron_v1_cd_media_close(cue_media); free(p); fclose(f); return ok;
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
    bool complete=!ferror(cf) && fgetc(cf)==EOF;
    bool original=complete && cue_size==2363u &&
        theron_v1_track02_raw_bytes_match_md5(cue_bytes,cue_size,
            "85706e7c2f658bc2792511d618dfc7a5");
    /* Legacy WAVs are decoded from lossy OGG companions. Retain the
     * historical paired CUE only as a documented fallback. */
    bool legacy=complete && theron_v1_track02_raw_bytes_match_md5(cue_bytes,cue_size,
            "72aeb5deb8410c34af802ea73aa88f38");
    fclose(cf);
    if ((!original && !legacy) ||
        (original && !theron_v1_jp_original_toc_matches(&d->toc))) return false;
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
        const char *hash=original ?
            (i ? "77e3f7b35a8fe89f2800023b1452d7ea" : "6e9a05c80a62e57b31262dfadaa2aa02") :
            hashes[i];
        if (original && (h.audio_is_vorbis ||
            h.audio_file_bytes!=theron_v1_jp_original_track_size(t))) goto fail;
        tmp.audio[i]=load_audio(&h,hash,&tmp.bytes[i]);
        if (!tmp.audio[i]) goto fail;
    }
    tmp.jp_cue_path=copy_path(cue);
    if (!tmp.jp_cue_path) goto fail;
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
    tmp.us_img_path=copy_path(img);
    if (!tmp.us_img_path) goto fail;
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
    /* The complete original IMG is authenticated above and remains live
     * until close. Borrow its audio spans instead of copying them. */
    for (unsigned t=1;t<=18u;t++) {
        if (t==2u || t==13u || t==17u) continue;
        size_t off=(size_t)lba[t-1u]*2352u;
        size_t len=(size_t)(lba[t]-lba[t-1u])*2352u;
        if (off>img_size || len>img_size-off) goto fail;
        tmp.extra[t-1u]=img+off; tmp.extra_bytes[t-1u]=len;
        tmp.extra_base[t-1u]=lba[t-1u]; tmp.extra_end[t-1u]=lba[t];
    }
    for (unsigned i=0;i<2u;i++) {
        unsigned track=i ? 17u : 13u;
        tmp.start[i]=lba[track-1u]; tmp.end[i]=lba[track];
        tmp.bytes[i]=(size_t)(tmp.end[i]-tmp.start[i])*2352u;
        size_t off=(size_t)tmp.start[i]*2352u;
        if (off>img_size || tmp.bytes[i]>img_size-off ||
            !theron_v1_track02_raw_bytes_match_md5(img+off,tmp.bytes[i],hashes[i])) goto fail;
        tmp.audio[i]=(uint8_t *)(img+off);
        tmp.audio_borrowed=true;
    }
    tmp.bound=true; tmp.drive=d; tmp.dma=dma;
    *c=tmp; d->cdda=c; dma->cdda=c; return true;
fail:
    return false;
}
/* MD5 of each original JP Rev 1 BIN, including stored INDEX 00.
 * Track 02 and 19 are data and are never admitted as PCM. */
static const char *const jp_audio_md5[19]={
    "94b35e830f55eb6ec03222eb081b6763",NULL,
    "01ab0d75a20c7bf187e64b74d5d03de1","713c8d4508e9d46823e92c7ec0bfee3f",
    "c1c4bf386d31f2796e71d7105ef79401","425166a23030f1383b0e844aabd4d079",
    "89fc2e16dbb5a641e4328fa4bc46149e","60b6b1ffde9e7d8f917588a2af3ee45c",
    "2e99a2f0665e2bfca3fa1ab5b1e398e8","943edfed43d6896d0ecbc842b0679db9",
    "cab482776ffa43b0d51038ae100fcc0a","3ef494e21ad5d11ef16a511c31e3bd5a",
    "6e9a05c80a62e57b31262dfadaa2aa02","ad5498ca1f608c0f8269342bd08894d7",
    "bd9811d60f31a253f33339e63a75ff55","23c5ebab1e6078a376b04534b6a285f2",
    "77e3f7b35a8fe89f2800023b1452d7ea","aa6593c7308051452916589bd8bc8f94",NULL
};
static bool load_jp_extra(TheronV1NativeCdda *,const TheronV1CdToc *,unsigned);
bool theron_v1_native_cdda_enable_jp_zip(TheronV1NativeCdda *c,const char *path)
{
    if (!c || !c->bound || c->jp_zip_path || c->jp_cue_path || !path ||
        !theron_v1_jp_original_toc_matches(&c->drive->toc) ||
        theron_v1_cd_media_region(c->drive->media)!=1u) return false;
    size_t n=strlen(path);
    if (!n || n>=4096u) return false;
    char *copy=malloc(n+1u);
    if (!copy) return false;
    memcpy(copy,path,n+1u); c->jp_zip_path=copy;
    /* Authenticate and map audio before playback. Decompression on the
     * emulation thread during a seek would interrupt frame and audio timing. */
    for (unsigned t=1;t<=18u;t++) {
        if (t==2u || t==13u || t==17u) continue;
        if (!load_jp_extra(c,&c->drive->toc,t)) {
            for (unsigned i=0;i<19u;i++) if (c->extra_mapped[i]) {
                firestaff_zip_free_mapped((uint8_t *)c->extra[i],c->extra_bytes[i]);
                c->extra[i]=NULL; c->extra_bytes[i]=0; c->extra_mapped[i]=false;
            }
            free(c->jp_zip_path); c->jp_zip_path=NULL;
            return false;
        }
    }
    return true;
}
/* Original US CloneCD raw spans, independently hashed from the pinned IMG.
 * These hashes also authenticate loose files reopened after binding. */
static const char *const us_audio_md5[19]={
    "520a4478e1457603173dd8a175fe67a5",NULL,
    "f41e41bf86f85bbf212001863108841a","60353009a1a30b43b956182a79c3385f",
    "c1c4bf386d31f2796e71d7105ef79401","425166a23030f1383b0e844aabd4d079",
    "89fc2e16dbb5a641e4328fa4bc46149e","60b6b1ffde9e7d8f917588a2af3ee45c",
    "2e99a2f0665e2bfca3fa1ab5b1e398e8","943edfed43d6896d0ecbc842b0679db9",
    "cab482776ffa43b0d51038ae100fcc0a","3ef494e21ad5d11ef16a511c31e3bd5a",
    "6e9a05c80a62e57b31262dfadaa2aa02","ad5498ca1f608c0f8269342bd08894d7",
    "bd9811d60f31a253f33339e63a75ff55","23c5ebab1e6078a376b04534b6a285f2",
    "ab9e3d95b9913de6390af91f78732ca7","a08ec1edd557f9f9b07450d2a7fdf9f4",NULL
};
/* PCM WAVE companions used by the original loose JP CUE. Full-file
 * hashes are from the existing verified media set, including RIFF headers.
 * Raw BIN companions are checked against jp_audio_md5 instead. */
static const char *const jp_wave_md5[19]={
    "bd047efbcb8f5f5123d5c056f1df4d0c",NULL,
    "29ed2ae88109ae46f535254f88298557","cb8fbf319d4d0846f35f08325bd12408",
    "56a722002493ed4ead7e39c735a1ed09","d3ddef7fa7bdeb3381d8965a374481cc",
    "fd717adb6469d9bfe206264502aa4e39","789a2663b1f8bbce9f7db1b6d1d807a9",
    "37dda4b30e5cb338d33eb71315faf5e2","ff5f97da44fdc5e9d605fd39b602408e",
    "0e39121d3edbca816b58687925bc2c8f","f75880ccab1b254dbfaabb44376d212d",
    "66282bfef04330e0a273e2f4ff15ec01","3378e9cc06c00ec8857a184ad77f83fd",
    "0eb1890588230a8fa3bd28d2e37968d8","74beda70148966d4ef51ef9c0c11f072",
    "57c003822ea247a7ca7b1e614585c8de","644c59d0e8b9c075d7e386efcc2e1b2d",NULL
};
static bool load_loose_extra(TheronV1NativeCdda *c,const TheronV1CdToc *toc,unsigned t)
{
    if (t<1u || t>18u || (toc->tracks[t-1u].control&4u)) return false;
    uint32_t base=toc->tracks[t-1u].start_lba,end=toc->tracks[t].start_lba;
    if (end<=base) return false;
    size_t size=0;
    uint8_t *data=NULL;
    if (c->us_img_path && us_audio_md5[t-1u]) {
        FILE *f=fopen(c->us_img_path,"rb");
        if (!f) return false;
        if (!fseek(f,0,SEEK_END) && ftell(f)==417971568L)
            data=image_span(f,base,end-base,us_audio_md5[t-1u]);
        fclose(f);
        size=(size_t)(end-base)*2352u;
    } else if (c->jp_cue_path && jp_audio_md5[t-1u]) {
        Theron_CddaHandoff h;
        if (theron_v1_cdda_handoff_from_verified_media(c->jp_cue_path,
                THERON_TRACK02_MD5_JP_ISO,t,&h)!=THERON_TRACK01_CDDA_AVAILABLE ||
            h.audio_is_vorbis || h.audio_file_bytes>80u*1024u*1024u ||
            h.audio_data_bytes>(uint64_t)(end-base)*2352u+2351u ||
            h.audio_data_bytes+226u*2352u<=(uint64_t)(end-base)*2352u) return false;
        const char *ext=strrchr(h.audio_path,'.');
        const char *hash=NULL;
        if (ext && (!strcmp(ext,".wav") || !strcmp(ext,".WAV")))
            hash=jp_wave_md5[t-1u];
        else if (h.audio_file_bytes==theron_v1_jp_original_track_size(t))
            hash=jp_audio_md5[t-1u];
        if (!hash) return false;
        data=load_audio(&h,hash,&size);
    }
    if (!data) return false;
    c->extra[t-1u]=data; c->extra_bytes[t-1u]=size;
    c->extra_base[t-1u]=base; c->extra_end[t-1u]=end;
    c->extra_owned[t-1u]=true;
    return true;
}
static bool load_jp_extra(TheronV1NativeCdda *c,const TheronV1CdToc *toc,unsigned t)
{
    if (!c->jp_zip_path || t<1u || t>18u || !jp_audio_md5[t-1u] ||
        !theron_v1_jp_original_toc_matches(toc)) return false;
    char name[128];
    int n=snprintf(name,sizeof name,
        "Dungeon Master - Theron's Quest (Japan) (Rev 1) (Track %02u).bin",t);
    if (n<0 || (size_t)n>=sizeof name) return false;
    size_t expected=theron_v1_jp_original_track_size(t),size=0;
    uint8_t *data=NULL;
    if (firestaff_zip_extract_by_name_mapped_exact_size(c->jp_zip_path,name,
            expected,&data,&size)) return false;
    if (!theron_v1_track02_raw_bytes_match_md5(data,size,jp_audio_md5[t-1u])) {
        firestaff_zip_free_mapped(data,size); return false;
    }
    /* Track 03 stores 150 sectors of INDEX 00 before INDEX 01.
     * Other audio members start at INDEX 01. The next track's stored
     * pregap, if any, is outside this member and remains silent. */
    uint32_t base=toc->tracks[t-1u].start_lba-(t==3u ? 150u : 0u);
    c->extra[t-1u]=data; c->extra_bytes[t-1u]=size;
    c->extra_base[t-1u]=base; c->extra_end[t-1u]=toc->tracks[t].start_lba;
    c->extra_mapped[t-1u]=true;
    return true;
}
void theron_v1_native_cdda_close(TheronV1NativeCdda *c)
{
    if (!c) return;
    if (c->bound) {
        if (c->drive && c->drive->cdda==c) c->drive->cdda=NULL;
        if (c->dma && c->dma->cdda==c) c->dma->cdda=NULL;
        if (!c->audio_borrowed) { free(c->audio[0]); free(c->audio[1]); }
        for (unsigned i=0;i<19u;i++) if (c->extra_mapped[i])
            firestaff_zip_free_mapped((uint8_t *)c->extra[i],c->extra_bytes[i]);
        for (unsigned i=0;i<19u;i++) if (c->extra_owned[i])
            free((void *)c->extra[i]);
        free(c->jp_zip_path); free(c->jp_cue_path); free(c->us_img_path);
    }
    memset(c,0,sizeof *c);
}
static bool address(const TheronV1CdToc *toc,const uint8_t cmd[10],uint32_t *lba)
{
    /* PCE Fast SAPSP/SAPEP select BCD track, absolute MSF, or LBA.
     * Playback remains bounded to authenticated track starts and audio
     * spans. Reject malformed BCD and MSF before converting. */
    unsigned mode=cmd[9]&0xc0u;
    if (mode==0x80u) {
        if ((cmd[2]>>4)>9u || (cmd[2]&15u)>9u) return false;
        unsigned t=(cmd[2]>>4)*10u+(cmd[2]&15u);
        if (!t) t=1u;
        if (t>toc->count) return false;
        *lba=toc->tracks[t-1u].start_lba;
    } else if (mode==0x40u) {
        unsigned n[3];
        for (unsigned i=0;i<3u;i++) {
            uint8_t v=cmd[i+2u];
            if ((v>>4)>9u || (v&15u)>9u) return false;
            n[i]=(v>>4)*10u+(v&15u);
        }
        if (n[1]>=60u || n[2]>=75u) return false;
        unsigned frames=(n[0]*60u+n[1])*75u+n[2];
        if (frames<150u) return false;
        *lba=frames-150u;
    } else {
        /* Unknown mode $C0 falls through to the LBA case in PCE Fast. */
        *lba=((uint32_t)cmd[3]<<16)|((uint32_t)cmd[4]<<8)|cmd[5];
    }
    return true;
}
/* SET AUDIO STOP POSITION can extend beyond the initial track. Admit
 * only complete ranges whose audio tracks are already bound and verified.
 * Data tracks and missing companions remain outside this bounded owner. */
static bool bound_audio_range(const TheronV1NativeCdda *c,const TheronV1CdToc *toc,
    uint32_t start,uint32_t end)
{
    if (end<=start || toc->count>19u) return false;
    bool found=false;
    for (unsigned i=0;i<toc->count;i++) {
        uint32_t lba=toc->tracks[i].start_lba;
        if (lba<start || lba>=end) continue;
        if (lba==start) found=true;
        if (toc->tracks[i].control&4u) return false;
        bool bound=c->extra[i]!=NULL;
        for (unsigned j=0;j<2u;j++)
            if (c->audio[j] && c->start[j]==lba) bound=true;
        if (!bound) return false;
    }
    return found;
}
bool theron_v1_native_cdda_command(TheronV1NativeCdda *c,const TheronV1CdToc *toc,
    uint64_t tick,const uint8_t cmd[10],uint8_t *status,bool *completed)
{
    uint32_t lba=0;
    if (!c || !c->bound || !toc || !cmd || !status || !completed) return false;
    *status=1u; *completed=false; /* Check Condition until accepted. */
    TheronV1CddaEvent e=c->live;
    if (cmd[0]==0xdau) {
        /* PCE Fast PAUSE checks CDDAStatus, which is STOPPED after
         * natural completion and SAPEP silent even while the command
         * position remains available for a later SAPEP. */
        if (!c->cd_active || e.mode==THERON_CDDA_STOPPED) return true;
        /* Repeated PAUSE must not move the start of the paused interval. */
        if (e.mode==THERON_CDDA_PAUSED || e.mode==THERON_CDDA_SEEK_PAUSE) {
            *status=0u; return true;
        }
        e.tick=tick; e.mode=THERON_CDDA_PAUSED;
        if (!event(c,e)) return false;
    } else {
        if (!address(toc,cmd,&lba)) return false;
        if (cmd[0]==0xd8u) {
            /* PCE Fast DoNEC_PCE_SAPSP suppresses a repeated start while
             * playing the same position within 190 ms. It refreshes the
             * timestamp and signals transfer-done without restarting CDDA.
             * SEEK_PLAY represents the reference's immediately playing
             * logical state while our physical seek is still pending.
             * Master clock is 236250000/11 Hz. */
            const uint64_t repeat_limit=(UINT64_C(236250000)*190u+10999u)/11000u;
            if (c->sapsp_seen && tick>=c->last_sapsp_tick &&
                tick-c->last_sapsp_tick<repeat_limit && e.start==lba &&
                (e.mode==THERON_CDDA_PLAYING || e.mode==THERON_CDDA_SEEK_PLAY)) {
                c->last_sapsp_tick=tick;
                *status=0u; *completed=true; return true;
            }
            unsigned i=0;
            while (i<2 && c->start[i]!=lba) ++i;
            if (i==2u) {
                unsigned t=0;
                while (t<toc->count && toc->tracks[t].start_lba!=lba) ++t;
                if (t>=18u || (toc->tracks[t].control&4u)) return false;
                if (!c->extra[t] && !load_jp_extra(c,toc,t+1u) &&
                    !load_loose_extra(c,toc,t+1u)) return false;
            }
            /* SAPSP resets read_sec_end to the disc leadout. Only
             * SAPEP supplies an earlier endpoint. */
            c->cd_active=true;
            if (!seek(c,tick,lba,toc->leadout,cmd[1] ?
                THERON_CDDA_SEEK_PLAY : THERON_CDDA_SEEK_PAUSE)) return false;
            /* SAPSP also selects NORMAL or SILENT, overriding any
             * preceding SAPEP loop/interrupt mode on a real restart. */
            c->play_mode=cmd[1] ? 3u : 0u;
            c->last_sapsp_tick=tick; c->sapsp_seen=true;
        } else if (cmd[0]==0xd9u) {
            /* PCE Fast switches on the complete SAPEP mode byte.
             * Unknown values select normal playback. */
            unsigned mode=cmd[1]<=3u ? cmd[1] : 3u;
            if (!c->cd_active) {
                /* SAPEP silent stops without starting the transport.
                 * PCE Fast accepts it even before the first SAPSP. No
                 * playback position or seek is created by this command.
                 * Non-silent requests still require a bound start. */
                if (mode) return false;
                *status=0u;
                return true;
            }
            if (!mode) {
                e.tick=tick; e.mode=THERON_CDDA_STOPPED; e.end=lba;
                if (!event(c,e)) return false;
            } else {
                if (!bound_audio_range(c,toc,e.start,lba)) return false;
                if (e.mode==THERON_CDDA_PAUSED || e.mode==THERON_CDDA_SEEK_PAUSE ||
                    e.mode==THERON_CDDA_STOPPED) {
                    /* SAPEP changes the mode without resetting read_sec
                     * or CDDAReadPos, including after SILENT or a natural
                     * endpoint. Shift the clock by the stopped interval.
                     * A pending physical seek retains its completion time. */
                    uint64_t origin;
                    if (!playback_sector_tick(e,e.sector,&origin)) return false;
                    if (tick<origin) {
                        e.mode=THERON_CDDA_SEEK_PLAY;
                    } else {
                        uint64_t paused_from=e.tick>origin ? e.tick : origin;
                        if (tick<paused_from || tick-paused_from>UINT64_MAX-e.paused_ticks)
                            return false;
                        e.paused_ticks+=tick-paused_from;
                        e.mode=THERON_CDDA_PLAYING;
                    }
                    e.tick=tick; e.end=lba; e.finish_tick=0;
                    if (e.mode==THERON_CDDA_PLAYING) {
                        /* A new endpoint can already be behind the paused
                         * read position. The next sector load observes it. */
                        uint64_t delta=(uint64_t)lba-e.start-1u, end_tick;
                        if (delta>UINT64_MAX-e.sector ||
                            !playback_sector_tick(e,e.sector+delta,&end_tick)) return false;
                        if (end_tick<=tick) {
                            if (tick<e.paused_ticks) return false;
                            uint64_t current=units_at(tick-e.paused_ticks,SECTOR_DEN);
                            if (current==UINT64_MAX ||
                                !playback_sector_tick(e,current+1u,&e.finish_tick)) return false;
                        }
                    }
                    if (!event(c,e)) return false;
                    if (e.mode==THERON_CDDA_PLAYING && e.paused_ticks) {
                        uint64_t sample=units_at(tick-e.paused_ticks,SAMPLE_DEN);
                        if (sample>UINT64_MAX-6u) return false;
                        c->subcode_next_sample=(sample/6u+1u)*6u;
                        c->subcode_active=true;
                    }
                    c->play_mode=mode;
                } else if (e.mode==THERON_CDDA_PLAYING || e.mode==THERON_CDDA_SEEK_PLAY) {
                    /* PCE Fast SAPEP changes the end and play mode in place.
                     * It leaves read_sec and CDDAReadPos untouched. Preserve
                     * the existing seek/sample clock rather than rewinding.
                     * Limit this path to an end still in the future. */
                    uint64_t end_tick;
                    uint64_t delta=(uint64_t)lba-e.start-1u;
                    if (delta>UINT64_MAX-e.sector ||
                        !playback_sector_tick(e,e.sector+delta,&end_tick)) return false;
                    e.finish_tick=0;
                    if (end_tick<=tick) {
                        /* The drive checks the end on the next sector load,
                         * including in loop mode. */
                        if (tick<e.paused_ticks) return false;
                        uint64_t current=units_at(tick-e.paused_ticks,SECTOR_DEN);
                        if (current==UINT64_MAX ||
                            !playback_sector_tick(e,current+1u,&e.finish_tick)) return false;
                    }
                    e.tick=tick; e.end=lba;
                    if (!event(c,e)) return false;
                    c->play_mode=mode;
                } else {
                    if (!seek(c,tick,e.start,lba,THERON_CDDA_SEEK_PLAY)) return false;
                    c->play_mode=mode;
                }
                if (mode==1u) {
                    /* PCE Fast tests read_sec_end only after the entire
                     * current sector has played. Schedule the boundary
                     * after the last requested sector for seamless loops. */
                    e=c->live;
                    if (!e.finish_tick) {
                        uint64_t length=(uint64_t)e.end-e.start;
                        if (!length || length>UINT64_MAX-e.sector ||
                            !playback_sector_tick(e,e.sector+length,&e.finish_tick))
                            return false;
                        if (!event(c,e)) return false;
                    }
                }
            }
        } else return false;
        /* SAPSP raises transfer-done immediately. SAPEP only raises it
         * later if interrupt playback reaches the end. */
        *completed=cmd[0]==0xd8u;
    }
    *status=0u; return true;
}
/* PCE Fast clocks one symbol per six stereo samples. A sector has 588
 * samples: two sync symbols followed by its 96 authentic P-W symbols.
 * Catch up without iterating over an arbitrarily large elapsed interval.
 * A full hardware FIFO drops subsequent symbols until software reads it. */
static bool advance_subcode(TheronV1NativeCdda *c,TheronV1CddaEvent e,uint64_t tick)
{
    if (!c->drive || !(theron_v1_cd_subchannel_is_us_original(c->drive->subchannel) ||
        theron_v1_cd_subchannel_matches_jp_original(c->drive->subchannel,&c->drive->toc))) {
        c->subcode_active=false; return true;
    }
    if (e.sector>UINT64_MAX/588u) return false;
    if (tick<e.paused_ticks) return false;
    uint64_t first=e.sector*588u, last=units_at(tick-e.paused_ticks,SAMPLE_DEN);
    if (!c->subcode_active) {
        c->subcode_next_sample=first; c->subcode_active=true;
    }
    if (last<first) return true;
    uint64_t n=c->subcode_next_sample;
    while (n<=last) {
        uint64_t sector=n/588u-e.sector;
        if (sector>UINT32_MAX-e.start) return false;
        uint32_t lba=e.start+(uint32_t)sector;
        int index=(int)((n%588u)/6u)-2;
        if (!theron_v1_cd_drive_subcode(c->drive,lba,index)) return false;
        if (n>UINT64_MAX-6u) return false;
        n+=6u;
        if (c->drive->subcode_count==16u && n<=last) {
            /* All remaining symbols are dropped. Preserve the IRQ even if
             * software acknowledged it while the FIFO was full. */
            c->drive->irq_flags|=0x10u;
            uint64_t steps=(last-n)/6u+1u;
            if (steps>(UINT64_MAX-n)/6u) return false;
            n+=steps*6u;
        }
    }
    c->subcode_next_sample=n;
    return true;
}
bool theron_v1_native_cdda_advance(TheronV1NativeCdda *c,uint64_t tick,bool *completed)
{
    if (!c || !c->bound || !completed) return false;
    *completed=false;
    for (;;) {
        TheronV1CddaEvent e=c->live;
        if (e.mode!=THERON_CDDA_PLAYING) c->subcode_active=false;
        if (e.mode!=THERON_CDDA_SEEK_PLAY && e.mode!=THERON_CDDA_SEEK_PAUSE &&
            e.mode!=THERON_CDDA_PLAYING) return true;
        uint64_t at;
        uint64_t target=e.sector;
        if (e.mode==THERON_CDDA_PLAYING) {
            if (e.end<=e.start) return false;
            /* PCE RunCDDA checks read_sec against the exclusive end
             * only when all 588 samples of the current sector have played. */
            if ((uint64_t)(e.end-e.start)>UINT64_MAX-target) return false;
            target+=e.end-e.start;
        }
        if (e.mode==THERON_CDDA_PLAYING && e.finish_tick) at=e.finish_tick;
        else if (!playback_sector_tick(e,target,&at)) return false;
        if (at>tick) {
            if (e.mode==THERON_CDDA_PLAYING && !advance_subcode(c,e,tick)) return false;
            if (e.mode==THERON_CDDA_PLAYING) {
                if (tick<e.paused_ticks) return false;
                uint64_t n=units_at(tick-e.paused_ticks,SECTOR_DEN);
                if (n>=e.sector && n-e.sector<e.end-e.start)
                {
                    c->head_lba=e.start+(uint32_t)(n-e.sector)+1u;
                    theron_v1_cd_subchannel_observe(c->drive ? c->drive->subchannel : NULL,e.start,c->head_lba-1u);
                }
            }
            return true;
        }
        if (e.mode==THERON_CDDA_PLAYING) {
            if (at && !advance_subcode(c,e,at-1u)) return false;
            c->subcode_active=false;
            uint32_t last=e.end-1u;
            if (e.finish_tick) {
                uint64_t n=units_at(at-e.paused_ticks-1u,SECTOR_DEN);
                if (n<e.sector || n-e.sector>UINT32_MAX-e.start) return false;
                last=e.start+(uint32_t)(n-e.sector);
            }
            theron_v1_cd_subchannel_observe(c->drive ? c->drive->subchannel : NULL,e.start,last);
            c->head_lba=last+1u;
            if (c->play_mode==1u) {
                if (e.finish_tick) {
                    /* PCE Fast loops by assigning read_sec_start to read_sec
                     * at the next sector load. No physical seek is issued.
                     * Keep the full final sector, then repeat at the same
                     * sector clock boundary. */
                    uint64_t origin=units_at(at-e.paused_ticks,SECTOR_DEN);
                    uint64_t length=(uint64_t)e.end-e.start;
                    if (!length || length>UINT64_MAX-origin) return false;
                    e.tick=at; e.sector=origin;
                    if (!playback_sector_tick(e,origin+length,&e.finish_tick) ||
                        !event(c,e)) return false;
                } else if (!seek(c,at,e.start,e.end,THERON_CDDA_SEEK_PLAY)) return false;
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
    c->cd_active=false;
    /* READ takes ownership of the drive even when CDDA is already
     * stopped. Do not enqueue an inaudible STOP for every data read:
     * the bounded mixer queue would otherwise fill while audio is idle. */
    if (e.mode==THERON_CDDA_STOPPED && tick>=e.tick) {
        c->subcode_active=false;
        return true;
    }
    e.tick=tick; e.mode=THERON_CDDA_STOPPED;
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
    if (tick<e.paused_ticks || (e.finish_tick && tick>=e.finish_tick)) return;
    uint64_t sample=units_at(tick-e.paused_ticks,SAMPLE_DEN);
    if (e.sector>UINT64_MAX/588u || sample<e.sector*588u) return;
    uint64_t offset=sample-e.sector*588u;
    uint64_t lba=(uint64_t)e.start+offset/588u;
    if (lba>=e.end && !e.finish_tick) return;
    for (unsigned i=0;i<2;i++) if (lba>=c->start[i] && lba<c->end[i]) {
        uint64_t pos=(lba-c->start[i])*2352u+(offset%588u)*4u;
        if (pos+4u>c->bytes[i]) return;
        const uint8_t *p=c->audio[i]+pos;
        *left=(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
        *right=(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8));
        return;
    }
    for (unsigned i=0;i<19u;i++) if (c->extra[i] &&
        lba>=c->extra_base[i] && lba<c->extra_end[i]) {
        uint64_t pos=(lba-c->extra_base[i])*2352u+(offset%588u)*4u;
        if (pos+4u>c->extra_bytes[i]) return;
        const uint8_t *p=c->extra[i]+pos;
        *left=(int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
        *right=(int16_t)((uint16_t)p[2]|((uint16_t)p[3]<<8));
        return;
    }
}
