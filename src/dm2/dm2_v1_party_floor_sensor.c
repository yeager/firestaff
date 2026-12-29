#include "dm2_v1_party_floor_sensor.h"

#include <string.h>

static uint16_t sensor_word(const uint8_t *p, int big_endian)
{
    return big_endian ? (uint16_t)(((uint16_t)p[0] << 8) | p[1])
                      : (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

int dm2_v1_plan_party_floor_sensor(const uint8_t record[6], int big_endian,
                                  int arriving, int party_present,
                                  int party_direction, int nonfloating_creature, int inventory_match,
                                  DM2_V1_PartyFloorSensorPlan *plan)
{
    uint16_t w2, w4, data;
    int type, active, action;
    if (!plan) return 0;
    memset(plan, 0, sizeof(*plan));
    if (!record || party_direction < 0 || party_direction > 3 ||
        (arriving != 0 && arriving != 1)) return 0;
    w2 = sensor_word(record + 2, big_endian);
    w4 = sensor_word(record + 4, big_endian);
    type = w2 & 0x7f;
    if (type != 1 && type != 2 && type != 3 && type != 4 && type != 5 && type != 6 && type != 7 && type != 8) return 0;
    data = (w2 >> 7) & 0x1ff;
    plan->supported = 1;

    /* SKULLWIN/c_moverec.cpp:1858-1860 has empty cases 4 and 5
     * after decrementing the DB3 type. These floor sensors never invoke
     * an actuator for a party transition, even with the sound bit set. */
    if (type == 5 || type == 6) return 1;
    /* For the party sentinel vw_110 is -1. Type 4 compares the
     * unsigned nine-bit data against that value and cannot match. */
    if (type == 4) return 1;
    /* Type 7 compares vw_10c and vw_104 at 3D3BB. Both are -1
     * for the party on a floor, so skip00867 is never entered. */
    if (type == 7) return 1;

    /* SKULLWIN/c_moverec.cpp:1790-1914. Type 1 checks nonfloating
     * creatures through skip00867. Type 2 with zero data takes the
     * direct skip00869 path and bypasses that check. */
    if (!party_present) return 1;
    if (type == 1 && nonfloating_creature)
        return 1;
    active = arriving;
    /* Type 8 evaluates the party inventory independently of direction.
     * SKULLWIN/c_moverec.cpp:1873-1880 calls _2fcf_16ff. */
    if (type == 8) {
        if (inventory_match < 0 || inventory_match > 1) return 0;
        active = inventory_match;
    }
    /* Type 3 takes the party-facing path at 3D352. For a party
     * transition it has the same directional predicate as type 2. */
    if ((type == 2 || type == 3) && data != 0)
        active = arriving ? data == (unsigned)(party_direction + 1) : 0;

    /* At 3D4C9 the source XORs the transition value with bit 5.
     * Action 3 emits its inverse unconditionally. Other actions emit
     * only when that value is nonzero. */
    active ^= (w4 >> 5) & 1;
    action = (w4 >> 3) & 3;
    if (action == 3) {
        plan->invoke = 1;
        plan->action = !active;
    } else if (active) {
        plan->invoke = 1;
        plan->action = action;
    }
    plan->sound_required = plan->invoke && ((w4 >> 6) & 1);
    return 1;
}
