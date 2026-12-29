/* Material selection follows the Modern viewport. Controlled previews use
 * the first/default subtype when a packet has no subtype dimension. */
#include <string.h>
#include "csb_v22_amulet.h"
#include "csb_v22_boots.h"
#include "csb_v22_boulder.h"
#include "csb_v22_closed_helmet.h"
#include "csb_v22_coin.h"
#include "csb_v22_compass.h"
#include "csb_v22_corbum.h"
#include "csb_v22_firestaff.h"
#include "csb_v22_golden_halter.h"
#include "csb_v22_iron_helmet.h"
#include "csb_v22_jeweled_crown.h"
#include "csb_v22_key.h"
#include "csb_v22_leather_jerkin.h"
#include "csb_v22_leather_sandals.h"
#include "csb_v22_mail_aketon.h"
#include "csb_v22_plate_cuirass.h"
#include "csb_v22_plate_gauntlets.h"
#include "csb_v22_plate_greaves.h"
#include "csb_v22_shared_chest.h"
#include "csb_v22_shared_food.h"
#include "csb_v22_shared_gem.h"
#include "csb_v22_shared_potion.h"
#include "csb_v22_shared_scroll.h"
#include "csb_v22_sword.h"
#include "csb_v22_torch.h"
#include "csb_v22_upright_boots.h"
#include "csb_v22_waterskin.h"
#include "csb_v22_wooden_shield.h"
#include "csb_v22_woven_robe.h"
static int object_material(const char *name, int variant,
    const uint8_t palette[16][3], uint8_t *color, uint8_t *detail, size_t size)
{
    if (!strcmp(name, "amulet"))
        return csb_v22_amulet_textures(palette, color, detail, size);
    if (!strcmp(name, "arrow"))
        return csb_v22_arrow_textures(palette, color, detail, size);
    if (!strcmp(name, "ashes"))
        return csb_v22_ashes_textures(palette, color, detail, size);
    if (!strcmp(name, "axe"))
        return csb_v22_axe_textures(palette, color, detail, size);
    if (!strcmp(name, "blue_box"))
        return csb_v22_blue_box_textures(palette, color, detail, size);
    if (!strcmp(name, "bones"))
        return csb_v22_bones_textures(palette, color, detail, size);
    if (!strcmp(name, "boots"))
        return csb_v22_boots_textures(palette, 1, color, detail, size);
    if (!strcmp(name, "boulder"))
        return csb_v22_boulder_textures(palette, color, detail, size);
    if (!strcmp(name, "bow"))
        return csb_v22_bow_textures(palette, color, detail, size);
    if (!strcmp(name, "choker"))
        return csb_v22_choker_textures(palette, color, detail, size);
    if (!strcmp(name, "closed_helmet"))
        return csb_v22_closed_helmet_textures(palette, color, detail, size);
    if (!strcmp(name, "compass"))
        return csb_v22_compass_textures(palette, color, detail, size);
    if (!strcmp(name, "complete_staff"))
        return csb_v22_complete_staff_textures(palette, color, detail, size);
    if (!strcmp(name, "corbum"))
        return csb_v22_corbum_textures(palette, color, detail, size);
    if (!strcmp(name, "crossbow"))
        return csb_v22_crossbow_textures(palette, color, detail, size);
    if (!strcmp(name, "dagger"))
        return csb_v22_dagger_textures(palette, color, detail, size);
    if (!strcmp(name, "dart"))
        return csb_v22_dart_textures(palette, color, detail, size);
    if (!strcmp(name, "dawn_mirror"))
        return csb_v22_dawn_mirror_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_arrow"))
        return csb_v22_arrow_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_ashes"))
        return csb_v22_ashes_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_axe"))
        return csb_v22_axe_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_bones"))
        return csb_v22_bones_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_bow"))
        return csb_v22_bow_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_chest"))
        return csb_v22_shared_chest_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_choker"))
        return csb_v22_choker_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_corbum"))
        return csb_v22_corbum_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_crossbow"))
        return csb_v22_crossbow_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_dagger"))
        return csb_v22_dagger_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_dart"))
        return csb_v22_dart_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_dawn_mirror"))
        return csb_v22_dawn_mirror_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_dragon_spit"))
        return csb_v22_dragon_spit_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_flamitt"))
        return csb_v22_flamitt_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_food"))
        return csb_v22_shared_food_textures(variant, palette, color, detail, size);
    if (!strcmp(name, "distant_horn"))
        return csb_v22_horn_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_lock_picks"))
        return csb_v22_lock_picks_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_moonstone"))
        return csb_v22_moonstone_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_pendant"))
        return csb_v22_pendant_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_rock"))
        return csb_v22_stone_club_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_rope"))
        return csb_v22_rope_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_round_potion"))
        return csb_v22_shared_potion_textures(3, palette, color, detail, size);
    if (!strcmp(name, "distant_sceptre"))
        return csb_v22_sceptre_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_serpent_staff"))
        return csb_v22_serpent_staff_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_slayer"))
        return csb_v22_slayer_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_staff"))
        return csb_v22_staff_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_stone_club"))
        return csb_v22_stone_club_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_sword"))
        return csb_v22_sword_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_throwing_star"))
        return csb_v22_throwing_star_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_vorpal_blade"))
        return csb_v22_vorpal_blade_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_waterskin"))
        return csb_v22_waterskin_textures(palette, color, detail, size);
    if (!strcmp(name, "distant_wood_club"))
        return csb_v22_wood_club_textures(palette, color, detail, size);
    if (!strcmp(name, "dragon_spit"))
        return csb_v22_dragon_spit_textures(palette, color, detail, size);
    if (!strcmp(name, "f31_coin"))
        return csb_v22_coin_textures(variant == 7, palette, color, detail, size);
    if (!strcmp(name, "f31_flask"))
        return csb_v22_shared_potion_textures(0, palette, color, detail, size);
    if (!strcmp(name, "f31_waterskin"))
        return csb_v22_waterskin_textures(palette, color, detail, size);
    if (!strcmp(name, "firestaff"))
        return csb_v22_firestaff_textures(palette, color, detail, size);
    if (!strcmp(name, "flamitt"))
        return csb_v22_flamitt_textures(palette, color, detail, size);
    if (!strcmp(name, "golden_halter"))
        return csb_v22_golden_halter_textures(palette, color, detail, size);
    if (!strcmp(name, "green_box"))
        return csb_v22_green_box_textures(palette, color, detail, size);
    if (!strcmp(name, "horn"))
        return csb_v22_horn_textures(palette, color, detail, size);
    if (!strcmp(name, "iron_helmet"))
        return csb_v22_iron_helmet_textures(palette, color, detail, size);
    if (!strcmp(name, "jeweled_crown"))
        return csb_v22_jeweled_crown_textures(palette, color, detail, size);
    if (!strcmp(name, "key"))
        return csb_v22_key_textures(0, palette, color, detail, size);
    if (!strcmp(name, "leather_jerkin"))
        return csb_v22_leather_jerkin_textures(palette, color, detail, size);
    if (!strcmp(name, "leather_sandals"))
        return csb_v22_leather_sandals_textures(palette, color, detail, size);
    if (!strcmp(name, "lock_picks"))
        return csb_v22_lock_picks_textures(palette, color, detail, size);
    if (!strcmp(name, "mace"))
        return csb_v22_mace_textures(palette, color, detail, size);
    if (!strcmp(name, "magnifier"))
        return csb_v22_magnifier_textures(palette, color, detail, size);
    if (!strcmp(name, "mail_aketon"))
        return csb_v22_mail_aketon_textures(palette, color, detail, size);
    if (!strcmp(name, "moonstone"))
        return csb_v22_moonstone_textures(palette, color, detail, size);
    if (!strcmp(name, "morningstar"))
        return csb_v22_morningstar_textures(palette, color, detail, size);
    if (!strcmp(name, "pendant"))
        return csb_v22_pendant_textures(palette, color, detail, size);
    if (!strcmp(name, "plate_cuirass"))
        return csb_v22_plate_cuirass_textures(palette, color, detail, size);
    if (!strcmp(name, "plate_gauntlets"))
        return csb_v22_plate_gauntlets_textures(palette, color, detail, size);
    if (!strcmp(name, "plate_greaves"))
        return csb_v22_plate_greaves_textures(palette, color, detail, size);
    if (!strcmp(name, "rabbit_foot"))
        return csb_v22_rabbit_foot_textures(palette, color, detail, size);
    if (!strcmp(name, "ring"))
        return csb_v22_ring_textures(palette, color, detail, size);
    if (!strcmp(name, "rock"))
        return csb_v22_stone_club_textures(palette, color, detail, size);
    if (!strcmp(name, "rope"))
        return csb_v22_rope_textures(palette, color, detail, size);
    if (!strcmp(name, "round_shield"))
        return csb_v22_wooden_shield_textures(palette, color, detail, size);
    if (!strcmp(name, "sceptre"))
        return csb_v22_sceptre_textures(palette, color, detail, size);
    if (!strcmp(name, "serpent_staff"))
        return csb_v22_serpent_staff_textures(palette, color, detail, size);
    if (!strcmp(name, "shared_chest"))
        return csb_v22_shared_chest_textures(palette, color, detail, size);
    if (!strcmp(name, "shared_food"))
        return csb_v22_shared_food_textures(variant, palette, color, detail, size);
    if (!strcmp(name, "shared_gem"))
        return csb_v22_shared_gem_textures(variant, palette, color, detail, size);
    if (!strcmp(name, "shared_round_potion"))
        return csb_v22_shared_potion_textures(3, palette, color, detail, size);
    if (!strcmp(name, "shared_scroll"))
        return csb_v22_shared_scroll_textures(palette, color, detail, size);
    if (!strcmp(name, "slayer"))
        return csb_v22_slayer_textures(palette, color, detail, size);
    if (!strcmp(name, "staff"))
        return csb_v22_staff_textures(palette, color, detail, size);
    if (!strcmp(name, "stone_club"))
        return csb_v22_stone_club_textures(palette, color, detail, size);
    if (!strcmp(name, "sword"))
        return csb_v22_sword_textures(palette, color, detail, size);
    if (!strcmp(name, "throwing_star"))
        return csb_v22_throwing_star_textures(palette, color, detail, size);
    if (!strcmp(name, "torch"))
        return csb_v22_torch_textures(palette, color, detail, size);
    if (!strcmp(name, "torch_lit"))
        return csb_v22_torch_textures(palette, color, detail, size);
    if (!strcmp(name, "upright_boots"))
        return csb_v22_upright_boots_textures(1, palette, color, detail, size);
    if (!strcmp(name, "vorpal_blade"))
        return csb_v22_vorpal_blade_textures(palette, color, detail, size);
    if (!strcmp(name, "wand"))
        return csb_v22_wand_textures(palette, color, detail, size);
    if (!strcmp(name, "wood_club"))
        return csb_v22_wood_club_textures(palette, color, detail, size);
    if (!strcmp(name, "wooden_shield"))
        return csb_v22_wooden_shield_textures(palette, color, detail, size);
    if (!strcmp(name, "woven_robe"))
        return csb_v22_woven_robe_textures(palette, color, detail, size);
    if (!strcmp(name, "stick") || !strcmp(name, "distant_stick"))
        return csb_v22_wood_club_textures(palette, color, detail, size);
    return 0;
}

