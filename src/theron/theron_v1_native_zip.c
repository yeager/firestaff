#include "theron_v1_native_zip.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "firestaff_zip_extract.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

bool theron_v1_native_zip_path(const char *path,char *out,size_t cap)
{
    if (!path || !out || !cap) return false;
    const char *end=strstr(path,"::");
    size_t n=end ? (size_t)(end-path) : strlen(path);
    if (n<4 || n>=cap || path[n-4]!='.' ||
        tolower((unsigned char)path[n-3])!='z' ||
        tolower((unsigned char)path[n-2])!='i' ||
        tolower((unsigned char)path[n-1])!='p') return false;
    memcpy(out,path,n); out[n]=0; return true;
}
void theron_v1_native_zip_close(TheronV1NativeZip *z)
{
    if (!z) return;
    firestaff_zip_free_mapped(z->ccd,z->ccd_size);
    firestaff_zip_free_mapped(z->img,z->img_size);
    firestaff_zip_free_mapped(z->sub,z->sub_size);
    free(z->track02); free(z->track19);
    memset(z,0,sizeof *z);
}
static uint8_t *project(const uint8_t *img,size_t size,uint32_t first,size_t count)
{
    if (!img || count>SIZE_MAX/2048u || first>size/2352u ||
        count>size/2352u-first) return NULL;
    uint8_t *p=malloc(count*2048u);
    if (!p) return NULL;
    for (size_t i=0;i<count;i++) memcpy(p+i*2048u,img+(first+i)*2352u+16u,2048u);
    return p;
}
bool theron_v1_native_zip_open_us(const char *path,TheronV1NativeZip *out)
{
    if (!path || !out) return false;
    TheronV1NativeZip z={0};
    if (firestaff_zip_extract_by_name_mapped_exact_size(path,
            "Dungeon Master - Theron's Quest (USA).ccd",3611u,&z.ccd,&z.ccd_size) ||
        firestaff_zip_extract_by_name_mapped_exact_size(path,
            "Dungeon Master - Theron's Quest (USA).img",417971568u,&z.img,&z.img_size) ||
        firestaff_zip_extract_by_name_mapped_exact_size(path,
            "Dungeon Master - Theron's Quest (USA).sub",17060064u,&z.sub,&z.sub_size) ||
        !theron_v1_cd_toc_resolve_us_clonecd_bytes(z.ccd,z.ccd_size,&z.toc) ||
        !theron_v1_track02_raw_bytes_match_md5(z.img,z.img_size,"45d0593e3574ac92bd5a2d0170eb5383") ||
        !theron_v1_track02_raw_bytes_match_md5(z.sub,z.sub_size,"0198f939a8b82dd03b75a93435f6d138"))
        goto fail;
    z.size02=3221u*2048u; z.size19=2922u*2048u;
    z.track02=project(z.img,z.img_size,z.toc.tracks[1].start_lba,3221u);
    z.track19=project(z.img,z.img_size,z.toc.tracks[18].start_lba,2922u);
    if (!z.track02 || !z.track19 ||
        !theron_v1_track02_raw_bytes_match_md5(z.track02,z.size02,THERON_TRACK02_MD5_US_ISO) ||
        !theron_v1_track02_raw_bytes_match_md5(z.track19,z.size19,"51b40a17b92a30339957ba564aa0015c"))
        goto fail;
    *out=z; return true;
fail:
    theron_v1_native_zip_close(&z); return false;
}
