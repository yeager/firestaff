/* Runtime regression for the byte-sized EVENT.C.Ticks field.
 * Reuses the real F0887/F0209 C04 fixture and exercises a source-owned C33
 * event. The high byte remains part of the raw C word/receipt but must not
 * affect the gameplay deadline. This is a synthetic fixture, not media proof.
 */
#define main unused_f0209_terrain_runtime_main
#include "test_dm1_v1_f0209_terrain_runtime_pc34_compat.c"
#undef main

typedef struct SourceTicksOutcome {
    struct TimelineEvent_Compat continuation;
    struct DungeonGroup_Compat group;
    struct CreatureAIState_Compat ai;
    struct RngState_Compat rng;
    int timelineCount;
    int behavior;
} SourceTicksOutcome;

static int run_source_word(unsigned rawWord, SourceTicksOutcome *out)
{
    struct TickResult_Compat result;
    struct TimelineEvent_Compat input;
    struct DM1CreatureInfo_Compat info;

    if (!out || rawWord > 0xffffu || !rt_init(&f, 0) ||
        !F0890d_ORCH_GetCreatureInfoForWorld_Compat(
            &f.world, CREATURE_TYPE_WIZARD_EYE, &info)) return 0;
    /* Keep an active same-map group so F0887 reaches the actual F0209 C33
     * consumer. The raw/typed C04 is linked onto the exact source square. */
    f.groups[0].creatureType = CREATURE_TYPE_WIZARD_EYE;
    rt_group_raw(&f, 0);
    f.world.creatureAI[0].creatureType = CREATURE_TYPE_WIZARD_EYE;
    f.world.creatureAI[0].groupMapIndex = 0;
    f.world.creatureAI[0].groupMapX = 1;
    f.world.creatureAI[0].groupMapY = 1;
    f.world.party.mapIndex = f.world.partyMapIndex = 0;
    f.world.party.mapX = 2;
    f.world.party.mapY = 2;
    /* rt_init already links the C04 after the TP head at map0(1,1); retain
     * that authentic structural owner instead of appending the same group. */
    if (rt_group_owners(&f, 0, 1, 1) != 1) return 0;
    memset(&input, 0, sizeof(input));
    input.kind = TIMELINE_EVENT_CREATURE_REACTION;
    input.fireAtTick = 101;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.aux0 = 0;
    input.aux1 = CREATURE_TYPE_WIZARD_EYE;
    input.aux2 = DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
    input.aux3 = (int)rawWord;
    input.aux4 = 0x100 | TIMELINE_AUX4_SOURCE_PRIORITY_VALID |
                 (255 - info.movementTicks);
    if (!F0721_TIMELINE_Schedule_Compat(&f.world.timeline, &input)) return 0;

    /* Prove the raw source word is still present immediately before the
     * actual F0887 dispatch; do not normalize it in this fixture. */
    if (f.world.timeline.events[0].aux3 != (int)rawWord ||
        !(f.world.timeline.events[0].aux4 & 0x100) ||
        rt_group_owners(&f, 0, 1, 1) != 1) {
        fprintf(stderr,
            "fixture C04 receipt mismatch: raw%04x owner%d eventraw%d flags%x\n",
            rawWord, rt_group_owners(&f, 0, input.mapX, input.mapY),
            f.world.timeline.events[0].aux3, f.world.timeline.events[0].aux4);
        return 0;
    }
    f.world.gameTick = f.world.timeline.nowTick = 101;
    memset(&result, 0, sizeof(result));
    int dispatched = F0887_ORCH_DispatchTimelineEvents_Compat(&f.world, &result);
    if (dispatched != 1 || f.world.timeline.count != 1) {
        fprintf(stderr,
            "F0887/F0209 result for raw%04x: dispatched%d queue%d behavior%d aiState%d emissions%d\n",
            rawWord, dispatched, f.world.timeline.count, f.groups[0].behavior,
            f.world.creatureAI[0].stateKind, result.emissionCount);
        for (int i = 0; i < f.world.timeline.count; ++i) {
            const struct TimelineEvent_Compat *e = &f.world.timeline.events[i];
            fprintf(stderr, "  event type%d due%u word%04x flags%x\n",
                e->aux2, e->fireAtTick, (unsigned)e->aux3, e->aux4);
        }
        return 0;
    }

    memset(out, 0, sizeof(*out));
    out->continuation = f.world.timeline.events[0];
    out->group = f.groups[0];
    out->ai = f.world.creatureAI[0];
    out->rng = f.world.masterRng;
    out->timelineCount = f.world.timeline.count;
    out->behavior = f.groups[0].behavior;
    if (out->continuation.kind != TIMELINE_EVENT_CREATURE_REACTION ||
        !(out->continuation.aux4 & 0x100) ||
        out->continuation.mapIndex != 0 ||
        out->continuation.aux0 != 0) {
        fprintf(stderr,
            "F0209 did not publish C continuation for raw%04x: count%d kind%d flags%x map%d group%d\n",
            rawWord, f.world.timeline.count, out->continuation.kind,
            out->continuation.aux4, out->continuation.mapIndex,
            out->continuation.aux0);
        return 0;
    }
    return 1;
}

