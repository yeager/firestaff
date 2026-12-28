#include "dm2_v1_party_floor_sensor.h"

#include <assert.h>
#include <stdio.h>

static void check(int type, int data, int control, int arriving, int present,
                  int facing, int creature, int invoke, int action, int sound)
{
    uint16_t w2 = (uint16_t)(type | (data << 7));
    uint16_t w4 = (uint16_t)control;
    for (int be = 0; be <= 1; ++be) {
        uint8_t record[6] = {0};
        DM2_V1_PartyFloorSensorPlan plan;
        record[2 + be] = (uint8_t)w2;
        record[3 - be] = (uint8_t)(w2 >> 8);
        record[4 + be] = (uint8_t)w4;
        record[5 - be] = (uint8_t)(w4 >> 8);
        assert(dm2_v1_plan_party_floor_sensor(record, be, arriving, present,
                                             facing, creature, -1, &plan));
        assert(plan.supported && plan.invoke == invoke);
        if (invoke) assert(plan.action == action);
        assert(plan.sound_required == sound);
    }
}

int main(void)
{
    uint8_t unsupported[6] = {0, 0, 9, 0, 0, 0};
    DM2_V1_PartyFloorSensorPlan plan;
    assert(!dm2_v1_plan_party_floor_sensor(unsupported, 0, 1, 1, 0, 0, -1, &plan));
    assert(!plan.supported && !plan.invoke);
    assert(!dm2_v1_plan_party_floor_sensor(NULL, 0, 1, 1, 0, 0, -1, &plan));
    /* Type 1: nonfloating creatures suppress the ordinary transition. */
    check(1, 0, 0, 1, 1, 0, 0, 1, 0, 0);
    check(1, 0, 8, 0, 1, 0, 0, 0, 0, 0);
    check(1, 0, 12, 0, 1, 0, 0, 0, 0, 0);
    check(1, 0, 40, 0, 1, 0, 0, 1, 1, 0);
    check(1, 0, 40, 1, 1, 0, 0, 0, 0, 0);
    check(1, 0, 8, 1, 1, 0, 1, 0, 0, 0);
    check(1, 0, 24, 1, 1, 0, 0, 1, 0, 0);
    check(1, 0, 24, 1, 1, 0, 1, 0, 0, 0);
    check(1, 0, 72, 1, 1, 0, 0, 1, 1, 1);
    check(1, 0, 8, 1, 0, 0, 0, 0, 0, 0);
    /* Type 2: directional data checks arrival; departure has value zero.
     * The directional path does not use creature occupancy. */
    check(2, 0, 8, 1, 1, 0, 0, 1, 1, 0);
    check(2, 0, 8, 1, 1, 0, 1, 1, 1, 0);
    check(2, 2, 8, 1, 1, 1, 1, 1, 1, 0);
    check(2, 2, 8, 1, 1, 2, 0, 0, 0, 0);
    check(2, 2, 40, 0, 1, 1, 0, 1, 1, 0);
    check(2, 2, 24, 1, 1, 2, 0, 1, 1, 0);
    /* Types 5 and 6 are inert in the floor-party dispatch. */
    for (int type = 5; type <= 7; ++type)
        for (int arriving = 0; arriving <= 1; ++arriving) {
            check(type, 511, 0xfff8, arriving, 1, 3, 1, 0, 0, 0);
            check(type, 0, 0x0040, arriving, 1, 0, 0, 0, 0, 0);
        }
    /* Type 3 matches the party facing on arrival, including zero data.
     * Type 4 compares against the absent item sentinel. */
    check(3, 0, 8, 1, 1, 0, 0, 1, 1, 0);
    check(3, 2, 8, 1, 1, 1, 1, 1, 1, 0);
    check(3, 2, 8, 1, 1, 2, 0, 0, 0, 0);
    check(3, 2, 40, 0, 1, 1, 0, 1, 1, 0);
    check(4, 511, 0x0040, 1, 1, 0, 0, 0, 0, 0);
    {
        uint8_t record[6] = {0, 0, 8, 0, 24, 0};
        assert(!dm2_v1_plan_party_floor_sensor(record, 0, 1, 1, 0, 0, -1, &plan));
        assert(dm2_v1_plan_party_floor_sensor(record, 0, 1, 1, 0, 0, 1, &plan));
        assert(plan.invoke && plan.action == 0);
        assert(dm2_v1_plan_party_floor_sensor(record, 0, 0, 1, 0, 0, 0, &plan));
        assert(plan.invoke && plan.action == 1);
    }
    puts("PASS: party floor sensor planning in both byte orders");
    return 0;
}
