#include "dm1_v1_movement_edition_policy_pc34_compat.h"
#include <stdio.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line%d %s\n",__LINE__,#x);return 1;}}while(0)
int main(void)
{
 /* Independent MEDIA014 family partition: ST6 +Amiga2/demo5 +F20two +IIGSone. */
 const char *early[]={"c10c512f63461ebe79b5ac365115b61b","edf47d7da5de8184604d6d80477ef01f","b3cfd84e44cdf07ce2eeba47e87f772b","7eee396993745e8af212f44d75ff6c1a","5095a13692702235d2e74f6b2b1367a9","9ce2eaf7a9e78620e3f17594437caffa","2bdc5f431f84c0ece738f54dbd787c3b","0d7af44dd14f383464288abdcec76afc","6a2f135b53c2220f0251fa103e2a6e7e","dd373954b3fb127db7387946131ea322","0679e39da9dcc2e855cb33c6c64ddcb5","b35931b55db649a1bd2d415b61b29801","491ca939f9abb33ceeb26619b841fe91","1045a36952e64eb2bc7b4c7b2965b112"};
 /* MEDIA593: PC34two +Amiga36one +PC98two +X68one. */
 const char *later[]={"fa6b1aa29e191418713bf2cda93d962e","f934d97e43e1ba6e5159839acbcd0611","7f9458e4a3972d06e649a6fa85a7f34b","eaec2131541573658da99c13865c2e67","3e3b9b1800c67b4ce850e087813c325d","fe08a97c64766614b71164fa06eda545"};
 for(unsigned i=0;i<sizeof(early)/sizeof(early[0]);i++) {
  int lev=-1,p=DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat(early[i]);
  CHECK(p==1&&DM1_V1_MoveExplosionLevitatesForPolicy_Compat(p,&lev)&&lev==0);
 }
 for(unsigned i=0;i<sizeof(later)/sizeof(later[0]);i++) {
  int lev=-1,p=DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat(later[i]);
  CHECK(p==2&&DM1_V1_MoveExplosionLevitatesForPolicy_Compat(p,&lev)&&lev==1);
 }
 const char *csbEarly[]={"ebf6a57af3f27782e358c0490bfd2f2e","e0ce7ac5160ca5540e90cf09ab9fad49"};
 const char *csbLater[]={"405b757038eea3c263e60f240854d6de","761d6fc588b31aeaaa9caf3725e111b9","21197b1d4994fd835c403d5a33dcac2b","61fbfd56887c94adc26888a9491c6611","291e1bc6803e3dc4b974c60117ca5d68","cefaddfdf5651df2c91f61b5611a8362"};
 for(unsigned i=0;i<2;i++)CHECK(DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat(csbEarly[i])==1);
 for(unsigned i=0;i<6;i++)CHECK(DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat(csbLater[i])==2);
 int lev=-1;
 CHECK(DM1_V1_MoveExplosionLevitatesForPolicy_Compat(0,&lev)&&lev==1);
 CHECK(DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat(0)==3);
 CHECK(DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat("")==3);
 CHECK(DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat("not-an-admitted-identity")==3);
 CHECK(!DM1_V1_MoveExplosionLevitatesForPolicy_Compat(3,&lev)&&lev==0);
 CHECK(!DM1_V1_MoveExplosionLevitatesForPolicy_Compat(-1,&lev)&&lev==0);
 CHECK(!DM1_V1_MoveExplosionLevitatesForPolicy_Compat(4,&lev)&&lev==0);
 CHECK(!DM1_V1_MoveExplosionLevitatesForPolicy_Compat(0,0));
 puts("PASS exact28 F0264 identities:20DM1 unchanged +8CSB direct hashes/default/unknown");return 0;
}
