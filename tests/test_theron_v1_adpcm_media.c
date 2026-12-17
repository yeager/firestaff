#include "theron_v1_adpcm_media.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int test_region(const char *path, bool jp)
{
    if (!path) return 77;
    FILE *f=fopen(path,"rb");
    if (!f) return 1;
    size_t size=jp ? 8102640u : 8104992u, gap=jp ? 224u : 225u;
    const char *md5=jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN;
    const char *iso_md5=jp ? THERON_TRACK02_MD5_JP_ISO : THERON_TRACK02_MD5_US_ISO;
    uint8_t *bin=malloc(size), *iso=malloc(6596608u);
    assert(bin && iso);
    assert(fread(bin,1,size,f)==size && fgetc(f)==EOF);
    fclose(f);
    for (size_t i=0;i<3221u;i++)
        memcpy(iso+i*2048u,bin+(i+gap)*2352u+16u,2048u);
    Theron_V1_AdpcmMedia *raw=theron_v1_adpcm_media_open(bin,size,md5);
    Theron_V1_AdpcmMedia *packed=theron_v1_adpcm_media_open(iso,6596608u,iso_md5);
    assert(raw && packed);
    assert(!theron_v1_adpcm_media_open(bin,size-1u,md5));
    assert(!theron_v1_adpcm_media_open(bin,size,"unknown"));
    assert(!theron_v1_adpcm_media_open(iso,6596608u,
        jp ? THERON_TRACK02_MD5_US_ISO : THERON_TRACK02_MD5_JP_ISO));
    uint32_t first=jp ? 3590u : 3234u;
    uint8_t expected[2048], got[2048];
    memcpy(expected,iso+1626u*2048u,2048);
    /* Both handles must remain valid after caller-owned input changes. */
    memset(bin,0,size); memset(iso,0,6596608u);
    assert(!theron_v1_adpcm_media_open(bin,size,md5));
    free(bin); free(iso);
    static Theron_V1_AdpcmDevice d;
    theron_v1_adpcm_init(&d);
    assert(theron_v1_adpcm_media_load(raw,&d,first+1626u,0,0,2048));
    assert(theron_v1_adpcm_read(&d,0,got,2048) && !memcmp(got,expected,2048));
    assert(theron_v1_adpcm_media_load(packed,&d,first+1626u,0,2048,2048));
    assert(theron_v1_adpcm_read(&d,2048,got,2048) && !memcmp(got,expected,2048));
    assert(theron_v1_adpcm_media_load(raw,&d,first+3220u,2047,4096,1));
    assert(!theron_v1_adpcm_media_load(raw,&d,first+3221u,0,0,1));
    assert(!theron_v1_adpcm_media_load(raw,&d,first-1u,0,0,1));
    assert(!theron_v1_adpcm_media_load(raw,&d,first,2047,0,2));
    assert(!theron_v1_adpcm_media_load(raw,&d,first,0,65535,2));
    assert(!theron_v1_adpcm_media_load(NULL,&d,first,0,0,1));
    assert(theron_v1_adpcm_read(&d,0,got,2048) && !memcmp(got,expected,2048));
    /* Decode a bounded diagnostic window from the authentic sector.
     * The zero predictor is a test boundary, not a claimed playback start. */
    static const int16_t samples[16]={-10,-28,-13,1,-29,0,3,-28,
                                      35,-83,-67,-24,-116,-249,-409,-259};
    Theron_V1_AdpcmMedia *formats[]={raw,packed};
    for (unsigned format=0;format<2;++format) {
        theron_v1_adpcm_init(&d);
        assert(theron_v1_adpcm_media_load(formats[format],&d,first+1626u,32,0,8));
        Theron_V1_SyscardAdPlayRequest request={.length=8};
        assert(theron_v1_adpcm_play(&d,&request)==THERON_V1_ADPCM_OK);
        for (unsigned i=0;i<16;++i) {
            int16_t sample;
            assert(theron_v1_adpcm_clock(&d,&sample) && sample==samples[i]);
        }
        int16_t sample;
        assert(!theron_v1_adpcm_clock(&d,&sample));
    }
    theron_v1_adpcm_media_close(raw);
    theron_v1_adpcm_media_close(packed);
    return 0;
}

int main(void)
{
    int jp=test_region(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),true);
    int us=test_region(getenv("FIRESTAFF_THERON_TRACK02_RAW"),false);
    if (jp==1 || us==1) return 1;
    if (jp==77 && us==77) return 77;
    puts("Owned authenticated ADPCM media binding passed");
    return 0;
}
