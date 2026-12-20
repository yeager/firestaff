#include "nexus_v1_saturn_position.h"

#include <limits.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d\n", __LINE__); return 1; \
} } while (0)

int main(void)
{
    {
        Nexus_V1_SaturnTurnState turn;
        int16_t rate;
        unsigned i;
        /* Two ordinary input frames precede the retail double-tap turn.
         * The Ymir frame-30 captures retain 25 fast-turn steps. */
        CHECK(nexus_v1_saturn_quarter_turn(&turn, 0x80cb, 0, &rate));
        CHECK(turn.remaining == 0x3f35 && rate == 0x200);
        for (i = 0; i < 25; ++i) CHECK(nexus_v1_saturn_turn_step(&turn, rate, 1));
        CHECK(turn.angle == 0xb2cb && turn.remaining == 0x0d35);
        for (i = 0; i < 7; ++i) CHECK(nexus_v1_saturn_turn_step(&turn, rate, 1));
        CHECK(turn.angle == 0xc000 && turn.remaining == 0);
        CHECK(nexus_v1_saturn_quarter_turn(&turn, 0x7f35, 1, &rate));
        CHECK(turn.remaining == -0x3f35 && rate == -0x200);
        for (i = 0; i < 25; ++i) CHECK(nexus_v1_saturn_turn_step(&turn, rate, 1));
        CHECK(turn.angle == 0x4d35 && turn.remaining == -0x0d35);
        CHECK(!nexus_v1_saturn_quarter_turn(&turn, 0, 2, &rate));
    }
    {
        uint16_t pitch = 0;
        unsigned i;
        /* Ymir retail camera angles after 30 and 90 held frames. */
        for (i = 0; i < 29; ++i) CHECK(nexus_v1_saturn_view_step(&pitch, -1) == 1);
        CHECK(pitch == 0xf180);
        for (i = 0; i < 60; ++i) nexus_v1_saturn_view_step(&pitch, -1);
        CHECK(pitch == 0xf000);
        CHECK(nexus_v1_saturn_view_step(&pitch, -1) == 0);
        for (i = 0; i < 32; ++i) CHECK(nexus_v1_saturn_view_step(&pitch, 0) == 1);
        CHECK(pitch == 0 && nexus_v1_saturn_view_step(&pitch, 0) == 0);
        for (i = 0; i < 29; ++i) CHECK(nexus_v1_saturn_view_step(&pitch, 1) == 1);
        CHECK(pitch == 0x0e80);
        for (i = 0; i < 60; ++i) nexus_v1_saturn_view_step(&pitch, 1);
        CHECK(pitch == 0x1000);
        CHECK(nexus_v1_saturn_view_step(&pitch, 2) == -1 && pitch == 0x1000);
        pitch = 0x8000;
        CHECK(nexus_v1_saturn_view_step(&pitch, 0) == -1 && pitch == 0x8000);
        CHECK(nexus_v1_saturn_view_step(NULL, 0) == -1);
    }
    {
        uint8_t cell[8] = {0}, destination[16] = {0}, origin[16] = {0};
        CHECK(nexus_v1_saturn_collision_cell_rejected(cell, 7, destination, 16, origin, 16) == -1);
        CHECK(nexus_v1_saturn_collision_cell_rejected(cell, 8, destination, 15, origin, 16) == -1);
        CHECK(nexus_v1_saturn_collision_cell_rejected(cell, 8, destination, 16, NULL, 16) == -1);
        CHECK(nexus_v1_saturn_collision_cell_rejected(cell, 8, destination, 16, origin, 16) == 0);
        origin[4] = 1;
        CHECK(nexus_v1_saturn_collision_cell_rejected(cell, 8, destination, 16, origin, 16) == 1);
        origin[5] = 1;
        CHECK(nexus_v1_saturn_collision_cell_rejected(cell, 8, destination, 16, origin, 16) == 0);
        cell[1] = 1;
        CHECK(nexus_v1_saturn_collision_cell_rejected(cell, 8, destination, 16, origin, 16) == 1);
        destination[3] = 1;
        CHECK(nexus_v1_saturn_collision_cell_rejected(cell, 8, destination, 16, origin, 16) == 0);
    }
    {
        const int32_t probes[5] = {-1, -1, 0, 0x8000, -1};
        const int32_t clear[5] = {-1, -1, -1, -1, -1};
        CHECK(nexus_v1_saturn_collision_probe_mask(probes, 5) == 12);
        CHECK(nexus_v1_saturn_collision_probe_mask(clear, 5) == 0);
        CHECK(nexus_v1_saturn_collision_probe_mask(probes, 4) == -1);
        CHECK(nexus_v1_saturn_collision_probe_mask(NULL, 5) == -1);
        {
            const uint16_t expected[5] = {0x739, 0x1c8e, 0x31e3, 0x4738, 0x5c8d};
            unsigned i;
            uint16_t angle = 0;
            int32_t scale = 0;
            /* Captured probe arguments at frame 1366. */
            for (i = 0; i < 5; ++i) {
                CHECK(nexus_v1_saturn_collision_probe_parameters(0x31e3, 0x9000,
                    i, &angle, &scale));
                CHECK(angle == expected[i]);
                CHECK(scale == (i == 0 || i == 4 ? 0x9e66 : 0x9000));
            }
            CHECK(!nexus_v1_saturn_collision_probe_parameters(0, -1, 0, &angle, &scale));
            CHECK(!nexus_v1_saturn_collision_probe_parameters(0, 0, 5, &angle, &scale));
            CHECK(angle == expected[4] && scale == 0x9e66);
            CHECK(nexus_v1_saturn_collision_probe_parameters(0, 0, 0, &angle, &scale));
            CHECK(angle == 0xd556 && scale == 0);
            {
                uint8_t record[16] = {0}, output[16] = {0};
                output[0] = 7;
                CHECK(nexus_v1_saturn_collision_probe_placement(record, sizeof(record),
                    64, 64, NULL, 0, 0, 0, 0, output, sizeof(output)) == -1);
                CHECK(output[0] == 7);
                CHECK(nexus_v1_saturn_collision_probe_placement(record, sizeof(record),
                    64, 64, NULL, 0, 0, 0, 5, output, sizeof(output)) == -1);
                CHECK(output[0] == 7);
            }
        }
        {
            uint32_t response = 123;
            /* Captured final-probe-only hit at frame 1387. */
            CHECK(nexus_v1_saturn_collision_last_probe_response(0x10, 0xf1e3,
                0xc000, 0xffff, &response));
            CHECK(response == 0xc000001aU);
            CHECK(nexus_v1_saturn_collision_last_probe_response(0x10, 0x31e3,
                0, 0, &response));
            CHECK(response == 0x3aU);
            CHECK(!nexus_v1_saturn_collision_last_probe_response(8, 0, 0, 0, &response));
            CHECK(!nexus_v1_saturn_collision_last_probe_response(0x10, 0, 0xffff,
                0, &response));
            CHECK(response == 0x3aU);
        }
        {
            uint16_t secondary[3] = {0xffff, 0xffff, 0xffff};
            uint32_t response = 123;
            CHECK(nexus_v1_saturn_collision_fixed_response(4, secondary, 3, &response));
            CHECK(response == 2);
            /* The captured 0x0c path retains a source scratch word. */
            secondary[0] = 0xfe8c;
            CHECK(nexus_v1_saturn_collision_fixed_response(0x0c, secondary, 3, &response));
            CHECK(response == 0x22);
            CHECK(!nexus_v1_saturn_collision_fixed_response(0x10, secondary, 3, &response));
            CHECK(!nexus_v1_saturn_collision_fixed_response(4, secondary, 2, &response));
            CHECK(response == 0x22);
        }
        {
            uint16_t hits[5], secondary[5] = {0xffff, 0xffff, 0xffff, 0xffff, 0xffff};
            uint32_t response = 123;
            unsigned i;
            static const unsigned masks[] = {1, 2, 3, 8, 16, 24};
            static const uint32_t expected[] = {
                0x40000012U, 0x40000012U, 0x40000012U, 0x3aU, 0x1aU, 0x1aU
            };
            for (i = 0; i < sizeof(masks) / sizeof(masks[0]); ++i) {
                unsigned j;
                for (j = 0; j < 5; ++j)
                    hits[j] = masks[i] & (1U << j) ? (uint16_t)(j * 0x4000U) : 0xffffU;
                CHECK(nexus_v1_saturn_collision_angle_response(masks[i], 0x1234,
                    hits, secondary, 5, 2, &response));
                CHECK(response == expected[i]);
            }
            CHECK(!nexus_v1_saturn_collision_angle_response(4, 0, hits, secondary,
                5, 0, &response));
            CHECK(!nexus_v1_saturn_collision_angle_response(24, 0, hits, secondary,
                4, 0, &response));
            CHECK(response == 0x1aU);
        }
        {
            int32_t hits[5] = {-1, -1, -1, -1, -1};
            uint16_t secondary[5] = {0xffff, 0xffff, 0xffff, 0xffff, 0xffff};
            uint32_t response = 123;
            CHECK(nexus_v1_saturn_collision_response(hits, 5, secondary, 0, 0, -1, &response));
            CHECK(response == 4);
            CHECK(nexus_v1_saturn_collision_response(hits, 5, secondary, 0, 0, 1, &response));
            CHECK(response == 1);
            hits[2] = 0;
            secondary[1] = 0xfe8c;
            CHECK(nexus_v1_saturn_collision_response(hits, 5, secondary, 0, 0, 0, &response));
            CHECK(response == 0x22);
            hits[2] = -1;
            hits[4] = 0xc000;
            CHECK(nexus_v1_saturn_collision_response(hits, 5, secondary, 0xf1e3, 0, 0, &response));
            CHECK(response == 0xc000001aU);
            CHECK(!nexus_v1_saturn_collision_response(hits, 4, secondary, 0, 0, 0, &response));
            CHECK(!nexus_v1_saturn_collision_response(hits, 5, secondary, 0, 0, 2, &response));
            hits[4] = 0x10000;
            CHECK(!nexus_v1_saturn_collision_response(hits, 5, secondary, 0, 0, 0, &response));
            CHECK(response == 0xc000001aU);
        }
        CHECK(!nexus_v1_saturn_collision_retry_required(0x22, 0));
        CHECK(nexus_v1_saturn_collision_retry_required(0x12, 0));
        CHECK(!nexus_v1_saturn_collision_retry_required(0x12, 1));
        CHECK(!nexus_v1_saturn_collision_retry_required(0x10, 0));
        {
            uint8_t actor[20] = {0};
            Nexus_V1_SaturnCollisionRetryCall call = {0};
            actor[14] = 0x00; actor[15] = 0x24;
            CHECK(nexus_v1_saturn_collision_retry_call(0x40000012, actor,
                sizeof(actor), 0x400, &call));
            CHECK(call.angle == 0x4000 && call.scale == 0x366 &&
                call.probe_scale == 0x9000);
            actor[1] = 1;
            CHECK(!nexus_v1_saturn_collision_retry_call(0x40000012, actor,
                sizeof(actor), 0x400, &call));
            CHECK(!nexus_v1_saturn_collision_retry_call(0x40000012, actor,
                19, 0x400, &call));
            CHECK(!nexus_v1_saturn_collision_retry_call(0x40000012, NULL,
                sizeof(actor), 0x400, &call));
            CHECK(!nexus_v1_saturn_collision_retry_call(0x40000012, actor,
                sizeof(actor), 0x400, NULL));
            CHECK(call.angle == 0x4000 && call.scale == 0x366 &&
                call.probe_scale == 0x9000);
        }
        {
            uint16_t angle = 0x1234;
            int32_t scale = 123;
            CHECK(!nexus_v1_saturn_collision_retry_parameters(0x40010012, 1,
                0, 0, 0x400, &angle, &scale));
            CHECK(angle == 0x1234 && scale == 123);
            CHECK(nexus_v1_saturn_collision_retry_parameters(0x40000012, 0,
                0, 0, 0x400, &angle, &scale));
            CHECK(angle == 0x4000 && scale == 0x366);
            CHECK(nexus_v1_saturn_collision_retry_parameters(0x40010012, 0,
                0, 0, 0x400, &angle, &scale));
            CHECK(angle == 0xc001 && scale == 0x366);
            CHECK(nexus_v1_saturn_collision_retry_parameters(0xc0000012, 0,
                0, 0, -1, &angle, &scale));
            CHECK(angle == 0xc000 && scale == -1);
        }
    }
    {
        const Nexus_V1_SaturnPoint a[2] = {{0, 0}, {10, 10}};
        const Nexus_V1_SaturnPoint b[2] = {{0, 10}, {10, 0}};
        const Nexus_V1_SaturnPoint touch[2] = {{10, 10}, {20, 0}};
        const Nexus_V1_SaturnPoint apart[2] = {{20, 0}, {20, 10}};
        const Nexus_V1_SaturnPoint line[2] = {{2, 2}, {8, 8}};
        const Nexus_V1_SaturnPoint endpoint[2] = {{0, 0}, {0, 5}};
        const Nexus_V1_SaturnPoint horizontal[2] = {{0, 5}, {10, 5}};
        CHECK(nexus_v1_saturn_segments_cross(a, b) == 1);
        CHECK(nexus_v1_saturn_segments_cross(b, a) == 1);
        CHECK(nexus_v1_saturn_segments_cross(a, touch) == 0);
        CHECK(nexus_v1_saturn_segments_cross(a, apart) == 0);
        CHECK(nexus_v1_saturn_segments_cross(a, line) == 0);
        CHECK(nexus_v1_saturn_segments_cross(horizontal, endpoint) == 0);
        {
            const Nexus_V1_SaturnPoint through_start[2] = {{0, -5}, {0, 10}};
            CHECK(nexus_v1_saturn_segments_cross(horizontal, through_start) == 1);
            CHECK(nexus_v1_saturn_segments_cross(through_start, horizontal) == 0);
        }
        CHECK(nexus_v1_saturn_segments_cross(NULL, b) == -1);
    }
    {
        const Nexus_V1_SaturnCellBounds bounds = {-40, -40, 40, 40};
        Nexus_V1_SaturnPoint path[2] = {{0, 0}, {0, 0}};
        CHECK(nexus_v1_saturn_bounds_entry(path, &bounds) == -1);
        path[0].z = -60;
        CHECK(nexus_v1_saturn_bounds_entry(path, &bounds) == 0xc000);
        path[0].z = 60;
        CHECK(nexus_v1_saturn_bounds_entry(path, &bounds) == 0x4000);
        path[0].z = 0;
        path[0].x = -60;
        CHECK(nexus_v1_saturn_bounds_entry(path, &bounds) == 0);
        path[0].x = 60;
        CHECK(nexus_v1_saturn_bounds_entry(path, &bounds) == 0x8000);
        path[1].x = 41;
        CHECK(nexus_v1_saturn_bounds_entry(path, &bounds) == -1);
        CHECK(nexus_v1_saturn_bounds_entry(NULL, &bounds) == -1);
    }
    {
        uint8_t previous[16] = {0}, proposed[16] = {0};
        Nexus_V1_SaturnCellBounds bounds = {-40, -40, 40, 40};
        /* Proposed X is in the next grid cell, rebased to +60. */
        proposed[1] = 1;
        proposed[8] = 0xff;
        proposed[9] = 0xec;
        CHECK(nexus_v1_saturn_cell_motion_collision(previous, 16, proposed, 16, &bounds) == 0x8000);
        CHECK(nexus_v1_saturn_cell_motion_collision(previous, 15, proposed, 16, &bounds) == -1);
        bounds.x1 = bounds.z1 = 0;
        bounds.x2 = 10;
        bounds.z2 = -128;
        CHECK(nexus_v1_saturn_cell_motion_collision(previous, 16, proposed, 16, &bounds) == 1);
        previous[9] = 11;
        CHECK(nexus_v1_saturn_cell_motion_collision(previous, 16, proposed, 16, &bounds) == -1);
    }
    {
        Nexus_V1_SaturnCellBounds bounds = {-40, -40, 40, 40};
        CHECK(nexus_v1_saturn_point_in_bounds(-40, -40, &bounds) == 1);
        CHECK(nexus_v1_saturn_point_in_bounds(40, 40, &bounds) == 1);
        CHECK(nexus_v1_saturn_point_in_bounds(-41, 0, &bounds) == 0);
        CHECK(nexus_v1_saturn_point_in_bounds(41, 0, &bounds) == 0);
        CHECK(nexus_v1_saturn_point_in_bounds(0, -41, &bounds) == 0);
        CHECK(nexus_v1_saturn_point_in_bounds(0, 41, &bounds) == 0);
        CHECK(nexus_v1_saturn_point_in_bounds(0, 0, NULL) == -1);
    }
    int32_t position[2];
    Nexus_V1_SaturnCellBounds bounds = {1, 2, 3, 4};
    CHECK(nexus_v1_saturn_cell_bounds(NULL, 0, NULL, 0, &bounds) == -1);
    CHECK(bounds.x1 == 1 && bounds.z1 == 2 && bounds.x2 == 3 && bounds.z2 == 4);
    /* Japanese retail save, control and 30 frames of Up. */
    CHECK(nexus_v1_saturn_position(29, 47, 0, 0, position));
    CHECK(position[0] == 0x24e000 && position[1] == 0x3b6000);
    CHECK(nexus_v1_saturn_position(29, 47, 0, -1966080, position));
    CHECK(position[0] == 0x24e000 && position[1] == 0x3ae800);
    CHECK(nexus_v1_saturn_position(0, 0, -1, 63, position));
    CHECK(position[0] == 0x9fff && position[1] == 0xa000);
    CHECK(nexus_v1_saturn_position(INT16_MAX, INT16_MIN, 0, 0, position));
    CHECK(position[0] == -INT32_C(1610653696) && position[1] == INT32_C(1610653696));
    {
        static const uint16_t headings[4] = {0x8000, 0x4000, 0x0000, 0xc000};
        unsigned value;
        int direction = -1;
        uint16_t heading = 123;
        for (value = 0; value < 65536u; ++value) {
            unsigned i;
            int expected = -1;
            for (i = 0; i < 4; ++i)
                if (headings[i] == value) expected = (int)i;
            direction = -1;
            CHECK(nexus_v1_saturn_heading_direction((uint16_t)value, &direction) ==
                  (expected >= 0));
            CHECK(direction == expected);
            if (expected >= 0) {
                CHECK(nexus_v1_saturn_direction_heading(direction, &heading));
                CHECK(heading == value);
            }
        }
        heading = 123;
        CHECK(!nexus_v1_saturn_direction_heading(-1, &heading) && heading == 123);
        CHECK(!nexus_v1_saturn_direction_heading(4, &heading) && heading == 123);
        CHECK(!nexus_v1_saturn_heading_direction(0, NULL));
    }
    {
        Nexus_V1_SaturnTravelStep step;
        /* Captured player travel consumes the entire 0x400 scale. */
        CHECK(nexus_v1_saturn_travel_step(0x400, 0x400, 1, &step));
        CHECK(step.scale == 0x400 && step.remaining == 0 && step.complete);
        CHECK(nexus_v1_saturn_travel_step(0x800, 0x400, 1, &step));
        CHECK(step.scale == 0x400 && step.remaining == 0x400 && !step.complete);
        CHECK(nexus_v1_saturn_travel_step(0x300, 0x400, 1, &step));
        CHECK(step.scale == 0x300 && step.remaining == 0 && step.complete);
        CHECK(nexus_v1_saturn_travel_step(0x7fffffff, 0x40000000, 4, &step));
        CHECK(step.scale == 0 && step.remaining == 0x7fffffff && !step.complete);
        CHECK(!nexus_v1_saturn_travel_step(0, 0, 0, NULL));
        {
            uint8_t record[16] = {0}, output[16] = {0};
            step.remaining = 7;
            step.scale = 8;
            step.complete = 9;
            CHECK(nexus_v1_saturn_travel_placement(record, sizeof(record), 64, 64,
                  NULL, 0, 0, 1, 1, 1, output, sizeof(output), &step) == -1);
            CHECK(step.remaining == 7 && step.scale == 8 && step.complete == 9);
            CHECK(memcmp(record, output, sizeof(output)) == 0);
        }
    }
    {
        /* Paired retail input writes at frames 1307 and 1407. */
        Nexus_V1_SaturnTurnState turn = {0x8000, 0};
        int16_t rate = 0;
        CHECK(nexus_v1_saturn_turn_begin(&turn, 100, 1, 0, &rate));
        CHECK(turn.angle == 0x8000 && turn.remaining == 100 && rate == 100);
        CHECK(nexus_v1_saturn_turn_step(&turn, rate, 1));
        CHECK(turn.angle == 0x8064 && turn.remaining == 0);
        CHECK(nexus_v1_saturn_turn_begin(&turn, 100, 1, 1, &rate));
        CHECK(turn.angle == 0x8064 && turn.remaining == -100 && rate == -100);
        CHECK(nexus_v1_saturn_turn_step(&turn, rate, 1));
        CHECK(turn.angle == 0x8000 && turn.remaining == 0);
        {
            /* Captured held-input accumulator stores at frames 1307 and 1308. */
            int32_t accumulator = 0x0a0000;
            int16_t speed = 0;
            CHECK(nexus_v1_saturn_turn_speed(&accumulator, 0x3000, &speed) == 1);
            CHECK(accumulator == 0x0a3000 && speed == 100);
            CHECK(nexus_v1_saturn_turn_speed(&accumulator, 0x3000, &speed) == 1);
            CHECK(accumulator == 0x0a6000 && speed == 103);
            /* Captured limit path after the 38th accumulator store. */
            accumulator = 0x112000;
            CHECK(nexus_v1_saturn_turn_speed(&accumulator, 0x3000, &speed) == 0);
            CHECK(accumulator == 0x112000 && speed == 288);
            CHECK(nexus_v1_saturn_turn_speed(NULL, 0, &speed) == -1);
        }
        CHECK(!nexus_v1_saturn_turn_begin(&turn, 100, 1, 2, &rate));
        {
            Nexus_V1_SaturnTurnMotion motion = {{0x8000, 0}, 0x0a0000};
            unsigned tick;
            for (tick = 0; tick < 8; ++tick)
                CHECK(nexus_v1_saturn_turn_input(&motion, 0, 0x3000, 1, 1) == 1);
            CHECK(motion.turn.angle == 0x8389 && motion.turn.remaining == 0);
            CHECK(motion.speed_accumulator == 0x0b8000);
            CHECK(nexus_v1_saturn_turn_input(&motion, -1, 0x3000, 1, 1) == 0);
            CHECK(motion.speed_accumulator == 0x0a0000 && motion.turn.angle == 0x8389);
            CHECK(nexus_v1_saturn_turn_input(&motion, 1, 0x3000, 1, 1) == 1);
            CHECK(motion.turn.angle == 0x8325 && motion.turn.remaining == 0);
            CHECK(nexus_v1_saturn_turn_input(&motion, 2, 0x3000, 1, 1) == -1);
        }
        CHECK(!nexus_v1_saturn_turn_step(NULL, 100, 1));
    }
    CHECK(!nexus_v1_saturn_position(0, 0, 0, 0, NULL));
    return 0;
}
