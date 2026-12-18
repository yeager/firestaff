#include "theron_v1_jp_original_disc.h"
#include "theron_v1_adpcm_dma.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include <stdlib.h>
#include <string.h>

/* Original Japan Rev 1 multi-bin archive. Each length is the corresponding
 * original BIN size divided by 2352. INDEX 01 offsets come from the pinned
 * CUE (tracks 02, 03 and 19). The gaps are stored in the BIN files. */
static const uint32_t sectors[19]={
    3366,3445,12801,6730,5490,2675,13717,12839,6932,8597,
    11237,13793,7684,2501,13981,10470,32906,5811,3296
};
static const uint32_t index01[19]={
    0,224,150,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,224
};
size_t theron_v1_jp_original_track_size(unsigned track)
{ return track>=1u && track<=19u ? (size_t)sectors[track-1u]*2352u : 0u; }
static TheronV1CdToc original_toc(void)
{
    TheronV1CdToc toc={0};
    uint32_t pos=0;
    toc.count=19;
    for (unsigned i=0;i<19;i++) {
        toc.tracks[i]=(TheronV1CdTocTrack){(uint8_t)(i+1u),
            (uint8_t)(i==1u || i==18u ? 4u : 0u),pos+index01[i]};
        pos+=sectors[i];
    }
    toc.leadout=pos;
    return toc;
}
bool theron_v1_jp_original_toc_matches(const TheronV1CdToc *toc)
{
    if (!toc) return false;
    TheronV1CdToc expected=original_toc();
    if (toc->count!=expected.count || toc->leadout!=expected.leadout) return false;
    for (unsigned i=0;i<expected.count;i++)
        if (toc->tracks[i].number!=expected.tracks[i].number ||
            toc->tracks[i].control!=expected.tracks[i].control ||
            toc->tracks[i].start_lba!=expected.tracks[i].start_lba) return false;
    return true;
}
static bool media_ok(const TheronV1CdMedia *a,const TheronV1CdMedia *b)
{
    return theron_v1_cd_media_track(a)==2u && theron_v1_cd_media_track(b)==19u &&
        theron_v1_cd_media_region(a)==1u && theron_v1_cd_media_region(b)==1u &&
        theron_v1_cd_media_sector_count(a)==3221u &&
        theron_v1_cd_media_sector_count(b)==3072u;
}
bool theron_v1_jp_original_toc(const uint8_t *cue,size_t n,
    const TheronV1CdMedia *a,const TheronV1CdMedia *b,TheronV1CdToc *out)
{
    if (!out || !media_ok(a,b) || n!=2363u ||
        !theron_v1_track02_raw_bytes_match_md5(cue,n,"85706e7c2f658bc2792511d618dfc7a5"))
        return false;
    *out=original_toc();
    return true;
}
bool theron_v1_native_cdda_bind_jp_original(TheronV1NativeCdda *c,TheronV1CdDrive *d,
    TheronV1AdpcmDma *dma,const uint8_t *a,size_t na,const uint8_t *b,size_t nb)
{
    if (!c || !d || !d->bound || d->cdda || !dma || !dma->bound || dma->cdda ||
        !media_ok(d->media,d->track19) || !a || !b ||
        na!=(size_t)sectors[12]*2352u || nb!=(size_t)sectors[16]*2352u)
        return false;
    TheronV1CdToc toc=original_toc();
    if (d->toc.count!=toc.count || d->toc.leadout!=toc.leadout) return false;
    for (unsigned i=0;i<toc.count;i++)
        if (d->toc.tracks[i].number!=toc.tracks[i].number ||
            d->toc.tracks[i].control!=toc.tracks[i].control ||
            d->toc.tracks[i].start_lba!=toc.tracks[i].start_lba) return false;
    if (!theron_v1_track02_raw_bytes_match_md5(a,na,"6e9a05c80a62e57b31262dfadaa2aa02") ||
        !theron_v1_track02_raw_bytes_match_md5(b,nb,"77e3f7b35a8fe89f2800023b1452d7ea"))
        return false;
    TheronV1NativeCdda tmp={.play_mode=1u};
    tmp.audio[0]=malloc(na); tmp.audio[1]=malloc(nb);
    if (!tmp.audio[0] || !tmp.audio[1]) {
        free(tmp.audio[0]); free(tmp.audio[1]); return false;
    }
    memcpy(tmp.audio[0],a,na); memcpy(tmp.audio[1],b,nb);
    tmp.bytes[0]=na; tmp.bytes[1]=nb;
    tmp.start[0]=toc.tracks[12].start_lba; tmp.end[0]=toc.tracks[13].start_lba;
    tmp.start[1]=toc.tracks[16].start_lba; tmp.end[1]=toc.tracks[17].start_lba;
    tmp.bound=true; tmp.drive=d; tmp.dma=dma;
    *c=tmp; d->cdda=c; dma->cdda=c;
    return true;
}
