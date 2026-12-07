/* Independent fixed vectors from original RANDOM: seed*0xBB40E62D+11,
 * draw=(seed>>8)&3. No oracle calls the production selector or RNG. */
#include "dm1_v1_f0225_escape_selection_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d\n", __LINE__); return 1; } } while (0)
static int vector(const int cages[4], const int allowed[4], unsigned seed,
                  int selected, int slot, int draws, unsigned finalSeed)
{
    struct RngState_Compat rng = {seed};
    DM1_F0225EscapeSelectionPc34 out;
    int cageCopy[4], allowedCopy[4];
    memcpy(cageCopy,cages,sizeof(cageCopy));
    memcpy(allowedCopy,allowed,sizeof(allowedCopy));
    CHECK(DM1_F0225_SelectEscapePc34(cages,allowed,&rng,&out));
    CHECK(out.selected==selected && out.slot==slot && out.drawCount==draws);
    CHECK(rng.seed==finalSeed);
    CHECK(!memcmp(cages,cageCopy,sizeof(cageCopy)));
    CHECK(!memcmp(allowed,allowedCopy,sizeof(allowedCopy)));
    return 0;
}
int main(void)
{
    const int none[4]={0,0,0,0}, all[4]={1,1,1,1};
    const int south[4]={0,0,0,1}, east[4]={0,1,0,0};
    const int nsCages[4]={0,0,1,1}, three[4]={1,1,1,0};
    CHECK(!vector(all,all,0x12345678u,0,-1,0,0x12345678u));
    CHECK(!vector(none,all,1,1,2,1,0xbb40e638u));
    /* Seed0 yields slot0,3,2,0; denied attempts MUST each draw anew. */
    CHECK(!vector(none,south,0,1,3,2,0x0bc9e3fau));
    CHECK(!vector(none,east,0,1,1,4,0x46f91084u));
    CHECK(!vector(none,none,0,0,-1,4,0x46f91084u));
    CHECK(!vector(nsCages,east,0,1,1,2,0x0bc9e3fau));
    CHECK(!vector(three,none,0,0,-1,1,11));
    int bad[4]={0,0,2,0};
    struct RngState_Compat rng={7};
    DM1_F0225EscapeSelectionPc34 out={9,8,7}, old=out;
    CHECK(!DM1_F0225_SelectEscapePc34(bad,all,&rng,&out));
    CHECK(rng.seed==7 && !memcmp(&out,&old,sizeof(out)));
    CHECK(!DM1_F0225_SelectEscapePc34(all,bad,&rng,&out));
    CHECK(rng.seed==7 && !memcmp(&out,&old,sizeof(out)));
    CHECK(!DM1_F0225_SelectEscapePc34(NULL,all,&rng,&out));
    CHECK(rng.seed==7 && !memcmp(&out,&old,sizeof(out)));
    puts("PASS F0225 fixed selection/RNG vectors; physical integration not tested");
    return 0;
}
