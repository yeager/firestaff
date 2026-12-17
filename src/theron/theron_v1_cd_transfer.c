#include "theron_v1_cd_transfer.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track19_inventory.h"
#include <stdlib.h>
#include <string.h>

struct TheronV1CdMedia {
    size_t size, width, gap, sectors;
    unsigned track, region;
    uint8_t bytes[];
};

TheronV1CdMedia *theron_v1_cd_media_open(const uint8_t *track, size_t size,
    const char *md5)
{
    size_t expected, width, gap;
    if (!track || !md5) return NULL;
    if (!strcmp(md5, THERON_TRACK02_MD5_JP_BIN))
        expected=8102640u, width=2352u, gap=224u;
    else if (!strcmp(md5, THERON_TRACK02_MD5_US_BIN))
        expected=8104992u, width=2352u, gap=225u;
    else if (!strcmp(md5, THERON_TRACK02_MD5_JP_ISO) ||
             !strcmp(md5, THERON_TRACK02_MD5_US_ISO))
        expected=6596608u, width=2048u, gap=0u;
    else return NULL;
    if (size!=expected || size>SIZE_MAX-sizeof(TheronV1CdMedia)) return NULL;
    TheronV1CdMedia *m=malloc(sizeof *m+size);
    if (!m) return NULL;
    m->size=size; m->width=width; m->gap=gap;
    m->sectors=size/width-gap; m->track=2;
    m->region=(!strcmp(md5,THERON_TRACK02_MD5_JP_BIN) ||
               !strcmp(md5,THERON_TRACK02_MD5_JP_ISO)) ? 1u : 2u;
    memcpy(m->bytes,track,size);
    if (!theron_v1_track02_raw_bytes_match_md5(m->bytes,size,md5)) {
        free(m);
        return NULL;
    }
    return m;
}

TheronV1CdMedia *theron_v1_cd_media_open_track19(const uint8_t *track,
    size_t size,const char *md5)
{
    size_t width,gap,sectors; unsigned region;
    if (!track || !md5) return NULL;
    if (!strcmp(md5,THERON_V1_TRACK19_JP_REV1_RAW_MD5) &&
        size==THERON_V1_TRACK19_JP_REV1_RAW_BYTES)
        width=2352,gap=224,sectors=3072,region=1;
    else if (!strcmp(md5,THERON_V1_TRACK19_US_RAW_MD5) &&
        size==THERON_V1_TRACK19_US_RAW_BYTES)
        width=2352,gap=225,sectors=2922,region=2;
    else if (!strcmp(md5,"f9f069a5e489b91207f3156059b756f1") && size==6291456u)
        width=2048,gap=0,sectors=3072,region=1;
    else if (!strcmp(md5,"51b40a17b92a30339957ba564aa0015c") && size==5984256u)
        width=2048,gap=0,sectors=2922,region=2;
    else return NULL;
    if (size>SIZE_MAX-sizeof(TheronV1CdMedia)) return NULL;
    TheronV1CdMedia *m=malloc(sizeof *m+size);
    if (!m) return NULL;
    m->size=size; m->width=width; m->gap=gap; m->sectors=sectors;
    m->track=19; m->region=region; memcpy(m->bytes,track,size);
    if (!theron_v1_track02_raw_bytes_match_md5(m->bytes,size,md5)) {
        free(m); return NULL;
    }
    return m;
}
unsigned theron_v1_cd_media_track(const TheronV1CdMedia *m)
{ return m ? m->track : 0u; }
unsigned theron_v1_cd_media_region(const TheronV1CdMedia *m)
{ return m ? m->region : 0u; }
size_t theron_v1_cd_media_pregap_sectors(const TheronV1CdMedia *m)
{ return m ? m->gap : 0u; }

void theron_v1_cd_media_close(TheronV1CdMedia *media) { free(media); }

bool theron_v1_cd_transfer_begin(TheronV1CdTransfer *t,
    const TheronV1CdMedia *m, uint32_t lba, uint32_t start,
    uint8_t mode, uint8_t count, uint16_t dest)
{
    /* Only the two verified cold local-memory requests are supported. */
    if (!t || !m || m->track!=2u || mode!=1u || !((count==2u && dest==0x3000u) ||
        (count==17u && dest==0x4000u)) || lba<start)
        return false;
    size_t sector=(size_t)(lba-start), total=m->size/m->width;
    if (sector>SIZE_MAX-m->gap) return false;
    sector+=m->gap;
    if (sector>=total || total-sector<count) return false;
    *t=(TheronV1CdTransfer){m,(sector-m->gap)*2048u,(size_t)count*2048u,dest,false};
    return true;
}

static bool byte_at(const TheronV1CdMedia *m, size_t offset, uint8_t *value)
{
    size_t sector=offset/2048u, in=offset%2048u;
    if (sector>SIZE_MAX-m->gap) return false;
    sector+=m->gap;
    if (sector>=m->size/m->width) return false;
    *value=m->bytes[sector*m->width+(m->width==2352u ? 16u : 0u)+in];
    return true;
}

bool theron_v1_cd_transfer_byte(TheronV1CdTransfer *t,
    TheronV1CdWrite write, void *context)
{
    uint8_t value;
    if (!t || !t->media || !write || t->failed || !t->remaining ||
        !byte_at(t->media,t->user_offset,&value)) return false;
    if (!write(context,t->destination,value)) {
        t->failed=true;
        return false;
    }
    ++t->user_offset;
    ++t->destination;
    --t->remaining;
    return true;
}

size_t theron_v1_cd_media_sector_count(const TheronV1CdMedia *m)
{
    return m ? m->sectors : 0u;
}

bool theron_v1_cd_media_read_sector(const TheronV1CdMedia *m,
    size_t sector,uint8_t out[2048])
{
    if (!m || !out || sector>=theron_v1_cd_media_sector_count(m)) return false;
    size_t raw=(sector+m->gap)*m->width+(m->width==2352u ? 16u : 0u);
    memcpy(out,m->bytes+raw,2048u);
    return true;
}