/* Material bands and uniform factors from the corresponding viewport draw
 * paths. A catalog packet does not carry equipment subtype or flight state. */
static void object_metal(const char *name, float *uniform, unsigned *bands)
{
    if (!strncmp(name, "distant_", 8)) name+=8;
    *uniform=0; *bands=0;
    struct Band { const char *name; unsigned bits; };
    static const struct Band map[]={
        {"wooden_shield",6},{"round_shield",6},{"closed_helmet",3},
        {"upright_boots",4},{"leather_sandals",4},{"firestaff",2},
        {"compass",5},{"golden_halter",3},{"jeweled_crown",3},{"iron_helmet",3},
        {"leather_jerkin",2},{"plate_greaves",3},{"plate_gauntlets",3},
        {"plate_cuirass",3},{"boots",4},{"amulet",2},{"waterskin",4},
        {"f31_waterskin",4},{"sword",7},{"axe",7},{"dagger",7},
        {"dart",10},{"throwing_star",15},{"arrow",2},{"slayer",2},
        {"crossbow",6},{"staff",6},{"morningstar",6},
        {"mace",6},{"vorpal_blade",14},{"serpent_staff",6},{"sceptre",3},
        {"dragon_spit",3},{"wand",3},{"magnifier",3},{"lock_picks",4},
        {"choker",4},{"dawn_mirror",3},{"moonstone",3},{"pendant",2},
        {"green_box",4},{"blue_box",8}
    };
    for (size_t i=0;i<sizeof(map)/sizeof(map[0]);++i)
        if (!strcmp(name,map[i].name)) { *bands=map[i].bits; return; }
    if (!strcmp(name,"key")) *uniform=0.75f;
    else if (!strcmp(name,"mail_aketon") || !strcmp(name,"f31_coin")) *uniform=0.8f;
    else if (!strcmp(name,"shared_chest") || !strcmp(name,"chest") ||
             !strcmp(name,"distant_chest")) *bands=12u;
    else if (!strcmp(name,"shared_gem") || !strcmp(name,"gem") ||
             !strcmp(name,"stone_club")) *uniform=0.05f;
}
