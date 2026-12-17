#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_bitmap_initial_banks.h"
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
    TheronV1SceneColdBanks80To83 earlier={0}, earlier_saved;
    if (!theron_v1_scene_cold_banks80_83_read(track,(size_t)n,md5,&earlier) ||
        !earlier.ready || strcmp(earlier.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x83u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || earlier.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^earlier.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0xdbbd0a236321d39f),UINT64_C(0xaf5c9e2b3290259b),
             UINT64_C(0x47096d7faf82ca74),UINT64_C(0xe36a38bf2707bec5)}, /* JP */
            {UINT64_C(0x134e3013d73cb080),UINT64_C(0x5f76c29af837196e),
             UINT64_C(0x9c3f788deb2d2f6f),UINT64_C(0x49d9f40b8a739f64)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    earlier_saved=earlier;
    TheronV1SceneColdBanks7CTo7F code_banks={0}, code_saved;
    if (!theron_v1_scene_cold_banks7c_7f_read(track,(size_t)n,md5,&code_banks) ||
        !code_banks.ready || strcmp(code_banks.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x73u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || code_banks.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^code_banks.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0x2fdef5da4d4dc5fb),UINT64_C(0x9040fbafd0f4655f),
             UINT64_C(0xdabf91b21c0fbfd9),UINT64_C(0xece3250627dfaacf)}, /* JP */
            {UINT64_C(0xba1f3564c09221a8),UINT64_C(0x9ce293769f6836ac),
             UINT64_C(0xc1e2304d4e764c7c),UINT64_C(0xe3a8e351ceb77859)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    code_saved=code_banks;
    TheronV1SceneColdBanks78To7B overlap={0}, overlap_saved;
    if (!theron_v1_scene_cold_banks78_7b_read(track,(size_t)n,md5,&overlap) ||
        !overlap.ready || strcmp(overlap.track02_md5,md5)) { free(track); return 1; }
    for (unsigned b=0;b<4u;++b) {
        uint64_t fingerprint=UINT64_C(14695981039346656037);
        for (size_t i=0;i<8192u;++i) {
            size_t sector=0x63u+4u*b+i/2048u, offset=i%2048u;
            size_t raw=iso ? sector*2048u+offset :
                ((jp ? 224u : 225u)+sector)*2352u+16u+offset;
            if (raw>=(size_t)n || overlap.bytes[b][i]!=track[raw]) { free(track); return 1; }
            fingerprint=(fingerprint^overlap.bytes[b][i])*UINT64_C(1099511628211);
        }
        static const uint64_t expected[2][4]={
            {UINT64_C(0xc90a0321ac047f28),UINT64_C(0xde3208e7c1d6b8bf),
             UINT64_C(0xabf04eb20ec957a4),UINT64_C(0x0e99e93289ad73cd)}, /* JP */
            {UINT64_C(0x708c1e3dc006d159),UINT64_C(0x869e96e5cc2cdaca),
             UINT64_C(0xcb4757caf5cdbf54),UINT64_C(0x68d17422ba477d70)} /* US */
        };
        if (fingerprint!=expected[jp ? 0 : 1][b]) { free(track); return 1; }
    }
    if (jp) {
        TheronV1BitmapInitialBanks *bitmap=malloc(sizeof *bitmap);
        if (!bitmap || !theron_v1_bitmap_initial_banks_read(track,(size_t)n,md5,bitmap)) {
            free(bitmap); free(track); return 1;
        }
        const uint8_t *bank78=theron_v1_bitmap_initial_bank(bitmap,0x78u);
        bool equal=bank78 && !memcmp(bank78,overlap.bytes[0],8192u);
        free(bitmap);
        if (!equal) { free(track); return 1; }
    }
    overlap_saved=overlap;
    before=bank;
    track[0]^=1;
    if (theron_v1_scene_cold_bank87_read(track,(size_t)n,md5,&bank) ||
        memcmp(&bank,&before,sizeof bank) ||
        theron_v1_scene_cold_banks84_86_read(track,(size_t)n,md5,&preceding) ||
        memcmp(&preceding,&saved,sizeof saved) ||
        theron_v1_scene_cold_banks80_83_read(track,(size_t)n,md5,&earlier) ||
        memcmp(&earlier,&earlier_saved,sizeof earlier) ||
        theron_v1_scene_cold_banks7c_7f_read(track,(size_t)n,md5,&code_banks) ||
        memcmp(&code_banks,&code_saved,sizeof code_banks) ||
        theron_v1_scene_cold_banks78_7b_read(track,(size_t)n,md5,&overlap) ||
        memcmp(&overlap,&overlap_saved,sizeof overlap)) { free(track); return 1; }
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
