/* The guest clears the hover before polling. A host must not require the
 * previous hover or zero-page payload to be present at that poll.
 */
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef NDEBUG
#error Assertions required
#endif

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)length,md5));
    size_t bank=(jp?0x81800u:0x82000u)+3u*8192u;
    /* LDA #0, STA $2911, LDA #3, JSR pad reader, LDX $290D,
     * CPX #0, BEQ to the mode-zero path, then LDA #$50 / STA $2911.
     */
    const uint8_t poll[]={0xa9,0x00,0x8d,0x11,0x29,0xa9,0x03,0x20,
        jp?0xe7:0xed,0x44,0xae,0x0d,0x29,0xe0,0x00,0xf0,0x04,0x44,
        0x7b,0x80,0x6a,0xa9,0x50,0x8d,0x11,0x29};
    uint8_t actual[sizeof poll];
    assert(scene_media_copy_user(track,(size_t)length,md5,
        bank+((jp?0xd26bu:0xd279u)&8191u),actual,sizeof poll));
    assert(!memcmp(actual,poll,sizeof poll));
    /* The default helper builds C9/C7/CA, then publishes $50.
     * Its D588/D596 call reads the cursor shadow; this is later than
     * the pad poll and is not a host XY hitbox table.
     */
    const uint8_t payload[]={0xa9,0x02,0x85,0xc9,0xa2,0x0c,0x20,
        jp?0x88:0x96,0xd5,0x85,0xc8,0xa9,0xff,0x85,0xc7,0x85,
        0xca,0xa9,0x50,0x8d,0x11,0x29,0x60};
    assert(scene_media_copy_user(track,(size_t)length,md5,
        bank+((jp?0xd4feu:0xd50cu)&8191u),actual,sizeof payload));
    assert(!memcmp(actual,payload,sizeof payload));
    free(track);
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) { check(paths[i],ids[i],i<2); n++; }
    if (!n) return 77;
    puts("PASS: source hover is cleared before poll and rebuilt afterward");
    return 0;
}
