#ifndef DM1_V1_OFFPARTY_EDITION_POLICY_H
#define DM1_V1_OFFPARTY_EDITION_POLICY_H
#include <stdint.h>
#include "dm1_g0380_bounded_reader.h"
/* GROUP.C F0209:1934-1938, MEDIA002 versus MEDIA240. This is group
 * timing identity, independent of projectile, sensor and statistic policies. */
enum DM1OffPartyEditionPolicy {
    DM1_OFFPARTY_UNSUPPORTED = 0,
    DM1_OFFPARTY_EARLY_MIN10 = 1,
    DM1_OFFPARTY_MAP_DISTANCE16 = 2
};
typedef struct DM1OffPartySourcePolicy {
    int timing, addressMode, nativeEndian;
} DM1OffPartySourcePolicy;
int dm1_v1_offparty_source_policy_resolve_graphics_md5(const char *graphicsMd5,DM1OffPartySourcePolicy *out);
int dm1_v1_offparty_source_policy_bind_admitted_graphics(int isDm1,const char *graphicsMd5,int *bound,DM1OffPartySourcePolicy *out);
/* Existing timing-only APIs retain their exact output/compatibility contract. */
int dm1_v1_offparty_policy_resolve_graphics_md5(const char *graphicsMd5,int *outPolicy);
/* Outputs always cleared. An authenticated DM1 attempt is bound even when
 * unknown, so unsupported identity cannot masquerade as legacy unbound.
 * Non-DM1 callers remain unbound even with a recognized DM1 graphics hash. */
int dm1_v1_offparty_policy_bind_admitted_graphics(int isDm1,const char *graphicsMd5,int *bound,int *policy);
int dm1_v1_offparty_policy_enabled(int bound,int policy);
int dm1_v1_offparty_policy_delay(int policy,int movementTicks,int groupMapIndex,int partyMapIndex,uint32_t *delay);
#endif
