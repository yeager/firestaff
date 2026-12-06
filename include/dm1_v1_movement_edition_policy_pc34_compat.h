/* MOVESENS.C F0264:151-157 / BUG0_26, MEDIA014 versus MEDIA593.
 * Independent authenticated movement policy; not a projectile/sensor flag. */
#ifndef DM1_V1_MOVEMENT_EDITION_POLICY_PC34_COMPAT_H
#define DM1_V1_MOVEMENT_EDITION_POLICY_PC34_COMPAT_H
enum DM1MoveExplosionLevitationPolicy_Compat {
 DM1_MOVE_EXPLOSION_PC34_DEFAULT=0,
 DM1_MOVE_EXPLOSION_EARLY_FALLS=1,
 DM1_MOVE_EXPLOSION_LATER_LEVITATES=2,
 DM1_MOVE_EXPLOSION_UNADMITTED=3
};
int DM1_V1_MoveExplosionLevitationPolicyFromGraphicsMd5_Compat(const char *md5);
int DM1_V1_MoveExplosionLevitatesForPolicy_Compat(int policy,int *outLevitates);
#endif
