#ifndef FIRESTAFF_DM2_V1_PARTY_FLOOR_SENSOR_H
#define FIRESTAFF_DM2_V1_PARTY_FLOOR_SENSOR_H

#include <stdint.h>

typedef struct {
    int supported;
    int invoke;
    int action;
    int sound_required;
} DM2_V1_PartyFloorSensorPlan;

/* Plan one DB3 floor sensor for a party MOVE_RECORD_TO transition.
 * The caller supplies the nonfloating-creature occupancy of this tile and
 * the party facing at the source transition. No state or timers are changed.
 * inventory_match is the source inventory query result for type 8, or -1
 * when that query cannot be resolved. Returns zero for unsupported inputs. */
int dm2_v1_plan_party_floor_sensor(const uint8_t record[6], int big_endian,
                                  int arriving, int party_present,
                                  int party_direction, int nonfloating_creature, int inventory_match,
                                  DM2_V1_PartyFloorSensorPlan *plan);
#endif
