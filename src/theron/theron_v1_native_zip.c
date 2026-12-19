#include "theron_v1_native_zip.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
#include "firestaff_zip_extract.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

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

/* Try only case variants of the selected descriptor's own stem. This
 * accommodates case-sensitive filesystems without searching other discs. */
static bool clonecd_sidecar(const char *ccd,const char *lower,char *out,size_t cap)
{
    size_t n=strlen(ccd);
    if (n<4 || n>=cap) return false;
    bool upper=ccd[n-3]>='A' && ccd[n-3]<='Z';
    memcpy(out,ccd,n-3);
    for (unsigned attempt=0;attempt<8;attempt++) {
        unsigned mask=upper ? (7u^attempt) : attempt;
        for (unsigned i=0;i<3;i++)
            out[n-3+i]=(char)((mask&(1u<<i)) ? toupper((unsigned char)lower[i]) : lower[i]);
        out[n]=0;
        FILE *f=fopen(out,"rb");
        if (f) { fclose(f); return true; }
    }
    out[0]=0;
    return false;
}
bool theron_v1_native_clonecd_paths_us(const char *ccd, char *img, size_t img_cap,
    char *sub, size_t sub_cap, char *track02, size_t track_cap, TheronV1CdToc *toc)
{
    if (!ccd || !img || !sub || !track02 || !toc) return false;
    size_t n=strlen(ccd);
    if (n<4 || ccd[n-4]!='.' || tolower((unsigned char)ccd[n-3])!='c' ||
        tolower((unsigned char)ccd[n-2])!='c' || tolower((unsigned char)ccd[n-1])!='d' ||
        n>=img_cap || n>=sub_cap || !theron_v1_cd_toc_resolve_us_clonecd(ccd,toc))
        return false;
    if (!clonecd_sidecar(ccd,"img",img,img_cap) ||
        !clonecd_sidecar(ccd,"sub",sub,sub_cap)) return false;
    uint32_t first=toc->tracks[1].start_lba, end=toc->tracks[2].start_lba;
    if (first!=3234u || end!=6605u) return false;
    int written=snprintf(track02,track_cap,"%s::slice@%zu:%zu",img,
        (size_t)first*2352u,(size_t)(end-first)*2352u);
    return written>0 && (size_t)written<track_cap;
}
