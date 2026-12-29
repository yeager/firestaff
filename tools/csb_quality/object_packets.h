#ifndef CSB_QUALITY_OBJECT_PACKETS_H
#define CSB_QUALITY_OBJECT_PACKETS_H
/* Measure expanded Modern viewport object packets before placement.
 * See docs/CSB_MODERN_OBJECT_SCORECARD.md for limits and scoring. */
#include "csb_v22_shared_chest.h"
#include "csb_v22_shared_gem.h"
#include "csb_v22_shared_food.h"
#include "csb_v22_shared_potion.h"
#include "csb_v22_shared_scroll.h"
#include "csb_v22_coin.h"
#include "csb_v22_key.h"
#include "csb_v22_sword.h"
#include "csb_v22_waterskin.h"
#include "csb_v22_amulet.h"
#include "csb_v22_wooden_shield.h"
#include "csb_v22_iron_helmet.h"
#include "csb_v22_closed_helmet.h"
#include "csb_v22_jeweled_crown.h"
#include "csb_v22_golden_halter.h"
#include "csb_v22_boulder.h"
#include "csb_v22_compass.h"
#include "csb_v22_firestaff.h"
#include "csb_v22_torch.h"
#include "csb_v22_leather_sandals.h"
#include "csb_v22_upright_boots.h"
#include "csb_v22_boots.h"
#include "csb_v22_mail_aketon.h"
#include "csb_v22_plate_cuirass.h"
#include "csb_v22_plate_gauntlets.h"
#include "csb_v22_plate_greaves.h"
#include "csb_v22_leather_jerkin.h"
#include "csb_v22_woven_robe.h"
#include "csb_v22_actor_packet.h"
#include "csb_v22_corbum.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef int (*Builder)(float *, size_t, int *);
typedef int (*Variant)(int, float *, size_t, int *);
typedef struct Object {
    const char *name;
    Builder build;
    Variant variant;
    int first, last;
} Object;

#define ITEM(name) {#name, csb_v22_##name##_build, NULL, 0, 0}
#define RANGE(name, lo, hi) {#name, NULL, csb_v22_##name##_build, lo, hi}
static const Object objects[] = {
    ITEM(amulet),
    ITEM(arrow),
    ITEM(ashes),
    ITEM(axe),
    ITEM(blue_box),
    ITEM(bones),
    ITEM(boots),
    ITEM(boulder),
    ITEM(bow),
    ITEM(choker),
    ITEM(closed_helmet),
    ITEM(compass),
    ITEM(complete_staff),
    ITEM(corbum),
    ITEM(crossbow),
    ITEM(dagger),
    ITEM(dart),
    ITEM(dawn_mirror),
    ITEM(distant_arrow),
    ITEM(distant_ashes),
    ITEM(distant_axe),
    ITEM(distant_bones),
    ITEM(distant_bow),
    RANGE(distant_chest, 0, 1),
    ITEM(distant_choker),
    ITEM(distant_corbum),
    ITEM(distant_crossbow),
    ITEM(distant_dagger),
    ITEM(distant_dart),
    ITEM(distant_dawn_mirror),
    ITEM(distant_dragon_spit),
    ITEM(distant_flamitt),
    RANGE(distant_food, 29, 36),
    ITEM(distant_horn),
    ITEM(distant_lock_picks),
    ITEM(distant_moonstone),
    ITEM(distant_pendant),
    ITEM(distant_rock),
    ITEM(distant_rope),
    ITEM(distant_round_potion),
    ITEM(distant_sceptre),
    ITEM(distant_serpent_staff),
    ITEM(distant_slayer),
    ITEM(distant_staff),
    ITEM(distant_stick),
    ITEM(distant_stone_club),
    ITEM(distant_sword),
    ITEM(distant_throwing_star),
    ITEM(distant_vorpal_blade),
    ITEM(distant_waterskin),
    ITEM(distant_wood_club),
    ITEM(dragon_spit),
    RANGE(f31_coin, 6, 8),
    ITEM(f31_flask),
    ITEM(f31_waterskin),
    ITEM(firestaff),
    ITEM(flamitt),
    ITEM(golden_halter),
    ITEM(green_box),
    ITEM(horn),
    ITEM(iron_helmet),
    ITEM(jeweled_crown),
    ITEM(key),
    ITEM(leather_jerkin),
    ITEM(leather_sandals),
    ITEM(lock_picks),
    ITEM(mace),
    ITEM(magnifier),
    ITEM(mail_aketon),
    ITEM(moonstone),
    ITEM(morningstar),
    ITEM(pendant),
    ITEM(plate_cuirass),
    ITEM(plate_gauntlets),
    ITEM(plate_greaves),
    ITEM(rabbit_foot),
    ITEM(ring),
    ITEM(rock),
    ITEM(rope),
    ITEM(round_shield),
    ITEM(sceptre),
    ITEM(serpent_staff),
    RANGE(shared_chest, 0, 1),
    RANGE(shared_food, 29, 36),
    RANGE(shared_gem, 26, 28),
    ITEM(shared_round_potion),
    ITEM(shared_scroll),
    ITEM(slayer),
    ITEM(staff),
    ITEM(stick),
    ITEM(stone_club),
    ITEM(sword),
    ITEM(throwing_star),
    ITEM(torch),
    ITEM(torch_lit),
    ITEM(upright_boots),
    ITEM(vorpal_blade),
    ITEM(wand),
    ITEM(wood_club),
    ITEM(wooden_shield),
    ITEM(woven_robe),
};

#undef ITEM
#undef RANGE
#endif
