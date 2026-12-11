#ifndef FIRESTAFF_DM1_PC34_DOOR_SQUARE_NATIVE_TIMELINE_H
#define FIRESTAFF_DM1_PC34_DOOR_SQUARE_NATIVE_TIMELINE_H

struct TimelineEvent_Compat;
struct DM1_Event_V1;

/* Pack a NEW live C01/C02/C05-C10 producer. Reject out-of-range integers;
 * never infer a type from unrelated host aux fields. Unowned C bytes are
 * canonical zero. New C02 producers have zero Priority. */
int DM1_PC34_DoorSquare_PackNew(
    const struct TimelineEvent_Compat *payload, struct DM1_Event_V1 *source);

/* Validate an existing/current source binding, without changing either row.
 * C01/C02 and non-wall square events do not own C.Cell; C02 also does not
 * own C.Effect. Those bytes remain in the caller's source template. Existing
 * C02 Priority is compared with aux4 but is not forced to fresh-producer zero.
 * C06 owns Cell and must match exactly. aux2 may be zero or the source Type,
 * except C02 whose aux0..3 retain projectile attack/owner metadata. New C02
 * host Cell is 0..3; it is not copied into the native C union. */
int DM1_PC34_DoorSquare_BindingMatches(
    const struct DM1_Event_V1 *source,
    const struct TimelineEvent_Compat *payload);

#endif