int main(void)
{
    SourceTicksOutcome low, lowPlusOne, opaqueHigh;
    if (!run_source_word(0x0022u, &low) ||
        !run_source_word(0x0023u, &lowPlusOne) ||
        !run_source_word(0x8522u, &opaqueHigh)) {
        fprintf(stderr, "FAIL source C33 runtime fixture admission\n");
        return 1;
    }

    /* GROUP.C F0209 T0209054/T0209136: for the same C33 decision, the low
     * C.Ticks byte is 0x22 = 34. The 0x85 high byte belongs to the opaque
     * C word and must not turn this into a 34082-tick delay. */
    if (low.continuation.fireAtTick != opaqueHigh.continuation.fireAtTick ||
        low.continuation.aux2 != opaqueHigh.continuation.aux2 ||
        low.continuation.aux3 != opaqueHigh.continuation.aux3 ||
        low.continuation.aux4 != opaqueHigh.continuation.aux4 ||
        memcmp(&low.group, &opaqueHigh.group, sizeof(low.group)) ||
        memcmp(&low.ai, &opaqueHigh.ai, sizeof(low.ai)) ||
        memcmp(&low.rng, &opaqueHigh.rng, sizeof(low.rng)) ||
        low.timelineCount != opaqueHigh.timelineCount ||
        low.behavior != opaqueHigh.behavior) {
        fprintf(stderr,
            "FAIL opaque high C byte changed F0209 result: low due%u/type%d/rest%d, high due%u/type%d/rest%d\n",
            low.continuation.fireAtTick, low.continuation.aux2,
            low.continuation.aux3, opaqueHigh.continuation.fireAtTick,
            opaqueHigh.continuation.aux2, opaqueHigh.continuation.aux3);
        return 1;
    }

    /* F0209 asks for C38 at T135/T136, but F0179's earlier aspect deadline
     * wins both F0208 plans. The resulting C33 still carries the exact
     * F0208 difference in C.Ticks, so 34->35 must increment that remainder
     * by one. This catches an implementation that ignores C.Ticks entirely.
     */
    if (lowPlusOne.continuation.fireAtTick != low.continuation.fireAtTick ||
        lowPlusOne.continuation.aux2 != low.continuation.aux2 ||
        lowPlusOne.continuation.aux3 != low.continuation.aux3 + 1 ||
        lowPlusOne.continuation.aux4 != low.continuation.aux4) {
        fprintf(stderr,
            "FAIL C.Ticks low-byte increment not reflected: ticks34 due%u/remainder%d, ticks35 due%u/remainder%d\n",
            low.continuation.fireAtTick, low.continuation.aux3,
            lowPlusOne.continuation.fireAtTick, lowPlusOne.continuation.aux3);
        return 1;
    }

    /* This fixture places the party diagonally at (2,2) from the group at
     * (1,1), so it does not enter F0209's adjacent-attack branch. With no
     * visible-party transition, F0209 schedules the behavior event after
     * exactly C.Ticks (F0209:2094), yielding T135/T136. Wizard Eye's PC34
     * animation word is 0x0113, whose nonattack aspect interval is one tick.
     * F0179 adds its source random 0/1, so at T101 its deadline is T102 or
     * T103; F0208 promotes the behavior event to that earlier aspect time
     * and stores eventMapTime minus that deadline in C.Ticks. */
    if (low.continuation.aux2 != DM1_EVENT_UPDATE_ASPECT_CREATURE_0 ||
        low.continuation.fireAtTick < 102u ||
        low.continuation.fireAtTick > 103u ||
        low.behavior != DM1_BEHAVIOR_WANDER ||
        lowPlusOne.behavior != DM1_BEHAVIOR_WANDER ||
        low.continuation.aux3 != (int)(135u - low.continuation.fireAtTick) ||
        lowPlusOne.continuation.aux3 != (int)(136u - lowPlusOne.continuation.fireAtTick)) {
        fprintf(stderr, "FAIL unexpected F0209/F0208 deadline/remainder %u/%d and %u/%d\n",
            low.continuation.fireAtTick, low.continuation.aux3,
            lowPlusOne.continuation.fireAtTick, lowPlusOne.continuation.aux3);
        return 1;
    }
    printf("PASS source C.Ticks byte: 0x0022/0x8522 preserve identical F0208 deadline; 0x0023 increments C.Ticks remainder\n");
    return 0;
}
