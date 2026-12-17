#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check(const char *path, const char *md5, bool iso, bool jp)
{
    FILE *f=fopen(path,"rb");
    if (!f || fseek(f,0,SEEK_END)) { if (f) fclose(f); return 1; }
    long n=ftell(f);
    if (n<=0 || fseek(f,0,SEEK_SET)) { fclose(f); return 1; }
    uint8_t *track=malloc((size_t)n);
    if (!track || fread(track,1,(size_t)n,f)!=(size_t)n) {
        free(track); fclose(f); return 1;
    }
    fclose(f);
    TheronV1SceneColdBank87 bank={0}, before;
    if (!theron_v1_scene_cold_bank87_read(track,(size_t)n,md5,&bank) ||
        !bank.ready || strcmp(bank.track02_md5,md5)) { free(track); return 1; }
    uint64_t hash=UINT64_C(14695981039346656037);
    for (size_t i=0;i<sizeof bank.bytes;++i) {
        size_t sector=0x9fu+i/2048u, offset=i%2048u;
        size_t raw=iso ? sector*2048u+offset :
            ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
        if (raw>=(size_t)n || bank.bytes[i]!=track[raw]) { free(track); return 1; }
        hash=(hash^bank.bytes[i])*UINT64_C(1099511628211);
    }
    /* FNV-1a of all 8192 observed $87 writes in each cold capture. */
    if (hash!=(jp ? UINT64_C(0x0953e7a05beca320) : UINT64_C(0x2873fd6b0ab7e576))) { free(track); return 1; }
    TheronV1SceneColdBanks84To86 preceding={0}, saved;
    if (!theron_v1_scene_cold_banks84_86_read(track,(size_t)n,md5,&preceding) ||
        !preceding.ready || strcmp(preceding.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<3u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x93u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || preceding.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^preceding.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][3]={
            {UINT64_C(0x5a85ab63f9e39c85),UINT64_C(0x74147c0232ea1517),
             UINT64_C(0x377ab630a2138c42)}, /* JP */
            {UINT64_C(0xb437a43fdea9d57b),UINT64_C(0x8ec60828308c1028),
             UINT64_C(0xee6f16c56c8ce220)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    saved=preceding;
    before=bank;
    track[0]^=1;
    if (theron_v1_scene_cold_bank87_read(track,(size_t)n,md5,&bank) ||
        memcmp(&bank,&before,sizeof bank) ||
        theron_v1_scene_cold_banks84_86_read(track,(size_t)n,md5,&preceding) ||
        memcmp(&preceding,&saved,sizeof saved)) { free(track); return 1; }
    free(track);
    return 0;
}

int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned tested=0;
    for (unsigned i=0;i<4u;++i) if (paths[i]) {
        if (check(paths[i],ids[i],(i&1u)!=0u,i<2u)) return 1;
        ++tested;
    }
    if (!tested) return 77;
    puts("PASS: cold regional bank $87 CD transfer projection");
    return 0;
}
