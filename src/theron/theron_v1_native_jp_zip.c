#include "theron_v1_native_jp_zip.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_track19_inventory.h"
#include "firestaff_zip_extract.h"
#include <string.h>
#include <stdio.h>

void theron_v1_native_jp_zip_close(TheronV1NativeJpZip *z)
{
    if (!z) return;
    firestaff_zip_free_mapped(z->cue,z->cue_size);
    firestaff_zip_free_mapped(z->track02,z->size02);
    firestaff_zip_free_mapped(z->track19,z->size19);
    firestaff_zip_free_mapped(z->audio13,z->size13);
    firestaff_zip_free_mapped(z->audio17,z->size17);
    memset(z,0,sizeof *z);
}
bool theron_v1_native_jp_zip_open(const char *path,TheronV1NativeJpZip *out)
{
    if (!path || !out) return false;
    TheronV1NativeJpZip z={0};
    const char *prefix="Dungeon Master - Theron's Quest (Japan) (Rev 1)";
    char name[128];
    char member_names[19][128];
    FirestaffZipExpectedMember members[20];
    members[0]=(FirestaffZipExpectedMember){"Dungeon Master - Theron's Quest (Japan) (Rev 1).cue",2363u};
    for (unsigned i=0;i<19u;i++) {
        int n=snprintf(member_names[i],sizeof member_names[i],"%s (Track %02u).bin",prefix,i+1u);
        if (n<0 || (size_t)n>=sizeof member_names[i]) goto fail;
        members[i+1u]=(FirestaffZipExpectedMember){member_names[i],theron_v1_jp_original_track_size(i+1u)};
    }
    if (firestaff_zip_verify_members(path,members,20u)) goto fail;
    /* Every requested size is bounded before decompression. No archive member
     * is extracted to disk. */
    if (firestaff_zip_extract_by_name_mapped_exact_size(path,
            "Dungeon Master - Theron's Quest (Japan) (Rev 1).cue",2363u,&z.cue,&z.cue_size))
        goto fail;
    const unsigned tracks[]={2,19,13,17};
    const size_t sizes[]={8102640u,7752192u,18072768u,77394912u};
    uint8_t **data[]={&z.track02,&z.track19,&z.audio13,&z.audio17};
    size_t *length[]={&z.size02,&z.size19,&z.size13,&z.size17};
    for (unsigned i=0;i<4;i++) {
        int n=snprintf(name,sizeof name,"%s (Track %02u).bin",prefix,tracks[i]);
        if (n<0 || (size_t)n>=sizeof name ||
            firestaff_zip_extract_by_name_mapped_exact_size(path,name,sizes[i],data[i],length[i]))
            goto fail;
    }
    TheronV1CdMedia *a=theron_v1_cd_media_open(z.track02,z.size02,THERON_TRACK02_MD5_JP_BIN);
    TheronV1CdMedia *b=theron_v1_cd_media_open_track19(z.track19,z.size19,
        THERON_V1_TRACK19_JP_REV1_RAW_MD5);
    bool ok=theron_v1_jp_original_toc(z.cue,z.cue_size,a,b,&z.toc) &&
        theron_v1_track02_raw_bytes_match_md5(z.audio13,z.size13,"6e9a05c80a62e57b31262dfadaa2aa02") &&
        theron_v1_track02_raw_bytes_match_md5(z.audio17,z.size17,"77e3f7b35a8fe89f2800023b1452d7ea");
    theron_v1_cd_media_close(a); theron_v1_cd_media_close(b);
    if (!ok) goto fail;
    *out=z; return true;
fail:
    theron_v1_native_jp_zip_close(&z); return false;
}
