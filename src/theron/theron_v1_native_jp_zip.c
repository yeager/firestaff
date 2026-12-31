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
    if (strlen(path)>=sizeof z.archive_path) goto fail;
    memcpy(z.archive_path,path,strlen(path)+1u);
    *out=z; return true;
fail:
    theron_v1_native_jp_zip_close(&z); return false;
}

/* MD5 values of the original Rev 1 ZIP members, including stored pregap.
 * The original CUE puts INDEX 01 of track 03 at sector 150 in its member.
 * Other audio members start at sector zero. Data tracks are excluded. */
bool theron_v1_native_jp_zip_audio(const TheronV1NativeJpZip *zip, unsigned track,
    uint8_t **data, size_t *size, size_t *offset, size_t *length)
{
    static const char *const hashes[20]={
        NULL,
        "94b35e830f55eb6ec03222eb081b6763",NULL,
        "01ab0d75a20c7bf187e64b74d5d03de1",
        "713c8d4508e9d46823e92c7ec0bfee3f",
        "c1c4bf386d31f2796e71d7105ef79401",
        "425166a23030f1383b0e844aabd4d079",
        "89fc2e16dbb5a641e4328fa4bc46149e",
        "60b6b1ffde9e7d8f917588a2af3ee45c",
        "2e99a2f0665e2bfca3fa1ab5b1e398e8",
        "943edfed43d6896d0ecbc842b0679db9",
        "cab482776ffa43b0d51038ae100fcc0a",
        "3ef494e21ad5d11ef16a511c31e3bd5a",
        "6e9a05c80a62e57b31262dfadaa2aa02",
        "ad5498ca1f608c0f8269342bd08894d7",
        "bd9811d60f31a253f33339e63a75ff55",
        "23c5ebab1e6078a376b04534b6a285f2",
        "77e3f7b35a8fe89f2800023b1452d7ea",
        "aa6593c7308051452916589bd8bc8f94",NULL
    };
    char name[128];
    uint8_t *mapped=NULL;
    size_t mapped_size=0u, expected, skip;
    int n;
    if (!zip || !zip->cue || !zip->archive_path[0] || !data || !size ||
        !offset || !length || track>=20u || !hashes[track] ||
        !theron_v1_jp_original_toc_matches(&zip->toc)) return false;
    expected=theron_v1_jp_original_track_size(track);
    skip=track==3u ? 150u*2352u : 0u;
    if (expected<=skip) return false;
    n=snprintf(name,sizeof name,
        "Dungeon Master - Theron's Quest (Japan) (Rev 1) (Track %02u).bin",track);
    if (n<0 || (size_t)n>=sizeof name ||
        firestaff_zip_extract_by_name_mapped_exact_size(zip->archive_path,
            name,expected,&mapped,&mapped_size)) return false;
    if (!theron_v1_track02_raw_bytes_match_md5(mapped,mapped_size,hashes[track])) {
        firestaff_zip_free_mapped(mapped,mapped_size);
        return false;
    }
    *data=mapped; *size=mapped_size; *offset=skip; *length=mapped_size-skip;
    return true;
}
