#include "dm1_v1_movement_edition_policy_pc34_compat.h"
#include <string.h>
int DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat(const char *md5)
{
 /* MOVESENS.C F0264:151 MEDIA014: ST, IIGS, Amiga2.x and FMTowns
  * omit C15 (BUG0_26). MEDIA593: PC34, Amiga3.x, PC98 and X68000
  * include C15. Known hashes do not expand original launcher admission. */
 static const struct {const char *md5;int policy;} table[]={
 {"c10c512f63461ebe79b5ac365115b61b",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* fmtowns-en */
 {"edf47d7da5de8184604d6d80477ef01f",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* fmtowns-ja */
 {"fa6b1aa29e191418713bf2cda93d962e",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* pc34-en */
 {"f934d97e43e1ba6e5159839acbcd0611",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* pc34-multi */
 {"b3cfd84e44cdf07ce2eeba47e87f772b",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* st10a-en */
 {"7eee396993745e8af212f44d75ff6c1a",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* st10b-en */
 {"5095a13692702235d2e74f6b2b1367a9",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* st11-en */
 {"9ce2eaf7a9e78620e3f17594437caffa",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* st12-en */
 {"2bdc5f431f84c0ece738f54dbd787c3b",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* st12-de */
 {"0d7af44dd14f383464288abdcec76afc",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* st13-fr */
 {"6a2f135b53c2220f0251fa103e2a6e7e",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* amiga20-en */
 {"dd373954b3fb127db7387946131ea322",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* amiga20-fr */
 {"0679e39da9dcc2e855cb33c6c64ddcb5",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* amiga20-de */
 {"b35931b55db649a1bd2d415b61b29801",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* amiga21-en */
 {"7f9458e4a3972d06e649a6fa85a7f34b",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* amiga36-multi */
 {"491ca939f9abb33ceeb26619b841fe91",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* amiga-demo-en */
 {"1045a36952e64eb2bc7b4c7b2965b112",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* iigs20-en */
 {"eaec2131541573658da99c13865c2e67",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* pc98-20a-ja: known hash, not new launcher admission */
 {"3e3b9b1800c67b4ce850e087813c325d",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* pc98-20b-ja: known hash, not new launcher admission */
 {"fe08a97c64766614b71164fa06eda545",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* x68000-ja: known hash, not new launcher admission */
 /* CSB uses the same explicit F0264 MEDIA families, not DM1 defaults.
  * Identities: asset_status_m12.c g_csbVersions, original admitted assets. */
 {"405b757038eea3c263e60f240854d6de",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* F31E */
 {"761d6fc588b31aeaaa9caf3725e111b9",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* F31J */
 {"21197b1d4994fd835c403d5a33dcac2b",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* A31E */
 {"61fbfd56887c94adc26888a9491c6611",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* A31M/A33M */
 {"ebf6a57af3f27782e358c0490bfd2f2e",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* S20E/S21E */
 {"e0ce7ac5160ca5540e90cf09ab9fad49",DM1_MOVE_EXPLOSION_EARLY_FALLS}, /* S20E/S21E HD */
 {"291e1bc6803e3dc4b974c60117ca5d68",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* A35E */
 {"cefaddfdf5651df2c91f61b5611a8362",DM1_MOVE_EXPLOSION_LATER_LEVITATES}, /* A35M */
 };
 if(md5)for(unsigned i=0;i<sizeof(table)/sizeof(table[0]);i++)
  if(!strcmp(md5,table[i].md5))return table[i].policy;
 return DM1_MOVE_EXPLOSION_UNADMITTED;
}
int DM1_V1_MoveExplosionLevitatesForPolicy_Compat(int policy,int *outLevitates)
{
 if(!outLevitates)return 0;
 *outLevitates=0;
 if(policy==DM1_MOVE_EXPLOSION_EARLY_FALLS)return 1;
 if(policy==DM1_MOVE_EXPLOSION_PC34_DEFAULT||policy==DM1_MOVE_EXPLOSION_LATER_LEVITATES){*outLevitates=1;return 1;}
 return 0;
}
