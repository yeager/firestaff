#include "dm1_v1_melee_action_f0402_pc34_compat.h"
#include <stdio.h>
int main(void) {
 struct DM1GroupBehaviorContext_Compat ctx={0};int fail=0;
 /* Actual PC34 G0243 Giggler properties710A, fear0, fixed canonical seed1.
  * First RANDOM16=6; next 16-bit sample is16071. No seed search or live state. */
 for(int count=2;count<=3;++count) {
  struct RngState_Compat r={1};int flee=-1,delay=-1;
  ctx.creatureInfo.properties=0x710a;
  int valid=dm1_v1_melee_f0190_fear_for_source_pc34(&ctx,count,&r,&flee,&delay);
  int expected=count==2?59:83;
  if(!valid||!flee||delay!=expected||r.seed!=0xaf3ec7e3u) {
   fprintf(stderr,"FAIL Count%d flee%d delay%d/%d RNG%08x\n",count,flee,delay,expected,r.seed);++fail;
  } else printf("PASS Count%d adjustedFear%d modulus%d delay%d RNG%08x\n",count,count-1,100-4*(count-1),delay,r.seed);
 }
 {
  struct RngState_Compat r={1};int flee=-1,delay=-1;ctx.creatureInfo.properties=0x58ff;
  if(!dm1_v1_melee_f0190_fear_for_source_pc34(&ctx,3,&r,&flee,&delay)||flee||delay||r.seed!=1)++fail;
  else puts("PASS immune fear15 consumes no RNG");
 }
 {
  struct RngState_Compat r={0x13579bdf};int flee=-1,delay=-1;ctx.creatureInfo.properties=0x710a;
  if(!dm1_v1_melee_f0190_fear_for_source_pc34(&ctx,2,&r,&flee,&delay)||flee||delay||r.seed!=0xf930c03e)++fail;
  else puts("PASS gate-false consumes exactly RANDOM16 and no delay RNG");
 }

 const char*known[]={"c10c512f63461ebe79b5ac365115b61b","edf47d7da5de8184604d6d80477ef01f","fa6b1aa29e191418713bf2cda93d962e","f934d97e43e1ba6e5159839acbcd0611","b3cfd84e44cdf07ce2eeba47e87f772b","7eee396993745e8af212f44d75ff6c1a","5095a13692702235d2e74f6b2b1367a9","9ce2eaf7a9e78620e3f17594437caffa","2bdc5f431f84c0ece738f54dbd787c3b","0d7af44dd14f383464288abdcec76afc","6a2f135b53c2220f0251fa103e2a6e7e","dd373954b3fb127db7387946131ea322","0679e39da9dcc2e855cb33c6c64ddcb5","b35931b55db649a1bd2d415b61b29801","7f9458e4a3972d06e649a6fa85a7f34b","491ca939f9abb33ceeb26619b841fe91","1045a36952e64eb2bc7b4c7b2965b112"};
 for(unsigned i=0;i<sizeof(known)/sizeof(known[0]);++i)
  if(dm1_v1_melee_source_program_admitted_pc34(known[i])!=(i==2||i==3))++fail;
 if(dm1_v1_melee_source_program_admitted_pc34(0)||dm1_v1_melee_source_program_admitted_pc34("unknown"))++fail;
 if(!fail)puts("PASS PC 3.4 English and multilingual admission, fifteen other known edition fingerprints and unknown/null remain legacy");
 return !!fail;
}
