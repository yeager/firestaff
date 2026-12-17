#include "theron_v1_adpcm_media_sector.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f=fopen(path,"rb");
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) { fclose(f); return NULL; }
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return NULL; }
    uint8_t *p=malloc((size_t)n);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n) {
        free(p); fclose(f); return NULL;
    }
    fclose(f); *size=(size_t)n; return p;
}

static int msf_lba(const uint8_t *header)
{
    if (header[0] || header[11] || header[15]!=1) return -1;
    for (unsigned i=1;i<=10;i++) if (header[i]!=0xff) return -1;
    int v[3];
    for (unsigned i=0;i<3;i++) {
        unsigned b=header[12+i];
        if ((b & 15u)>9u || (b >> 4)>9u) return -1;
        v[i]=(int)((b >> 4)*10u+(b & 15u));
    }
    if (v[1]>=60 || v[2]>=75) return -1;
    return (v[0]*60+v[1])*75+v[2]-150;
}

static int test_pair(const char *bin_path,const char *iso_path,int jp)
{
    if (!bin_path) return 77;
    size_t bn=0,in=0;
    uint8_t *bin=read_file(bin_path,&bn), *iso=NULL;
    if (!bin) return 1;
    if (iso_path) iso=read_file(iso_path,&in);
    else {
        /* Reconstruct only in test memory. The loader independently verifies
         * the full ISO MD5 before accepting this user-data stream. */
        size_t gap=jp ? 224u : 225u;
        if (bn%2352u || bn/2352u<=gap) { free(bin); return 1; }
        in=(bn/2352u-gap)*2048u;
        iso=malloc(in);
        if (iso) for (size_t i=0;i<in/2048u;i++)
            memcpy(iso+i*2048u,bin+(i+gap)*2352u+16u,2048u);
    }
    if (!iso) { free(bin); return 1; }
    const char *bm=jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN;
    const char *im=jp ? THERON_TRACK02_MD5_JP_ISO : THERON_TRACK02_MD5_US_ISO;
    uint32_t first=jp ? 3590u : 3234u, lba=first+1626u;
    size_t pregap=jp ? 224u : 225u;
    size_t raw=(1626u+pregap)*2352u+16u+37u;
    if (raw+200u>bn || msf_lba(bin+pregap*2352u)!=(int)first ||
        msf_lba(bin+(1626u+pregap)*2352u)!=(int)lba) {
        free(bin); free(iso); return 1;
    }
    static Theron_V1_AdpcmDevice a,b;
    theron_v1_adpcm_init(&a); theron_v1_adpcm_init(&b);
    int ok=theron_v1_adpcm_load_sector(&a,bin,bn,bm,lba,37,500,200) &&
        theron_v1_adpcm_load_sector(&b,iso,in,im,lba,37,500,200);
    uint8_t ab[200],bb[200];
    ok=ok && theron_v1_adpcm_read(&a,500,ab,200) &&
        theron_v1_adpcm_read(&b,500,bb,200) &&
        !memcmp(ab,bb,200) && !memcmp(ab,bin+raw,200);
    ok=ok && !theron_v1_adpcm_load_sector(&a,bin,bn,bm,first-1,0,500,1) &&
        !theron_v1_adpcm_load_sector(&a,bin,bn,bm,lba,2047,500,2) &&
        !theron_v1_adpcm_load_sector(&a,bin,bn,bm,lba,0,65535,2);
    bin[raw]^=1;
    ok=ok && !theron_v1_adpcm_load_sector(&a,bin,bn,bm,lba,37,500,200) &&
        theron_v1_adpcm_read(&a,500,bb,200) && !memcmp(ab,bb,200);
    free(bin); free(iso); return ok ? 0 : 1;
}

int main(void)
{
    int jp=test_pair(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),1);
    int us=test_pair(getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO"),0);
    if (jp==1 || us==1) return 1;
    if (jp==77 && us==77) return 77;
    puts("Authenticated ADPCM sector transfer parity passed");
    return 0;
}
