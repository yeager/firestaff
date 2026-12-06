/* Legacy explicit comparison control for the shared F0825 helper.
 * ReDMCSB PROJEXPL.C F0219:755-760 selects all-map +1 only for
 * MEDIA265 S20E/S21E. CSB Amiga A31/A35 and FM Towns F31 retain
 * MEDIA183's party-map +1 / other-map +3 rule.
 *
 * This process-wide flag is not an authenticated game-edition owner and
 * has no production setter. Actual CSB runtime requeueing derives cadence
 * from its admitted variant and restored source map versus party map, independently of this
 * comparison flag. Do not enable it for every CSB save. */
#ifndef REDMCSB_CSB_V1_PROJECTILE_SPEED_PC34_COMPAT_H
#define REDMCSB_CSB_V1_PROJECTILE_SPEED_PC34_COMPAT_H

#ifdef __cplusplus
extern "C" {
#endif

int  csb_v1_projectile_speed_normalization_get(void);
void csb_v1_projectile_speed_normalization_set(int enabled);

#ifdef __cplusplus
}
#endif

#endif /* REDMCSB_CSB_V1_PROJECTILE_SPEED_PC34_COMPAT_H */
