#include "dm1_v1_offparty_edition_policy.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
    static const char *md5[]={"c10c512f63461ebe79b5ac365115b61b","edf47d7da5de8184604d6d80477ef01f","fa6b1aa29e191418713bf2cda93d962e","f934d97e43e1ba6e5159839acbcd0611","b3cfd84e44cdf07ce2eeba47e87f772b","7eee396993745e8af212f44d75ff6c1a","5095a13692702235d2e74f6b2b1367a9","9ce2eaf7a9e78620e3f17594437caffa","2bdc5f431f84c0ece738f54dbd787c3b","0d7af44dd14f383464288abdcec76afc","6a2f135b53c2220f0251fa103e2a6e7e","dd373954b3fb127db7387946131ea322","0679e39da9dcc2e855cb33c6c64ddcb5","b35931b55db649a1bd2d415b61b29801","7f9458e4a3972d06e649a6fa85a7f34b","491ca939f9abb33ceeb26619b841fe91","1045a36952e64eb2bc7b4c7b2965b112","eaec2131541573658da99c13865c2e67","3e3b9b1800c67b4ce850e087813c325d","fe08a97c64766614b71164fa06eda545"};
    static const int timing[20]={2,2,2,2,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2};
    static const int address[20]={2,2,2,2,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2};
    static const int endian[20]={1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,2};
    DM1OffPartySourcePolicy p;int bound,old;
    for(int i=0;i<20;i++){
        CHECK(dm1_v1_offparty_source_policy_resolve_graphics_md5(md5[i],&p));
        CHECK(p.timing==timing[i]&&p.addressMode==address[i]&&p.nativeEndian==endian[i]);
        CHECK(dm1_v1_offparty_policy_resolve_graphics_md5(md5[i],&old)&&old==timing[i]);
        CHECK(dm1_v1_offparty_source_policy_bind_admitted_graphics(1,md5[i],&bound,&p)&&bound==1);
        CHECK(p.timing==timing[i]&&p.addressMode==address[i]&&p.nativeEndian==endian[i]);
        CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,md5[i],&bound,&old)&&bound==1&&old==timing[i]);
        CHECK(!dm1_v1_offparty_source_policy_bind_admitted_graphics(0,md5[i],&bound,&p)&&!bound&&!p.timing&&!p.addressMode&&!p.nativeEndian);
    }
    p=(DM1OffPartySourcePolicy){2,2,2};bound=1;
    CHECK(!dm1_v1_offparty_source_policy_bind_admitted_graphics(1,"unknown",&bound,&p)&&bound==1&&!p.timing&&!p.addressMode&&!p.nativeEndian);
    CHECK(!dm1_v1_offparty_source_policy_bind_admitted_graphics(1,NULL,&bound,&p)&&bound==1&&!p.timing&&!p.addressMode&&!p.nativeEndian);
    CHECK(!dm1_v1_offparty_source_policy_resolve_graphics_md5(NULL,&p)&&!p.timing&&!p.addressMode&&!p.nativeEndian);
    CHECK(!dm1_v1_offparty_source_policy_resolve_graphics_md5(md5[0],NULL));
    CHECK(!dm1_v1_offparty_source_policy_bind_admitted_graphics(1,md5[0],NULL,&p)&&!p.timing&&!p.addressMode&&!p.nativeEndian);
    CHECK(!dm1_v1_offparty_source_policy_bind_admitted_graphics(1,md5[0],&bound,NULL)&&bound==0);
    CHECK(dm1_v1_offparty_policy_enabled(1,2)&&!dm1_v1_offparty_policy_enabled(0,2));
    puts("PASS central20-hash timing/address/endian + unknown/CSBscope controls");return 0;
}
