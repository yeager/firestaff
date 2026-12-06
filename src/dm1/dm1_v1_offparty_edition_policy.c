#include "dm1_v1_offparty_edition_policy.h"
#include <stddef.h>
#include <string.h>
/* One authenticated20-hash registry owns independent GROUP.C timing,
 * F0139 MEDIA001/MEDIA227 addressing and native CPU memory word order.
 * Known PC98/X68000 hashes do not expand launcher/CSB admission. */
int dm1_v1_offparty_source_policy_resolve_graphics_md5(const char *md5,DM1OffPartySourcePolicy *out)
{
    static const struct {const char *md5;DM1OffPartySourcePolicy value;} editions[]={
        {"c10c512f63461ebe79b5ac365115b61b",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE}}, /* fmtowns-en */
        {"edf47d7da5de8184604d6d80477ef01f",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE}}, /* fmtowns-ja */
        {"fa6b1aa29e191418713bf2cda93d962e",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE}}, /* pc34-en */
        {"f934d97e43e1ba6e5159839acbcd0611",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE}}, /* pc34-multi */
        {"b3cfd84e44cdf07ce2eeba47e87f772b",{DM1_OFFPARTY_EARLY_MIN10,DM1_G0380_GROUP_INDEX_ONLY,DM1_G0380_NATIVE_BE}}, /* st10a-en */
        {"7eee396993745e8af212f44d75ff6c1a",{DM1_OFFPARTY_EARLY_MIN10,DM1_G0380_GROUP_INDEX_ONLY,DM1_G0380_NATIVE_BE}}, /* st10b-en */
        {"5095a13692702235d2e74f6b2b1367a9",{DM1_OFFPARTY_EARLY_MIN10,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* st11-en */
        {"9ce2eaf7a9e78620e3f17594437caffa",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* st12-en */
        {"2bdc5f431f84c0ece738f54dbd787c3b",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* st12-de */
        {"0d7af44dd14f383464288abdcec76afc",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* st13-fr */
        {"6a2f135b53c2220f0251fa103e2a6e7e",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* amiga20-en */
        {"dd373954b3fb127db7387946131ea322",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* amiga20-fr */
        {"0679e39da9dcc2e855cb33c6c64ddcb5",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* amiga20-de */
        {"b35931b55db649a1bd2d415b61b29801",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* amiga21-en */
        {"7f9458e4a3972d06e649a6fa85a7f34b",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* amiga36-multi */
        {"491ca939f9abb33ceeb26619b841fe91",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* amiga-demo-en */
        {"1045a36952e64eb2bc7b4c7b2965b112",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE}}, /* iigs20-en */
        {"eaec2131541573658da99c13865c2e67",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE}}, /* pc98-20a-ja: known hash, not new launcher admission */
        {"3e3b9b1800c67b4ce850e087813c325d",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE}}, /* pc98-20b-ja: known hash, not new launcher admission */
        {"fe08a97c64766614b71164fa06eda545",{DM1_OFFPARTY_MAP_DISTANCE16,DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_BE}}, /* x68000-ja: known hash, not new launcher admission */
    };
    if(!out)return 0;
    memset(out,0,sizeof(*out));
    if(!md5)return 0;
    for(size_t i=0;i<sizeof(editions)/sizeof(editions[0]);i++)
        if(!strcmp(md5,editions[i].md5)){*out=editions[i].value;return 1;}
    return 0;
}
int dm1_v1_offparty_source_policy_bind_admitted_graphics(int isDm1,const char *md5,int *bound,DM1OffPartySourcePolicy *out)
{
    if(bound)*bound=0;
    if(out)memset(out,0,sizeof(*out));
    if(!bound||!out||!isDm1)return 0;
    *bound=1;
    return dm1_v1_offparty_source_policy_resolve_graphics_md5(md5,out);
}
int dm1_v1_offparty_policy_resolve_graphics_md5(const char *md5,int *out)
{
    DM1OffPartySourcePolicy value;
    if(!out)return 0;
    *out=DM1_OFFPARTY_UNSUPPORTED;
    if(!dm1_v1_offparty_source_policy_resolve_graphics_md5(md5,&value))return 0;
    *out=value.timing;return 1;
}
int dm1_v1_offparty_policy_bind_admitted_graphics(int isDm1,const char *md5,int *bound,int *policy)
{
    if(bound)*bound=0;
    if(policy)*policy=DM1_OFFPARTY_UNSUPPORTED;
    if(!bound||!policy)return 0;
    if(!isDm1)return 0;
    *bound=1;
    return dm1_v1_offparty_policy_resolve_graphics_md5(md5,policy);
}
int dm1_v1_offparty_policy_enabled(int bound,int policy)
{return bound==1&&(policy==DM1_OFFPARTY_EARLY_MIN10||policy==DM1_OFFPARTY_MAP_DISTANCE16);}
int dm1_v1_offparty_policy_delay(int policy,int movement,int groupMap,int partyMap,uint32_t *out)
{
    int minimum,distance;
    if(!out||movement<0||movement>255||groupMap<0||groupMap>255||partyMap<0||partyMap>255||groupMap==partyMap)return 0;
    if(policy==DM1_OFFPARTY_EARLY_MIN10)minimum=10;
    else if(policy==DM1_OFFPARTY_MAP_DISTANCE16){distance=groupMap>partyMap?groupMap-partyMap:partyMap-groupMap;minimum=distance<<4;}
    else return 0;
    /* GROUP.C:1934-1938 max(10,MovementTicks*2) or
     * max(abs(CurrentMap-PartyMap)*16,MovementTicks*2). No RNG here. */
    *out=(uint32_t)(movement*2>minimum?movement*2:minimum);
    return 1;
}
