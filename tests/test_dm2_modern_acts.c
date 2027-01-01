/* The table that tells what the creatures of DM2 do in their pictures. */
#include "dm2_modern_tap.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "../src/engine/dm2_modern_acts.inc"

static int s_failures;

static void check(int ok, const char *what, int type, int field)
{
    if (ok) return;
    fprintf(stderr, "type %d picture 0x%02x: %s\n", type, (unsigned)field, what);
    ++s_failures;
}

static CreatureAct act_of(int type, int field, int known)
{
    DM2_ModernPicture p = {0};
    CreatureAct act;
    p.type = type;
    p.field = field;
    check(creature_act(&p, &act) == known, "the type", type, field);
    return act;
}

int main(void)
{
    static uint8_t used[128][256];
    CreatureAct act;
    for (size_t i = 0; i < sizeof(s_acts) / sizeof(s_acts[0]); ++i) {
        const int type = s_acts[i].type;
        int field = s_acts[i].first;
        for (const char *c = s_acts[i].acts; *c; ++c, ++field) {
            check(strchr(".123456789ALZabcdepqrstwxyz", *c) != NULL, "an unknown letter", type, field);
            check(field < 256, "past the last picture", type, field);
            check(!used[type][field & 255], "two entries", type, field);
            used[type][field & 255] = 1;
            act = act_of(type, field, 1);
            check(act.strike >= 0 && act.strike <= 1 && act.tall > 0 && act.tall <= 1 &&
                  act.gone >= 0 && act.gone < 1 && act.fall >= 0 && act.fall < 1.5f,
                  "out of range", type, field);
        }
    }
    /* The barbarian stands, lifts the cleaver, lands it, and lies dead. */
    act = act_of(14, 0x00, 1);
    check(act.strike == 0 && act.fall == 0 && act.tall == 1, "stands", 14, 0);
    act = act_of(14, 0x04, 1);
    check(act.strike > 0.35f && act.strike < 0.45f, "lifts", 14, 4);
    act = act_of(14, 0x05, 1);
    check(act.strike == 1, "lands", 14, 5);
    act = act_of(14, 0x0a, 1);
    check(act.fall > 1.4f && act.strike == 0, "lies", 14, 0x0a);
    /* The slime crawls flat and stands up between. */
    act = act_of(9, 0x10, 1);
    check(act.tall == 1, "stands", 9, 0x10);
    act = act_of(9, 0x12, 1);
    check(act.tall < 0.5f && act.strike == 0, "crawls", 9, 0x12);
    /* The lion man casts, the tree comes apart and the bat has no entry. */
    act = act_of(82, 0x2c, 1);
    check(act.sparks && act.strike > 0.35f, "casts", 82, 0x2c);
    act = act_of(18, 0x3a, 1);
    check(act.gone > 0.75f, "comes apart", 18, 0x3a);
    act = act_of(28, 0x01, 0);
    check(act.strike == 0, "has no entry", 28, 1);
    if (!s_failures) puts("DM2 creature pictures: ok");
    return s_failures != 0;
}
