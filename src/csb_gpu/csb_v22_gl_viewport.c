/* CSB-only read-only adapter for the source scene and the isolated GL view. */
#include "csb_v22_gl_viewport.h"
#include "csb_v22_scene_source.h"
#include "csb_v1_atari_st_wall_ornament_data.h"

#include "csb_v22_draw_packet.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_source_horizontal.h"
#include "csb_v22_wide_scene.h"
#include "csb_v22_wide_creature.h"
#include "csb_v22_wide_effects.h"
#include "csb_v22_wide_floor_object.h"
#include "csb_v22_wide_alcove.h"
#include "csb_v22_wide_door_decor.h"
#include "csb_v22_door_source.h"
#include "csb_v22_wide_potion.h"
#include "csb_v22_wide_floor_ornament.h"
#include "csb_v22_wide_floor_footprints.h"
#include "csb_v22_floor_ornament_world.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v22_inscription_world.h"
#include "fmtowns_system_glyph.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"
#include "csb_v22_gl_renderer.h"
#include "csb_v22_live_material_f31.h"
#include "csb_v22_live_scene_pc34.h"
#include "csb_v22_source_environment.h"
#include "csb_v22_scene_things_pc34.h"
#include "csb_v22_mummy_aspect_pc34.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_mummy_mesh.h"
#include "csb_v22_bob_creature.h"
#include "csb_v22_creature_motion.h"
#include "csb_v22_creature_locomotion.h"
#include "csb_v22_tripo_skeleton.h"
#include "csb_v22_tripo_golem.h"
#include "csb_v22_shared_creature.h"
#include "csb_v22_shared_chest.h"
#include "csb_v22_item_lod.h"
#include "csb_v22_gl_scan.h"
#include "dm1_modern_fittings.h"
#include "dm1_modern_floor_set.h"
#include "dm1_modern_marks.h"
#include "csb_v22_gl_sculpt.h"
#include "csb_v22_gl_volume.h"
#include "dm1_modern_creature_skin.h"
#include "csb_v22_shared_gem.h"
#include "csb_v22_shared_food.h"
#include "csb_v22_shared_potion.h"
#include "csb_v22_shared_scroll.h"
#include "csb_v22_coin.h"
#include "csb_v22_key.h"
#include "csb_v22_sword.h"
#include "csb_v22_corbum.h"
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
#include "csb_v22_plate_cuirass.h"
#include "csb_v22_plate_gauntlets.h"
#include "csb_v22_plate_greaves.h"
#include "csb_v22_leather_jerkin.h"
#include "csb_v22_woven_robe.h"
#include "csb_v22_boots.h"
#include "csb_v22_mail_aketon.h"
#include "csb_v1_viewport_pc34_compat.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_fmtowns_f0115_aspect.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v22_inscription_world.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <SDL3/SDL.h>

#define CSB_V22_VIEWPORT_ROCKPILE_MIRRORED_ATTACK 396
#define CSB_V22_VIEWPORT_SCREAMER_MIRRORED_ATTACK 397
#define CSB_V22_VIEWPORT_CREATURE_ASPECTS 398
#define CSB_V22_VIEWPORT_MATERIAL_CACHE_SLOTS 4
#define CSB_V22_FLOOR_DECAL_PIXELS (224u * 136u)

/* Find installed resources relative to the executable, then the source tree
 * in developer builds. A Linux package keeps share/ beside bin/. A Windows
 * folder and a macOS application bundle keep it beside the program or in
 * Resources. An explicit empty environment override disables the bundle for
 * diagnostics. */
static const char *csb_bundle_path(
    const char *override_name, const char *relative, const char *sentinel,
    char *path, size_t capacity)
{
    static const char *const places[] = {"../share", "share"};
    const char *override = getenv(override_name);
    const char *base;
    char file[2048];
    int n;
    FILE *stream;
    if (override) return override[0] ? override : NULL;
    base = SDL_GetBasePath();
    for (size_t i = 0; base && i < sizeof(places) / sizeof(places[0]); ++i) {
        n = snprintf(path, capacity, "%s%s/firestaff/csb/%s", base, places[i], relative);
        if (n > 0 && (size_t)n < capacity &&
            (n = snprintf(file, sizeof(file), "%s%s", path, sentinel)) > 0 &&
            (size_t)n < sizeof(file) && (stream = fopen(file, "rb")) != NULL) {
            fclose(stream);
            return path;
        }
    }
#ifdef FIRESTAFF_SOURCE_DIR
    n = snprintf(path, capacity, "%s/assets-v2/environment/%s",
                 FIRESTAFF_SOURCE_DIR, relative);
    if (n > 0 && (size_t)n < capacity &&
        (n = snprintf(file, sizeof(file), "%s%s", path, sentinel)) > 0 &&
        (size_t)n < sizeof(file) && (stream = fopen(file, "rb")) != NULL) {
        fclose(stream);
        return path;
    }
#endif
    return NULL;
}

static int f31_explosion_aspect(uint8_t type)
{
    /* ReDMCSB DUNVIEW.C F0115:5955-6020 routes the named ordinary
     * explosion types to fire, spell, poison, or smoke. Rebirth and
     * fluxcage have separate paths. */
    if (type == 0 || type == 2) return 0;
    if (type == 1 || type == 3 || type == 4) return 1;
    if (type == 6 || type == 7) return 2;
    if (type == 40) return 3;
    return -1;
}

typedef struct CSB_V22_ViewportCreatureAspect {
    uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    CSB_V22_MummyMesh mesh;
    int width, height, valid;
} CSB_V22_ViewportCreatureAspect;

typedef struct CSB_V22_ViewportMaterialCacheEntry {
    CSB_V22_LiveMaterialF31 *material;
    uint8_t palette_rgb6[16][3];
    const uint8_t *graphics;
    size_t graphics_size;
} CSB_V22_ViewportMaterialCacheEntry;

enum {
    FIXED_ROCK, FIXED_STICK, FIXED_FLAMITT, FIXED_MACE, FIXED_VORPAL,
    FIXED_SERPENT_STAFF, FIXED_SCEPTRE, FIXED_DRAGON_SPIT, FIXED_HORN, FIXED_WAND,
    FIXED_RING, FIXED_COMPLETE_STAFF, FIXED_MAGNIFIER, FIXED_LOCK_PICKS, FIXED_CHOKER,
    FIXED_RABBIT_FOOT, FIXED_ROPE, FIXED_DAWN_MIRROR, FIXED_MOONSTONE, FIXED_PENDANT,
    FIXED_GREEN_BOX, FIXED_BLUE_BOX, FIXED_ASHES, FIXED_BONES, FIXED_CORBUM,
    FIXED_ITEM_COUNT, FIRST_FIXED_ITEM = 10,
    CSB_WEAPON_MODELS = FIRST_FIXED_ITEM + FIXED_ITEM_COUNT,
    /* C14 shapes reuse the palette of their near model. */
    BONES_FAR_SHAPE = CSB_WEAPON_MODELS, STICK_FAR_SHAPE,
    WOOD_CLUB_FAR_SHAPE, STONE_CLUB_FAR_SHAPE, STAR_FAR_SHAPE, DART_FAR_SHAPE,
    ARROW_FAR_SHAPE, SLAYER_FAR_SHAPE, BOW_FAR_SHAPE, CROSSBOW_FAR_SHAPE,
    ROPE_FAR_SHAPE, STAFF_FAR_SHAPE, SERPENT_STAFF_FAR_SHAPE, VORPAL_FAR_SHAPE,
    DAWN_MIRROR_FAR_SHAPE, LOCK_PICKS_FAR_SHAPE, CHOKER_FAR_SHAPE, MOONSTONE_FAR_SHAPE,
    PENDANT_FAR_SHAPE, CORBUM_FAR_SHAPE, ASHES_FAR_SHAPE, SCEPTRE_FAR_SHAPE,
    DRAGON_SPIT_FAR_SHAPE, HORN_FAR_SHAPE, ROCK_FAR_SHAPE, FLAMITT_FAR_SHAPE, CSB_WEAPON_SHAPES
};

enum {
    BLADE_SWORD, BLADE_AXE, BLADE_DAGGER,
    BLADE_SWORD_FAR, BLADE_AXE_FAR, BLADE_DAGGER_FAR, BLADE_SHAPES
};

/* Each distance has its own lazily populated shape slots. Both use
 * the same eight source palettes. */
enum { FOOD_VARIANTS = 8, FOOD_SHAPE_COUNT = 2*FOOD_VARIANTS };

/* Four centered and four packed Skeleton directions, eight Golem
 * slots and a single G622 strike that already fits a quarter square. */
enum { SKELETON_STRIKE_SLOT = 16, TRIPO_TEMPLATE_COUNT };

/* What the things on one spot show from above and to the party. */
#define PILE_CELL 0.02f /* Squares. */
#define PILE_CELLS 48
#define PILE_LOW 0.12f
#define PILE_REACH 0.25f
typedef struct PileSpot {
    int place;
    float x, z, side[2][PILE_CELLS * PILE_CELLS];
} PileSpot;

typedef struct CSB_V22_GLViewportState {
    CSB_V22_GLRenderer renderer;
    int shared_output;
    CSB_V22_ViewportMaterialCacheEntry material_cache[
        CSB_V22_VIEWPORT_MATERIAL_CACHE_SLOTS];
    int material_cache_current;
    CSB_V22_ActorPacket *actor_packets;
    CSB_V22_WideScene *wide_scene;
    CSB_V22_WideGeometryCache wide_geometry_cache;
    uint8_t teleporter_rgba[CSB_V22_TELEPORTER_RGBA_BYTES];
    uint8_t fluxcage_rgba[CSB_V22_TELEPORTER_RGBA_BYTES];
    int fluxcage_texture_valid;
    uint8_t teleporter_palette[16][3];
    const uint8_t *teleporter_graphics;
    size_t teleporter_graphics_size;
    int teleporter_texture_valid;
    CSB_V22_FloorOrnamentWorld floor_world[CSB_V22_GL_MAX_FLOOR_DECALS];
    uint8_t *floor_rgba[CSB_V22_GL_MAX_FLOOR_DECALS];
    int floor_graphic[CSB_V22_GL_MAX_FLOOR_DECALS];
    int floor_width[CSB_V22_GL_MAX_FLOOR_DECALS];
    int floor_height[CSB_V22_GL_MAX_FLOOR_DECALS];
    CSB_V22_WallOrnamentWorld wall_world[CSB_V22_GL_MAX_WALL_DECALS];
    CSB_V22_WallClippedOrnament wall_clips[CSB_V22_GL_MAX_WALL_DECALS];
    uint8_t *wall_rgba[CSB_V22_GL_MAX_WALL_DECALS];
    int wall_graphic[CSB_V22_GL_MAX_WALL_DECALS];
    int wall_width[CSB_V22_GL_MAX_WALL_DECALS];
    int wall_height[CSB_V22_GL_MAX_WALL_DECALS];
    const uint8_t *wall_graphics;
    size_t wall_graphics_size;
    uint8_t wall_palette[16][3];
    CSB_V22_InscriptionWorld inscription_world;
    uint8_t inscription_font[65536];
    size_t inscription_font_size;
    int inscription_font_width, inscription_plaque_width, inscription_font_variant;

    const uint8_t *floor_graphics;
    size_t floor_graphics_size;
    uint8_t floor_palette[16][3];
    float *tripo_templates[TRIPO_TEMPLATE_COUNT];
    int tripo_template_counts[TRIPO_TEMPLATE_COUNT];
    uint16_t golem_indices[CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES];
    uint16_t golem_representatives[CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES];
    int golem_index_count;
    int indexed_golem;
    float *shared_templates[CSB_V22_SHARED_CREATURE_COUNT * 8];
    int shared_vertex_count[CSB_V22_SHARED_CREATURE_COUNT * 8];
    uint8_t *shared_rgba[CSB_V22_SHARED_CREATURE_COUNT];
    uint8_t *rockpile_attack_rgba;
    uint8_t *rockpile_detail;
    int rockpile_attack_texture_valid;
    uint64_t rockpile_attack_texture_id;
    uint8_t *scorpion_detail;
    uint8_t *slime_devil_detail;
    uint8_t *flying_eye_detail;
    uint8_t *hellhound_detail;
    uint8_t *screamer_detail;
    uint8_t *vexirk_detail;
    uint8_t *ant_man_detail;
    uint8_t *water_elemental_detail;
    uint8_t *viper_demon_detail;
    uint8_t *red_dragon_material[2];
    uint8_t red_dragon_palette[2][16][3];
    uint64_t red_dragon_cache_id[2];
    uint64_t red_dragon_builds;
    int red_dragon_slot;
    uint64_t red_dragon_id;
    uint8_t *viper_front_material;
    uint64_t viper_front_id;
    uint8_t *oitu_detail;
    /* Each F31 aspect and mirror owns relief derived from its albedo. */
    uint8_t mummy_detail[8][CSB_V22_BOB_TEXTURE_BYTES];
    uint8_t lord_order_detail[CSB_V22_BOB_TEXTURE_BYTES];
    uint8_t zytaz_detail[CSB_V22_BOB_TEXTURE_BYTES];
    /* Source-aligned plate relief is cached per aspect and mirror. */
    uint8_t armour_detail[8][CSB_V22_BOB_TEXTURE_BYTES];
    int shared_texture_valid[CSB_V22_SHARED_CREATURE_COUNT];
    uint64_t shared_texture_id[CSB_V22_SHARED_CREATURE_COUNT];
    uint64_t next_texture_id;
    float *chest_templates[4];
    int chest_vertex_count[4], chest_texture_valid;
    uint64_t chest_texture_id;
    uint8_t chest_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t chest_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *gem_templates[3];
    int gem_vertex_count[3], gem_texture_valid[3];
    uint64_t gem_texture_id[3];
    uint8_t gem_color[3][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t gem_detail[3][CSB_V22_CHEST_TEXTURE_BYTES];
    float *food_templates[FOOD_SHAPE_COUNT];
    int food_vertex_count[FOOD_SHAPE_COUNT], food_texture_valid[FOOD_VARIANTS];
    uint64_t food_texture_id[FOOD_VARIANTS];
    uint8_t food_color[FOOD_VARIANTS][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t food_detail[FOOD_VARIANTS][CSB_V22_CHEST_TEXTURE_BYTES];
    PileSpot piles[CSB_V22_GL_MAX_ACTORS];
    int pile_count;
    float *potion_template, *round_potion_template[2], *scroll_template, *coin_template[3];
    float *key_template[2], *waterskin_template[2], *amulet_template, *wooden_shield_template, *round_shield_template, *iron_helmet_template;
    int wooden_shield_vertex_count, round_shield_vertex_count, wooden_shield_texture_valid;
    uint64_t wooden_shield_texture_id;
    uint8_t wooden_shield_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t wooden_shield_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    int iron_helmet_vertex_count, iron_helmet_texture_valid;
    uint64_t iron_helmet_texture_id;
    uint8_t iron_helmet_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t iron_helmet_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *upright_boots_template, *white_boots_template;
    int upright_boots_vertex_count, upright_boots_texture_valid[2];
    uint64_t upright_boots_texture_id[2];
    uint8_t upright_boots_color[2][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t upright_boots_detail[2][CSB_V22_CHEST_TEXTURE_BYTES];
    float *leather_sandals_template;
    int leather_sandals_vertex_count, leather_sandals_texture_valid;
    uint64_t leather_sandals_texture_id;
    uint8_t leather_sandals_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t leather_sandals_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *torch_template[2];
    float torch_flame_center[3];
    int torch_vertex_count[2], torch_texture_valid;
    uint64_t torch_texture_id;
    uint8_t torch_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t torch_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *firestaff_template;
    int firestaff_vertex_count, firestaff_texture_valid;
    uint64_t firestaff_texture_id;
    uint8_t firestaff_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t firestaff_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *compass_template;
    int compass_vertex_count, compass_texture_valid;
    uint64_t compass_texture_id;
    uint8_t compass_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t compass_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *boulder_template;
    int boulder_vertex_count, boulder_texture_valid;
    uint64_t boulder_texture_id;
    uint8_t boulder_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t boulder_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *golden_halter_template;
    int golden_halter_vertex_count, golden_halter_texture_valid;
    uint64_t golden_halter_texture_id;
    uint8_t golden_halter_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t golden_halter_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *jeweled_crown_template;
    int jeweled_crown_vertex_count, jeweled_crown_texture_valid;
    uint64_t jeweled_crown_texture_id;
    uint8_t jeweled_crown_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t jeweled_crown_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *closed_helmet_template;
    int closed_helmet_vertex_count, closed_helmet_texture_valid;
    uint64_t closed_helmet_texture_id;
    uint8_t closed_helmet_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t closed_helmet_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *woven_robe_template, *blue_robe_template;
    int woven_robe_vertex_count, woven_robe_texture_valid[2];
    uint64_t woven_robe_texture_id[2];
    uint8_t woven_robe_color[2][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t woven_robe_detail[2][CSB_V22_CHEST_TEXTURE_BYTES];
    float *leather_jerkin_template;
    int leather_jerkin_vertex_count, leather_jerkin_texture_valid[2];
    uint64_t leather_jerkin_texture_id[2];
    uint8_t leather_jerkin_color[2][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t leather_jerkin_detail[2][CSB_V22_CHEST_TEXTURE_BYTES];
    float *plate_greaves_template;
    int plate_greaves_vertex_count, plate_greaves_texture_valid;
    uint64_t plate_greaves_texture_id;
    uint8_t plate_greaves_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t plate_greaves_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *plate_gauntlets_template;
    int plate_gauntlets_vertex_count, plate_gauntlets_texture_valid;
    uint64_t plate_gauntlets_texture_id;
    uint8_t plate_gauntlets_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t plate_gauntlets_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *plate_cuirass_template;
    int plate_cuirass_vertex_count, plate_cuirass_texture_valid;
    uint64_t plate_cuirass_texture_id;
    uint8_t plate_cuirass_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t plate_cuirass_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *mail_aketon_template;
    int mail_aketon_vertex_count, mail_aketon_texture_valid;
    uint64_t mail_aketon_texture_id;
    uint8_t mail_aketon_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t mail_aketon_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *boots_template;
    int boots_vertex_count, boots_texture_valid[2];
    uint64_t boots_texture_id[2];
    uint8_t boots_color[2][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t boots_detail[2][CSB_V22_CHEST_TEXTURE_BYTES];
    int amulet_vertex_count, amulet_texture_valid;
    uint64_t amulet_texture_id;
    uint8_t amulet_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t amulet_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    int waterskin_vertex_count[2], waterskin_texture_valid;
    uint64_t waterskin_texture_id;
    uint8_t waterskin_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t waterskin_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    float *blade_template[BLADE_SHAPES], *weapon_template[CSB_WEAPON_SHAPES];
    int weapon_vertex_count[CSB_WEAPON_SHAPES], weapon_texture_valid[CSB_WEAPON_MODELS];
    uint64_t weapon_texture_id[CSB_WEAPON_MODELS];
    uint8_t weapon_color[CSB_WEAPON_MODELS][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t weapon_detail[CSB_WEAPON_MODELS][CSB_V22_CHEST_TEXTURE_BYTES];
    int blade_vertex_count[BLADE_SHAPES];
    int blade_texture_valid[3];
    uint64_t blade_texture_id[3];
    uint8_t blade_color[3][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t blade_detail[3][CSB_V22_CHEST_TEXTURE_BYTES];
    int key_vertex_count[2], key_texture_valid[2];
    uint64_t key_texture_id[2];
    uint8_t key_color[2][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t key_detail[2][CSB_V22_CHEST_TEXTURE_BYTES];
    int coin_vertex_count[3], coin_texture_valid[2];
    uint64_t coin_texture_id[2];
    uint8_t coin_color[2][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t coin_detail[2][CSB_V22_CHEST_TEXTURE_BYTES];
    int scroll_vertex_count, scroll_texture_valid;
    uint64_t scroll_texture_id;
    uint8_t scroll_color[CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t scroll_detail[CSB_V22_CHEST_TEXTURE_BYTES];
    int potion_vertex_count, round_potion_vertex_count[2], potion_texture_valid[4];
    uint64_t potion_texture_id[4];
    uint8_t potion_color[4][CSB_V22_CHEST_TEXTURE_BYTES];
    uint8_t potion_detail[4][CSB_V22_CHEST_TEXTURE_BYTES];
    CSB_V22_LocomotionTracker locomotion;
    CSB_V22_CreatureWalk walk;
    float *motion_world[CSB_V22_GL_MAX_ACTORS];
    size_t motion_capacity[CSB_V22_GL_MAX_ACTORS];
    float *tripo_world[CSB_V22_GL_MAX_ACTORS];
    CSB_V22_Sculpt sculpts[27];
    CSB_V22_GLVolume volumes[CSB_V22_GL_MAX_VOLUMES];
    int actors_full;
    int volume_count;
    uint64_t sculpt_texture_id[27];
    CSB_V22_Scan scans[86][CSB_V22_SCAN_TONES]; /* F0115 graphics 498 to 583. */
    float *scan_world[CSB_V22_GL_MAX_ACTORS];
    /* Alcove objects of the current frame that a scanned model replaces. */
    struct {
        const CSB_V22_SceneThing *thing;
        int graphic, mirror, layer;
        float x, y, z, scale; /* Bottom centre on the wall plane. */
    } alcove_scans[CSB_V22_GL_MAX_ACTORS];
    int alcove_scan_count;
    /* Wall fittings of this frame that have a model. Each keeps its decal
     * until the model is in the scene. */
    struct {
        unsigned kind;
        int decal, map_x, map_y;
        float wall[3], normal[3]; /* The middle of the graphic on the wall. */
        float size;               /* Height of the graphic. */
        float along;              /* From the middle of the wall to the right. */
    } wall_fittings[CSB_V22_GL_MAX_ACTORS];
    int wall_fitting_count;
    float fitting_shadows[CSB_V22_GL_MAX_STONE_FITTINGS][8];
    int fitting_shadow_count;
    CSB_V22_Scan fitting_scans[DM1_FITTING_TORCH + 1];
    /* Where the picture of each kind lies on a wall, from its middle and the
     * floor, and its height. Zero until measured in this graphics file. */
    float fitting_place[DM1_FITTING_TORCH + 1][3];
    /* Rebirths in the front alcoves of this view. */
    struct { uint16_t handle; int step; float x, plane; } rebirths[4];
    int rebirth_count;
    float stone_rooms[CSB_V22_GL_MAX_STONE_ROOMS][4];
    int stone_room_count;
    float door_windows[CSB_V22_GL_MAX_DOOR_WINDOWS][8];
    int door_window_count;
    /* Thieves' Eye: a copy of the game where the square ahead is open, and
     * the masks of the hole in a wall (0) and in a door (1). */
    CSB_V1_BootProfile *eye_profile;
    CSB_V1_DungeonData eye_dungeon;
    size_t eye_raw_size;
    const uint8_t *eye_graphics;
    uint8_t *eye_mask[2];
    uint64_t eye_mask_id[2];
    int eye_width[2], eye_height[2];
    int eye_open; /* The wall ahead gets the hole in this drawing. */
    int carved_stone;
    int torch_fire[CSB_V22_GL_MAX_ACTORS]; /* 1 + the volume of a burning torch. */
    float *sculpt_world[CSB_V22_GL_MAX_ACTORS];
    int tripo_world_pose[CSB_V22_GL_MAX_ACTORS];
    float tripo_world_x[CSB_V22_GL_MAX_ACTORS], tripo_world_z[CSB_V22_GL_MAX_ACTORS];
    uint8_t tripo_rgba[CSB_V22_SKELETON_SURFACE_BYTES];
    uint8_t skeleton_detail[CSB_V22_SKELETON_SURFACE_BYTES];
    int tripo_texture_valid;
    uint64_t skeleton_texture_id;
    uint8_t tripo_golem_rgba[CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES];
    int tripo_golem_texture_valid;
    CSB_V22_ViewportCreatureAspect **creature_aspects;
    uint8_t actor_palette_rgb6[16][3];
    const uint8_t *actor_graphics;
    size_t actor_graphics_size;
    int actor_cache_valid;
    int zytaz_back_clear;
    int healthy;
    int hdr_active;
    float hdr_environment[CSB_V22_ENV_FLOATS];
    int fluxcages_suppressed;
    int width, height;
    uint8_t *d0c_pattern;
    uint8_t *d0c_overlay;
} CSB_V22_GLViewportState;

static int viewport_environment(const CSB_V22_GLViewportState *state,
                                const CSB_V22_LiveMaterialF31 *material,
                                float output[CSB_V22_ENV_FLOATS])
{
    if (state->hdr_active) {
        memcpy(output, state->hdr_environment, sizeof(state->hdr_environment));
        return 1;
    }
    return csb_v22_source_environment_build(
        material->albedo_rgba, sizeof(material->albedo_rgba), material->rects,
        output, CSB_V22_ENV_FLOATS);
}

/* What moved in the last frame. The walk belongs to the viewport that drew it. */
static int s_doors_moving;
static const CSB_V22_CreatureWalk *s_walk;

void csb_v22_gl_viewport_close(CSB_V22_GLViewport *viewport)
{
    CSB_V22_GLViewportState *state;
    int slot;
    if (!viewport || !(state = (CSB_V22_GLViewportState *)viewport->state))
        return;
    if (s_walk == &state->walk) {
        s_walk = NULL;
        s_doors_moving = 0;
    }
    csb_v22_gl_renderer_destroy(&state->renderer);
    free(state->d0c_pattern);
    free(state->d0c_overlay);
    for (slot = 0; slot < CSB_V22_VIEWPORT_MATERIAL_CACHE_SLOTS; ++slot)
        csb_v22_live_material_free_f31(
            state->material_cache[slot].material);
    free(state->actor_packets);
    free(state->wide_scene);
    for (slot = 0; slot < CSB_V22_GL_MAX_FLOOR_DECALS; ++slot)
        free(state->floor_rgba[slot]);
    for (slot = 0; slot < CSB_V22_GL_MAX_WALL_DECALS; ++slot)
        free(state->wall_rgba[slot]);
    for (slot = 0; slot < TRIPO_TEMPLATE_COUNT; ++slot) free(state->tripo_templates[slot]);
    for (slot = 0; slot < CSB_V22_SHARED_CREATURE_COUNT * 8; ++slot)
        free(state->shared_templates[slot]);
    for (slot = 0; slot < CSB_V22_SHARED_CREATURE_COUNT; ++slot)
        free(state->shared_rgba[slot]);
    free(state->rockpile_attack_rgba);
    free(state->viper_front_material);
    free(state->rockpile_detail);
    free(state->scorpion_detail);
    free(state->slime_devil_detail);
    free(state->flying_eye_detail);
    free(state->hellhound_detail);
    free(state->screamer_detail);
    free(state->vexirk_detail);
    free(state->ant_man_detail);
    free(state->water_elemental_detail);
    free(state->viper_demon_detail);
    free(state->red_dragon_material[0]);
    free(state->red_dragon_material[1]);
    free(state->oitu_detail);
    for (slot = 0; slot < 4; ++slot) free(state->chest_templates[slot]);
    for (slot = 0; slot < 3; ++slot) free(state->gem_templates[slot]);
    for (slot = 0; slot < FOOD_SHAPE_COUNT; ++slot) free(state->food_templates[slot]);
    free(state->potion_template);
    free(state->round_potion_template[0]);
    free(state->round_potion_template[1]);
    free(state->scroll_template);
    for (int i = 0; i < 3; ++i) free(state->coin_template[i]);
    free(state->key_template[0]);
    free(state->key_template[1]);
    free(state->wooden_shield_template);
    free(state->round_shield_template);
    free(state->white_boots_template);
    free(state->upright_boots_template);
    free(state->leather_sandals_template);
    free(state->torch_template[0]);
    free(state->torch_template[1]);
    free(state->firestaff_template);
    free(state->compass_template);
    free(state->boulder_template);
    free(state->golden_halter_template);
    free(state->jeweled_crown_template);
    free(state->closed_helmet_template);
    free(state->iron_helmet_template);
    free(state->boots_template);
    free(state->blue_robe_template);
    free(state->woven_robe_template);
    free(state->leather_jerkin_template);
    free(state->plate_greaves_template);
    free(state->plate_gauntlets_template);
    free(state->plate_cuirass_template);
    free(state->mail_aketon_template);
    for (slot = 0; slot < BLADE_SHAPES; ++slot) free(state->blade_template[slot]);
    for (slot = 0; slot < CSB_WEAPON_SHAPES; ++slot)
        free(state->weapon_template[slot]);
    free(state->waterskin_template[0]);
    free(state->waterskin_template[1]);
    free(state->amulet_template);
    for (slot = 0; slot < CSB_V22_GL_MAX_ACTORS; ++slot) {
        free(state->tripo_world[slot]);
        free(state->motion_world[slot]);
        free(state->sculpt_world[slot]);
        free(state->scan_world[slot]);
    }
    for (slot = 0; slot < 27; ++slot) csb_v22_sculpt_free(&state->sculpts[slot]);
    for (slot = 0; slot <= DM1_FITTING_TORCH; ++slot)
        csb_v22_scan_free(&state->fitting_scans[slot]);
    for (slot = 0; slot < 86; ++slot) 
        for (int tone = 0; tone < CSB_V22_SCAN_TONES; ++tone)
            csb_v22_scan_free(&state->scans[slot][tone]);
    if (state->creature_aspects)
        for (slot = 0; slot < CSB_V22_VIEWPORT_CREATURE_ASPECTS; ++slot)
            free(state->creature_aspects[slot]);
    free(state->creature_aspects);
    free(state->eye_profile);
    free(state->eye_dungeon.raw_data);
    free(state->eye_mask[0]);
    free(state->eye_mask[1]);
    free(state);
    viewport->state = NULL;
}

int csb_v22_gl_viewport_set_hdr_output(CSB_V22_GLViewport *viewport, float headroom)
{
    CSB_V22_GLViewportState *state = viewport ? viewport->state : NULL;
    return state && state->healthy &&
        csb_v22_gl_renderer_set_hdr_output(&state->renderer, headroom);
}

int csb_v22_gl_viewport_read_hdr(CSB_V22_GLViewport *viewport, float *rgba, size_t count)
{
    CSB_V22_GLViewportState *state = viewport ? viewport->state : NULL;
    return state && state->healthy &&
        csb_v22_gl_renderer_read_hdr(&state->renderer, rgba, count);
}

int csb_v22_gl_viewport_read_hdr_half(CSB_V22_GLViewport *viewport, uint16_t *rgba, size_t count)
{
    CSB_V22_GLViewportState *state = viewport ? viewport->state : NULL;
    return state && state->healthy &&
        csb_v22_gl_renderer_read_hdr_half(&state->renderer, rgba, count);
}

int csb_v22_gl_viewport_set_floor_normal_filter(
    CSB_V22_GLViewport *viewport, int enabled)
{
    CSB_V22_GLViewportState *state = viewport
        ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    return state && state->healthy &&
        csb_v22_gl_renderer_set_floor_normal_filter(&state->renderer, enabled);
}

int csb_v22_gl_viewport_set_temporal_aa(
    CSB_V22_GLViewport *viewport, int enabled)
{
    CSB_V22_GLViewportState *state = viewport
        ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    return state && state->healthy &&
        csb_v22_gl_renderer_set_temporal_aa(&state->renderer, enabled);
}

int csb_v22_gl_viewport_reset_temporal_aa(CSB_V22_GLViewport *viewport)
{
    CSB_V22_GLViewportState *state = viewport
        ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    return state && state->healthy &&
        csb_v22_gl_renderer_reset_temporal_aa(&state->renderer);
}

int csb_v22_gl_viewport_set_motion_blur(
    CSB_V22_GLViewport *viewport, float strength)
{
    CSB_V22_GLViewportState *state = viewport
        ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    return state && state->healthy &&
        csb_v22_gl_renderer_set_motion_blur(&state->renderer, strength);
}

int csb_v22_gl_viewport_set_contact_occlusion(
    CSB_V22_GLViewport *viewport, float strength)
{
    CSB_V22_GLViewportState *state = viewport
        ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    return state && state->healthy &&
        csb_v22_gl_renderer_set_contact_occlusion(&state->renderer,
                                                   strength);
}

int csb_v22_gl_viewport_set_fluxcages_suppressed(
    CSB_V22_GLViewport *viewport, int suppressed)
{
    CSB_V22_GLViewportState *state = viewport
        ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    if (!state || !state->healthy) return 0;
    suppressed = !!suppressed;
    if (state->fluxcages_suppressed != suppressed) {
        if (!csb_v22_gl_renderer_reset_temporal_aa(&state->renderer)) return 0;
        state->fluxcages_suppressed = suppressed;
    }
    return 1;
}

static int reject_frame(CSB_V22_GLViewportState *state)
{
    if (state && state->renderer.state)
        csb_v22_gl_renderer_reset_temporal_aa(&state->renderer);
    return 0;
}

static CSB_V22_ViewportCreatureAspect *aspect_for_slot(
    CSB_V22_GLViewportState *state, int slot)
{
    CSB_V22_ViewportCreatureAspect *cached;
    if (!state || !state->creature_aspects || slot < 0 ||
        slot >= CSB_V22_VIEWPORT_CREATURE_ASPECTS)
        return NULL;
    cached = state->creature_aspects[slot];
    if (!cached) {
        /* Most source aspects never appear in one session. Keep only
         * silhouettes that a frame actually requests. */
        cached = (CSB_V22_ViewportCreatureAspect *)calloc(
            1, sizeof(*cached));
        if (cached) state->creature_aspects[slot] = cached;
    }
    return cached;
}

static void transform_object_vertices(float *world,
    int vertices, int flying, float x, float z)
{
    for (int i = 0; i < vertices; ++i) {
        float *v = world + i*8;
        if (flying) {
            float y = v[1], pz = v[2], ny = v[6], nz = v[7];
            v[1] = 0.5f + 0.8191520f*y - 0.5735764f*pz;
            v[2] = z + 0.5735764f*y + 0.8191520f*pz;
            v[6] = 0.8191520f*ny - 0.5735764f*nz;
            v[7] = 0.5735764f*ny + 0.8191520f*nz;
        } else v[2] += z;
        v[0] += x;
    }
}

static void place_small_object(CSB_V22_ActorPacket *packet, const float *shape,
    int vertices, int flying, float x, float z)
{
    packet->vertex_count = vertices;
    packet->extended_vertices = NULL;
    memcpy(packet->vertices, shape, (size_t)vertices * 8u * sizeof(float));
    transform_object_vertices(packet->vertices, vertices, flying, x, z);
}

static int prepare_wooden_shield(CSB_V22_GLViewportState *state, int round, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    float **shape = round ? &state->round_shield_template : &state->wooden_shield_template;
    int *count = round ? &state->round_shield_vertex_count : &state->wooden_shield_vertex_count;
    if (!*shape) {
        *shape = malloc(capacity * sizeof(float));
        if (!*shape || !(round ? csb_v22_round_shield_build : csb_v22_wooden_shield_build)(
                *shape, capacity, count)) {
            free(*shape);
            *shape = NULL;
            return 0;
        }
    }
    if (!state->wooden_shield_texture_valid) {
        if (!csb_v22_wooden_shield_textures(palette, state->wooden_shield_color,
                state->wooden_shield_detail, sizeof(state->wooden_shield_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->wooden_shield_texture_id = state->next_texture_id;
        state->wooden_shield_texture_valid = 1;
    }
    place_small_object(packet, *shape, *count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x57534844) +
        (unsigned)!!flying + 2u*(unsigned)!!round;
    draw->packet = packet;
    draw->rgba = state->wooden_shield_color;
    draw->detail_rgba = state->wooden_shield_detail;
    draw->rgba_size = sizeof(state->wooden_shield_color);
    draw->detail_size = sizeof(state->wooden_shield_detail);
    draw->texture_id = state->wooden_shield_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 6u;
    return 1;
}

static int prepare_closed_helmet(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->closed_helmet_template) {
        state->closed_helmet_template = malloc(capacity * sizeof(float));
        if (!state->closed_helmet_template ||
            !csb_v22_closed_helmet_build(state->closed_helmet_template, capacity,
                &state->closed_helmet_vertex_count)) {
            free(state->closed_helmet_template);
            state->closed_helmet_template = NULL;
            return 0;
        }
    }
    if (!state->closed_helmet_texture_valid) {
        if (!csb_v22_closed_helmet_textures(palette, state->closed_helmet_color,
                state->closed_helmet_detail, sizeof(state->closed_helmet_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->closed_helmet_texture_id = state->next_texture_id;
        state->closed_helmet_texture_valid = 1;
    }
    place_small_object(packet, state->closed_helmet_template,
        state->closed_helmet_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x43484c4d) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->closed_helmet_color;
    draw->detail_rgba = state->closed_helmet_detail;
    draw->rgba_size = sizeof(state->closed_helmet_color);
    draw->detail_size = sizeof(state->closed_helmet_detail);
    draw->texture_id = state->closed_helmet_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 3u;
    return 1;
}

static int prepare_upright_boots(CSB_V22_GLViewportState *state, int white,
    int flying, float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (white < 0 || white > 1) return 0;
    if (!state->upright_boots_template) {
        state->upright_boots_template = malloc(capacity * sizeof(float));
        if (!state->upright_boots_template ||
            !csb_v22_upright_boots_build(state->upright_boots_template, capacity,
                &state->upright_boots_vertex_count)) {
            free(state->upright_boots_template);
            state->upright_boots_template = NULL;
            return 0;
        }
    }
    if (white && !state->white_boots_template) {
        const float sy = 28.0f/25.0f;
        int n = state->upright_boots_vertex_count;
        float *shape = malloc((size_t)n * 8u * sizeof(float));
        if (!shape) return 0;
        memcpy(shape, state->upright_boots_template, (size_t)n * 8u * sizeof(float));
        for (int i = 0; i < n; ++i) {
            float *p = shape + i*8;
            float nx = p[5], ny = p[6]/sy, nz = p[7];
            float length = sqrtf(nx*nx + ny*ny + nz*nz);
            p[1] *= sy;
            p[5] = nx/length; p[6] = ny/length; p[7] = nz/length;
        }
        state->white_boots_template = shape;
    }
    if (!state->upright_boots_texture_valid[white]) {
        if (!csb_v22_upright_boots_textures(white, palette,
                state->upright_boots_color[white], state->upright_boots_detail[white],
                sizeof(state->upright_boots_color[white])) ||
            ++state->next_texture_id == 0) return 0;
        state->upright_boots_texture_id[white] = state->next_texture_id;
        state->upright_boots_texture_valid[white] = 1;
    }
    place_small_object(packet, white ? state->white_boots_template :
        state->upright_boots_template, state->upright_boots_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x55504254) + (unsigned)(2*white + !!flying);
    draw->packet = packet;
    draw->rgba = state->upright_boots_color[white];
    draw->detail_rgba = state->upright_boots_detail[white];
    draw->rgba_size = sizeof(state->upright_boots_color[white]);
    draw->detail_size = sizeof(state->upright_boots_detail[white]);
    draw->texture_id = state->upright_boots_texture_id[white];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 4u;
    return 1;
}

static int prepare_leather_sandals(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->leather_sandals_template) {
        state->leather_sandals_template = malloc(capacity * sizeof(float));
        if (!state->leather_sandals_template ||
            !csb_v22_leather_sandals_build(state->leather_sandals_template, capacity,
                &state->leather_sandals_vertex_count)) {
            free(state->leather_sandals_template);
            state->leather_sandals_template = NULL;
            return 0;
        }
    }
    if (!state->leather_sandals_texture_valid) {
        if (!csb_v22_leather_sandals_textures(palette, state->leather_sandals_color,
                state->leather_sandals_detail, sizeof(state->leather_sandals_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->leather_sandals_texture_id = state->next_texture_id;
        state->leather_sandals_texture_valid = 1;
    }
    place_small_object(packet, state->leather_sandals_template,
        state->leather_sandals_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x53414e44) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->leather_sandals_color;
    draw->detail_rgba = state->leather_sandals_detail;
    draw->rgba_size = sizeof(state->leather_sandals_color);
    draw->detail_size = sizeof(state->leather_sandals_detail);
    draw->texture_id = state->leather_sandals_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 4u;
    return 1;
}

/* F31 WEAPON.Lit is bit 15 of the little-endian word at record +2.
 * ReDMCSB DEFS.H:1382-1389 reserves it for torches. */
static int torch_source_lit(const CSB_V1_RuntimeProfile *runtime, uint16_t handle)
{
    int type = -1, size = 0;
    const uint8_t *record;
    if (!runtime || !runtime->dungeon_handle) return 0;
    record = csb_v1_dungeon_get_thing_record(
        runtime->dungeon_handle, handle, &type, NULL, &size);
    return record && type == 5 && size >= 4 && (record[3] & 0x80u);
}

static int prepare_torch(CSB_V22_GLViewportState *state, int lit, int flying,
    uint32_t tick, uint16_t handle,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    lit = !!lit;
    if (!state->torch_template[lit]) {
        state->torch_template[lit] = malloc(capacity * sizeof(float));
        if (!state->torch_template[lit] ||
            !(lit ? csb_v22_torch_lit_build(state->torch_template[lit], capacity,
                                            &state->torch_vertex_count[lit])
                  : csb_v22_torch_build(state->torch_template[lit], capacity,
                                        &state->torch_vertex_count[lit]))) {
            free(state->torch_template[lit]);
            state->torch_template[lit] = NULL;
            return 0;
        }
        if (lit) csb_v22_torch_flame_center(state->torch_flame_center);
    }
    if (!state->torch_texture_valid) {
        if (!csb_v22_torch_textures(palette, state->torch_color,
                state->torch_detail, sizeof(state->torch_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->torch_texture_id = state->next_texture_id;
        state->torch_texture_valid = 1;
    }
    packet->vertex_count = state->torch_vertex_count[lit];
    packet->extended_vertices = NULL;
    memcpy(packet->vertices, state->torch_template[lit],
           (size_t)packet->vertex_count * 8u * sizeof(float));
    if (lit && !csb_v22_torch_animate(packet->vertices, packet->vertex_count,
                                      tick, handle)) return 0;
    transform_object_vertices(packet->vertices, packet->vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x544f5243) + (unsigned)lit * 2u + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->torch_color;
    draw->detail_rgba = state->torch_detail;
    draw->rgba_size = sizeof(state->torch_color);
    draw->detail_size = sizeof(state->torch_detail);
    draw->texture_id = state->torch_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 0;
    draw->emissive_bands = lit ? 4u : 0u;
    draw->emissive_strength = lit ? 2.5f * csb_v22_torch_flicker(tick, handle) : 0.0f;
    if (lit) {
        const float *flame = state->torch_flame_center;
        draw->torch_light_position[0] = x + flame[0];
        draw->torch_light_position[1] = flying ?
            0.5f + 0.8191520f*flame[1] - 0.5735764f*flame[2] : flame[1];
        draw->torch_light_position[2] = z + (flying ?
            0.5735764f*flame[1] + 0.8191520f*flame[2] : flame[2]);
        /* Modern illumination is an artistic interpretation of the source
         * lit flag. It never changes the game's light or palette state. */
        draw->torch_light_intensity = 0.65f * csb_v22_torch_flicker(tick, handle);
    }
    return 1;
}

static int prepare_firestaff(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->firestaff_template) {
        state->firestaff_template = malloc(capacity * sizeof(float));
        if (!state->firestaff_template ||
            !csb_v22_firestaff_build(state->firestaff_template, capacity,
                &state->firestaff_vertex_count)) {
            free(state->firestaff_template);
            state->firestaff_template = NULL;
            return 0;
        }
    }
    if (!state->firestaff_texture_valid) {
        if (!csb_v22_firestaff_textures(palette, state->firestaff_color,
                state->firestaff_detail, sizeof(state->firestaff_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->firestaff_texture_id = state->next_texture_id;
        state->firestaff_texture_valid = 1;
    }
    place_small_object(packet, state->firestaff_template,
        state->firestaff_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x46495245) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->firestaff_color;
    draw->detail_rgba = state->firestaff_detail;
    draw->rgba_size = sizeof(state->firestaff_color);
    draw->detail_size = sizeof(state->firestaff_detail);
    draw->texture_id = state->firestaff_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 2u;
    draw->emissive_bands = 4u;
    draw->emissive_strength = 2.5f;
    return 1;
}

static int prepare_compass(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->compass_template) {
        state->compass_template = malloc(capacity * sizeof(float));
        if (!state->compass_template ||
            !csb_v22_compass_build(state->compass_template, capacity,
                &state->compass_vertex_count)) {
            free(state->compass_template);
            state->compass_template = NULL;
            return 0;
        }
    }
    if (!state->compass_texture_valid) {
        if (!csb_v22_compass_textures(palette, state->compass_color,
                state->compass_detail, sizeof(state->compass_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->compass_texture_id = state->next_texture_id;
        state->compass_texture_valid = 1;
    }
    place_small_object(packet, state->compass_template,
        state->compass_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x434f4d50) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->compass_color;
    draw->detail_rgba = state->compass_detail;
    draw->rgba_size = sizeof(state->compass_color);
    draw->detail_size = sizeof(state->compass_detail);
    draw->texture_id = state->compass_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 5u;
    return 1;
}

static int prepare_boulder(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->boulder_template) {
        state->boulder_template = malloc(capacity * sizeof(float));
        if (!state->boulder_template ||
            !csb_v22_boulder_build(state->boulder_template, capacity,
                &state->boulder_vertex_count)) {
            free(state->boulder_template);
            state->boulder_template = NULL;
            return 0;
        }
    }
    if (!state->boulder_texture_valid) {
        if (!csb_v22_boulder_textures(palette, state->boulder_color,
                state->boulder_detail, sizeof(state->boulder_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->boulder_texture_id = state->next_texture_id;
        state->boulder_texture_valid = 1;
    }
    place_small_object(packet, state->boulder_template,
        state->boulder_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x424f554c) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->boulder_color;
    draw->detail_rgba = state->boulder_detail;
    draw->rgba_size = sizeof(state->boulder_color);
    draw->detail_size = sizeof(state->boulder_detail);
    draw->texture_id = state->boulder_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 0u;
    return 1;
}

static int prepare_golden_halter(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->golden_halter_template) {
        state->golden_halter_template = malloc(capacity * sizeof(float));
        if (!state->golden_halter_template ||
            !csb_v22_golden_halter_build(state->golden_halter_template, capacity,
                &state->golden_halter_vertex_count)) {
            free(state->golden_halter_template);
            state->golden_halter_template = NULL;
            return 0;
        }
    }
    if (!state->golden_halter_texture_valid) {
        if (!csb_v22_golden_halter_textures(palette, state->golden_halter_color,
                state->golden_halter_detail, sizeof(state->golden_halter_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->golden_halter_texture_id = state->next_texture_id;
        state->golden_halter_texture_valid = 1;
    }
    place_small_object(packet, state->golden_halter_template,
        state->golden_halter_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x48414c54) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->golden_halter_color;
    draw->detail_rgba = state->golden_halter_detail;
    draw->rgba_size = sizeof(state->golden_halter_color);
    draw->detail_size = sizeof(state->golden_halter_detail);
    draw->texture_id = state->golden_halter_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 3u;
    return 1;
}

static int prepare_jeweled_crown(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->jeweled_crown_template) {
        state->jeweled_crown_template = malloc(capacity * sizeof(float));
        if (!state->jeweled_crown_template ||
            !csb_v22_jeweled_crown_build(state->jeweled_crown_template, capacity,
                &state->jeweled_crown_vertex_count)) {
            free(state->jeweled_crown_template);
            state->jeweled_crown_template = NULL;
            return 0;
        }
    }
    if (!state->jeweled_crown_texture_valid) {
        if (!csb_v22_jeweled_crown_textures(palette, state->jeweled_crown_color,
                state->jeweled_crown_detail, sizeof(state->jeweled_crown_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->jeweled_crown_texture_id = state->next_texture_id;
        state->jeweled_crown_texture_valid = 1;
    }
    place_small_object(packet, state->jeweled_crown_template,
        state->jeweled_crown_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x43524f57) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->jeweled_crown_color;
    draw->detail_rgba = state->jeweled_crown_detail;
    draw->rgba_size = sizeof(state->jeweled_crown_color);
    draw->detail_size = sizeof(state->jeweled_crown_detail);
    draw->texture_id = state->jeweled_crown_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 3u;
    return 1;
}

static int prepare_iron_helmet(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->iron_helmet_template) {
        state->iron_helmet_template = malloc(capacity * sizeof(float));
        if (!state->iron_helmet_template ||
            !csb_v22_iron_helmet_build(state->iron_helmet_template, capacity,
                &state->iron_helmet_vertex_count)) {
            free(state->iron_helmet_template);
            state->iron_helmet_template = NULL;
            return 0;
        }
    }
    if (!state->iron_helmet_texture_valid) {
        if (!csb_v22_iron_helmet_textures(palette, state->iron_helmet_color,
                state->iron_helmet_detail, sizeof(state->iron_helmet_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->iron_helmet_texture_id = state->next_texture_id;
        state->iron_helmet_texture_valid = 1;
    }
    place_small_object(packet, state->iron_helmet_template,
        state->iron_helmet_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x49484c4d) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->iron_helmet_color;
    draw->detail_rgba = state->iron_helmet_detail;
    draw->rgba_size = sizeof(state->iron_helmet_color);
    draw->detail_size = sizeof(state->iron_helmet_detail);
    draw->texture_id = state->iron_helmet_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 3u;
    return 1;
}

static int prepare_woven_robe(CSB_V22_GLViewportState *state, int blue, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (blue < 0 || blue > 1) return 0;
    if (!state->woven_robe_template) {
        state->woven_robe_template = malloc(capacity * sizeof(float));
        if (!state->woven_robe_template ||
            !csb_v22_woven_robe_build(state->woven_robe_template, capacity,
                &state->woven_robe_vertex_count)) {
            free(state->woven_robe_template);
            state->woven_robe_template = NULL;
            return 0;
        }
    }
    if (blue && !state->blue_robe_template) {
        const float sx = 61.0f/64.0f, sz = 18.0f/16.0f;
        int n = state->woven_robe_vertex_count;
        float *shape = malloc((size_t)n * 8u * sizeof(float));
        if (!shape) return 0;
        memcpy(shape, state->woven_robe_template, (size_t)n * 8u * sizeof(float));
        for (int i = 0; i < n; ++i) {
            float *p = shape + i*8;
            float nx = p[5]/sx, ny = p[6], nz = p[7]/sz;
            float length = sqrtf(nx*nx + ny*ny + nz*nz);
            p[0] *= sx; p[2] *= sz;
            p[5] = nx/length; p[6] = ny/length; p[7] = nz/length;
        }
        state->blue_robe_template = shape;
    }
    if (!state->woven_robe_texture_valid[blue]) {
        if (!(blue ? csb_v22_blue_robe_textures : csb_v22_woven_robe_textures)(
                palette, state->woven_robe_color[blue], state->woven_robe_detail[blue],
                sizeof(state->woven_robe_color[blue])) ||
            ++state->next_texture_id == 0) return 0;
        state->woven_robe_texture_id[blue] = state->next_texture_id;
        state->woven_robe_texture_valid[blue] = 1;
    }
    place_small_object(packet, blue ? state->blue_robe_template : state->woven_robe_template,
        state->woven_robe_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x524f4245) + (unsigned)(2*blue + !!flying);
    draw->packet = packet;
    draw->rgba = state->woven_robe_color[blue];
    draw->detail_rgba = state->woven_robe_detail[blue];
    draw->rgba_size = sizeof(state->woven_robe_color[blue]);
    draw->detail_size = sizeof(state->woven_robe_detail[blue]);
    draw->texture_id = state->woven_robe_texture_id[blue];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 0u;
    return 1;
}

static int prepare_leather_jerkin(CSB_V22_GLViewportState *state, int green, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (green < 0 || green > 1) return 0;
    if (!state->leather_jerkin_template) {
        state->leather_jerkin_template = malloc(capacity * sizeof(float));
        if (!state->leather_jerkin_template ||
            !csb_v22_leather_jerkin_build(state->leather_jerkin_template, capacity,
                &state->leather_jerkin_vertex_count)) {
            free(state->leather_jerkin_template);
            state->leather_jerkin_template = NULL;
            return 0;
        }
    }
    if (!state->leather_jerkin_texture_valid[green]) {
        if (!(green ? csb_v22_elven_doublet_textures : csb_v22_leather_jerkin_textures)(
                palette, state->leather_jerkin_color[green],
                state->leather_jerkin_detail[green], sizeof(state->leather_jerkin_color[green])) ||
            ++state->next_texture_id == 0) return 0;
        state->leather_jerkin_texture_id[green] = state->next_texture_id;
        state->leather_jerkin_texture_valid[green] = 1;
    }
    place_small_object(packet, state->leather_jerkin_template,
        state->leather_jerkin_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x4a45524b) + (unsigned)(2*green + !!flying);
    draw->packet = packet;
    draw->rgba = state->leather_jerkin_color[green];
    draw->detail_rgba = state->leather_jerkin_detail[green];
    draw->rgba_size = sizeof(state->leather_jerkin_color[green]);
    draw->detail_size = sizeof(state->leather_jerkin_detail[green]);
    draw->texture_id = state->leather_jerkin_texture_id[green];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 2u;
    return 1;
}

static int prepare_plate_greaves(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->plate_greaves_template) {
        state->plate_greaves_template = malloc(capacity * sizeof(float));
        if (!state->plate_greaves_template ||
            !csb_v22_plate_greaves_build(state->plate_greaves_template, capacity,
                &state->plate_greaves_vertex_count)) {
            free(state->plate_greaves_template);
            state->plate_greaves_template = NULL;
            return 0;
        }
    }
    if (!state->plate_greaves_texture_valid) {
        if (!csb_v22_plate_greaves_textures(palette, state->plate_greaves_color,
                state->plate_greaves_detail, sizeof(state->plate_greaves_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->plate_greaves_texture_id = state->next_texture_id;
        state->plate_greaves_texture_valid = 1;
    }
    place_small_object(packet, state->plate_greaves_template,
        state->plate_greaves_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x47524541) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->plate_greaves_color;
    draw->detail_rgba = state->plate_greaves_detail;
    draw->rgba_size = sizeof(state->plate_greaves_color);
    draw->detail_size = sizeof(state->plate_greaves_detail);
    draw->texture_id = state->plate_greaves_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 3u;
    return 1;
}

static int prepare_plate_gauntlets(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->plate_gauntlets_template) {
        state->plate_gauntlets_template = malloc(capacity * sizeof(float));
        if (!state->plate_gauntlets_template ||
            !csb_v22_plate_gauntlets_build(state->plate_gauntlets_template, capacity,
                &state->plate_gauntlets_vertex_count)) {
            free(state->plate_gauntlets_template);
            state->plate_gauntlets_template = NULL;
            return 0;
        }
    }
    if (!state->plate_gauntlets_texture_valid) {
        if (!csb_v22_plate_gauntlets_textures(palette, state->plate_gauntlets_color,
                state->plate_gauntlets_detail, sizeof(state->plate_gauntlets_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->plate_gauntlets_texture_id = state->next_texture_id;
        state->plate_gauntlets_texture_valid = 1;
    }
    place_small_object(packet, state->plate_gauntlets_template,
        state->plate_gauntlets_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x4741554e) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->plate_gauntlets_color;
    draw->detail_rgba = state->plate_gauntlets_detail;
    draw->rgba_size = sizeof(state->plate_gauntlets_color);
    draw->detail_size = sizeof(state->plate_gauntlets_detail);
    draw->texture_id = state->plate_gauntlets_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 3u;
    return 1;
}

static int prepare_plate_cuirass(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->plate_cuirass_template) {
        state->plate_cuirass_template = malloc(capacity * sizeof(float));
        if (!state->plate_cuirass_template ||
            !csb_v22_plate_cuirass_build(state->plate_cuirass_template, capacity,
                &state->plate_cuirass_vertex_count)) {
            free(state->plate_cuirass_template);
            state->plate_cuirass_template = NULL;
            return 0;
        }
    }
    if (!state->plate_cuirass_texture_valid) {
        if (!csb_v22_plate_cuirass_textures(palette, state->plate_cuirass_color,
                state->plate_cuirass_detail, sizeof(state->plate_cuirass_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->plate_cuirass_texture_id = state->next_texture_id;
        state->plate_cuirass_texture_valid = 1;
    }
    place_small_object(packet, state->plate_cuirass_template,
        state->plate_cuirass_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x504c4154) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->plate_cuirass_color;
    draw->detail_rgba = state->plate_cuirass_detail;
    draw->rgba_size = sizeof(state->plate_cuirass_color);
    draw->detail_size = sizeof(state->plate_cuirass_detail);
    draw->texture_id = state->plate_cuirass_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 3u;
    return 1;
}

static int prepare_mail_aketon(CSB_V22_GLViewportState *state, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->mail_aketon_template) {
        state->mail_aketon_template = malloc(capacity * sizeof(float));
        if (!state->mail_aketon_template ||
            !csb_v22_mail_aketon_build(state->mail_aketon_template, capacity,
                &state->mail_aketon_vertex_count)) {
            free(state->mail_aketon_template);
            state->mail_aketon_template = NULL;
            return 0;
        }
    }
    if (!state->mail_aketon_texture_valid) {
        if (!csb_v22_mail_aketon_textures(palette, state->mail_aketon_color,
                state->mail_aketon_detail, sizeof(state->mail_aketon_color)) ||
            ++state->next_texture_id == 0) return 0;
        state->mail_aketon_texture_id = state->next_texture_id;
        state->mail_aketon_texture_valid = 1;
    }
    place_small_object(packet, state->mail_aketon_template,
        state->mail_aketon_vertex_count, flying, x, z);
    packet->extended_shape_id = UINT32_C(0x4d41494c) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->mail_aketon_color;
    draw->detail_rgba = state->mail_aketon_detail;
    draw->rgba_size = sizeof(state->mail_aketon_color);
    draw->detail_size = sizeof(state->mail_aketon_detail);
    draw->texture_id = state->mail_aketon_texture_id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic = 0.8f;
    return 1;
}

static int prepare_boots(CSB_V22_GLViewportState *state, int brown, int flying,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (brown < 0 || brown > 1) return 0;
    if (!state->boots_template) {
        state->boots_template = malloc(capacity * sizeof(float));
        if (!state->boots_template || !csb_v22_boots_build(state->boots_template,
                capacity, &state->boots_vertex_count)) {
            free(state->boots_template);
            state->boots_template = NULL;
            return 0;
        }
    }
    if (!state->boots_texture_valid[brown]) {
        if (!csb_v22_boots_textures(palette, brown, state->boots_color[brown],
                state->boots_detail[brown], sizeof(state->boots_color[brown])) ||
            ++state->next_texture_id == 0) return 0;
        state->boots_texture_id[brown] = state->next_texture_id;
        state->boots_texture_valid[brown] = 1;
    }
    place_small_object(packet, state->boots_template, state->boots_vertex_count,
                       flying, x, z);
    packet->extended_shape_id = UINT32_C(0x424f4f54) + (unsigned)!!flying;
    draw->packet = packet;
    draw->rgba = state->boots_color[brown];
    draw->detail_rgba = state->boots_detail[brown];
    draw->rgba_size = sizeof(state->boots_color[brown]);
    draw->detail_size = sizeof(state->boots_detail[brown]);
    draw->texture_id = state->boots_texture_id[brown];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = 4u;
    return 1;
}

static int is_key_aspect(int subtype, int graphic)
{
    return subtype >= 9 && subtype <= 24 && graphic == (subtype <= 16 ? 517 : 561);
}

static int prepare_key_or_scroll(CSB_V22_GLViewportState *state, int scroll,
    int gold, int flying, float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (gold < 0 || gold > 1) return 0;
    float **shape = scroll ? &state->scroll_template : &state->key_template[gold];
    int *vertices = scroll ? &state->scroll_vertex_count : &state->key_vertex_count[gold];
    if (!*shape) {
        *shape = malloc(capacity * sizeof(float));
        if (!*shape || !(scroll ? csb_v22_shared_scroll_build(*shape, capacity, vertices)
                                : csb_v22_key_build(*shape, capacity, vertices) &&
                                  csb_v22_key_fit_f31(*shape, *vertices, gold))) {
            free(*shape);
            *shape = NULL;
            return 0;
        }
    }
    if (scroll) {
        if (!state->scroll_texture_valid) {
            if (!csb_v22_shared_scroll_textures(palette, state->scroll_color,
                    state->scroll_detail, sizeof(state->scroll_color)) ||
                ++state->next_texture_id == 0) return 0;
            state->scroll_texture_id = state->next_texture_id;
            state->scroll_texture_valid = 1;
        }
        draw->rgba = state->scroll_color;
        draw->detail_rgba = state->scroll_detail;
        draw->rgba_size = sizeof(state->scroll_color);
        draw->detail_size = sizeof(state->scroll_detail);
        draw->texture_id = state->scroll_texture_id;
    } else {
        if (!state->key_texture_valid[gold]) {
            if (!csb_v22_key_textures(gold, palette, state->key_color[gold],
                    state->key_detail[gold], sizeof(state->key_color[gold])) ||
                ++state->next_texture_id == 0) return 0;
            state->key_texture_id[gold] = state->next_texture_id;
            state->key_texture_valid[gold] = 1;
        }
        draw->rgba = state->key_color[gold];
        draw->detail_rgba = state->key_detail[gold];
        draw->rgba_size = sizeof(state->key_color[gold]);
        draw->detail_size = sizeof(state->key_detail[gold]);
        draw->texture_id = state->key_texture_id[gold];
        draw->metallic = 0.75f;
    }
    place_small_object(packet, *shape, *vertices, flying, x, z);
    packet->extended_shape_id = (scroll ? UINT32_C(0x5343524c) :
        UINT32_C(0x4b455900) + 2u*(unsigned)gold) + (unsigned)!!flying;
    draw->packet = packet;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    return 1;
}

static int prepare_gem_actor(CSB_V22_GLViewportState *state, int subtype,
    int flying, float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    int gem = subtype - 26;
    if (gem < 0 || gem >= 3) return 0;
    if (!state->gem_templates[gem]) {
        state->gem_templates[gem] = malloc(capacity * sizeof(float));
        if (!state->gem_templates[gem] ||
            !csb_v22_shared_gem_build(subtype, state->gem_templates[gem],
                capacity, &state->gem_vertex_count[gem])) {
            free(state->gem_templates[gem]);
            state->gem_templates[gem] = NULL;
            return 0;
        }
    }
    if (!state->gem_texture_valid[gem]) {
        if (!csb_v22_shared_gem_textures(subtype, palette, state->gem_color[gem],
                state->gem_detail[gem], sizeof(state->gem_color[gem])) ||
            ++state->next_texture_id == 0) return 0;
        state->gem_texture_id[gem] = state->next_texture_id;
        state->gem_texture_valid[gem] = 1;
    }
    place_small_object(packet, state->gem_templates[gem],
        state->gem_vertex_count[gem], flying, x, z);
    packet->extended_shape_id = UINT32_C(0x47454d00) + (unsigned)gem +
        (flying ? 3u : 0u);
    draw->packet = packet;
    draw->rgba = state->gem_color[gem];
    draw->rgba_size = sizeof(state->gem_color[gem]);
    draw->detail_rgba = state->gem_detail[gem];
    draw->detail_size = sizeof(state->gem_detail[gem]);
    draw->texture_id = state->gem_texture_id[gem];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic = 0.05f;
    return 1;
}

static int is_amulet(int subtype, int graphic)
{
    return graphic == 514 &&
        (subtype == 2 || subtype == 3 || subtype == 37 || subtype == 38);
}

static int prepare_amulet_or_skin(CSB_V22_GLViewportState *state, int skin,
    int flying, int distant, float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    int lod = skin && distant;
    float **shape = skin ? &state->waterskin_template[lod] : &state->amulet_template;
    int *vertices = skin ? &state->waterskin_vertex_count[lod] : &state->amulet_vertex_count;
    int *valid = skin ? &state->waterskin_texture_valid : &state->amulet_texture_valid;
    uint64_t *id = skin ? &state->waterskin_texture_id : &state->amulet_texture_id;
    uint8_t *color = skin ? state->waterskin_color : state->amulet_color;
    uint8_t *detail = skin ? state->waterskin_detail : state->amulet_detail;
    if (!*shape) {
        int (*build)(float *, size_t, int *) = !skin ? csb_v22_amulet_build :
            lod ? csb_v22_distant_waterskin_build : csb_v22_f31_waterskin_build;
        *shape = malloc(capacity * sizeof(float));
        if (!*shape || !build(*shape, capacity, vertices)) {
            free(*shape);
            *shape = NULL;
            return 0;
        }
    }
    if (!*valid) {
        if (!(skin ? csb_v22_waterskin_textures(palette, color, detail,
                         sizeof(state->waterskin_color))
                   : csb_v22_amulet_textures(palette, color, detail,
                         sizeof(state->amulet_color))) ||
            ++state->next_texture_id == 0) return 0;
        *id = state->next_texture_id;
        *valid = 1;
    }
    place_small_object(packet, *shape, *vertices, flying, x, z);
    packet->extended_shape_id = (skin ? UINT32_C(0x534b494e) :
        UINT32_C(0x414d554c)) + (unsigned)!!flying + 2u*lod;
    draw->packet = packet;
    draw->rgba = color;
    draw->detail_rgba = detail;
    draw->rgba_size = draw->detail_size = CSB_V22_CHEST_TEXTURE_BYTES;
    draw->texture_id = *id;
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = skin ? 4 : 2;
    return 1;
}

static int prepare_food_actor(CSB_V22_GLViewportState *state, int count,
    int subtype, int flying, int distant, float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    int food = subtype - 29;
    int shape = food + (distant ? FOOD_VARIANTS : 0);
    int world_pose = (flying ? -3000 : -2000) - shape;
    if (food < 0 || food >= FOOD_VARIANTS) return 0;
    if (!state->food_templates[shape]) {
        size_t limit = distant ? CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u : capacity;
        float *local = malloc(limit * sizeof(float));
        if (!local) return 0;
        int *n = &state->food_vertex_count[shape];
        if (!(distant ? csb_v22_distant_food_build(subtype, local, limit, n) :
                        csb_v22_shared_food_build(subtype, local, limit, n))) {
            free(local);
            return 0;
        }
        state->food_templates[shape] = local;
    }
    if (!state->food_texture_valid[food]) {
        if (!csb_v22_shared_food_textures(subtype, palette, state->food_color[food],
                state->food_detail[food], sizeof(state->food_color[food])) ||
            ++state->next_texture_id == 0) return 0;
        state->food_texture_id[food] = state->next_texture_id;
        state->food_texture_valid[food] = 1;
    }
    int vertices = state->food_vertex_count[shape];
    if (vertices <= CSB_V22_ACTOR_PACKET_MAX_VERTICES) {
        place_small_object(packet, state->food_templates[shape], vertices, flying, x, z);
    } else {
        if (!state->tripo_world[count])
            state->tripo_world[count] = malloc(capacity * sizeof(float));
        if (!state->tripo_world[count]) return 0;
        if (state->tripo_world_pose[count] != world_pose ||
            state->tripo_world_x[count] != x || state->tripo_world_z[count] != z) {
            float *world = state->tripo_world[count];
            memcpy(world, state->food_templates[shape], (size_t)vertices * 8u * sizeof(float));
            transform_object_vertices(world, vertices, flying, x, z);
            state->tripo_world_pose[count] = world_pose;
            state->tripo_world_x[count] = x;
            state->tripo_world_z[count] = z;
        }
        packet->vertex_count = vertices;
        packet->extended_vertices = state->tripo_world[count];
    }
    packet->extended_shape_id = UINT32_C(0x464f4f00) + (unsigned)food +
        (flying ? 8u : 0u) + (distant ? 16u : 0u);
    draw->packet = packet;
    draw->rgba = state->food_color[food];
    draw->rgba_size = sizeof(state->food_color[food]);
    draw->detail_rgba = state->food_detail[food];
    draw->detail_size = sizeof(state->food_detail[food]);
    draw->texture_id = state->food_texture_id[food];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    return 1;
}

static int is_coin_aspect(int subtype, int graphic)
{
    return subtype >= 6 && subtype <= 8 && graphic == (subtype == 7 ? 582 : 503);
}

static int prepare_coin_actor(CSB_V22_GLViewportState *state, int subtype,
    int flying, float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (subtype < 6 || subtype > 8) return 0;
    int variant = subtype-6, silver = subtype == 7;
    float **shape = &state->coin_template[variant];
    int *vertices = &state->coin_vertex_count[variant];
    if (!*shape) {
        *shape = malloc(capacity * sizeof(float));
        if (!*shape || !csb_v22_f31_coin_build(subtype, *shape, capacity, vertices)) {
            free(*shape);
            *shape = NULL;
            return 0;
        }
    }
    if (!state->coin_texture_valid[silver]) {
        if (!csb_v22_coin_textures(silver, palette, state->coin_color[silver],
                state->coin_detail[silver], sizeof(state->coin_color[silver])) ||
            ++state->next_texture_id == 0) return 0;
        state->coin_texture_id[silver] = state->next_texture_id;
        state->coin_texture_valid[silver] = 1;
    }
    packet->vertex_count = *vertices;
    packet->extended_vertices = NULL;
    packet->extended_shape_id = UINT32_C(0x434f494e) + 2u*(unsigned)variant + (unsigned)!!flying;
    memcpy(packet->vertices, *shape,
           (size_t)packet->vertex_count * 8u * sizeof(float));
    for (int i = 0; i < packet->vertex_count; ++i) {
        float *v = packet->vertices + i*8;
        if (flying) {
            /* F31 503/582 are 10x4 and 9x4. Tilt the coin to retain
             * the shallow source ellipse while exposing its 3D rim. */
            float y = v[1], pz = v[2], ny = v[6], nz = v[7];
            v[1] = 0.5f + 0.9063078f*y - 0.4226183f*pz;
            v[2] = z + 0.4226183f*y + 0.9063078f*pz;
            v[6] = 0.9063078f*ny - 0.4226183f*nz;
            v[7] = 0.4226183f*ny + 0.9063078f*nz;
        } else v[2] += z;
        v[0] += x;
    }
    draw->packet = packet;
    draw->rgba = state->coin_color[silver];
    draw->rgba_size = sizeof(state->coin_color[silver]);
    draw->detail_rgba = state->coin_detail[silver];
    draw->detail_size = sizeof(state->coin_detail[silver]);
    draw->texture_id = state->coin_texture_id[silver];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic = 0.8f;
    return 1;
}

/* Both clubs, the Arrow and the Slayer reuse their floor palettes in
 * flight. Only the vertex cache varies at C14. */
static int prepare_weapon_shape(CSB_V22_GLViewportState *state, int model,
    int distant, CSB_V22_ActorPacket *packet)
{
    static int (*const builds[])(float *, size_t, int *) = {
        csb_v22_wood_club_build, csb_v22_stone_club_build, csb_v22_bow_build,
        csb_v22_crossbow_build, csb_v22_slayer_build, csb_v22_arrow_build,
        csb_v22_staff_build, csb_v22_morningstar_build
    };
    static const uint32_t ids[] = {
        UINT32_C(0x5744434c), UINT32_C(0x5354434c), UINT32_C(0x424f5720),
        UINT32_C(0x58424f57), UINT32_C(0x534c4159), UINT32_C(0x41525257),
        UINT32_C(0x53544146), UINT32_C(0x4d535452)
    };
    _Static_assert(sizeof(builds)/sizeof(builds[0]) == sizeof(ids)/sizeof(ids[0]),
                   "weapon shape cache size");
    if (model < 0 || (size_t)model >= sizeof(builds)/sizeof(builds[0])) return 0;
    static const struct {
        int shape;
        int (*build)(float *, size_t, int *);
    } far_models[sizeof(builds)/sizeof(builds[0])] = {
        [0] = {WOOD_CLUB_FAR_SHAPE, csb_v22_distant_wood_club_build},
        [1] = {STONE_CLUB_FAR_SHAPE, csb_v22_distant_stone_club_build},
        [2] = {BOW_FAR_SHAPE, csb_v22_distant_bow_build},
        [3] = {CROSSBOW_FAR_SHAPE, csb_v22_distant_crossbow_build},
        [4] = {SLAYER_FAR_SHAPE, csb_v22_distant_slayer_build},
        [5] = {ARROW_FAR_SHAPE, csb_v22_distant_arrow_build},
        [6] = {STAFF_FAR_SHAPE, csb_v22_distant_staff_build}
    };
    const int reduced = distant && far_models[model].build;
    const int shape = reduced ? far_models[model].shape : model;
    if (!state->weapon_template[shape]) {
        const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
        int (*build)(float *, size_t, int *) =
            reduced ? far_models[model].build : builds[model];
        float *vertices = malloc(capacity * sizeof(float));
        if (!vertices || !build(vertices, capacity, &state->weapon_vertex_count[shape])) {
            free(vertices);
            return 0;
        }
        state->weapon_template[shape] = vertices;
    }
    packet->vertex_count = state->weapon_vertex_count[shape];
    packet->extended_vertices = NULL;
    packet->extended_shape_id = ids[model] + (unsigned)reduced;
    memcpy(packet->vertices, state->weapon_template[shape],
           (size_t)packet->vertex_count * 8u * sizeof(float));
    return 1;
}

static int prepare_flying_weapon(CSB_V22_GLViewportState *state,
    int graphic, int projectile_graphic, int flags, int distant, float x, float z,
    const uint8_t palette[16][3], CSB_V22_ActorPacket *packet,
    CSB_V22_GLActorDraw *draw)
{
    const int model = graphic == 542 ? 0 : graphic == 543 ? 1 :
                      graphic == 513 ? 2 : graphic == 544 ? 3 :
                      graphic == 510 ? 6 : graphic == 532 ? 7 : -1;
    if (!prepare_weapon_shape(state, model, distant, packet)) return 0;
    if (!state->weapon_texture_valid[model]) {
        uint8_t *color = state->weapon_color[model], *detail = state->weapon_detail[model];
        size_t size = sizeof(state->weapon_color[model]);
        int built = model == 1 ? csb_v22_stone_club_textures(palette, color, detail, size) :
                    model == 2 ? csb_v22_bow_textures(palette, color, detail, size) :
                    model == 3 ? csb_v22_crossbow_textures(palette, color, detail, size) :
                    model == 6 ? csb_v22_staff_textures(palette, color, detail, size) :
                    model == 7 ? csb_v22_morningstar_textures(palette, color, detail, size) :
                                 csb_v22_wood_club_textures(palette, color, detail, size);
        if (!built || ++state->next_texture_id == 0) return 0;
        state->weapon_texture_id[model] = state->next_texture_id;
        state->weapon_texture_valid[model] = 1;
    }
    if (model < 2)
        packet->extended_shape_id ^= (uint32_t)(1 + (projectile_graphic-468)*4 + flags)
                                     * UINT32_C(0x9e3779b9);
    if (model < 2) {
        if (!csb_v22_club_flight_transform(packet->vertices, packet->vertex_count,
                graphic, projectile_graphic, flags, x, z)) return 0;
    } else {
        /* Zero-ordinal projectiles use a fixed source object aspect. */
        for (int i = 0; i < packet->vertex_count; ++i) {
            float *v = packet->vertices + i*8;
            float y = v[1], nz = v[7], ny = v[6];
            v[0] += x;
            v[1] = 0.5f - v[2];
            float depth = model == 7 ? 0.055f : model == 2 ? 0.020f :
                          model == 3 ? 0.035f : 2.0f*0.9f/82.0f;
            v[2] = z + y - depth;
            v[6] = -nz;
            v[7] = ny;
        }
    }
    draw->packet = packet;
    draw->rgba = state->weapon_color[model];
    draw->rgba_size = sizeof(state->weapon_color[model]);
    draw->detail_rgba = state->weapon_detail[model];
    draw->detail_size = sizeof(state->weapon_detail[model]);
    draw->texture_id = state->weapon_texture_id[model];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic = model == 1 ? 0.05f : 0;
    draw->metallic_bands = (model == 7 || model == 6 || model == 3) ? 6u : 0u;
    return 1;
}

static int prepare_blade_texture(CSB_V22_GLViewportState *state, int graphic,
    const uint8_t palette[16][3], CSB_V22_GLActorDraw *draw)
{
    const int slot = graphic == 512 ? 1 : graphic == 516 ? 2 : 0;
    if (!state->blade_texture_valid[slot]) {
        if (!(graphic == 512 ? csb_v22_axe_textures :
              graphic == 516 ? csb_v22_dagger_textures : csb_v22_sword_textures)(
                palette, state->blade_color[slot], state->blade_detail[slot],
                sizeof(state->blade_color[slot])) || ++state->next_texture_id == 0)
            return 0;
        state->blade_texture_id[slot] = state->next_texture_id;
        state->blade_texture_valid[slot] = 1;
    }
    draw->rgba = state->blade_color[slot];
    draw->rgba_size = sizeof(state->blade_color[slot]);
    draw->detail_rgba = state->blade_detail[slot];
    draw->detail_size = sizeof(state->blade_detail[slot]);
    draw->texture_id = state->blade_texture_id[slot];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic = 0;
    draw->metallic_bands = 7u;
    return 1;
}

/* Floor and projectile poses share one source palette and one cached
 * geometry per detail level. Direction -1 selects the G0209 floor fit. */
static int prepare_blade(CSB_V22_GLViewportState *state,
    int graphic, int direction, int distant, float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    static int (*const builds[])(float *, size_t, int *) = {
        csb_v22_sword_build, csb_v22_axe_build, csb_v22_dagger_build,
        csb_v22_distant_sword_build, csb_v22_distant_axe_build, csb_v22_distant_dagger_build
    };
    static const uint32_t shapes[] = {
        UINT32_C(0x53575244), UINT32_C(0x41584520), UINT32_C(0x44414752),
        UINT32_C(0x53575246), UINT32_C(0x41584546), UINT32_C(0x44414746)
    };
    if ((graphic != 511 && graphic != 512 && graphic != 516) ||
        direction < -1 || direction > 3) return 0;
    _Static_assert(BLADE_SHAPES == sizeof(builds)/sizeof(builds[0]) &&
                   BLADE_SHAPES == sizeof(shapes)/sizeof(shapes[0]), "blade cache size");
    const int slot = graphic == 512 ? (distant ? BLADE_AXE_FAR : BLADE_AXE) :
                     graphic == 516 ? (distant ? BLADE_DAGGER_FAR : BLADE_DAGGER) :
                     distant ? BLADE_SWORD_FAR : BLADE_SWORD;
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    float **model = &state->blade_template[slot];
    int *count = &state->blade_vertex_count[slot];
    if (!*model) {
        *model = malloc(capacity * sizeof(float));
        if (!*model || !builds[slot](*model, capacity, count)) {
            free(*model);
            *model = NULL;
            return 0;
        }
    }
    if (!prepare_blade_texture(state, graphic, palette, draw)) return 0;
    packet->vertex_count = *count;
    packet->extended_vertices = NULL;
    packet->extended_shape_id = shapes[slot];
    memcpy(packet->vertices, *model, (size_t)*count * 8u * sizeof(float));
    if (direction >= 0) {
        packet->extended_shape_id ^= (uint32_t)(direction + 1) * UINT32_C(0x9e3779b9);
        if (!csb_v22_blade_flight_transform(packet->vertices, *count, graphic,
                                             direction, x, z)) return 0;
    } else {
        for (int vertex = 0; vertex < *count; ++vertex) {
            packet->vertices[vertex*8] += x;
            packet->vertices[vertex*8+2] += z;
        }
    }
    draw->packet = packet;
    return 1;
}

/* G0237 assigns the same object aspect to floor and thrown junk,
 * and to weapons whose G0238 M066 ordinal is zero (F0142:1219-1226). */
static int fixed_item_kind(int type, int subtype, int graphic)
{
    if (type == 10 && subtype == 50 && graphic == 577) return FIXED_MAGNIFIER;
    if (type == 10 && subtype == 49 && graphic == 576) return FIXED_LOCK_PICKS;
    if (type == 10 && subtype == 48 && graphic == 574) return FIXED_CHOKER;
    if (type == 10 && subtype == 46 && graphic == 572) return FIXED_RABBIT_FOOT;
    if (type == 10 && subtype == 45 && graphic == 571) return FIXED_ROPE;
    if (type == 10 && subtype == 44 && graphic == 563) return FIXED_DAWN_MIRROR;
    if (type == 10 && subtype == 39 && graphic == 557) return FIXED_MOONSTONE;
    if (type == 10 && (subtype == 40 || subtype == 41) && graphic == 558) return FIXED_PENDANT;
    if (type == 10 && subtype == 43 && graphic == 562) return FIXED_GREEN_BOX;
    if (type == 10 && subtype == 42 && graphic == 578) return FIXED_BLUE_BOX;
    if (type == 10 && subtype == 4 && graphic == 539) return FIXED_ASHES;
    if (type == 10 && (subtype == 5 || subtype == 52) && graphic == 540) return FIXED_BONES;
    if (type == 10 && (subtype == 47 || subtype == 51) && graphic == 573) return FIXED_CORBUM;
    if (type != 5) return -1;
    if (subtype == 30 && graphic == 546) return FIXED_ROCK;
    if (subtype == 33 && graphic == 549) return FIXED_STICK;
    if (subtype == 3 && graphic == 536) return FIXED_FLAMITT;
    if ((subtype == 20 || subtype == 21) && graphic == 520) return FIXED_MACE;
    if (subtype == 16 && graphic == 541) return FIXED_VORPAL;
    if (subtype == 40 && graphic == 550) return FIXED_SERPENT_STAFF;
    if (subtype == 42 && graphic == 529) return FIXED_SCEPTRE;
    if (subtype == 41 && graphic == 531) return FIXED_DRAGON_SPIT;
    if (subtype == 43 && graphic == 564) return FIXED_HORN;
    if ((subtype == 35 || subtype == 36) && graphic == 530) return FIXED_WAND;
    if ((subtype == 0 || subtype == 1) && graphic == 537) return FIXED_RING;
    if (subtype == 45 && graphic == 581) return FIXED_COMPLETE_STAFF;
    return -1;
}

static int prepare_fixed_item(CSB_V22_GLViewportState *state, int kind, int flying, int distant,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    static int (*const builds[])(float *, size_t, int *) = {
        csb_v22_rock_build, csb_v22_stick_build, csb_v22_flamitt_build,
        csb_v22_mace_build, csb_v22_vorpal_blade_build, csb_v22_serpent_staff_build,
        csb_v22_sceptre_build, csb_v22_dragon_spit_build, csb_v22_horn_build,
        csb_v22_wand_build, csb_v22_ring_build, csb_v22_complete_staff_build,
        csb_v22_magnifier_build, csb_v22_lock_picks_build, csb_v22_choker_build,
        csb_v22_rabbit_foot_build, csb_v22_rope_build, csb_v22_dawn_mirror_build,
        csb_v22_moonstone_build, csb_v22_pendant_build,
        csb_v22_green_box_build, csb_v22_blue_box_build, csb_v22_ashes_build, csb_v22_bones_build,
        csb_v22_corbum_build
    };
    static int (*const textures[])(const uint8_t [16][3], uint8_t *, uint8_t *, size_t) = {
        csb_v22_stone_club_textures, csb_v22_wood_club_textures,
        csb_v22_flamitt_textures, csb_v22_mace_textures, csb_v22_vorpal_blade_textures,
        csb_v22_serpent_staff_textures, csb_v22_sceptre_textures, csb_v22_dragon_spit_textures,
        csb_v22_horn_textures, csb_v22_wand_textures, csb_v22_ring_textures,
        csb_v22_complete_staff_textures, csb_v22_magnifier_textures, csb_v22_lock_picks_textures,
        csb_v22_choker_textures, csb_v22_rabbit_foot_textures, csb_v22_rope_textures,
        csb_v22_dawn_mirror_textures, csb_v22_moonstone_textures, csb_v22_pendant_textures,
        csb_v22_green_box_textures, csb_v22_blue_box_textures, csb_v22_ashes_textures,
        csb_v22_bones_textures, csb_v22_corbum_textures
    };
    static const uint32_t shapes[] = {
        UINT32_C(0x524f434b), UINT32_C(0x5354494b), UINT32_C(0x464c414d),
        UINT32_C(0x4d414345), UINT32_C(0x564f5250), UINT32_C(0x53525054),
        UINT32_C(0x4c594620), UINT32_C(0x44535054), UINT32_C(0x484f524e),
        UINT32_C(0x57414e44), UINT32_C(0x52494e46), UINT32_C(0x43535446), UINT32_C(0x4d41474e),
        UINT32_C(0x5049434a), UINT32_C(0x43484f4a), UINT32_C(0x52414254), UINT32_C(0x524f5046),
        UINT32_C(0x4441574e), UINT32_C(0x4d4f4f4e), UINT32_C(0x50454e44),
        UINT32_C(0x424f5840), UINT32_C(0x424f5844), UINT32_C(0x41534845), UINT32_C(0x424f4e45),
        UINT32_C(0x434f5242)
    };
    static const unsigned metal[] = {0, 0, 0, 6, 14, 6, 3, 3, 0, 0, 3, 2, 3, 4, 4, 4, 0, 3, 3, 2, 4, 8, 0, 0, 0};
    _Static_assert(FIXED_ITEM_COUNT == sizeof(metal)/sizeof(metal[0]) &&
                   FIXED_ITEM_COUNT == sizeof(builds)/sizeof(builds[0]) &&
                   FIXED_ITEM_COUNT == sizeof(textures)/sizeof(textures[0]) &&
                   FIXED_ITEM_COUNT == sizeof(shapes)/sizeof(shapes[0]),
                   "fixed item cache size");
    if (kind < 0 || kind >= FIXED_ITEM_COUNT) return 0;
    const int model = FIRST_FIXED_ITEM + kind;
    static const struct {
        int shape;
        int (*build)(float *, size_t, int *);
    } far_models[FIXED_ITEM_COUNT] = {
        /* DUNGEON.C G0238:293 and F0142:1219-1226 keep G546 in flight. */
        [FIXED_ROCK] = {ROCK_FAR_SHAPE, csb_v22_distant_rock_build},
        /* DUNGEON.C G0238:266, F0142:1219-1226, DUNVIEW.C F0115:4995-4998.
         * G536 has no lateral flip or direction-specific flight image. */
        [FIXED_FLAMITT] = {FLAMITT_FAR_SHAPE, csb_v22_distant_flamitt_build},
        [FIXED_HORN] = {HORN_FAR_SHAPE, csb_v22_distant_horn_build},
        [FIXED_DRAGON_SPIT] = {DRAGON_SPIT_FAR_SHAPE, csb_v22_distant_dragon_spit_build},
        [FIXED_SCEPTRE] = {SCEPTRE_FAR_SHAPE, csb_v22_distant_sceptre_build},
        [FIXED_ASHES] = {ASHES_FAR_SHAPE, csb_v22_distant_ashes_build},
        [FIXED_CORBUM] = {CORBUM_FAR_SHAPE, csb_v22_distant_corbum_build},
        [FIXED_PENDANT] = {PENDANT_FAR_SHAPE, csb_v22_distant_pendant_build},
        [FIXED_MOONSTONE] = {MOONSTONE_FAR_SHAPE, csb_v22_distant_moonstone_build},
        [FIXED_CHOKER] = {CHOKER_FAR_SHAPE, csb_v22_distant_choker_build},
        [FIXED_LOCK_PICKS] = {LOCK_PICKS_FAR_SHAPE, csb_v22_distant_lock_picks_build},
        [FIXED_DAWN_MIRROR] = {DAWN_MIRROR_FAR_SHAPE, csb_v22_distant_dawn_mirror_build},
        [FIXED_VORPAL] = {VORPAL_FAR_SHAPE, csb_v22_distant_vorpal_blade_build},
        [FIXED_SERPENT_STAFF] = {SERPENT_STAFF_FAR_SHAPE, csb_v22_distant_serpent_staff_build},
        [FIXED_ROPE] = {ROPE_FAR_SHAPE, csb_v22_distant_rope_build},
        [FIXED_BONES] = {BONES_FAR_SHAPE, csb_v22_distant_bones_build},
        [FIXED_STICK] = {STICK_FAR_SHAPE, csb_v22_distant_stick_build}
    };
    const int reduced = distant && far_models[kind].build;
    const int shape = reduced ? far_models[kind].shape : model;
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->weapon_template[shape]) {
        int (*build)(float *, size_t, int *) =
            reduced ? far_models[kind].build : builds[kind];
        state->weapon_template[shape] = malloc(capacity * sizeof(float));
        if (!state->weapon_template[shape] ||
            !build(state->weapon_template[shape], capacity, &state->weapon_vertex_count[shape])) {
            free(state->weapon_template[shape]);
            state->weapon_template[shape] = NULL;
            return 0;
        }
    }
    if (!state->weapon_texture_valid[model]) {
        if (!textures[kind](palette, state->weapon_color[model],
                state->weapon_detail[model], sizeof(state->weapon_color[model])) ||
            ++state->next_texture_id == 0) return 0;
        state->weapon_texture_id[model] = state->next_texture_id;
        state->weapon_texture_valid[model] = 1;
    }
    place_small_object(packet, state->weapon_template[shape],
        state->weapon_vertex_count[shape], flying, x, z);
    packet->extended_shape_id = shapes[kind] + (unsigned)!!flying + 2u*reduced;
    draw->packet = packet;
    draw->rgba = state->weapon_color[model];
    draw->rgba_size = sizeof(state->weapon_color[model]);
    draw->detail_rgba = state->weapon_detail[model];
    draw->detail_size = sizeof(state->weapon_detail[model]);
    draw->texture_id = state->weapon_texture_id[model];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = metal[kind];
    return 1;
}

static int prepare_small_weapon(CSB_V22_GLViewportState *state, int star, int direction, int distant,
    float x, float z, const uint8_t palette[16][3],
    CSB_V22_ActorPacket *packet, CSB_V22_GLActorDraw *draw)
{
    const int model = star ? 9 : 8;
    const int reduced = !!distant;
    const int shape = reduced ? (star ? STAR_FAR_SHAPE : DART_FAR_SHAPE) : model;
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    if (!state->weapon_template[shape]) {
        int (*build)(float *, size_t, int *) = star
            ? (reduced ? csb_v22_distant_throwing_star_build : csb_v22_throwing_star_build)
            : (reduced ? csb_v22_distant_dart_build : csb_v22_dart_build);
        state->weapon_template[shape] = malloc(capacity * sizeof(float));
        if (!state->weapon_template[shape] ||
            !build(state->weapon_template[shape], capacity, &state->weapon_vertex_count[shape])) {
            free(state->weapon_template[shape]);
            state->weapon_template[shape] = NULL;
            return 0;
        }
    }
    if (!state->weapon_texture_valid[model]) {
        if (!(star ? csb_v22_throwing_star_textures(palette, state->weapon_color[model],
                state->weapon_detail[model], sizeof(state->weapon_color[model])) :
                csb_v22_dart_textures(palette, state->weapon_color[model],
                state->weapon_detail[model], sizeof(state->weapon_color[model]))) ||
            ++state->next_texture_id == 0) return 0;
        state->weapon_texture_id[model] = state->next_texture_id;
        state->weapon_texture_valid[model] = 1;
    }
    packet->vertex_count = state->weapon_vertex_count[shape];
    packet->extended_vertices = NULL;
    /* One floor pose and four flight directions per detail level. */
    packet->extended_shape_id = (star ? UINT32_C(0x53544152) : UINT32_C(0x44415254)) +
        (unsigned)(direction + 1) + 5u*reduced;
    memcpy(packet->vertices, state->weapon_template[shape],
           (size_t)packet->vertex_count * 8u * sizeof(float));
    if (direction >= 0) {
        if (!(star ? csb_v22_throwing_star_flight_transform(packet->vertices,
                packet->vertex_count, direction, x, z) :
                csb_v22_dart_flight_transform(packet->vertices,
                packet->vertex_count, direction, x, z))) return 0;
    } else for (int i = 0; i < packet->vertex_count; ++i) {
        packet->vertices[i*8] += x;
        packet->vertices[i*8+2] += z;
    }
    draw->packet = packet;
    draw->rgba = state->weapon_color[model];
    draw->rgba_size = sizeof(state->weapon_color[model]);
    draw->detail_rgba = state->weapon_detail[model];
    draw->detail_size = sizeof(state->weapon_detail[model]);
    draw->texture_id = state->weapon_texture_id[model];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic_bands = star ? 15u : 10u;
    return 1;
}

static int prepare_flying_arrow(
    CSB_V22_GLViewportState *state, CSB_V22_ActorPacket *packet,
    int slayer, int direction, int distant, float x, float z, const uint8_t palette[16][3],
    CSB_V22_GLActorDraw *draw)
{
    const int model = slayer ? 4 : 5;
    if (!prepare_weapon_shape(state, model, distant, packet)) return 0;
    if (!state->weapon_texture_valid[model]) {
        if (!(slayer ? csb_v22_slayer_textures : csb_v22_arrow_textures)(
                palette, state->weapon_color[model], state->weapon_detail[model],
                sizeof(state->weapon_color[model])) ||
            ++state->next_texture_id == 0) return 0;
        state->weapon_texture_id[model] = state->next_texture_id;
        state->weapon_texture_valid[model] = 1;
    }
    packet->extended_shape_id ^= (uint32_t)(direction + 1) * UINT32_C(0x9e3779b9);
    if (!(slayer ? csb_v22_slayer_flight_transform(packet->vertices,
                          packet->vertex_count, direction, x, z)
                 : csb_v22_arrow_flight_transform(packet->vertices,
                          packet->vertex_count, direction, x, z))) return 0;
    draw->packet = packet;
    draw->rgba = state->weapon_color[model];
    draw->rgba_size = sizeof(state->weapon_color[model]);
    draw->detail_rgba = state->weapon_detail[model];
    draw->detail_size = sizeof(state->weapon_detail[model]);
    draw->texture_id = state->weapon_texture_id[model];
    draw->width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draw->height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draw->metallic = 0.0f;
    draw->metallic_bands = 2u;
    return 1;
}

static int prewarm_source_light_rows(
    CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3])
{
    uint8_t palette[256][3];
    float environment[CSB_V22_ENV_FLOATS];
    int light;
    if (csb_v22_scene_variant_fmtowns((int)profile->variant_id) &&
        (!profile->fmtowns_executable_bytes ||
         !profile->fmtowns_executable_size)) return 1;
    /* ReDMCSB VIDEODRV.C G8151..G8156 contains four original dungeon
     * light rows. Prepare them before the first live frame only when
     * the session begins on the exact source row zero. F0093 register
     * replacements remain dynamic and use the ordinary cache path. */
    if (!csb_v22_scene_base_palette_rgb6(profile, 0, palette)) return 0;
    if (memcmp(palette, active_palette_rgb6,
               sizeof(state->material_cache[0].palette_rgb6)) != 0)
        return 1;
    for (light = 1; light < CSB_V22_VIEWPORT_MATERIAL_CACHE_SLOTS;
         ++light) {
        CSB_V22_ViewportMaterialCacheEntry *entry =
            &state->material_cache[light];
        if (!csb_v22_scene_base_palette_rgb6(profile, light, palette) ||
            !csb_v22_live_material_build_f31(profile,
                (const uint8_t (*)[3])palette, &entry->material) ||
            !viewport_environment(state, entry->material, environment) ||
            !csb_v22_gl_renderer_update_materials(
                &state->renderer, entry->material->albedo_rgba,
                sizeof(entry->material->albedo_rgba),
                entry->material->detail_rgba,
                sizeof(entry->material->detail_rgba),
                environment, CSB_V22_ENV_FLOATS)) return 0;
        memcpy(entry->palette_rgb6, palette,
               sizeof(entry->palette_rgb6));
        entry->graphics = state->material_cache[0].graphics;
        entry->graphics_size = state->material_cache[0].graphics_size;
    }
    if (!viewport_environment(state, state->material_cache[0].material,
                              environment) ||
        !csb_v22_gl_renderer_update_materials(
            &state->renderer,
            state->material_cache[0].material->albedo_rgba,
            sizeof(state->material_cache[0].material->albedo_rgba),
            state->material_cache[0].material->detail_rgba,
            sizeof(state->material_cache[0].material->detail_rgba),
            environment, CSB_V22_ENV_FLOATS)) return 0;
    return 1;
}

/* Optional Modern scene resolution. Invalid values retain native rendering. */
static float csb_modern_scene_scale(void)
{
    const char *value = getenv("FIRESTAFF_CSB_RENDER_SCALE");
    char *end;
    float scale;
    if (!value || !*value) return 1.0f;
    scale = strtof(value, &end);
    if (*end || !(scale >= 0.5f && scale <= 1.0f)) {
        SDL_LogWarn(SDL_LOG_CATEGORY_RENDER,
            "Invalid CSB render scale; using native resolution.");
        return 1.0f;
    }
    return scale;
}

int csb_v22_gl_viewport_set_scene_scale(
    CSB_V22_GLViewport *viewport, float scene_scale)
{
    CSB_V22_GLViewportState *state = viewport
        ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    return state && csb_v22_gl_renderer_set_scene_scale(&state->renderer, scene_scale);
}

int csb_v22_gl_viewport_open_scaled(
    CSB_V22_GLViewport *viewport, int width, int height, float scene_scale,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3])
{
    CSB_V22_GLViewportState *state;
    float environment[CSB_V22_ENV_FLOATS];
    if (!viewport || viewport->state || !profile || !active_palette_rgb6 ||
        !(scene_scale >= 0.5f && scene_scale <= 1.0f))
        return 0;
    state = (CSB_V22_GLViewportState *)calloc(1, sizeof(*state));
    if (!state) return 0;
    viewport->state = state;
    {
        const char *indexed = getenv("CSB_MODERN_INDEXED_GOLEM");
        state->indexed_golem = indexed && strcmp(indexed, "1") == 0;
    }
    {
        char resource[2048];
        const char *path = csb_bundle_path("FIRESTAFF_CSB_HDRI",
            "shared-dungeon-hdri-v1/dungeon-light.pfm", "", resource,
            sizeof(resource));
        if (path && path[0]) {
            state->hdr_active = csb_v22_source_environment_load_pfm(
                path, state->hdr_environment, CSB_V22_ENV_FLOATS);
            if (!state->hdr_active)
                SDL_LogWarn(SDL_LOG_CATEGORY_RENDER,
                    "Could not load CSB HDR lighting; using source lighting.");
        }
    }
    state->width = width;
    state->height = height;
    state->d0c_pattern = (uint8_t *)malloc(224u * 136u * 4u);
    state->d0c_overlay = (uint8_t *)malloc(224u * 136u * 4u);
    state->actor_packets = (CSB_V22_ActorPacket *)calloc(
        CSB_V22_GL_MAX_ACTORS, sizeof(*state->actor_packets));
    state->creature_aspects = (CSB_V22_ViewportCreatureAspect **)calloc(
        CSB_V22_VIEWPORT_CREATURE_ASPECTS, sizeof(*state->creature_aspects));
    if (!state->d0c_pattern || !state->d0c_overlay || !state->actor_packets ||
        !state->creature_aspects ||
        !csb_v22_bob_lord_order_detail(state->lord_order_detail,
                                       sizeof(state->lord_order_detail)) ||
        !csb_v22_bob_zytaz_detail(state->zytaz_detail,
                                  sizeof(state->zytaz_detail)) ||
        !csb_v22_live_material_build_f31(profile, active_palette_rgb6,
                                          &state->material_cache[0].material) ||
        !viewport_environment(state, state->material_cache[0].material,
                              environment) ||
        !csb_v22_gl_renderer_create_scaled(
            &state->renderer, width, height, scene_scale,
            state->material_cache[0].material->albedo_rgba,
            sizeof(state->material_cache[0].material->albedo_rgba),
            state->material_cache[0].material->detail_rgba,
            sizeof(state->material_cache[0].material->detail_rgba),
            environment, CSB_V22_ENV_FLOATS) ||
        /* The V2.2 Modern viewport owns this synthetic air density.
         * Original rendering never opens this GL viewport. */
        !csb_v22_gl_renderer_set_atmosphere(&state->renderer, 0.045f)) {
        csb_v22_gl_viewport_close(viewport);
        return 0;
    }
    /* Modern has a thin indoor haze. Original mode never enters this
     * renderer. Density is measured per dungeon tile. */
    /* ReDMCSB DUNVIEW.C F0098:2992 clears the F31 viewport's central
     * black area before drawing floor, ceiling and walls. Keep uncovered
     * pixels black in the enclosed dungeon while retaining lit scene fog. */
    if (!csb_v22_gl_renderer_set_background(&state->renderer, 0, 0, 0) ||
        !csb_v22_gl_renderer_set_atmosphere(&state->renderer, 0.045f) ||
        !csb_v22_gl_renderer_set_depth_of_field(&state->renderer, 0.65f)) {
        csb_v22_gl_viewport_close(viewport);
        return 0;
    }
    /* Modern uses bundled materials when available. Original mode never
     * enters this viewport. Missing or incomplete packs retain source maps. */
    {
        char resource[2048];
        const char *maps = csb_bundle_path("FIRESTAFF_CSB_PBR_DIR",
            "shared-dungeon-pbr-v1/maps", "/floor_basecolor.png",
            resource, sizeof(resource));
        if (maps && maps[0] &&
            !csb_v22_gl_renderer_load_shared_dungeon(
                &state->renderer, maps,
                state->material_cache[0].material->rects))
            SDL_LogWarn(SDL_LOG_CATEGORY_RENDER,
                        "Could not load CSB shared PBR maps; using source materials.");
    }
    {
        const char *stone = getenv("FIRESTAFF_CSB_MODERN_STONE");
        const int large = height >= 1200;
        state->carved_stone = !stone || strcmp(stone, "0") != 0;
        if (state->carved_stone &&
            !(large && csb_v22_gl_renderer_set_carved_stone(&state->renderer, 2048)) &&
            !csb_v22_gl_renderer_set_carved_stone(&state->renderer, 1024))
            SDL_LogWarn(SDL_LOG_CATEGORY_RENDER,
                        "Could not carve the CSB stone; using the earlier materials.");
    }
    memcpy(state->material_cache[0].palette_rgb6, active_palette_rgb6,
           sizeof(state->material_cache[0].palette_rgb6));
    state->material_cache[0].graphics = csb_v22_scene_graphics(
        profile, &state->material_cache[0].graphics_size);
    if (!prewarm_source_light_rows(state, profile, active_palette_rgb6)) {
        csb_v22_gl_viewport_close(viewport);
        return 0;
    }
    state->healthy = 1;
    return 1;
}

int csb_v22_gl_viewport_open(
    CSB_V22_GLViewport *viewport, int width, int height,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3])
{
    return csb_v22_gl_viewport_open_scaled(viewport, width, height,
        csb_modern_scene_scale(), profile, active_palette_rgb6);
}

static int prepare_potion_actor(
    CSB_V22_GLViewportState *state, int count, int variant, int distant,
    float actor_x, float actor_z, float height_offset, uint32_t actor_key,
    const uint8_t active_palette_rgb6[16][3], CSB_V22_GLActorDraw *draws)
{
    const size_t capacity = CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u;
    CSB_V22_ActorPacket *packet = &state->actor_packets[count];
    const int round_flask = variant == 1 || variant == 3;
    const int lod = round_flask && distant;
    float **template = round_flask ? &state->round_potion_template[lod]
                                   : &state->potion_template;
    int *vertex_count = round_flask ? &state->round_potion_vertex_count[lod]
                                     : &state->potion_vertex_count;
    if (!*template) {
        int (*build)(float *, size_t, int *) = !round_flask ? csb_v22_f31_flask_build :
            lod ? csb_v22_distant_round_potion_build : csb_v22_shared_round_potion_build;
        *template = malloc(capacity * sizeof(float));
        if (!*template || !build(*template, capacity, vertex_count)) {
            free(*template);
            *template = NULL;
            return 0;
        }
    }
    if (!state->potion_texture_valid[variant]) {
        if (!csb_v22_shared_potion_textures(variant, active_palette_rgb6,
                state->potion_color[variant], state->potion_detail[variant],
                sizeof(state->potion_color[variant])) ||
            ++state->next_texture_id == 0) return 0;
        state->potion_texture_id[variant] = state->next_texture_id;
        state->potion_texture_valid[variant] = 1;
    }
    packet->vertex_count = *vertex_count;
    packet->extended_vertices = NULL;
    packet->extended_shape_id = UINT32_C(0x504f5400) + (uint32_t)variant + 4u*lod;
    memcpy(packet->vertices, *template,
           (size_t)packet->vertex_count * 8u * sizeof(float));
    for (int vertex = 0; vertex < packet->vertex_count; ++vertex) {
        packet->vertices[vertex*8+1] += height_offset;
        packet->vertices[vertex*8] += actor_x;
        packet->vertices[vertex*8+2] += actor_z;
    }
    draws[count].packet = packet;
    draws[count].rgba = state->potion_color[variant];
    draws[count].rgba_size = sizeof(state->potion_color[variant]);
    draws[count].detail_rgba = state->potion_detail[variant];
    draws[count].detail_size = sizeof(state->potion_detail[variant]);
    draws[count].texture_id = state->potion_texture_id[variant];
    draws[count].width = CSB_V22_CHEST_TEXTURE_WIDTH;
    draws[count].height = CSB_V22_CHEST_TEXTURE_HEIGHT;
    draws[count].actor_key = actor_key;
    return 1;
}

/* Wide candidates retain their source view ID where one exists. Extra
 * candidates use the same live group owner and quarter-cell placement. */
static int viewport_creature_visible(
    const CSB_V22_SceneThing *group, int direction, int member,
    const CSB_V22_WideThings *wide, const CSB_V22_WideCells *cells,
    int index, int *visible)
{
    if (wide) {
        CSB_V22_WideCreaturePlacement placement;
        if (!csb_v22_wide_creature_placement(wide, index, cells, direction,
                                             member, &placement)) return 0;
        *visible = placement.visible;
        return 1;
    }
    return csb_v22_scene_creature_in_f0115_order_pc34(
        group, direction, member, visible);
}

static int viewport_creature_position(
    const CSB_V22_SceneThing *group, int direction, int member,
    const CSB_V22_WideThings *wide, const CSB_V22_WideCells *cells,
    int index, float *x, float *z)
{
    if (wide) {
        CSB_V22_WideCreaturePlacement placement;
        if (!csb_v22_wide_creature_placement(wide, index, cells, direction,
                                             member, &placement)) return 0;
        *x = placement.x;
        *z = placement.z;
        return 1;
    }
    return csb_v22_scene_creature_position_pc34(group, direction, member, x, z);
}

/* Identify the bind topology independently of placement and animation.
 * Authored extended packets already carry a stable shape identity. */
static uint64_t viewport_bind_shape_id(const CSB_V22_ActorPacket *packet,
                                       float x, float z)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    const uint64_t prime = UINT64_C(1099511628211);
    hash = (hash ^ (uint32_t)packet->vertex_count) * prime;
    if (packet->extended_shape_id) {
        hash = (hash ^ UINT32_C(0x80000000)) * prime;
        hash = (hash ^ packet->extended_shape_id) * prime;
    } else {
        const float *vertices = csb_v22_actor_packet_vertices(packet);
        for (int i = 0; i < packet->vertex_count; ++i) {
            const float *v = vertices + i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
            int32_t p[3] = { (int32_t)lroundf((v[0]-x)*4096.0f),
                             (int32_t)lroundf(v[1]*4096.0f),
                             (int32_t)lroundf((v[2]-z)*4096.0f) };
            for (int c = 0; c < 3; ++c) hash = (hash ^ (uint32_t)p[c]) * prime;
            for (int c = 3; c < 8; ++c) {
                uint32_t bits;
                memcpy(&bits, &v[c], sizeof(bits));
                hash = (hash ^ bits) * prime;
            }
        }
    }
    return hash ? hash : 1;
}

/* Animate a private packet after placement. Cached bind geometry must remain
 * immutable, particularly the high-detail shared and Tripo templates. */
static int viewport_animate_creature(CSB_V22_GLViewportState *state, int slot,
    CSB_V22_GLActorDraw *draw, const CSB_V22_SceneThing *group, int member,
    const CSB_V1_RuntimeProfile *runtime, float x, float z)
{
    CSB_V22_ActorPacket *packet = &state->actor_packets[slot];
    uint32_t key = csb_v22_scene_creature_key(group->handle, member);
    int cell = group->active_cells == 0xffu ? 4 :
        (group->active_cells >> (member * 2)) & 3;
    int direction = (group->active_directions >> (member * 2)) & 3;
    int delta = (runtime->party_dir - direction + 4) & 3;
    /* F0115 selects side and rear before the frontal attack aspect.
     * These types have no directional source image, so their rig basis
     * must remain stable when only the group's facing changes. */
    int type = group->creature_type;
    /* ReDMCSB DUNGEON.C G0243:699 and DUNVIEW.C F0115:5321-5346,
     * 5465-5468. C11 (0x0225) has no side or back bitmap to override
     * G618. Keep its attack motion through turns and reflections. */
    int attack = (delta == 2 || type == 11) && type != 2 && type != 26 &&
                 !!(group->active_aspects[member] & 0x80u);
    int rig_delta = (type == 1 || type == 3 || type == 6 || type == 7 || type == 8 ||
                     type == 11 || type == 20 || type == 26) ? 2 : delta;
    float locomotion = csb_v22_creature_locomotion(&state->locomotion, key,
        runtime->current_level, group->creature_type, group->map_x, group->map_y,
        cell, runtime->tick_count);
    int motion_state = attack ? 2 : locomotion > 0 ? 1 : 0;
    float origin[3] = {x, (group->creature_type == 3 || group->creature_type == 17)
                         ? 0.26f : 0.0f, z};
    if (!csb_v22_creature_motion_supported(group->creature_type)) return 1;
    draw->deformation_id = viewport_bind_shape_id(packet, x, z);
    const float *input = csb_v22_actor_packet_vertices(packet);
    size_t floats = (size_t)packet->vertex_count * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
    float *output = packet->vertices;
    if (packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES) {
        if (state->motion_capacity[slot] < floats) {
            float *p = realloc(state->motion_world[slot], floats * sizeof(float));
            if (!p) return 0;
            state->motion_world[slot] = p;
            state->motion_capacity[slot] = floats;
        }
        output = state->motion_world[slot];
    }
    int result = csb_v22_creature_motion_copy(output, input, packet->vertex_count,
        origin, group->creature_type, rig_delta, motion_state, locomotion,
        runtime->tick_count + (key & 15u));
    if (result != 1) return 0;
    if (packet->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES)
        packet->extended_vertices = output;
    packet->extended_shape_id = 0;
    /* Indexed representatives describe the bind pose and cannot be reused
     * after deformation. The renderer accepts expanded triangles. */
    draw->indices = NULL;
    draw->representatives = NULL;
    draw->indexed_vertex_count = 0;
    return 1;
}

static float viewport_linear(float s)
{
    return s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
}

/* A Vexirk's cast lights nearby geometry in the source yellow. Reuse the
 * bounded point-light visibility budget. */
static void viewport_cast_light(CSB_V22_GLActorDraw *draw,
                                const uint8_t active_palette_rgb6[16][3],
                                float x, float z)
{
    draw->torch_light_position[0] = x;
    draw->torch_light_position[1] = 0.58f;
    draw->torch_light_position[2] = z;
    for (int c = 0; c < 3; ++c)
        draw->torch_light_color[c] =
            viewport_linear(active_palette_rgb6[11][c] / 63.0f);
    draw->torch_light_intensity = draw->torch_light_color[0] ||
        draw->torch_light_color[1] || draw->torch_light_color[2] ? 0.30f : 0.0f;
}

static CSB_V22_WalkPlace walk_place(const CSB_V22_SceneThing *group, int member,
                                    const CSB_V1_RuntimeProfile *runtime)
{
    return (CSB_V22_WalkPlace){
        csb_v22_scene_creature_key(group->handle, member), runtime->current_level,
        group->map_x, group->map_y,
        group->active_cells == 0xffu ? 4 : (group->active_cells >> (member * 2)) & 3,
        (group->active_directions >> (member * 2)) & 3, group->creature_count,
        runtime->party_x, runtime->party_y, runtime->party_dir, 0 };
}

/* What flies goes evenly from one quarter square to the next. */
static void fly_on(CSB_V22_GLViewportState *state, const CSB_V22_SceneThing *thing,
                   const CSB_V1_RuntimeProfile *runtime, float *x, float *z)
{
    const CSB_V22_WalkPlace place = {
        UINT32_C(0x80000000) | (thing->handle & 0x3fffu), runtime->current_level,
        thing->map_x, thing->map_y, thing->cell, 0, thing->projectile_slot,
        runtime->party_x, runtime->party_y, runtime->party_dir, 1 };
    float angle = 0.0f;
    csb_v22_creature_walk(&state->walk, &place, x, z, &angle);
}

/* Put a jointed body in the slot. Returns 0 when the creature has none, and
 * -1 on failure. */
static int viewport_sculpt_creature(CSB_V22_GLViewportState *state, int slot,
    CSB_V22_GLActorDraw *draw, const CSB_V22_SceneThing *group, int member,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3], float x, float z)
{
    const int type = group->creature_type;
    const uint32_t key = csb_v22_scene_creature_key(group->handle, member);
    const int direction = (group->active_directions >> (member * 2)) & 3;
    float white = 0.0f;
    CSB_V22_Sculpt *sculpt;
    CSB_V22_SculptPlace place;
    CSB_V22_ActorPacket *packet = &state->actor_packets[slot];
    if (type > 26 || !csb_v22_sculpt_load(sculpt = &state->sculpts[type], type))
        return 0;
    if (!state->sculpt_texture_id[type]) {
        if (++state->next_texture_id == 0) return -1;
        state->sculpt_texture_id[type] = state->next_texture_id;
    }
    if (!state->sculpt_world[slot])
        state->sculpt_world[slot] = malloc((size_t)DM1_MODERN_SCULPT_MAX_INDICES *
                                           8u * sizeof(float));
    place.x = x;
    place.z = z;
    place.square_x = (float)group->lateral;
    place.square_z = -(float)group->depth;
    /* A lone creature may fill its square. Beside the party its tail or wing
     * would then reach in front of the wall ahead, where DUNVIEW.C
     * F0126/F0127 (D0L/D0R) never draw a creature. Move it outward. */
    if (group->active_cells == 0xffu && group->depth == 0 &&
        (group->lateral == -1 || group->lateral == 1)) {
        place.x += 0.5f * (float)group->lateral;
        place.square_x += 0.5f * (float)group->lateral;
    }
    place.lift = type == 3 || type == 17 ? 0.26f : 0.0f;
    /* Lord Order and the Grey Lord have only a front picture. */
    place.delta = type == 25 || type == 26 ? 2 : (runtime->party_dir - direction + 4) & 3;
    place.packed = group->active_cells != 0xffu && group->creature_count > 1;
    place.walk = &state->walk;
    place.stands = walk_place(group, member, runtime);
    if (!state->sculpt_world[slot] ||
        !csb_v22_sculpt_build(sculpt, &place,
            csb_v22_sculpt_phase(runtime->tick_count, key),
            csb_v22_sculpt_strike(key, group->active_aspects[member] & 0x80u),
            state->sculpt_world[slot], (size_t)DM1_MODERN_SCULPT_MAX_INDICES * 8u))
        return -1;
    packet->vertex_count = (int)sculpt->body.indexCount;
    packet->extended_vertices = state->sculpt_world[slot];
    packet->extended_shape_id = 0;
    draw->packet = packet;
    draw->rgba = sculpt->color;
    draw->detail_rgba = sculpt->detail;
    draw->rgba_size = draw->detail_size = DM1_MODERN_SKIN_BYTES;
    draw->width = draw->height = DM1_MODERN_SKIN_SIZE;
    draw->texture_id = state->sculpt_texture_id[type];
    draw->deformation_id = UINT64_C(0x5343554c50540000) + (uint64_t)type;
    if (sculpt->body.solid < sculpt->body.indexCount) {
        draw->veil_start = (int)sculpt->body.solid;
        draw->veil_opacity = fmaxf(0.01f, sculpt->body.opacity);
        if (sculpt->body.hem > 0.0f) {
            /* The same hem as dm1_modern_creature_sculpt_fade(). */
            draw->veil_hem[0] = place.lift + sculpt->scale * 0.13f * sculpt->body.hem;
            draw->veil_hem[1] = place.lift + sculpt->scale * sculpt->body.hem;
        }
    }
    draw->sculpt_skin = 1;
    /* VIDEODRV.C G8151 dims white, color 15, with the light level. Cyan,
     * color 4, keeps its brightness in all six rows. */
    for (int c = 0; c < 3; ++c)
        white = fmaxf(white, (float)active_palette_rgb6[15][c] / 63.0f);
    draw->sculpt_light = viewport_linear(white);
    draw->actor_key = key;
    draw->dof_subject = 1;
    draw->body_shadow_subject = 1;
    return 1;
}

static CSB_V22_Scan *native_scan(CSB_V22_GLViewportState *state,
    const CSB_V22_SceneThing *thing, int native_graphic)
{
    const int index = native_graphic - 498;
    return index < 0 || index >= 86 ? NULL : csb_v22_scan_tone(state->scans[index],
        thing->type, thing->object_subtype, native_graphic);
}

/* Put the scanned model that DM1 Modern uses for the same floor graphic in the
 * slot. Returns 0 when there is none, and -1 on failure. */
static int viewport_scan_object(CSB_V22_GLViewportState *state, int slot,
    CSB_V22_GLActorDraw *draw, int type, int subtype, int native_graphic,
    int flying, int mirror, const uint8_t active_palette_rgb6[16][3], float x, float z)
{
    const int index = native_graphic - 498;
    CSB_V22_ActorPacket *packet = &state->actor_packets[slot];
    float white = 0.0f, *world;
    CSB_V22_Scan *scan;
    if (index < 0 || index >= 86 ||
        !(scan = csb_v22_scan_tone(state->scans[index], type, subtype, native_graphic)))
        return 0;
    if (!scan->texture_id) {
        if (++state->next_texture_id == 0) return -1;
        scan->texture_id = state->next_texture_id;
    }
    world = packet->vertices;
    if (scan->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES) {
        if (!state->scan_world[slot])
            state->scan_world[slot] = malloc((size_t)CSB_V22_SCAN_MAX_VERTICES *
                                             8u * sizeof(float));
        world = state->scan_world[slot];
        if (!world || scan->vertex_count > CSB_V22_SCAN_MAX_VERTICES) return -1;
    }
    memcpy(world, scan->vertices, (size_t)scan->vertex_count * 8u * sizeof(float));
    if (mirror) csb_v22_scan_mirror(world, scan->vertex_count);
    if (flying)
        for (int i = 0; i < scan->vertex_count; ++i) {
            /* The pose below tilts the item towards the party, so most of the
             * depth that a lying item needs is too much here. */
            float *v = world + i * 8;
            v[1] -= 0.5f * scan->height;
            v[2] *= 0.7f;
            v[7] /= 0.7f;
            const float length = sqrtf(v[5] * v[5] + v[6] * v[6] + v[7] * v[7]);
            for (int k = 5; k < 8; ++k) v[k] /= length;
        }
    transform_object_vertices(world, scan->vertex_count, flying, x, z);
    packet->vertex_count = scan->vertex_count;
    packet->extended_vertices = world == packet->vertices ? NULL : world;
    packet->extended_shape_id = UINT32_C(0x5343414e) + (uint32_t)index * 4u +
        (uint32_t)!!flying + 2u * (uint32_t)!!mirror;
    draw->packet = packet;
    draw->rgba = scan->color;
    draw->detail_rgba = scan->detail;
    draw->rgba_size = draw->detail_size =
        (size_t)scan->width * CSB_V22_SCAN_TEXTURE_SIZE * 4u;
    draw->width = scan->width;
    draw->height = CSB_V22_SCAN_TEXTURE_SIZE;
    draw->texture_id = scan->texture_id;
    draw->metallic_bands = scan->metallic_bands ? scan->metallic_bands | 16u : 0u;
    draw->sculpt_skin = 1;
    for (int c = 0; c < 3; ++c)
        white = fmaxf(white, (float)active_palette_rgb6[15][c] / 63.0f);
    draw->sculpt_light = viewport_linear(white);
    draw->veil_start = scan->clear_from;
    draw->veil_opacity = scan->clear_from ? 0.22f : 0.0f;
    if (scan->clear_from) {
        draw->veil_hem[0] = CSB_V22_GL_GLASS_HEM;
        draw->veil_hem[1] = CSB_V22_GL_GLASS_HEM + 1.0f;
    }
    return 1;
}

/* DUNVIEW.C G0215/F0115 draw an item at the party's feet hardly larger than
 * one on the next square. In perspective the eye is so close that it would
 * grow to about twice that size, so a model there is made smaller. */
#define NEAR_ITEM 0.68f

static void shrink_near_item(CSB_V22_GLViewportState *state, int slot,
                             float x, float z, float scale)
{
    CSB_V22_ActorPacket *packet = &state->actor_packets[slot];
    float *world = packet->extended_vertices ? state->scan_world[slot] : packet->vertices;
    for (int v = 0; v < packet->vertex_count; ++v) {
        float *at = world + v * 8;
        at[0] = x + scale * (at[0] - x);
        at[1] *= scale;
        at[2] = z - 0.05f + scale * (at[2] - z);
    }
    packet->extended_shape_id ^= 0x20000000u;
}

/* The original draws a thing on the floor over the wall beside it. A solid one
 * would stick into that wall, so keep long things within their square. */
static void keep_in_square(CSB_V22_GLViewportState *state, int slot, float x)
{
    CSB_V22_ActorPacket *packet = &state->actor_packets[slot];
    float *world = packet->extended_vertices ? state->scan_world[slot] : packet->vertices;
    const float middle = roundf(x), edge = 0.48f;
    float left = 9.0f, right = -9.0f, move = 0.0f;
    for (int v = 0; v < packet->vertex_count; ++v) {
        left = fminf(left, world[v * 8] - middle);
        right = fmaxf(right, world[v * 8] - middle);
    }
    if (right - left > 2.0f * edge) move = -0.5f * (left + right);
    else if (right > edge) move = edge - right;
    else if (left < -edge) move = -edge - left;
    if (move != 0.0f)
        for (int v = 0; v < packet->vertex_count; ++v) world[v * 8] += move;
}

/* Where a triangle meets the cells of a pile, seen along one axis: 1 from
 * above, 2 from the party. reach is its extent along that axis. */
static int pile_cells(const float *face, const PileSpot *pile, int along,
                      int first[2], int last[2], float reach[2])
{
    const int across[2] = {0, 3 - along};
    const float start[2] = {pile->x - 0.5f * PILE_CELLS * PILE_CELL,
        along == 1 ? pile->z - 0.5f * PILE_CELLS * PILE_CELL : 0.0f};
    for (int k = 0; k < 2; ++k) {
        const float *at = face + across[k];
        first[k] = (int)floorf((fminf(at[0], fminf(at[8], at[16])) - start[k]) / PILE_CELL);
        last[k] = (int)floorf((fmaxf(at[0], fmaxf(at[8], at[16])) - start[k]) / PILE_CELL);
        if (first[k] < 0) first[k] = 0;
        if (last[k] >= PILE_CELLS) last[k] = PILE_CELLS - 1;
        if (first[k] > last[k]) return 0;
    }
    face += along;
    reach[0] = fminf(face[0], fminf(face[8], face[16]));
    reach[1] = fmaxf(face[0], fmaxf(face[8], face[16]));
    return 1;
}

/* How far a model must go along the axis to clear what lies there, or, with
 * add, put the model there. */
static float pile_clear(PileSpot *pile, const float *world, int vertex_count,
                        int along, int add)
{
    int first[2], last[2];
    float reach[2], move = 0.0f;
    for (int v = 0; v < vertex_count; v += 3) {
        if (!pile_cells(world + v * 8, pile, along, first, last, reach)) continue;
        for (int r = first[1]; r <= last[1]; ++r)
            for (int c = first[0]; c <= last[0]; ++c) {
                float *side = &pile->side[along - 1][r * PILE_CELLS + c];
                if (add) *side = fmaxf(*side, reach[1]);
                else move = fmaxf(move, *side - reach[0]);
            }
    }
    /* The cells are a little larger than the shapes in them. */
    return fmaxf(0.0f, move - 0.5f * PILE_CELL);
}

/* F0115 draws the things of a square over each other. Their models have
 * bodies, so lay each one on those that already lie on its spot when they are
 * low, or else in front of them. */
static void place_in_pile(CSB_V22_GLViewportState *state, int slot, int place,
                          float x, float z)
{
    CSB_V22_ActorPacket *packet = &state->actor_packets[slot];
    float *world = packet->extended_vertices ? state->scan_world[slot] : packet->vertices;
    PileSpot *pile = state->piles;
    while (pile < state->piles + state->pile_count && pile->place != place) ++pile;
    if (pile == state->piles + CSB_V22_GL_MAX_ACTORS) return;
    if (pile == state->piles + state->pile_count) {
        ++state->pile_count;
        pile->place = place;
        pile->x = x;
        pile->z = z;
        for (int k = 0; k < 2; ++k)
            for (int i = 0; i < PILE_CELLS * PILE_CELLS; ++i) pile->side[k][i] = -9999.0f;
    } else {
        float top = 0.0f;
        for (int i = 0; i < PILE_CELLS * PILE_CELLS; ++i) top = fmaxf(top, pile->side[0][i]);
        const float lift = pile_clear(pile, world, packet->vertex_count, 1, 0);
        const float step = pile_clear(pile, world, packet->vertex_count, 2, 0);
        /* Nothing lies steadily on a bottle, and a short step is enough for
         * thin things such as arrows. */
        const int along = top <= PILE_LOW && step > 0.05f && step > 1.3f * lift ? 1 : 2;
        const float move = along == 1 ? lift : step;
        for (int v = 0; v < packet->vertex_count; ++v)
            world[v * 8 + along] += fminf(move, PILE_REACH);
    }
    (void)pile_clear(pile, world, packet->vertex_count, 1, 1);
    (void)pile_clear(pile, world, packet->vertex_count, 2, 1);
}

/* Add the scanned models that lie on alcove shelves. The recess is part of the
 * wall picture, so each model leans towards the party like an item in flight
 * and is flattened to stand just in front of the wall. */
static int append_alcove_scans(CSB_V22_GLViewportState *state,
    const uint8_t active_palette_rgb6[16][3], CSB_V22_GLActorDraw *draws, int count)
{
    for (int i = 0; i < state->alcove_scan_count && count < CSB_V22_GL_MAX_ACTORS; ++i) {
        const CSB_V22_SceneThing *thing = state->alcove_scans[i].thing;
        CSB_V22_ActorPacket *packet = &state->actor_packets[count];
        const float scale = state->alcove_scans[i].scale / (0.9f / 82.0f);
        float *world, bottom = 9.0f, back = 9.0f;
        memset(&draws[count], 0, sizeof(draws[count]));
        if (viewport_scan_object(state, count, &draws[count], thing->type,
                thing->object_subtype, state->alcove_scans[i].graphic, 1,
                state->alcove_scans[i].mirror, active_palette_rgb6, 0.0f, 0.0f) != 1)
            return -1;
        world = packet->extended_vertices ? state->scan_world[count] : packet->vertices;
        for (int v = 0; v < packet->vertex_count; ++v) {
            bottom = fminf(bottom, world[v * 8 + 1]);
            back = fminf(back, world[v * 8 + 2]);
        }
        for (int v = 0; v < packet->vertex_count; ++v) {
            float *at = world + v * 8;
            at[0] = state->alcove_scans[i].x + scale * at[0];
            /* The eye is above most shelves, which shortens the model. */
            at[1] = state->alcove_scans[i].y + 1.2f * scale * (at[1] - bottom);
            at[2] = state->alcove_scans[i].z + 0.02f +
                0.02f * (float)state->alcove_scans[i].layer + 0.3f * scale * (at[2] - back);
        }
        packet->extended_shape_id ^= 0x40000000u;
        draws[count].recessed = 1;
        draws[count++].actor_key = (((uint32_t)thing->handle & 0x3fffu) << 2) | 1u;
    }
    return count;
}

/* The switch that turns the jointed bodies off also brings back these older
 * looks. */
static int viewport_volumes_enabled(void)
{
    const char *skins = getenv("FIRESTAFF_CREATURE_SKINS");
    return !skins || skins[0];
}

/* A creature that burns or glows lights the dungeon near it, and more so
 * when it strikes. The colors are those of its own fire, in linear light. */
static void viewport_creature_light(CSB_V22_GLVolume *volume)
{
    static const struct { float color[3], rest, strike; } glow[4] = {
        [CSB_V22_VOLUME_FLAME] = {{1.0f, 0.26f, 0.045f}, 0.60f, 0.35f},
        [CSB_V22_VOLUME_SHROUD] = {{1.0f, 0.34f, 0.06f}, 0.16f, 0.24f},
        [CSB_V22_VOLUME_RIFT] = {{0.60f, 0.72f, 1.0f}, 0.12f, 0.45f},
        [CSB_V22_VOLUME_BREATH] = {{1.0f, 0.28f, 0.05f}, 0.0f, 1.10f},
    };
    const int kind = volume->kind;
    float strike = volume->attack;
    if (kind == CSB_V22_VOLUME_BREATH) strike = fmaxf(0.0f, (strike - 0.35f) / 0.65f);
    memcpy(volume->color, glow[kind].color, sizeof(volume->color));
    volume->light = (glow[kind].rest + glow[kind].strike * strike) *
        (0.90f + 0.06f * sinf(volume->seconds * 11.0f) + 0.04f * sinf(volume->seconds * 23.0f));
}

/* The heights are those of the front graphics G608, G617 and G647, on the
 * scale of csb_v22_gl_sculpt.c. */
static void viewport_volume_creature(CSB_V22_GLVolume *volume,
    const CSB_V22_SceneThing *group, int member,
    const CSB_V1_RuntimeProfile *runtime, int zytaz_offset, float x, float z)
{
    static const float pixels[3] = {84.0f, 82.0f, 85.0f};
    const uint32_t key = csb_v22_scene_creature_key(group->handle, member);
    memset(volume, 0, sizeof(*volume));
    volume->kind = csb_v22_gl_volume_kind(group->creature_type);
    volume->foot[0] = x;
    volume->foot[2] = z;
    volume->height = pixels[volume->kind] * 0.9f / 82.0f;
    volume->seconds = csb_v22_sculpt_seconds(runtime->tick_count, key);
    volume->attack = csb_v22_sculpt_strike(key,
        (group->active_aspects[member] & 0x80u) &&
        (volume->kind != CSB_V22_VOLUME_SHROUD || zytaz_offset == 3));
    /* G648 shows the side of a Zytaz as a fainter cloud. */
    volume->strength = zytaz_offset == 1 ? 0.5f : 1.0f;
    /* This scene is exposed brighter than DM1's. Keep the flame black. */
    if (volume->kind == CSB_V22_VOLUME_FLAME) volume->strength = 0.5f;
    viewport_creature_light(volume);
}

/* G599 breathes fire. It starts just under the tip of the nose, the point
 * furthest ahead in the upper part of the body. */
static void viewport_hellhound_breath(CSB_V22_GLViewportState *state, int slot,
    const CSB_V22_SceneThing *group, int member,
    const CSB_V1_RuntimeProfile *runtime)
{
    const uint32_t key = csb_v22_scene_creature_key(group->handle, member);
    const int direction = (group->active_directions >> (member * 2)) & 3;
    const int delta = (runtime->party_dir - direction + 4) & 3;
    const CSB_V22_ActorPacket *packet = &state->actor_packets[slot];
    const float *nose = NULL, ahead_x = delta == 3 ? 1.0f : delta == 1 ? -1.0f : 0.0f;
    CSB_V22_GLVolume *volume = &state->volumes[state->volume_count];
    if (state->volume_count >= CSB_V22_GL_MAX_VOLUMES) return;
    memset(volume, 0, sizeof(*volume));
    volume->attack = csb_v22_sculpt_strike(key, group->active_aspects[member] & 0x80u);
    /* From behind the body hides it. */
    if (delta == 0 || volume->attack < 0.36f || !viewport_volumes_enabled()) return;
    for (int i = 0; i < packet->vertex_count; ++i) {
        const float *v = packet->extended_vertices +
                         (size_t)i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        if (v[1] > 0.38f && (!nose || (delta == 2 ? v[2] > nose[2]
                                       : ahead_x * v[0] > ahead_x * nose[0])))
            nose = v;
    }
    if (!nose) return;
    ++state->volume_count;
    volume->kind = CSB_V22_VOLUME_BREATH;
    volume->height = 1.0f;
    volume->mouth = nose[1] - 0.045f;
    volume->strength = 1.0f;
    volume->seconds = csb_v22_sculpt_seconds(runtime->tick_count, key);
    volume->foot[0] = nose[0] - 0.05f * ahead_x;
    volume->foot[2] = nose[2] - (delta == 2 ? 0.20f : 0.0f);
    volume->aim[0] = delta == 3 ? 0.42f : delta == 1 ? -0.42f : 0.02f;
    volume->aim[1] = delta == 2 ? -0.40f : -0.16f;
    viewport_creature_light(volume);
}

/* A spell in flight (burst 0), an explosion (1) or one around the eye (2),
 * drawn as in DM1 Modern. Both games share
 * the original bitmaps, and the color comes from them. foot is below the
 * middle of the effect. */
static int viewport_spell_volume(CSB_V22_GLViewportState *state, int kind,
    const CSB_V22_ViewportCreatureAspect *aspect, uint32_t key, int burst,
    float x, float y, float z, float size, const CSB_V1_RuntimeProfile *runtime)
{
    CSB_V22_GLVolume *volume = &state->volumes[state->volume_count];
    double sum[3] = {0.0, 0.0, 0.0}, weights = 0.0;
    float strongest = 1.0f;
    if (!viewport_volumes_enabled() || state->volume_count >= CSB_V22_GL_MAX_VOLUMES)
        return 0;
    ++state->volume_count;
    memset(volume, 0, sizeof(*volume));
    for (size_t i = 0; aspect && i < (size_t)aspect->width * aspect->height; ++i) {
        const uint8_t *c = aspect->rgba + i * 4u;
        double weight = c[3] ? 1.0 + c[0] + c[1] + c[2] : 0.0;
        for (int k = 0; k < 3; ++k) sum[k] += weight * c[k];
        weights += weight;
    }
    for (int k = 0; k < 3; ++k) {
        volume->color[k] = weights > 0.0 ? (float)(sum[k] / weights) : 200.0f;
        strongest = fmaxf(strongest, volume->color[k]);
    }
    if (kind == CSB_V22_VOLUME_FIRE) {
        static const float fire[3] = {1.0f, 0.30f, 0.055f};
        memcpy(volume->color, fire, sizeof(fire));
    } else if (kind == CSB_V22_VOLUME_BOLT && !aspect) {
        /* The yellow of the original lightning. */
        static const float bolt[3] = {1.0f, 0.82f, 0.10f};
        memcpy(volume->color, bolt, sizeof(bolt));
    } else if (kind >= CSB_V22_VOLUME_POISON) {
        /* The dark palettes leave these bitmaps almost black. */
        static const float cloud[2][3] = {{0.14f, 0.34f, 0.042f}, {0.23f, 0.21f, 0.18f}};
        const float shade = strongest < 90.0f ? 0.35f :
            strongest > 210.0f ? 0.82f : strongest / 255.0f;
        for (int k = 0; k < 3; ++k)
            volume->color[k] = cloud[kind == CSB_V22_VOLUME_SMOKE][k] * (0.3f + shade);
    } else {
        /* What gives light does not follow the light of the room. */
        const float target = kind <= CSB_V22_VOLUME_SPARKS
            ? 1.0f : fminf(1.0f, strongest * 1.15f / 255.0f);
        for (int k = 0; k < 3; ++k)
            volume->color[k] = viewport_linear(volume->color[k] * target / strongest);
    }
    volume->kind = kind;
    volume->attack = (float)burst;
    volume->strength = 1.0f;
    volume->seconds = csb_v22_sculpt_seconds(runtime->tick_count, key);
    volume->height = size;
    volume->foot[0] = x;
    volume->foot[1] = y - 0.5f * size;
    volume->foot[2] = z;
    /* The lightning in an altar lies close to the stone around it. */
    if (kind == CSB_V22_VOLUME_BOLT && burst)
        volume->light = 0.16f * (0.8f + 0.2f * sinf(volume->seconds * 23.0f));
    else if (kind <= CSB_V22_VOLUME_SPARKS)
        volume->light = (kind == CSB_V22_VOLUME_FIRE ? 1.5f : 0.6f) *
            (burst ? 1.5f : 1.0f) *
            (0.93f + 0.07f * sinf(volume->seconds * 23.0f));
    return 1;
}

/* A burning torch is the scanned torch with a small fire at its head. Returns
 * 0 when either is unavailable, and -1 on failure. */
static int viewport_lit_torch(CSB_V22_GLViewportState *state, int slot,
    CSB_V22_GLActorDraw *draw, uint16_t handle, int native_graphic, int flying,
    int mirror, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3], float x, float z)
{
    const float flicker = csb_v22_torch_flicker(runtime->game_time, handle);
    const CSB_V22_ActorPacket *packet = &state->actor_packets[slot];
    const float side = mirror ? -1.0f : 1.0f;
    const float *vertices;
    float tip = -9.0f, head[3] = {0.0f, 0.0f, 0.0f};
    int scanned, count = 0;
    if (!viewport_volumes_enabled() || state->volume_count >= CSB_V22_GL_MAX_VOLUMES)
        return 0;
    scanned = viewport_scan_object(state, slot, draw, 5, 2, native_graphic, flying,
                                   mirror, active_palette_rgb6, x, z);
    if (scanned != 1) return scanned;
    vertices = csb_v22_actor_packet_vertices(packet);
    for (int i = 0; i < packet->vertex_count; ++i)
        tip = fmaxf(tip, side * vertices[i * 8]);
    for (int i = 0; i < packet->vertex_count; ++i)
        if (side * vertices[i * 8] > tip - 0.07f) {
            for (int k = 0; k < 3; ++k) head[k] += vertices[i * 8 + k];
            ++count;
        }
    for (int k = 0; k < 3; ++k) head[k] /= (float)count;
    if (!viewport_spell_volume(state, CSB_V22_VOLUME_FIRE, NULL, handle, 0, head[0],
                               head[1] + 0.045f, head[2], 0.20f, runtime)) return 0;
    /* The torch lights the scene itself, as the older model does. */
    state->volumes[state->volume_count - 1].light = 0.0f;
    state->torch_fire[slot] = state->volume_count;
    draw->torch_light_position[0] = head[0];
    draw->torch_light_position[1] = head[1] + 0.06f;
    draw->torch_light_position[2] = head[2];
    draw->torch_light_intensity = 0.65f * flicker;
    return 1;
}

/* The F31 source image of an explosion and its shallow silhouette. */
static CSB_V22_ViewportCreatureAspect *explosion_aspect_image(
    CSB_V22_GLViewportState *state, const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette[256][3], int aspect)
{
    CSB_V22_ViewportCreatureAspect *cached =
        aspect < 0 ? NULL : aspect_for_slot(state, 240 + aspect);
    int width, height;
    if (!cached || cached->valid) return cached;
    if (!csb_v22_fmtowns_explosion_aspect_build(
            graphics, graphics_size, palette, aspect,
            cached->rgba, sizeof(cached->rgba), &width, &height) ||
        !csb_v22_mummy_mesh_build(
            cached->rgba, (size_t)width * height * 4u,
            width, height, &cached->mesh)) return NULL;
    /* It is an M614 C15 overlay. V2.2 lifts it around the eye line and
     * scales it relative to the 82-pixel Mummy source. */
    for (int quad = 0; quad < cached->mesh.quad_count; ++quad)
        for (int vertex = 0; vertex < 4; ++vertex) {
            CSB_V22_MummyMeshVertex *point =
                &cached->mesh.quads[quad].vertices[vertex];
            const float scale = (float)height / 82.0f;
            point->x *= scale;
            point->y = point->y * scale + 0.5f - 0.45f * scale;
            point->z *= scale;
        }
    cached->width = width;
    cached->height = height;
    cached->valid = 1;
    return cached;
}

static int viewport_explosion_kind(int aspect)
{
    return aspect == 0 ? CSB_V22_VOLUME_FIRE : aspect == 1 ? CSB_V22_VOLUME_SPARKS :
        aspect == 2 ? CSB_V22_VOLUME_POISON : CSB_V22_VOLUME_SMOKE;
}

static int viewport_actors_full(CSB_V22_GLViewportState *state, int count)
{
    if (count < CSB_V22_GL_MAX_ACTORS) return 0;
    state->actors_full = 1;
    return 1;
}

/* A thrown object without a model of its own for the flight keeps the one it
 * has on the floor, tipped toward the viewer at the height of a throw. */
static void viewport_lift_thrown(CSB_V22_GLViewportState *state,
    CSB_V22_GLActorDraw *draws, int from, int to)
{
    for (; from < to; ++from) {
        CSB_V22_ActorPacket *packet = &state->actor_packets[from];
        float *vertices = packet->extended_vertices
            ? (float *)packet->extended_vertices : packet->vertices;
        float low[2] = {1e9f, 1e9f}, high[2] = {-1e9f, -1e9f};
        for (int i = 0; i < packet->vertex_count; ++i)
            for (int k = 0; k < 2; ++k) {
                low[k] = fminf(low[k], vertices[i * 8 + 1 + k]);
                high[k] = fmaxf(high[k], vertices[i * 8 + 1 + k]);
            }
        const float y = 0.5f * (low[0] + high[0]), z = 0.5f * (low[1] + high[1]);
        for (int i = 0; i < packet->vertex_count; ++i) vertices[i * 8 + 1] -= y;
        for (int i = 0; i < packet->vertex_count; ++i) vertices[i * 8 + 2] -= z;
        transform_object_vertices(vertices, packet->vertex_count, 1, 0.0f, z);
        if (draws[from].torch_light_intensity > 0.0f) {
            float light[8] = {0.0f, draws[from].torch_light_position[1] - y,
                              draws[from].torch_light_position[2] - z};
            transform_object_vertices(light, 1, 1, 0.0f, z);
            if (state->torch_fire[from]) {
                float *foot = state->volumes[state->torch_fire[from] - 1].foot;
                foot[1] += light[1] - draws[from].torch_light_position[1];
                foot[2] += light[2] - draws[from].torch_light_position[2];
            }
            draws[from].torch_light_position[1] = light[1];
            draws[from].torch_light_position[2] = light[2];
        }
    }
}

static int prepare_scene_actors(
    CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const CSB_V22_SceneThings *things,
    const CSB_V22_WideThings *wide, const CSB_V22_WideCells *cells,
    CSB_V22_GLActorDraw draws[CSB_V22_GL_MAX_ACTORS])
{
    CSB_V22_SceneThings resolved;
    uint8_t palette[256][3] = {{0}};
    const uint8_t *graphics;
    size_t graphics_size;
    int pile_ordinals[CSB_V22_SCENE_SNAPSHOT_CELLS][4] = {{0}};
    int wide_pile_ordinals[CSB_V22_WIDE_MAX_CELLS][4] = {{0}};
    int item, count = 0, thrown_from = CSB_V22_GL_MAX_ACTORS;
    if (!state || !profile || !runtime || !draws ||
        (wide ? (!cells || wide->count < 0 ||
                 wide->count > CSB_V22_WIDE_MAX_THINGS) :
         (!things || !csb_v22_scene_things_resolve_active_groups_pc34(
             runtime, things, &resolved)))) return -1;
    memset(draws, 0, CSB_V22_GL_MAX_ACTORS * sizeof(draws[0]));
    csb_v22_sculpt_begin_scene();
    state->volume_count = 0;
    state->pile_count = 0;
    memset(state->torch_fire, 0, sizeof(state->torch_fire));
    state->actors_full = 0;
    graphics = csb_v22_scene_graphics(profile, &graphics_size);
    if (!graphics) return -1;
    if (!state->actor_cache_valid ||
        state->actor_graphics != graphics ||
        state->actor_graphics_size != graphics_size ||
        memcmp(state->actor_palette_rgb6, active_palette_rgb6,
               sizeof(state->actor_palette_rgb6)) != 0) {
        int slot;
        state->tripo_texture_valid = 0;
        state->tripo_golem_texture_valid = 0;
        state->chest_texture_valid = 0;
        memset(state->gem_texture_valid, 0, sizeof(state->gem_texture_valid));
        memset(state->food_texture_valid, 0, sizeof(state->food_texture_valid));
        memset(state->potion_texture_valid, 0, sizeof(state->potion_texture_valid));
        state->scroll_texture_valid = 0;
        memset(state->coin_texture_valid, 0, sizeof(state->coin_texture_valid));
        memset(state->blade_texture_valid, 0, sizeof(state->blade_texture_valid));
        memset(state->weapon_texture_valid, 0, sizeof(state->weapon_texture_valid));
        memset(state->key_texture_valid, 0, sizeof(state->key_texture_valid));
        state->waterskin_texture_valid = 0;
        state->amulet_texture_valid = 0;
        state->wooden_shield_texture_valid = 0;
        memset(state->upright_boots_texture_valid, 0, sizeof(state->upright_boots_texture_valid));
        state->leather_sandals_texture_valid = 0;
        state->torch_texture_valid = 0;
        state->firestaff_texture_valid = 0;
        state->compass_texture_valid = 0;
        state->boulder_texture_valid = 0;
        state->golden_halter_texture_valid = 0;
        state->jeweled_crown_texture_valid = 0;
        state->closed_helmet_texture_valid = 0;
        state->iron_helmet_texture_valid = 0;
        memset(state->woven_robe_texture_valid, 0, sizeof(state->woven_robe_texture_valid));
        memset(state->leather_jerkin_texture_valid, 0, sizeof(state->leather_jerkin_texture_valid));
        state->plate_greaves_texture_valid = 0;
        state->plate_gauntlets_texture_valid = 0;
        state->plate_cuirass_texture_valid = 0;
        state->mail_aketon_texture_valid = 0;
        state->boots_texture_valid[0] = state->boots_texture_valid[1] = 0;
        memset(state->shared_texture_valid, 0, sizeof(state->shared_texture_valid));
        state->rockpile_attack_texture_valid = 0;
        state->viper_front_id = 0;
        state->red_dragon_id = 0;
        for (slot = 0; slot < CSB_V22_VIEWPORT_CREATURE_ASPECTS; ++slot)
            if (state->creature_aspects[slot])
                state->creature_aspects[slot]->valid = 0;
        memcpy(state->actor_palette_rgb6, active_palette_rgb6,
               sizeof(state->actor_palette_rgb6));
        state->actor_graphics = graphics;
        state->actor_graphics_size = graphics_size;
        state->zytaz_back_clear = 0;
        state->actor_cache_valid = 1;
    }
    memcpy(palette, active_palette_rgb6, sizeof(palette[0]) * 16u);
    for (item = 0; item < (wide ? wide->count : resolved.count); ++item) {
        const CSB_V22_SceneThing *group = wide ? &wide->items[item] :
                                                &resolved.items[item];
        int member;
        viewport_lift_thrown(state, draws, thrown_from, count);
        thrown_from = group->type >= 5 && group->type <= 10 &&
                      group->projectile_slot != 0xffffu ? count : CSB_V22_GL_MAX_ACTORS;
        if (group->type >= 5 && group->type <= 10) {
            int native_graphic, slot;
            CSB_V22_ViewportCreatureAspect *cached;
            float actor_x, actor_z;
            int visible, mirror = 0, width, height;
            if (wide) {
                int cell = wide->cell_indices[item];
                if (cell < 0 || cell >= cells->count || group->cell > 3) return -1;
                if (group->type == 8) {
                    static const int depth_view[5] = {0, 3, 6, 11, 11};
                    CSB_V22_WidePotionPlacement placement;
                    int shift_x, shift_y, source_view;
                    if (!csb_v22_wide_potion_placement(wide, item, cells,
                            runtime->party_dir, &placement)) return -1;
                    if (!placement.visible) continue;
                    native_graphic =
                        csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            group->type, group->object_subtype);
                    mirror = 0;
                    actor_x = placement.x;
                    actor_z = placement.z;
                    source_view = group->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE
                        ? depth_view[cells->cells[cell].depth] : group->view_square;
                    if (!csb_v22_scene_floor_pile_shift_pc34(source_view, group->cell,
                            runtime->party_dir, wide_pile_ordinals[cell][group->cell],
                            &shift_x, &shift_y)) return -1;
                    float depth_scale = -actor_z > 0.5f ? -actor_z : 0.5f;
                    actor_x += (float)shift_x * depth_scale * 0.010f;
                    actor_z += (float)shift_y * 0.025f;
                } else {
                    CSB_V22_WideFloorObjectPlacement placement;
                    if (!csb_v22_wide_floor_object_placement(wide, item, cells,
                            runtime->party_dir, wide_pile_ordinals[cell][group->cell],
                            &placement)) return -1;
                    if (!placement.visible) continue;
                    native_graphic = placement.native_graphic;
                    mirror = placement.mirror;
                    actor_x = placement.x;
                    actor_z = placement.z;
                }
                ++wide_pile_ordinals[cell][group->cell];
            } else {
                native_graphic =
                    csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                        group->type, group->object_subtype);
                if (native_graphic < 498 || native_graphic > 583 ||
                    !csb_v22_scene_floor_object_position_pc34(
                        group, runtime->party_dir, native_graphic,
                        &visible, &mirror, &actor_x, &actor_z)) return -1;
                if (!visible) continue;
                {
                    int shift_x, shift_y;
                    int ordinal = pile_ordinals[group->view_square][group->cell]++;
                    float depth_scale = -actor_z > 0.5f ? -actor_z : 0.5f;
                    if (!csb_v22_scene_floor_pile_shift_pc34(
                            group->view_square, group->cell, runtime->party_dir,
                            ordinal, &shift_x, &shift_y)) return -1;
                    actor_x += (float)shift_x * depth_scale * 0.010f;
                    actor_z += (float)shift_y * 0.025f;
                }
            }
            if (thrown_from == count)
                fly_on(state, group, runtime, &actor_x, &actor_z);
            if (viewport_actors_full(state, count)) return -1;
            {
                const int lit = group->type == 5 && group->object_subtype == 2 &&
                    torch_source_lit(runtime, group->handle);
                const int scanned = lit
                    ? viewport_lit_torch(state, count, &draws[count], group->handle,
                          native_graphic, 0, mirror, runtime, active_palette_rgb6,
                          actor_x, actor_z)
                    : viewport_scan_object(state, count, &draws[count],
                          group->type, group->object_subtype, native_graphic, 0, mirror,
                          active_palette_rgb6, actor_x, actor_z);
                if (scanned < 0) return -1;
                if (scanned) {
                    const int flies = thrown_from == count;
                    /* A thing in the air gets its full size on the way. */
                    const float away = fminf(1.0f, fmaxf(0.0f, (-actor_z - 0.25f) / 0.5f));
                    const float scale = flies ? NEAR_ITEM + (1.0f - NEAR_ITEM) * away
                        : group->depth == 0 ? NEAR_ITEM : 1.0f;
                    if (scale < 1.0f && !lit)
                        shrink_near_item(state, count, actor_x, actor_z, scale);
                    if (!lit && !flies) keep_in_square(state, count, actor_x);
                    if (!lit && !flies)
                        place_in_pile(state, count,
                            (wide ? wide->cell_indices[item] : group->view_square) * 4 +
                                group->cell, actor_x, actor_z);
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
            }
            if (group->type == 10 &&
                is_amulet(group->object_subtype, native_graphic)) {
                if (!prepare_amulet_or_skin(state, 0, 0, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 10 && group->object_subtype == 1 &&
                native_graphic == 505) {
                if (!prepare_amulet_or_skin(state, 1, 0,
                        csb_v22_item_is_distant(group->depth,
                            (group->cell - runtime->party_dir + 4) & 3), actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && (native_graphic == 523 || native_graphic == 568)) {
                if (!prepare_woven_robe(state, native_graphic == 568, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && (native_graphic == 522 || native_graphic == 506)) {
                if (!prepare_leather_jerkin(state, native_graphic == 506, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 555) {
                if (!prepare_plate_greaves(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 521) {
                if (!prepare_plate_gauntlets(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 519) {
                if (!prepare_plate_cuirass(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 518) {
                if (!prepare_mail_aketon(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && (native_graphic == 507 || native_graphic == 528)) {
                if (!prepare_boots(state, native_graphic == 528, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && (native_graphic == 556 || native_graphic == 580)) {
                if (!prepare_upright_boots(state, native_graphic == 580, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 554) {
                if (!prepare_leather_sandals(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 583) {
                if (!prepare_golden_halter(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 552) {
                if (!prepare_jeweled_crown(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 551) {
                if (!prepare_closed_helmet(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && native_graphic == 508 &&
                (group->object_subtype == 25 || group->object_subtype == 26 ||
                 group->object_subtype == 27 || group->object_subtype == 36)) {
                if (!prepare_iron_helmet(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 6 && (native_graphic == 509 || native_graphic == 553)) {
                if (!prepare_wooden_shield(state, native_graphic == 553, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 5 && group->object_subtype == 2 &&
                native_graphic == 534) {
                if (!prepare_torch(state, torch_source_lit(runtime, group->handle),
                        0, runtime->game_time, group->handle, actor_x, actor_z, active_palette_rgb6,
                        &state->actor_packets[count], &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            /* ReDMCSB C07 THE FIRESTAFF uses the F31 G538 object aspect. */
            if (group->type == 5 && group->object_subtype == 7 &&
                native_graphic == 538) {
                if (!prepare_firestaff(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            int kind = fixed_item_kind(group->type, group->object_subtype, native_graphic);
            if (kind >= 0) {
                if (!prepare_fixed_item(state, kind, 0,
                        csb_v22_item_is_distant(group->depth,
                            (group->cell - runtime->party_dir + 4) & 3),
                        actor_x, actor_z, active_palette_rgb6,
                        &state->actor_packets[count], &draws[count])) return -1;
                if (mirror && (kind == FIXED_GREEN_BOX || kind == FIXED_BLUE_BOX)) {
                    /* G0209 FLIP_ON_RIGHT applies to the floor pose alone. */
                    CSB_V22_ActorPacket *packet = &state->actor_packets[count];
                    csb_v22_magical_box_mirror(packet->vertices, packet->vertex_count, actor_x);
                    packet->extended_shape_id += 2u;
                }
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 5 && ((group->object_subtype == 31 && native_graphic == 547) ||
                 (group->object_subtype == 32 && native_graphic == 548))) {
                if (!prepare_small_weapon(state, native_graphic == 548, -1,
                        csb_v22_item_is_distant(group->depth,
                            (group->cell - runtime->party_dir + 4) & 3), actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 5 && (native_graphic == 542 || native_graphic == 543 ||
                                      native_graphic == 513 || native_graphic == 544 ||
                                      native_graphic == 545 || native_graphic == 515 ||
                                      native_graphic == 510 || native_graphic == 532)) {
                const int stone = native_graphic == 543;
                const int bow = native_graphic == 513;
                const int crossbow = native_graphic == 544;
                const int slayer = native_graphic == 545;
                const int arrow = native_graphic == 515;
                const int staff = native_graphic == 510;
                const int morningstar = native_graphic == 532;
                const int model = morningstar ? 7 : staff ? 6 : arrow ? 5 : slayer ? 4 : crossbow ? 3 : bow ? 2 : stone;
                CSB_V22_ActorPacket *packet = &state->actor_packets[count];
                if (!prepare_weapon_shape(state, model,
                        csb_v22_item_is_distant(group->depth,
                            (group->cell - runtime->party_dir + 4) & 3), packet)) return -1;
                if (!state->weapon_texture_valid[model]) {
                    int built = morningstar
                        ? csb_v22_morningstar_textures(active_palette_rgb6,
                            state->weapon_color[model], state->weapon_detail[model],
                            sizeof(state->weapon_color[model]))
                        : staff
                        ? csb_v22_staff_textures(active_palette_rgb6,
                            state->weapon_color[model], state->weapon_detail[model],
                            sizeof(state->weapon_color[model]))
                        : (arrow || slayer)
                        ? (slayer ? csb_v22_slayer_textures : csb_v22_arrow_textures)(
                            active_palette_rgb6,
                            state->weapon_color[model], state->weapon_detail[model],
                            sizeof(state->weapon_color[model]))
                        : crossbow
                        ? csb_v22_crossbow_textures(active_palette_rgb6,
                            state->weapon_color[model], state->weapon_detail[model],
                            sizeof(state->weapon_color[model]))
                        : bow
                        ? csb_v22_bow_textures(active_palette_rgb6,
                            state->weapon_color[model], state->weapon_detail[model],
                            sizeof(state->weapon_color[model]))
                        : stone ? csb_v22_stone_club_textures(active_palette_rgb6,
                            state->weapon_color[model], state->weapon_detail[model],
                            sizeof(state->weapon_color[model]))
                        : csb_v22_wood_club_textures(active_palette_rgb6,
                            state->weapon_color[model], state->weapon_detail[model],
                            sizeof(state->weapon_color[model]));
                    if (!built || ++state->next_texture_id == 0) return -1;
                    state->weapon_texture_id[model] = state->next_texture_id;
                    state->weapon_texture_valid[model] = 1;
                }
                for (int vertex = 0; vertex < packet->vertex_count; ++vertex) {
                    packet->vertices[vertex*8] += actor_x;
                    packet->vertices[vertex*8+2] += actor_z;
                }
                draws[count].packet = packet;
                draws[count].rgba = state->weapon_color[model];
                draws[count].rgba_size = sizeof(state->weapon_color[model]);
                draws[count].detail_rgba = state->weapon_detail[model];
                draws[count].detail_size = sizeof(state->weapon_detail[model]);
                draws[count].texture_id = state->weapon_texture_id[model];
                draws[count].width = CSB_V22_CHEST_TEXTURE_WIDTH;
                draws[count].height = CSB_V22_CHEST_TEXTURE_HEIGHT;
                draws[count].metallic = stone ? 0.05f : 0.0f;
                draws[count].metallic_bands = (morningstar || staff || crossbow) ? 6u :
                    (arrow || slayer) ? 2u : 0u;
                draws[count].actor_key = (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            /* Several C05 weapon identities share the same F31 artwork. */
            if (group->type == 5 &&
                (native_graphic == 511 || native_graphic == 516 ||
                 native_graphic == 512)) {
                if (!prepare_blade(state, native_graphic, -1,
                        csb_v22_item_is_distant(group->depth,
                            (group->cell - runtime->party_dir + 4) & 3),
                        actor_x, actor_z, active_palette_rgb6,
                        &state->actor_packets[count], &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 10 && group->object_subtype == 0 &&
                native_graphic == 533) {
                if (!prepare_compass(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            /* ReDMCSB DUNGEON.C object 152 / C25_JUNK_BOULDER, F31 G575. */
            if (group->type == 10 && group->object_subtype == 25 &&
                native_graphic == 575) {
                if (!prepare_boulder(state, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 10 && is_key_aspect(
                    group->object_subtype, native_graphic)) {
                if (!prepare_key_or_scroll(state, 0, group->object_subtype >= 17,
                        0, actor_x, actor_z, active_palette_rgb6,
                        &state->actor_packets[count], &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 10 && is_coin_aspect(
                    group->object_subtype, native_graphic)) {
                if (!prepare_coin_actor(state, group->object_subtype, 0,
                        actor_x, actor_z, active_palette_rgb6,
                        &state->actor_packets[count], &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 7 && group->object_subtype == 0 &&
                native_graphic == 500) {
                if (!prepare_key_or_scroll(state, 1, 0, 0, actor_x, actor_z,
                        active_palette_rgb6, &state->actor_packets[count],
                        &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 8 && group->object_subtype <= 20 &&
                native_graphic == (group->object_subtype <= 5 ? 566 :
                                   group->object_subtype <= 15 ? 501 :
                                   group->object_subtype <= 19 ? 567 : 579)) {
                int variant = group->object_subtype <= 5 ? 3 :
                              group->object_subtype <= 15 ? 0 :
                              group->object_subtype <= 19 ? 1 : 2;
                if (!prepare_potion_actor(state, count, variant,
                        csb_v22_item_is_distant(group->depth, (group->cell - runtime->party_dir + 4) & 3),
                        actor_x, actor_z, 0.0f, (((uint32_t)group->handle & 0x3fffu) << 2) | 1u,
                        active_palette_rgb6, draws)) return -1;
                ++count;
                continue;
            }
            if (group->type == 10 && group->object_subtype >= 29 &&
                group->object_subtype <= 36) {
                static const int graphics[8] = {526,527,524,525,570,569,504,565};
                int food = group->object_subtype - 29;
                if (native_graphic == graphics[food]) {
                    if (!prepare_food_actor(state, count, group->object_subtype, 0,
                            csb_v22_food_uses_distant_model(group->object_subtype, group->depth,
                                (group->cell - runtime->party_dir + 4) & 3),
                            actor_x, actor_z, active_palette_rgb6,
                            &state->actor_packets[count], &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
            }
            if (group->type == 10 && group->object_subtype >= 26 &&
                group->object_subtype <= 28 &&
                native_graphic == (group->object_subtype == 26 ? 502 :
                                   group->object_subtype == 27 ? 559 : 560)) {
                if (!prepare_gem_actor(state, group->object_subtype, 0,
                        actor_x, actor_z, active_palette_rgb6,
                        &state->actor_packets[count], &draws[count])) return -1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (group->type == 9 && group->object_subtype == 0 &&
                native_graphic == 498) {
                const size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
                CSB_V22_ActorPacket *packet = &state->actor_packets[count];
                int distant = csb_v22_item_is_distant(group->depth,
                    (group->cell - runtime->party_dir + 4) & 3);
                int pose = !!mirror + 2*distant, world_pose = -1000 - pose;
                if (!state->chest_templates[pose]) {
                    size_t limit = distant ? CSB_V22_ACTOR_PACKET_MAX_VERTICES * 8u : capacity;
                    state->chest_templates[pose] = malloc(limit * sizeof(float));
                    if (!state->chest_templates[pose] ||
                        !(distant ? csb_v22_distant_chest_build : csb_v22_shared_chest_build)(
                            !!mirror, state->chest_templates[pose], limit, &state->chest_vertex_count[pose])) {
                        free(state->chest_templates[pose]);
                        state->chest_templates[pose] = NULL;
                        return -1;
                    }
                }
                if (!state->chest_texture_valid) {
                    if (!csb_v22_shared_chest_textures(active_palette_rgb6,
                            state->chest_color, state->chest_detail,
                            sizeof(state->chest_color)) ||
                        ++state->next_texture_id == 0) return -1;
                    state->chest_texture_id = state->next_texture_id;
                    state->chest_texture_valid = 1;
                }
                int vertices = state->chest_vertex_count[pose];
                if (distant) {
                    place_small_object(packet, state->chest_templates[pose], vertices,
                                       0, actor_x, actor_z);
                } else {
                    if (!state->tripo_world[count])
                        state->tripo_world[count] = malloc(capacity * sizeof(float));
                    if (!state->tripo_world[count]) return -1;
                    if (state->tripo_world_pose[count] != world_pose ||
                        state->tripo_world_x[count] != actor_x ||
                        state->tripo_world_z[count] != actor_z) {
                        memcpy(state->tripo_world[count], state->chest_templates[pose],
                               (size_t)vertices * 8u * sizeof(float));
                        for (int vertex = 0; vertex < vertices; ++vertex) {
                            state->tripo_world[count][vertex*8] += actor_x;
                            state->tripo_world[count][vertex*8+2] += actor_z;
                        }
                        state->tripo_world_pose[count] = world_pose;
                        state->tripo_world_x[count] = actor_x;
                        state->tripo_world_z[count] = actor_z;
                    }
                    packet->vertex_count = vertices;
                    packet->extended_vertices = state->tripo_world[count];
                }
                packet->extended_shape_id = UINT32_C(0x43485300) + (uint32_t)pose;
                draws[count].packet = packet;
                draws[count].rgba = state->chest_color;
                draws[count].rgba_size = sizeof(state->chest_color);
                draws[count].detail_rgba = state->chest_detail;
                draws[count].detail_size = sizeof(state->chest_detail);
                draws[count].texture_id = state->chest_texture_id;
                draws[count].width = CSB_V22_CHEST_TEXTURE_WIDTH;
                draws[count].height = CSB_V22_CHEST_TEXTURE_HEIGHT;
                /* G498 has brown panels and bright gold fittings. The
                 * upper half of the source color ramp represents metal. */
                draws[count].metallic_bands = 12u;
                draws[count].chest_wood = 1;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            slot = 10 + native_graphic - 498;
            if (mirror) {
                /* ReDMCSB DUNVIEW.C G0209:1424-1510 flags these
                 * three source aspects for a right-side bitmap flip. */
                slot = native_graphic == 498 ? 96 :
                    native_graphic == 562 ? 97 : 98;
            }
            cached = aspect_for_slot(state, slot);
            if (!cached) return -1;
            if (!cached->valid) {
                int quad, vertex;
                if (!csb_v22_fmtowns_floor_object_build(
                        graphics, graphics_size, palette,
                        group->type, group->object_subtype,
                        cached->rgba, sizeof(cached->rgba),
                        &width, &height)) return -1;
                if (mirror)
                    for (int y = 0; y < height; ++y)
                        for (int x = 0; x < width / 2; ++x)
                            for (int component = 0; component < 4;
                                 ++component) {
                                size_t left = ((size_t)y * width + x) * 4u +
                                              component;
                                size_t right = ((size_t)y * width +
                                                width - 1 - x) * 4u +
                                               component;
                                uint8_t hold = cached->rgba[left];
                                cached->rgba[left] = cached->rgba[right];
                                cached->rgba[right] = hold;
                            }
                if (!csb_v22_mummy_mesh_build(
                        cached->rgba, (size_t)width * height * 4u,
                        width, height, &cached->mesh)) return -1;
                /* ReDMCSB DUNVIEW.C F0115:4872-4890 uses the source
                 * object's own bitmap size. Scale its shallow V2.2
                 * silhouette relative to G0219's 82-pixel Mummy. */
                for (quad = 0; quad < cached->mesh.quad_count; ++quad)
                    for (vertex = 0; vertex < 4; ++vertex) {
                        CSB_V22_MummyMeshVertex *point =
                            &cached->mesh.quads[quad].vertices[vertex];
                        float scale = (float)height / 82.0f;
                        point->x *= scale;
                        point->y *= scale;
                        point->z *= scale;
                    }
                cached->width = width;
                cached->height = height;
                cached->valid = 1;
            }
            if (!csb_v22_actor_packet_from_mummy(
                    &cached->mesh, actor_x, actor_z,
                    &state->actor_packets[count])) return -1;
            draws[count].packet = &state->actor_packets[count];
            draws[count].rgba = cached->rgba;
            draws[count].rgba_size =
                (size_t)cached->width * cached->height * 4u;
            draws[count].width = cached->width;
            draws[count].height = cached->height;
            draws[count].actor_key =
                (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
            ++count;
            continue;
        }
        if (group->type == 14) {
            CSB_V1_RuntimeObjectOverlayInfo object;
            if (csb_v22_scene_projectile_object_pc34(group, runtime, &object)) {
                CSB_V22_ViewportCreatureAspect *cached;
                CSB_V22_ActorPacket *packet;
                float actor_x, actor_z;
                int visible, native_graphic, width, height;
                native_graphic =
                    csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                        object.thing_type, object.subtype_index);
                if (native_graphic < 498 || native_graphic > 583) return -1;
                if (wide) {
                    CSB_V22_WideEffectPlacement placement;
                    if (!csb_v22_wide_effect_placement(wide,item,cells,
                            runtime->party_dir,&placement)) return -1;
                    visible=placement.visible;
                    actor_x=placement.x; actor_z=placement.z;
                } else if (!csb_v22_scene_projectile_position_pc34(
                        group, runtime->party_dir, &visible, &actor_x, &actor_z))
                    return -1;
                if (!visible) continue;
                fly_on(state, group, runtime, &actor_x, &actor_z);
                if (viewport_actors_full(state, count)) return -1;
                {
                    const int lit = object.thing_type == 5 && object.subtype_index == 2 &&
                        torch_source_lit(runtime, group->projectile_slot);
                    const int scanned = lit
                        ? viewport_lit_torch(state, count, &draws[count],
                              group->projectile_slot, native_graphic, 1, 0, runtime,
                              active_palette_rgb6, actor_x, actor_z)
                        : viewport_scan_object(state, count, &draws[count],
                              object.thing_type, object.subtype_index, native_graphic, 1, 0,
                              active_palette_rgb6, actor_x, actor_z);
                    if (scanned < 0) return -1;
                    if (scanned) {
                        draws[count].actor_key =
                            (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                        ++count;
                        continue;
                    }
                }
                if ((object.thing_type == 10 && is_key_aspect(
                         object.subtype_index, native_graphic)) ||
                    (object.thing_type == 7 && object.subtype_index == 0 &&
                     native_graphic == 500)) {
                    if (!prepare_key_or_scroll(state, object.thing_type == 7,
                            object.thing_type == 10 && object.subtype_index >= 17,
                            1, actor_x, actor_z, active_palette_rgb6,
                            &state->actor_packets[count], &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && (native_graphic == 523 || native_graphic == 568)) {
                    if (!prepare_woven_robe(state, native_graphic == 568, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && (native_graphic == 522 || native_graphic == 506)) {
                    if (!prepare_leather_jerkin(state, native_graphic == 506, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 555) {
                    if (!prepare_plate_greaves(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 521) {
                    if (!prepare_plate_gauntlets(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 519) {
                    if (!prepare_plate_cuirass(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 518) {
                    if (!prepare_mail_aketon(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && (native_graphic == 507 || native_graphic == 528)) {
                    if (!prepare_boots(state, native_graphic == 528, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && (native_graphic == 556 || native_graphic == 580)) {
                    if (!prepare_upright_boots(state, native_graphic == 580, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 554) {
                    if (!prepare_leather_sandals(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 583) {
                    if (!prepare_golden_halter(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 552) {
                    if (!prepare_jeweled_crown(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 551) {
                    if (!prepare_closed_helmet(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && native_graphic == 508 &&
                    (object.subtype_index == 25 || object.subtype_index == 26 ||
                     object.subtype_index == 27 || object.subtype_index == 36)) {
                    if (!prepare_iron_helmet(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 6 && (native_graphic == 509 || native_graphic == 553)) {
                    if (!prepare_wooden_shield(state, native_graphic == 553, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 10 && object.subtype_index >= 29 &&
                    object.subtype_index <= 36) {
                    static const int graphics[8] = {526,527,524,525,570,569,504,565};
                    if (native_graphic == graphics[object.subtype_index - 29]) {
                        if (!prepare_food_actor(state, count, object.subtype_index, 1,
                                csb_v22_food_uses_distant_model(object.subtype_index, group->depth,
                                    (group->cell - runtime->party_dir + 4) & 3),
                                actor_x, actor_z, active_palette_rgb6,
                                &state->actor_packets[count], &draws[count])) return -1;
                        draws[count].actor_key =
                            (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                        ++count;
                        continue;
                    }
                }
                if (object.thing_type == 10 &&
                    ((object.subtype_index == 1 && native_graphic == 505) ||
                     is_amulet(object.subtype_index, native_graphic))) {
                    if (!prepare_amulet_or_skin(state, object.subtype_index == 1, 1,
                            csb_v22_item_is_distant(group->depth,
                                (group->cell - runtime->party_dir + 4) & 3),
                            actor_x, actor_z, active_palette_rgb6,
                            &state->actor_packets[count], &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 10 && object.subtype_index == 0 &&
                    native_graphic == 533) {
                    if (!prepare_compass(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 10 && object.subtype_index == 25 &&
                    native_graphic == 575) {
                    if (!prepare_boulder(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 10 && object.subtype_index >= 26 &&
                    object.subtype_index <= 28 &&
                    native_graphic == (object.subtype_index == 26 ? 502 :
                        object.subtype_index == 27 ? 559 : 560)) {
                    if (!prepare_gem_actor(state, object.subtype_index, 1,
                            actor_x, actor_z, active_palette_rgb6,
                            &state->actor_packets[count], &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 10 && is_coin_aspect(
                        object.subtype_index, native_graphic)) {
                    if (!prepare_coin_actor(state, object.subtype_index, 1,
                            actor_x, actor_z, active_palette_rgb6,
                            &state->actor_packets[count], &draws[count]))
                        return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 5 && object.subtype_index == 2 &&
                    native_graphic == 534) {
                    if (!prepare_torch(state, torch_source_lit(runtime, group->projectile_slot),
                            1, runtime->game_time, group->projectile_slot,
                            actor_x, actor_z, active_palette_rgb6,
                            &state->actor_packets[count], &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 5 && object.subtype_index == 7 &&
                    native_graphic == 538) {
                    if (!prepare_firestaff(state, 1, actor_x, actor_z,
                            active_palette_rgb6, &state->actor_packets[count],
                            &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                int kind = fixed_item_kind(object.thing_type, object.subtype_index, native_graphic);
                /* Keep the native raster flight path for the other object
                 * aspects. Only use metadata after F0142 resolved it. */
                if (kind == FIXED_ROCK || kind == FIXED_STICK ||
                    kind == FIXED_FLAMITT || kind == FIXED_MACE || kind == FIXED_VORPAL ||
                    kind == FIXED_SERPENT_STAFF || kind == FIXED_SCEPTRE ||
                    kind == FIXED_DRAGON_SPIT || kind == FIXED_HORN ||
                    kind == FIXED_WAND || kind == FIXED_RING || kind == FIXED_COMPLETE_STAFF ||
                    kind == FIXED_MAGNIFIER || kind == FIXED_LOCK_PICKS || kind == FIXED_CHOKER ||
                    kind == FIXED_RABBIT_FOOT || kind == FIXED_ROPE || kind == FIXED_DAWN_MIRROR ||
                    kind == FIXED_MOONSTONE || kind == FIXED_PENDANT ||
                    kind == FIXED_GREEN_BOX || kind == FIXED_BLUE_BOX || kind == FIXED_ASHES ||
                    kind == FIXED_BONES || kind == FIXED_CORBUM) {
                    if (!prepare_fixed_item(state, kind, 1,
                            csb_v22_item_is_distant(group->depth,
                                (group->cell - runtime->party_dir + 4) & 3),
                            actor_x, actor_z, active_palette_rgb6,
                            &state->actor_packets[count], &draws[count])) return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 5 && (native_graphic == 510 ||
                        native_graphic == 532 || native_graphic == 513 ||
                        native_graphic == 544)) {
                    if (!prepare_flying_weapon(state, native_graphic, 0, 0,
                            csb_v22_item_is_distant(group->depth,
                                (group->cell - runtime->party_dir + 4) & 3),
                            actor_x, actor_z, active_palette_rgb6,
                            &state->actor_packets[count], &draws[count]))
                        return -1;
                    draws[count].actor_key =
                        (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                    ++count;
                    continue;
                }
                if (object.thing_type == 8) {
                    int variant = object.subtype_index <= 5 ? 3 :
                                  object.subtype_index <= 15 ? 0 :
                                  object.subtype_index <= 19 ? 1 : 2;
                    float height = (variant == 1 || variant == 3 ? 16.0f : 18.0f) * 0.9f / 82.0f;
                    if (!prepare_potion_actor(state, count, variant,
                            csb_v22_item_is_distant(group->depth,
                                (group->cell - runtime->party_dir + 4) & 3),
                            actor_x, actor_z, 0.5f - height * 0.5f,
                            (((uint32_t)group->handle & 0x3fffu) << 2) | 1u,
                            active_palette_rgb6, draws)) return -1;
                    ++count;
                    continue;
                }
                cached = aspect_for_slot(state, 10 + native_graphic - 498);
                if (!cached) return -1;
                if (!cached->valid) {
                    if (!csb_v22_fmtowns_floor_object_build(
                            graphics, graphics_size, palette, object.thing_type,
                            object.subtype_index, cached->rgba,
                            sizeof(cached->rgba), &width, &height) ||
                        !csb_v22_mummy_mesh_build(cached->rgba,
                            (size_t)width * height * 4u, width, height,
                            &cached->mesh)) return -1;
                    for (int q = 0; q < cached->mesh.quad_count; ++q)
                        for (int v = 0; v < 4; ++v) {
                            CSB_V22_MummyMeshVertex *point =
                                &cached->mesh.quads[q].vertices[v];
                            float scale = (float)height / 82.0f;
                            point->x *= scale;
                            point->y *= scale;
                            point->z *= scale;
                        }
                    cached->width = width;
                    cached->height = height;
                    cached->valid = 1;
                }
                packet = &state->actor_packets[count];
                if (!csb_v22_actor_packet_from_mummy(
                        &cached->mesh, actor_x, actor_z, packet)) return -1;
                /* F0115's positive object-aspect branch centers its
                 * native object bitmap on the projectile zone. */
                float scale = (float)cached->height / 82.0f;
                for (int v = 0; v < packet->vertex_count; ++v)
                    packet->vertices[v * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS + 1]
                        += 0.5f - 0.45f * scale;
                draws[count].packet = packet;
                draws[count].rgba = cached->rgba;
                draws[count].rgba_size = (size_t)cached->width * cached->height * 4u;
                draws[count].width = cached->width;
                draws[count].height = cached->height;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            if (((group->projectile_slot >> 10) & 15u) == 5u) {
                CSB_V22_ViewportCreatureAspect *cached;
                CSB_V22_ActorPacket *packet;
                float actor_x, actor_z;
                int visible, graphic, flags, width, height;
                if (wide) {
                    CSB_V22_WideEffectPlacement placement;
                    if (!csb_v22_wide_effect_placement(wide,item,cells,
                            runtime->party_dir,&placement)) return -1;
                    visible=placement.visible;
                    actor_x=placement.x; actor_z=placement.z;
                } else if (!csb_v22_scene_projectile_position_pc34(
                        group, runtime->party_dir, &visible, &actor_x, &actor_z))
                    return -1;
                if (!visible) continue;
                fly_on(state, group, runtime, &actor_x, &actor_z);
                int image_ok = wide ?
                    csb_v22_scene_weapon_projectile_image_lane_pc34(
                        group,runtime,runtime->party_dir,
                        group->lateral < -2 ? -2 : group->lateral > 2 ? 2 : group->lateral,
                        &graphic,&flags) :
                    csb_v22_scene_weapon_projectile_image_pc34(
                        group,runtime,runtime->party_dir,&graphic,&flags);
                if (!image_ok ||
                    graphic < 454 || graphic >= 482 || flags < 0 || flags > 3 ||
                    viewport_actors_full(state, count)) return -1;
                {
                    CSB_V1_RuntimeObjectOverlayInfo weapon;
                    int direction;
                    if (csb_v1_runtime_object_overlay_info(
                            runtime, group->projectile_slot, &weapon) &&
                        weapon.thing_type == 5 &&
                        csb_v22_scene_projectile_direction_pc34(
                            group, runtime, &direction)) {
                        int floor_graphic =
                            csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                                weapon.thing_type, weapon.subtype_index);
                        if ((weapon.subtype_index == 31 && floor_graphic == 547 &&
                             graphic >= 474 && graphic <= 476) ||
                            (weapon.subtype_index == 32 && floor_graphic == 548 &&
                             graphic >= 480 && graphic <= 481)) {
                            packet = &state->actor_packets[count];
                            if (!prepare_small_weapon(state, floor_graphic == 548,
                                    (direction - runtime->party_dir + 4) & 3,
                                    csb_v22_item_is_distant(group->depth,
                                        (group->cell - runtime->party_dir + 4) & 3),
                                    actor_x, actor_z, active_palette_rgb6,
                                    packet, &draws[count])) return -1;
                            draws[count].actor_key =
                                (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                            ++count;
                            continue;
                        }
                        if ((floor_graphic == 543 && graphic >= 468 && graphic <= 470) ||
                            (floor_graphic == 542 && graphic >= 471 && graphic <= 473)) {
                            packet = &state->actor_packets[count];
                            if (!prepare_flying_weapon(state, floor_graphic, graphic, flags,
                                    csb_v22_item_is_distant(group->depth,
                                        (group->cell - runtime->party_dir + 4) & 3),
                                    actor_x, actor_z, active_palette_rgb6,
                                    packet, &draws[count])) return -1;
                            draws[count].actor_key =
                                (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                            ++count;
                            continue;
                        }
                        int matches = (floor_graphic == 511 && graphic >= 477 && graphic <= 479) ||
                                      (floor_graphic == 516 && graphic >= 457 && graphic <= 459) ||
                                      (floor_graphic == 512 && graphic >= 460 && graphic <= 462);
                        if (matches) {
                            packet = &state->actor_packets[count];
                            if (!prepare_blade(state, floor_graphic,
                                    (direction - runtime->party_dir + 4) & 3,
                                    csb_v22_item_is_distant(group->depth,
                                        (group->cell - runtime->party_dir + 4) & 3),
                                    actor_x, actor_z, active_palette_rgb6,
                                    packet, &draws[count])) return -1;
                            draws[count].actor_key =
                                (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                            ++count;
                            continue;
                        }
                    }
                    if (csb_v1_runtime_object_overlay_info(
                            runtime, group->projectile_slot, &weapon) &&
                        weapon.thing_type == 5 && (weapon.subtype_index == 27 || weapon.subtype_index == 28) &&
                        csb_v22_scene_projectile_direction_pc34(
                            group, runtime, &direction)) {
                        packet = &state->actor_packets[count];
                        if (!prepare_flying_arrow(state, packet,
                                weapon.subtype_index == 28, (direction-runtime->party_dir+4)&3,
                                csb_v22_item_is_distant(group->depth,
                                    (group->cell - runtime->party_dir + 4) & 3),
                                actor_x, actor_z, active_palette_rgb6,
                                &draws[count])) return -1;
                        draws[count].actor_key =
                            (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                        ++count;
                        continue;
                    }
                }
                if (!(cached = aspect_for_slot(state,
                        284 + (graphic - 454) * 4 + flags))) return -1;
                if (!cached->valid) {
                    if (!csb_v22_fmtowns_weapon_projectile_build(
                            graphics, graphics_size, palette, graphic,
                            cached->rgba, sizeof(cached->rgba), &width, &height))
                        return -1;
                    for (int y = 0; y < height; ++y)
                        for (int x = 0; x < width; ++x) {
                            int sx = flags & 1 ? width - 1 - x : x;
                            int sy = flags & 2 ? height - 1 - y : y;
                            size_t a = ((size_t)y * width + x) * 4u;
                            size_t b = ((size_t)sy * width + sx) * 4u;
                            if (a < b) for (int c = 0; c < 4; ++c) {
                                uint8_t t = cached->rgba[a+c];
                                cached->rgba[a+c] = cached->rgba[b+c];
                                cached->rgba[b+c] = t;
                            }
                        }
                    if (!csb_v22_mummy_mesh_build(cached->rgba,
                            (size_t)width * height * 4u, width, height, &cached->mesh))
                        return -1;
                    for (int q = 0; q < cached->mesh.quad_count; ++q)
                        for (int v = 0; v < 4; ++v) {
                            CSB_V22_MummyMeshVertex *point =
                                &cached->mesh.quads[q].vertices[v];
                            float scale = (float)height / 82.0f;
                            point->x *= scale;
                            point->y *= scale;
                            point->z *= scale;
                        }
                    cached->width = width;
                    cached->height = height;
                    cached->valid = 1;
                }
                packet = &state->actor_packets[count];
                if (!csb_v22_actor_packet_from_mummy(
                        &cached->mesh, actor_x, actor_z, packet)) return -1;
                float scale = (float)cached->height / 82.0f;
                for (int v = 0; v < packet->vertex_count; ++v)
                    packet->vertices[v * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS + 1]
                        += 0.5f - 0.45f * scale;
                draws[count].packet = packet;
                draws[count].rgba = cached->rgba;
                draws[count].rgba_size = (size_t)cached->width * cached->height * 4u;
                draws[count].width = cached->width;
                draws[count].height = cached->height;
                draws[count].actor_key =
                    (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
                ++count;
                continue;
            }
            CSB_V22_ViewportCreatureAspect *cached;
            float actor_x, actor_z;
            int visible, width, height, quad, vertex, aspect_slot;
            int image_delta = 0, flip_horizontal = 0;
            aspect_slot = group->projectile_slot == 0xff80u ? 244 :
                group->projectile_slot == 0xff83u ||
                group->projectile_slot == 0xff84u ? 245 :
                group->projectile_slot == 0xff81u ? 246 :
                group->projectile_slot == 0xff86u ||
                group->projectile_slot == 0xff87u ? 247 : -1;
            if (group->projectile_slot == 0xff82u) {
                /* The volume takes only its color from the image. */
                if (!csb_v22_scene_lightning_image_pc34(
                        group, runtime, runtime->party_dir,
                        &image_delta, &flip_horizontal) &&
                    !viewport_volumes_enabled()) return -1;
                aspect_slot = 248 + image_delta * 2 + flip_horizontal;
            }
            if (aspect_slot < 0) return -1;
            if (wide) {
                CSB_V22_WideEffectPlacement placement;
                if (!csb_v22_wide_effect_placement(wide,item,cells,
                        runtime->party_dir,&placement)) return -1;
                visible=placement.visible;
                actor_x=placement.x; actor_z=placement.z;
            } else if (!csb_v22_scene_projectile_position_pc34(
                    group, runtime->party_dir, &visible,
                    &actor_x, &actor_z)) return -1;
            if (!visible) continue;
            fly_on(state, group, runtime, &actor_x, &actor_z);
            if (viewport_actors_full(state, count) ||
                !(cached = aspect_for_slot(state, aspect_slot))) return -1;
            if (!cached->valid) {
                if (!(group->projectile_slot == 0xff82u ?
                      csb_v22_fmtowns_lightning_projectile_build(
                          graphics, graphics_size, palette, image_delta,
                          cached->rgba, sizeof(cached->rgba),
                          &width, &height) :
                      csb_v22_fmtowns_pseudo_projectile_build(
                          graphics, graphics_size, palette,
                          group->projectile_slot,
                          cached->rgba, sizeof(cached->rgba),
                          &width, &height))) return -1;
                if (flip_horizontal)
                    for (int y = 0; y < height; ++y)
                        for (int x = 0; x < width / 2; ++x)
                            for (int component = 0; component < 4;
                                 ++component) {
                                size_t left = ((size_t)y * width + x) * 4u +
                                              component;
                                size_t right = ((size_t)y * width +
                                                width - 1 - x) * 4u +
                                               component;
                                uint8_t hold = cached->rgba[left];
                                cached->rgba[left] = cached->rgba[right];
                                cached->rgba[right] = hold;
                            }
                if (!csb_v22_mummy_mesh_build(
                        cached->rgba, (size_t)width * height * 4u,
                        width, height, &cached->mesh)) return -1;
                /* ReDMCSB DUNGEON.C F0142:1165-1218 and DUNVIEW.C
                 * G0210:1511-1527 select source pseudo-Thing images.
                 * V2.2 positions its shallow mesh around eye height. */
                for (quad = 0; quad < cached->mesh.quad_count; ++quad)
                    for (vertex = 0; vertex < 4; ++vertex) {
                        CSB_V22_MummyMeshVertex *point =
                            &cached->mesh.quads[quad].vertices[vertex];
                        float scale = (float)height / 82.0f;
                        point->x *= scale;
                        point->y = point->y * scale +
                            0.5f - 0.45f * scale;
                        point->z *= scale;
                    }
                cached->width = width;
                cached->height = height;
                cached->valid = 1;
            }
            if (viewport_spell_volume(state,
                    group->projectile_slot == 0xff80u ? CSB_V22_VOLUME_FIRE :
                    group->projectile_slot == 0xff82u ? CSB_V22_VOLUME_BOLT :
                    group->projectile_slot == 0xff81u ? CSB_V22_VOLUME_SLIME :
                                                        CSB_V22_VOLUME_MAGIC,
                    cached, group->handle, 0, actor_x, 0.5f, actor_z,
                    (group->projectile_slot == 0xff80u ||
                     group->projectile_slot == 0xff81u ? 1.6f : 2.3f) *
                    (float)cached->height / 82.0f *
                    (float)(group->projectile_kinetic_energy < 95u ? 96u :
                        (unsigned)group->projectile_kinetic_energy + 1u) / 256.0f,
                    runtime))
                continue;
            if (!csb_v22_actor_packet_from_mummy(
                    &cached->mesh, actor_x, actor_z,
                    &state->actor_packets[count])) return -1;
            {
                /* ReDMCSB DUNVIEW.C F0115:5691-5719 scales these
                 * 0x0100 aspects with max(96, KineticEnergy+1)/256.
                 * The 3D projection
                 * supplies distance scale, so apply only this factor. */
                float energy_scale =
                    (float)(group->projectile_kinetic_energy < 95u ?
                            96u : (unsigned)group->projectile_kinetic_energy + 1u)
                    / 256.0f;
                CSB_V22_ActorPacket *packet = &state->actor_packets[count];
                for (vertex = 0; vertex < packet->vertex_count; ++vertex) {
                    float *point = packet->vertices +
                        vertex * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                    point[0] = actor_x + (point[0] - actor_x) * energy_scale;
                    point[1] = 0.5f + (point[1] - 0.5f) * energy_scale;
                    point[2] = actor_z + (point[2] - actor_z) * energy_scale;
                }
            }
            draws[count].packet = &state->actor_packets[count];
            draws[count].rgba = cached->rgba;
            draws[count].rgba_size =
                (size_t)cached->width * cached->height * 4u;
            draws[count].width = cached->width;
            draws[count].height = cached->height;
            draws[count].actor_key =
                (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
            ++count;
            continue;
        }
        if (group->type == 15) {
            CSB_V22_ViewportCreatureAspect *cached;
            float actor_x, actor_z;
            int visible, aspect;
            /* ReDMCSB DUNVIEW.C F0115:6025-6054 uses M636's source
             * explosion-pattern bitmap at D0C, not M614's image. */
            int wide_scale=0, wide_depth=-1;
            if (wide) {
                CSB_V22_WideEffectPlacement placement;
                if (!csb_v22_wide_effect_placement(wide,item,cells,
                        runtime->party_dir,&placement)) return -1;
                if (!placement.visible) continue;
                visible=placement.visible;
                actor_x=placement.x; actor_z=placement.z;
                wide_scale=placement.explosion_scale;
                wide_depth=cells->cells[wide->cell_indices[item]].depth;
            } else {
                if (group->view_square == 0) return -1;
                if (!csb_v22_scene_explosion_position_pc34(
                        group, runtime->party_dir, &visible,
                        &actor_x, &actor_z)) return -1;
                if (!visible) continue;
            }
            /* ReDMCSB DUNVIEW.C F0115:5955-5964,6020 selects the
             * fire/spell/poison/smoke image. Other families need their
             * own source palette and timing rules before admission. */
            aspect = f31_explosion_aspect(group->explosion_type);
            if (viewport_actors_full(state, count) ||
                !(cached = explosion_aspect_image(state, graphics, graphics_size,
                      palette, aspect))) return -1;
            {
                const int depth = wide ? (wide_depth < 2 ? 1 : wide_depth) :
                    group->view_square <= 5 ? 1 : group->view_square <= 10 ? 2 : 3;
                const float base = depth == 1 ? 32.0f : depth == 2 ? 21.0f : 14.0f;
                const int scale = wide ? wide_scale
                                       : csb_v22_scene_explosion_scale_pc34(group);
                if (viewport_spell_volume(state, viewport_explosion_kind(aspect),
                        cached, group->handle, 1, actor_x, 0.5f, actor_z,
                        1.6f * (float)cached->height / 82.0f * (float)scale / base,
                        runtime))
                    continue;
            }
            if (!csb_v22_actor_packet_from_mummy(
                    &cached->mesh, actor_x, actor_z,
                    &state->actor_packets[count])) return -1;
            {
                /* F0115 scales C15 images by attack and source view depth.
                 * The scene projection supplies distance. Apply the source
                 * size ratio around the effect's center in world space. */
                int vertex;
                int source_scale = wide ? wide_scale : csb_v22_scene_explosion_scale_pc34(group);
                int depth = wide ? (wide_depth < 2 ? 1 : wide_depth) :
                            group->view_square <= 5 ? 1 :
                            group->view_square <= 10 ? 2 : 3;
                float base = depth == 1 ? 32.0f : depth == 2 ? 21.0f : 14.0f;
                float factor = (float)source_scale / base;
                CSB_V22_ActorPacket *packet = &state->actor_packets[count];
                if (!source_scale) return -1;
                for (vertex = 0; vertex < packet->vertex_count; ++vertex) {
                    float *point = packet->vertices +
                        vertex * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                    point[0] = actor_x + (point[0] - actor_x) * factor;
                    point[1] = 0.5f + (point[1] - 0.5f) * factor;
                    point[2] = actor_z + (point[2] - actor_z) * factor;
                }
            }
            draws[count].packet = &state->actor_packets[count];
            draws[count].rgba = cached->rgba;
            draws[count].rgba_size =
                (size_t)cached->width * cached->height * 4u;
            draws[count].width = cached->width;
            draws[count].height = cached->height;
            draws[count].actor_key =
                (((uint32_t)group->handle & 0x3fffu) << 2) | 1u;
            ++count;
            continue;
        }
        /* F0115 draws many Thing classes. Until each class has source
         * geometry, refuse the complete frame instead of omitting it. */
        if (group->type != 4 ||
            (group->creature_type != 10 && group->creature_type != 7 &&
             group->creature_type != 6 && group->creature_type != 8 &&
             group->creature_type != 12 && group->creature_type != 9 &&
             group->creature_type != 11 && group->creature_type != 13 &&
             group->creature_type != 14 && group->creature_type != 15 &&
             group->creature_type != 16 && group->creature_type != 17 &&
             group->creature_type != 18 && group->creature_type != 20 &&
             group->creature_type != 21 && group->creature_type != 22 &&
             group->creature_type != 23 && group->creature_type != 24 &&
             group->creature_type != 26 && group->creature_type != 0 &&
             group->creature_type != 1 && group->creature_type != 2 &&
             group->creature_type != 3 && group->creature_type != 4 &&
             group->creature_type != 5 && group->creature_type != 19 &&
             group->creature_type != 25) ||
            !group->active_group_resolved) return -1;
        for (member = 0; member < group->creature_count; ++member) {
            CSB_V22_F31_MummyAspect aspect;
            CSB_V22_F31_RockpileAspect rock_aspect;
            CSB_V22_F31_ScreamerAspect screamer_aspect;
            CSB_V22_F31_GhostAspect ghost_aspect;
            CSB_V22_F31_SkeletonAspect skeleton_aspect;
            CSB_V22_F31_StoneGolemAspect golem_aspect;
            CSB_V22_F31_BlackFlameAspect flame_aspect;
            CSB_V22_F31_CouatlAspect couatl_aspect;
            CSB_V22_F31_VexirkAspect vexirk_aspect;
            CSB_V22_F31_MagentaWormAspect worm_aspect;
            CSB_V22_F31_TrolinAspect trolin_aspect;
            CSB_V22_F31_GiantWaspAspect wasp_aspect;
            CSB_V22_F31_AnimatedArmourAspect armour_aspect;
            CSB_V22_F31_WaterElementalAspect water_aspect;
            CSB_V22_F31_OituAspect oitu_aspect;
            CSB_V22_F31_DemonAspect demon_aspect;
            CSB_V22_F31_LordChaosAspect chaos_aspect;
            CSB_V22_F31_RedDragonAspect dragon_aspect;
            CSB_V22_F31_GreyLordAspect grey_aspect;
            CSB_V22_F31_GiantScorpionAspect scorpion_aspect;
            CSB_V22_F31_SwampSlimeAspect slime_aspect;
            CSB_V22_F31_GigglerAspect giggler_aspect;
            CSB_V22_F31_WizardEyeAspect eye_aspect;
            CSB_V22_F31_PainRatAspect rat_aspect;
            int mirror = 0, slot, width, height, x, y, visible;
            float actor_x, actor_z;
            CSB_V22_ViewportCreatureAspect *cached;
            uint8_t *rgba;
            if (!viewport_creature_visible(group, runtime->party_dir, member,
                    wide, cells, item, &visible)) return -1;
            if (!visible) {
                const CSB_V22_WalkPlace stands = walk_place(group, member, runtime);
                if (!viewport_creature_position(group, runtime->party_dir, member,
                        wide, cells, item, &actor_x, &actor_z)) return -1;
                if (!csb_v22_creature_walk_hidden(&state->walk, &stands,
                                                  actor_x, actor_z)) continue;
            }
            int zytaz_offset = -1;
            if (group->creature_type == 19) {
                /* G0243:718, F0115:5321-5360,5465-5468. Side and
                 * rear precede attack. Separate all reflected poses. */
                int direction = (group->active_directions >> (member * 2)) & 3;
                CSB_V1_FmtownsF0115AspectPlan plan = csb_v1_fmtowns_f0115_aspect_plan(
                    0xe23d, runtime->party_dir, direction, group->active_aspects[member]);
                zytaz_offset = plan.bitmap_offset;
                mirror = plan.mirror;
                if (zytaz_offset == 2) {
                    /* Verify G649 before skipping it. An invisible actor
                     * must use no draw slot and cast no shadow. */
                    if (!state->zytaz_back_clear) {
                        uint8_t back[3*3*4];
                        if (!csb_v22_fmtowns_zytaz_aspect_build(
                                graphics, graphics_size, palette, 2, back,
                                sizeof(back), &width, &height) ||
                            width != 3 || height != 3) return -1;
                        for (int i = 0; i < 9; ++i)
                            if (back[i*4+3]) return -1;
                        state->zytaz_back_clear = 1;
                    }
                    continue;
                }
            }
            if (csb_v22_gl_volume_kind(group->creature_type) >= 0 &&
                viewport_volumes_enabled()) {
                if (state->volume_count >= CSB_V22_GL_MAX_VOLUMES) continue;
                if (!viewport_creature_position(group, runtime->party_dir, member,
                        wide, cells, item, &actor_x, &actor_z)) return -1;
                const CSB_V22_WalkPlace stands = walk_place(group, member, runtime);
                float angle = 0.0f;
                csb_v22_creature_walk(&state->walk, &stands, &actor_x, &actor_z, &angle);
                viewport_volume_creature(&state->volumes[state->volume_count++],
                    group, member, runtime, zytaz_offset, actor_x, actor_z);
                continue;
            }
            if (viewport_actors_full(state, count)) return -1;
            if (csb_v22_sculpt_file(group->creature_type) >= 0) {
                if (!viewport_creature_position(group, runtime->party_dir, member,
                        wide, cells, item, &actor_x, &actor_z)) return -1;
                int placed = viewport_sculpt_creature(state, count, &draws[count],
                    group, member, runtime, active_palette_rgb6, actor_x, actor_z);
                if (placed < 0) return -1;
                if (placed) {
                    if (group->creature_type == 4)
                        viewport_hellhound_breath(state, count, group, member,
                                                  runtime);
                    if (group->creature_type == 14 &&
                        (group->active_aspects[member] & 0x80u))
                        viewport_cast_light(&draws[count], active_palette_rgb6,
                                            actor_x, actor_z);
                    ++count;
                    continue;
                }
            }
            if (csb_v22_shared_creature_index(group->creature_type) >= 0) {
                int direction = (group->active_directions >> (member * 2)) & 3;
                int delta = (runtime->party_dir - direction + 4) & 3;
                int asset = csb_v22_shared_creature_index(group->creature_type);
                int attack, pose, vertex_count, reflect, world_pose;
                size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES *
                                  CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                CSB_V22_ActorPacket *packet = &state->actor_packets[count];
                switch (group->creature_type) {
                case 0:
                    if (!csb_v22_giant_scorpion_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &scorpion_aspect, &mirror)) return -1;
                    attack = scorpion_aspect == CSB_V22_F31_GIANT_SCORPION_ATTACK;
                    break;
                case 1:
                    if (!csb_v22_swamp_slime_aspect_for_group_pc34(group,
                        member, &slime_aspect, &mirror)) return -1;
                    attack = slime_aspect == CSB_V22_F31_SWAMP_SLIME_ATTACK;
                    /* G0243:675 has no side or rear. Cache only the two
                     * source poses, keeping the mirror flag independent. */
                    delta = 2;
                    break;
                case 2:
                    if (!csb_v22_giggler_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &giggler_aspect, &mirror)) return -1;
                    attack = 0;
                    break;
                case 3:
                    if (!csb_v22_wizard_eye_aspect_for_group_pc34(group,
                        member, &eye_aspect, &mirror)) return -1;
                    attack = eye_aspect == CSB_V22_F31_WIZARD_EYE_ATTACK;
                    /* G0243:682 has only front and attack. */
                    delta = 2;
                    break;
                case 4:
                    if (!csb_v22_pain_rat_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &rat_aspect, &mirror)) return -1;
                    attack = rat_aspect == CSB_V22_F31_PAIN_RAT_ATTACK;
                    break;
                case 6:
                    if (!csb_v22_screamer_aspect_for_group_pc34(group,
                        member, &screamer_aspect, &mirror)) return -1;
                    attack = screamer_aspect == CSB_V22_F31_SCREAMER_ATTACK;
                    delta = 2;
                    break;
                case 7:
                    if (!csb_v22_rockpile_aspect_for_group_pc34(group,
                        member, &rock_aspect, &mirror)) return -1;
                    attack = rock_aspect == CSB_V22_F31_ROCKPILE_ATTACK;
                    break;
                case 8:
                    if (!csb_v22_ghost_aspect_for_group_pc34(group,
                        member, &ghost_aspect, &mirror)) return -1;
                    attack = ghost_aspect == CSB_V22_F31_GHOST_ATTACK;
                    break;
                case 11:
                    if (!csb_v22_black_flame_aspect_for_group_pc34(group,
                        member, &flame_aspect, &mirror)) return -1;
                    attack = flame_aspect == CSB_V22_F31_BLACK_FLAME_ATTACK;
                    break;
                case 13:
                    if (!csb_v22_couatl_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &couatl_aspect, &mirror)) return -1;
                    attack = couatl_aspect == CSB_V22_F31_COUATL_ATTACK;
                    break;
                case 14:
                    if (!csb_v22_vexirk_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &vexirk_aspect, &mirror)) return -1;
                    attack = vexirk_aspect == CSB_V22_F31_VEXIRK_ATTACK;
                    break;
                case 15:
                    if (!csb_v22_magenta_worm_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &worm_aspect, &mirror)) return -1;
                    attack = worm_aspect == CSB_V22_F31_MAGENTA_WORM_ATTACK;
                    break;
                case 16:
                    if (!csb_v22_trolin_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &trolin_aspect, &mirror)) return -1;
                    attack = trolin_aspect == CSB_V22_F31_TROLIN_ATTACK;
                    break;
                case 17:
                    if (!csb_v22_giant_wasp_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &wasp_aspect, &mirror)) return -1;
                    attack = wasp_aspect == CSB_V22_F31_GIANT_WASP_ATTACK;
                    break;
                case 20:
                    if (!csb_v22_water_elemental_aspect_for_group_pc34(group,
                        member, &water_aspect, &mirror)) return -1;
                    attack = water_aspect == CSB_V22_F31_WATER_ELEMENTAL_ATTACK;
                    break;
                case 21:
                    if (!csb_v22_oitu_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &oitu_aspect, &mirror)) return -1;
                    attack = oitu_aspect == CSB_V22_F31_OITU_ATTACK;
                    break;
                case 22:
                    if (!csb_v22_demon_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &demon_aspect, &mirror)) return -1;
                    attack = demon_aspect == CSB_V22_F31_DEMON_ATTACK;
                    break;
                case 23:
                    if (!csb_v22_lord_chaos_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &chaos_aspect, &mirror)) return -1;
                    attack = chaos_aspect == CSB_V22_F31_LORD_CHAOS_ATTACK;
                    break;
                case 26:
                    if (!csb_v22_grey_lord_aspect_for_group_pc34(group,
                        member, &grey_aspect, &mirror)) return -1;
                    attack = 0;
                    break;
                default:
                    if (!csb_v22_red_dragon_aspect_for_group_pc34(group,
                        runtime->party_dir, member, &dragon_aspect, &mirror)) return -1;
                    attack = dragon_aspect == CSB_V22_F31_RED_DRAGON_ATTACK;
                    break;
                }
                pose = asset * 8 + delta * 2 + attack;
                /* Preserve explicit front and attack flips. C00, C02, C04, C13, C15, C16,
                 * C17, C21, C22, C23 and C24 also reflect the side at delta 1. */
                reflect = !!mirror && (group->creature_type == 0 ||
                                       group->creature_type == 1 ||
                                       group->creature_type == 2 ||
                                       group->creature_type == 3 ||
                                       group->creature_type == 4 ||
                                       group->creature_type == 6 ||
                                       group->creature_type == 7 ||
                                       group->creature_type == 8 ||
                                       group->creature_type == 11 ||
                                       group->creature_type == 13 ||
                                       (group->creature_type == 14 && attack) ||
                                       group->creature_type == 15 ||
                                       group->creature_type == 16 ||
                                       group->creature_type == 17 ||
                                       group->creature_type == 20 ||
                                       (group->creature_type == 21 && (delta & 1)) ||
                                       group->creature_type == 22 ||
                                       group->creature_type == 23 ||
                                       group->creature_type == 24);
                /* The G665 fit is expressed in source image coordinates.
                 * The shared mesh's +X projects to screen left, so its
                 * resting front needs one basis reflection before F0115's
                 * optional bitmap reflection is applied. */
                if (group->creature_type == 24 && delta == 2 && !attack)
                    reflect = !reflect;
                /* G630 spans 64 pixels. Only the casting pose extends
                 * beyond a quarter square (DUNGEON.C G0243:708). */
                const int packed_cast = group->creature_type == 14 && attack &&
                                        group->active_cells != 0xffu;
                const int quarter = csb_v22_scene_needs_quarter_fit(group);
                /* Distinguish the fitted copy in both world and GPU caches. */
                const int variant = quarter || packed_cast ? 0x20000 : 0;
                world_pose = reflect ? -(17 + pose + variant) : 17 + pose + variant;
                if (!state->shared_templates[pose]) {
                    state->shared_templates[pose] = (float *)malloc(
                        capacity * sizeof(float));
                    if (!state->shared_templates[pose] ||
                        !csb_v22_shared_creature_build(group->creature_type,
                            delta, attack, state->shared_templates[pose],
                            capacity, &state->shared_vertex_count[pose]) ||
                        (group->creature_type == 15 &&
                         !csb_v22_scene_fit_worm_template(state->shared_templates[pose],
                             state->shared_vertex_count[pose], delta))) {
                        free(state->shared_templates[pose]);
                        state->shared_templates[pose] = NULL;
                        return -1;
                    }
                }
                const int viper_front = group->creature_type == 22 && delta == 2 && !attack;
                const int red_dragon = group->creature_type == 24;
                if (!viper_front && !red_dragon && !state->shared_texture_valid[asset]) {
                    if (!state->shared_rgba[asset])
                        state->shared_rgba[asset] = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->shared_rgba[asset]) return -1;
                    if (!csb_v22_shared_creature_texture(group->creature_type,
                            active_palette_rgb6,
                            state->shared_rgba[asset],
                            CSB_V22_SHARED_TEXTURE_BYTES)) return -1;
                    if (++state->next_texture_id == 0) return -1;
                    state->shared_texture_id[asset] = state->next_texture_id;
                    state->shared_texture_valid[asset] = 1;
                }
                if (group->creature_type == 7 && attack &&
                    !state->rockpile_attack_texture_valid) {
                    if (!state->rockpile_attack_rgba)
                        state->rockpile_attack_rgba = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->rockpile_attack_rgba ||
                        !csb_v22_rockpile_attack_texture(active_palette_rgb6,
                            state->rockpile_attack_rgba, CSB_V22_SHARED_TEXTURE_BYTES) ||
                        ++state->next_texture_id == 0) return -1;
                    state->rockpile_attack_texture_id = state->next_texture_id;
                    state->rockpile_attack_texture_valid = 1;
                }
                if (group->creature_type == 7 && !state->rockpile_detail) {
                    state->rockpile_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->rockpile_detail ||
                        !csb_v22_rockpile_detail(state->rockpile_detail,
                            CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->rockpile_detail);
                        state->rockpile_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 0 && !state->scorpion_detail) {
                    state->scorpion_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->scorpion_detail ||
                        !csb_v22_scorpion_detail(state->scorpion_detail,
                                             CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->scorpion_detail);
                        state->scorpion_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 1 && !state->slime_devil_detail) {
                    state->slime_devil_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->slime_devil_detail ||
                        !csb_v22_slime_devil_detail(state->slime_devil_detail,
                                             CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->slime_devil_detail);
                        state->slime_devil_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 3 && !state->flying_eye_detail) {
                    state->flying_eye_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->flying_eye_detail ||
                        !csb_v22_flying_eye_detail(state->flying_eye_detail,
                                             CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->flying_eye_detail);
                        state->flying_eye_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 4 && !state->hellhound_detail) {
                    state->hellhound_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->hellhound_detail ||
                        !csb_v22_hellhound_detail(state->hellhound_detail,
                                             CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->hellhound_detail);
                        state->hellhound_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 6 && !state->screamer_detail) {
                    state->screamer_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->screamer_detail ||
                        !csb_v22_screamer_detail(state->screamer_detail,
                                                CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->screamer_detail);
                        state->screamer_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 14 && !state->vexirk_detail) {
                    state->vexirk_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->vexirk_detail ||
                        !csb_v22_vexirk_detail(state->vexirk_detail,
                                              CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->vexirk_detail);
                        state->vexirk_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 16 && !state->ant_man_detail) {
                    state->ant_man_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->ant_man_detail ||
                        !csb_v22_ant_man_detail(state->ant_man_detail,
                                             CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->ant_man_detail);
                        state->ant_man_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 20 && !state->water_elemental_detail) {
                    state->water_elemental_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->water_elemental_detail ||
                        !csb_v22_water_elemental_detail(
                            state->water_elemental_detail, CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->water_elemental_detail);
                        state->water_elemental_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 22 && !viper_front && !state->viper_demon_detail) {
                    state->viper_demon_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->viper_demon_detail ||
                        !csb_v22_viper_demon_detail(state->viper_demon_detail,
                                             CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->viper_demon_detail);
                        state->viper_demon_detail = NULL;
                        return -1;
                    }
                }
                if (group->creature_type == 21 && !state->oitu_detail) {
                    state->oitu_detail = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
                    if (!state->oitu_detail ||
                        !csb_v22_oitu_detail(state->oitu_detail,
                                             CSB_V22_SHARED_TEXTURE_BYTES)) {
                        free(state->oitu_detail);
                        state->oitu_detail = NULL;
                        return -1;
                    }
                }
                if (!viewport_creature_position(group, runtime->party_dir, member,
                        wide, cells, item, &actor_x, &actor_z)) return -1;
                /* Each of G588/589 uses one centered source rectangle in
                 * every direction. DUNVIEW.C G0219:1628 and G0224:1844
                 * select coordinate set 0. Fit the G588 D1C floor contact
                 * and height under the wall-calibrated projection. */
                const int slime_fit = group->creature_type == 1 &&
                                      group->active_cells == 0xffu;
                if (slime_fit) actor_z += 0.166f;
                vertex_count = state->shared_vertex_count[pose];
                if (!state->tripo_world[count])
                    state->tripo_world[count] = (float *)malloc(
                        capacity * sizeof(float));
                if (!state->tripo_world[count]) return -1;
                if (state->tripo_world_pose[count] != world_pose ||
                    state->tripo_world_x[count] != actor_x ||
                    state->tripo_world_z[count] != actor_z) {
                    memcpy(state->tripo_world[count], state->shared_templates[pose],
                           (size_t)vertex_count * 8u * sizeof(float));
                    if (slime_fit) {
                        const float sy = 0.919f;
                        const float sx = sy * (111.0f / 160.0f);
                        for (int vertex = 0; vertex < vertex_count; ++vertex) {
                            float *v = state->tripo_world[count] + vertex * 8;
                            v[0] *= sx;
                            v[1] *= sy;
                            /* Transform normals by the inverse transpose. */
                            v[5] /= sx;
                            v[6] /= sy;
                            float length = sqrtf(v[5]*v[5] + v[6]*v[6] + v[7]*v[7]);
                            if (!(length > 0.0f)) return -1;
                            v[5] /= length;
                            v[6] /= length;
                            v[7] /= length;
                        }
                    }
                    if (packed_cast)
                        csb_v22_vexirk_fit_cast(state->tripo_world[count], vertex_count);
                    if (quarter && !csb_v22_scene_fit_quarter_copy(
                            state->tripo_world[count], vertex_count)) return -1;
                    if (reflect) {
                        /* Reverse each triangle after reflection to retain
                         * front-face winding for the scene renderer. */
                        for (int vertex = 0; vertex < vertex_count; vertex += 3) {
                            float *a = state->tripo_world[count] + (vertex+1)*8;
                            float *b = state->tripo_world[count] + (vertex+2)*8;
                            for (int component = 0; component < 8; ++component) {
                                float tmp = a[component];
                                a[component] = b[component];
                                b[component] = tmp;
                            }
                        }
                    }
                    for (int vertex = 0; vertex < vertex_count; ++vertex) {
                        if (reflect) {
                            state->tripo_world[count][vertex*8] *= -1;
                            state->tripo_world[count][vertex*8+5] *= -1;
                        }
                        state->tripo_world[count][vertex*8] += actor_x;
                        state->tripo_world[count][vertex*8+2] += actor_z;
                        if (group->creature_type == 17 || group->creature_type == 3)
                            /* D1C and D1C's coordinate set 2 are elevated. */
                            state->tripo_world[count][vertex*8+1] += 0.26f;
                    }
                    state->tripo_world_pose[count] = world_pose;
                    state->tripo_world_x[count] = actor_x;
                    state->tripo_world_z[count] = actor_z;
                }
                packet->vertex_count = vertex_count;
                if (vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES) {
                    packet->extended_vertices = state->tripo_world[count];
                } else {
                    memcpy(packet->vertices, state->tripo_world[count],
                           (size_t)vertex_count * 8u * sizeof(float));
                    packet->extended_vertices = NULL;
                }
                packet->extended_shape_id = UINT32_C(0x53485200) +
                    (uint32_t)(pose + variant) + (reflect ? UINT32_C(0x10000) : 0);
                draws[count].packet = packet;
                draws[count].rgba = state->shared_rgba[asset];
                draws[count].rgba_size = CSB_V22_SHARED_TEXTURE_BYTES;
                if (group->creature_type == 0) {
                    draws[count].detail_rgba = state->scorpion_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                if (group->creature_type == 1) {
                    draws[count].detail_rgba = state->slime_devil_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                if (group->creature_type == 3) {
                    draws[count].detail_rgba = state->flying_eye_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                if (group->creature_type == 4) {
                    draws[count].detail_rgba = state->hellhound_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                    if (attack) {
                        /* The fire shares its red and yellow with the eyes.
                         * The fangs use separate ivory in column one. */
                        draws[count].emissive_bands = (1u << 2) | (1u << 3);
                        draws[count].emissive_strength = 0.56f;
                    }
                }
                if (group->creature_type == 6) {
                    draws[count].detail_rgba = state->screamer_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                if (group->creature_type == 14) {
                    draws[count].detail_rgba = state->vexirk_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                if (group->creature_type == 16) {
                    draws[count].detail_rgba = state->ant_man_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                if (group->creature_type == 20) {
                    draws[count].detail_rgba = state->water_elemental_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                if (group->creature_type == 22) {
                    draws[count].detail_rgba = state->viper_demon_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                if (group->creature_type == 21) {
                    draws[count].detail_rgba = state->oitu_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                }
                draws[count].width = CSB_V22_SHARED_TEXTURE_WIDTH;
                draws[count].height = CSB_V22_SHARED_TEXTURE_HEIGHT;
                draws[count].texture_id = state->shared_texture_id[asset];
                if (red_dragon) {
                    const size_t size = CSB_V22_DRAGON_BYTES;
                    if (!state->red_dragon_id) {
                        int slot;
                        for (slot = 0; slot < 2; ++slot)
                            if (state->red_dragon_cache_id[slot] &&
                                !memcmp(state->red_dragon_palette[slot],
                                        active_palette_rgb6, 16u * 3u)) break;
                        if (slot == 2) {
                            slot = !state->red_dragon_cache_id[0] ? 0 :
                                   !state->red_dragon_cache_id[1] ? 1 :
                                   1 - state->red_dragon_slot;
                            state->red_dragon_cache_id[slot] = 0;
                            if (!state->red_dragon_material[slot])
                                state->red_dragon_material[slot] = malloc(2 * size);
                            uint8_t *material = state->red_dragon_material[slot];
                            if (!material || !csb_v22_red_dragon_material(
                                    active_palette_rgb6, material, material + size, size) ||
                                ++state->next_texture_id == 0) return -1;
                            memcpy(state->red_dragon_palette[slot],
                                   active_palette_rgb6, 16u * 3u);
                            state->red_dragon_cache_id[slot] = state->next_texture_id;
                            ++state->red_dragon_builds;
                        }
                        state->red_dragon_slot = slot;
                        state->red_dragon_id = state->red_dragon_cache_id[slot];
                    }
                    draws[count].width = CSB_V22_DRAGON_WIDTH;
                    draws[count].height = CSB_V22_DRAGON_HEIGHT;
                    draws[count].rgba_size = size;
                    draws[count].detail_size = size;
                    draws[count].rgba = state->red_dragon_material[state->red_dragon_slot];
                    draws[count].detail_rgba = draws[count].rgba + size;
                    draws[count].texture_id = state->red_dragon_id;
                }
                if (group->creature_type == 11) {
                    /* Only hot coals and flame tips emit. Keep the
                     * charcoal and ash under ordinary scene lighting. */
                    draws[count].emissive_bands = (1u << 2) | (1u << 3);
                    draws[count].emissive_strength = attack ? 0.65f : 0.40f;
                }
                if (group->creature_type == 14 && attack) {
                    /* G630's yellow discharge occupies slot 3. The red
                     * eyes and hands use slot 1 and retain ordinary lighting. */
                    draws[count].emissive_bands = 1u << 3;
                    draws[count].emissive_strength = 2.4f;
                    draws[count].emissive_core = 0.55f;
                    viewport_cast_light(&draws[count], active_palette_rgb6,
                                        actor_x, actor_z);
                }
                if (group->creature_type == 7) {
                    static const float cosine[4] = {-1, 0, 1, 0};
                    static const float sine[4] = {0, -1, 0, 1};
                    draws[count].detail_rgba = state->rockpile_detail;
                    draws[count].detail_size = CSB_V22_SHARED_TEXTURE_BYTES;
                    draws[count].rock_surface = CSB_V22_ROCKPILE_STONE;
                    draws[count].rock_origin[0] = actor_x;
                    draws[count].rock_origin[1] = actor_z;
                    draws[count].rock_basis[0] = cosine[delta];
                    draws[count].rock_basis[1] = sine[delta];
                    draws[count].rock_basis[2] = reflect ? -1.0f : 1.0f;
                }
                if (viper_front) {
                    const size_t size = CSB_V22_VIPER_FRONT_BYTES;
                    if (!state->viper_front_id) {
                        if (!state->viper_front_material)
                            state->viper_front_material = malloc(2*size);
                        uint8_t *front = state->viper_front_material;
                        if (!front || !csb_v22_viper_front_material(active_palette_rgb6,
                                front, front + size, size) ||
                            ++state->next_texture_id == 0) return -1;
                        state->viper_front_id = state->next_texture_id;
                    }
                    draws[count].width = CSB_V22_VIPER_FRONT_WIDTH;
                    draws[count].height = CSB_V22_VIPER_FRONT_HEIGHT;
                    draws[count].rgba_size = size;
                    draws[count].detail_size = size;
                    draws[count].rgba = state->viper_front_material;
                    draws[count].detail_rgba = state->viper_front_material + size;
                    draws[count].texture_id = state->viper_front_id;
                }
                if (group->creature_type == 7 && attack) {
                    draws[count].rgba = state->rockpile_attack_rgba;
                    draws[count].texture_id = state->rockpile_attack_texture_id;
                    /* Only the red arc slot emits. The eye stays lit normally. */
                    draws[count].emissive_bands = 1u << 3;
                    draws[count].emissive_strength = 0.6f;
                }
                draws[count].actor_key =
                    csb_v22_scene_creature_key(group->handle, member);
                draws[count].dof_subject = 1;
                draws[count].body_shadow_subject = 1;
                if (!viewport_animate_creature(state, count, &draws[count], group,
                        member, runtime, actor_x, actor_z)) return -1;
                /* Flying Eye G594/595 uses atlas cell 7 for the iris,
                 * as defined in export_flying_eye.py. */
                if (group->creature_type == 3) draws[count].dof_eye_slot = 8;
                /* C24's light_eye is the only source part in column 3.
                 * The shared mesh maps its four material slots to columns. */
                if (group->creature_type == 24) draws[count].dof_eye_slot = -4;
                ++count;
                continue;
            }
            if (group->creature_type == 12 || group->creature_type == 9) {
                int golem = group->creature_type == 9;
                int direction = (group->active_directions >> (member*2)) & 3;
                int delta = (runtime->party_dir - direction + 4) & 3;
                int attack, pose, vertex_count;
                int (*place)(const float *, int, float, float, float *, size_t);
                uint8_t *texture;
                size_t floats;
                CSB_V22_ActorPacket *packet = &state->actor_packets[count];
                /* F0115 selects the attack aspect only for the applicable
                 * facing. Both generated meshes remain volumetric. */
                if (golem) {
                    if (!csb_v22_stone_golem_aspect_for_group_pc34(group,
                            runtime->party_dir, member, &golem_aspect, &mirror))
                        return -1;
                    attack = golem_aspect == CSB_V22_F31_STONE_GOLEM_ATTACK;
                    vertex_count = csb_v22_tripo_golem_vertex_count();
                    place = csb_v22_tripo_golem_place;
                    texture = state->tripo_golem_rgba;
                    if (!state->tripo_golem_texture_valid) {
                        if (!csb_v22_tripo_golem_texture(active_palette_rgb6,
                                texture, sizeof(state->tripo_golem_rgba))) return -1;
                        state->tripo_golem_texture_valid = 1;
                    }
                } else {
                    if (!csb_v22_skeleton_aspect_for_group_pc34(group,
                            runtime->party_dir, member, &skeleton_aspect, &mirror))
                        return -1;
                    attack = skeleton_aspect == CSB_V22_F31_SKELETON_ATTACK;
                    vertex_count = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES;
                    place = csb_v22_tripo_skeleton_place;
                    texture = state->tripo_rgba;
                    if (!state->tripo_texture_valid) {
                        if (!csb_v22_skeleton_surface(active_palette_rgb6, texture,
                                state->skeleton_detail, sizeof(state->tripo_rgba)) ||
                            ++state->next_texture_id == 0) return -1;
                        state->skeleton_texture_id = state->next_texture_id;
                        state->tripo_texture_valid = 1;
                    }
                }
                if (!viewport_creature_position(group, runtime->party_dir, member,
                        wide, cells, item, &actor_x, &actor_z)) return -1;
                /* G0243:701 gives C12 a quarter square. Cache fitted
                 * G619-G621 separately from their centered poses. */
                int packed = !golem && !attack && group->active_cells != 0xffu;
                if (golem) pose = 8 + delta * 2 + attack;
                else pose = attack ? SKELETON_STRIKE_SLOT : delta * 2 + packed;
                /* The shared creature cache also uses world pose 17. */
                int world_pose = 0x54524900 + pose + 1;
                if (!state->tripo_templates[pose]) {
                    floats = (size_t)vertex_count * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                    float *local = malloc(floats * sizeof(float));
                    if (!local) return -1;
                    int built = golem
                        ? csb_v22_tripo_golem_build(delta, attack, local, floats)
                        : csb_v22_shared_skeleton_build(delta, attack, local, floats, &vertex_count);
                    if (!built || (packed && !csb_v22_scene_fit_quarter_copy(local, vertex_count))) {
                        free(local);
                        return -1;
                    }
                    state->tripo_templates[pose] = local;
                    state->tripo_template_counts[pose] = vertex_count;
                }
                vertex_count = state->tripo_template_counts[pose];
                floats = (size_t)vertex_count * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                if (!state->tripo_world[count])
                    state->tripo_world[count] = (float *)malloc(
                        CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES *
                        CSB_V22_ACTOR_PACKET_VERTEX_FLOATS * sizeof(float));
                /* Both models fit the same bounded packet allocation.
                 * Allocate the maximum when switching creature types. */
                if (!state->tripo_world[count]) return -1;
                if (state->tripo_world_pose[count] != world_pose ||
                    state->tripo_world_x[count] != actor_x ||
                    state->tripo_world_z[count] != actor_z) {
                    if (!place(state->tripo_templates[pose], vertex_count,
                            actor_x, actor_z, state->tripo_world[count], floats))
                        return -1;
                    state->tripo_world_pose[count] = world_pose;
                    state->tripo_world_x[count] = actor_x;
                    state->tripo_world_z[count] = actor_z;
                }
                packet->vertex_count = vertex_count;
                packet->extended_vertices = state->tripo_world[count];
                packet->extended_shape_id = (uint32_t)world_pose;
                draws[count].packet = packet;
                draws[count].rgba = texture;
                draws[count].rgba_size = golem ? CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES
                                               : CSB_V22_SKELETON_SURFACE_BYTES;
                draws[count].width = golem ? CSB_V22_TRIPO_GOLEM_TEXTURE_WIDTH
                                           : CSB_V22_SKELETON_SURFACE_WIDTH;
                draws[count].height = golem ? CSB_V22_TRIPO_GOLEM_TEXTURE_HEIGHT
                                            : CSB_V22_SKELETON_SURFACE_HEIGHT;
                draws[count].detail_rgba = golem ? csb_v22_tripo_golem_pbr()
                                                  : state->skeleton_detail;
                draws[count].detail_size = golem ? CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES
                                                  : CSB_V22_SKELETON_SURFACE_BYTES;
                /* G619-G622: pale bone, dark wood, oak shield and steel
                 * blade. The fitted four-view UV bands keep the materials
                 * attached when the source selects a different pose. */
                if (!golem) {
                    draws[count].metallic_bands = 8u;
                    draws[count].texture_id = state->skeleton_texture_id;
                }
                /* ReDMCSB DUNVIEW.C G0219:1636 and F0115:5319-5334
                 * select C09 direction and attack. Match pose_vertex's
                 * rotation so the stone stays fixed to that source pose. */
                if (golem) {
                    static const float cosine[4] = {-1, 0, 1, 0};
                    static const float sine[4] = {0, -1, 0, 1};
                    draws[count].rock_surface = attack ? CSB_V22_GOLEM_ATTACK_STONE
                                                       : CSB_V22_GOLEM_STONE;
                    draws[count].rock_origin[0] = actor_x;
                    draws[count].rock_origin[1] = actor_z;
                    draws[count].rock_basis[0] = cosine[delta];
                    draws[count].rock_basis[1] = sine[delta];
                    draws[count].rock_basis[2] = 1.0f;
                }
                if (golem && state->indexed_golem) {
                    if (!state->golem_index_count) {
                        state->golem_index_count = csb_v22_tripo_golem_index_map(
                            state->golem_indices, state->golem_representatives,
                            CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES);
                        if (!state->golem_index_count) state->golem_index_count = -1;
                    }
                    if (state->golem_index_count > 0) {
                        draws[count].indices = state->golem_indices;
                        draws[count].representatives = state->golem_representatives;
                        draws[count].indexed_vertex_count = state->golem_index_count;
                    }
                }
                draws[count].actor_key =
                    csb_v22_scene_creature_key(group->handle, member);
                draws[count].dof_subject = 1;
                draws[count].body_shadow_subject = 1;
                if (!viewport_animate_creature(state, count, &draws[count], group,
                        member, runtime, actor_x, actor_z)) return -1;
                ++count;
                continue;
            }
            if (group->creature_type == 10 || group->creature_type == 5 ||
                group->creature_type == 19 ||
                group->creature_type == 25 || group->creature_type == 18) {
                int model = group->creature_type == 5 ? 0 :
                            group->creature_type == 19 ? 1 : 2;
                int direction = (group->active_directions >> (member * 2)) & 3;
                int delta = (runtime->party_dir - direction + 4) & 3;
                int attack = 0;
                if (group->creature_type == 19) {
                    attack = zytaz_offset == 3;
                    slot = 252 + model * 8 + zytaz_offset * 2 + !!mirror;
                } else if (group->creature_type == 18) {
                    if (!csb_v22_animated_armour_aspect_for_group_pc34(group,
                            runtime->party_dir, member, &armour_aspect, &mirror))
                        return -1;
                    attack = armour_aspect == CSB_V22_F31_ANIMATED_ARMOUR_ATTACK;
                    slot = 276 + (int)armour_aspect * 2 + !!mirror;
                } else if (group->creature_type == 10) {
                    if (!csb_v22_mummy_aspect_for_group_pc34(group,
                            runtime->party_dir, member, &aspect, &mirror))
                        return -1;
                    attack = aspect == CSB_V22_F31_MUMMY_ATTACK;
                    slot = (int)aspect * 2 + !!mirror;
                } else {
                    slot = 252 + model * 8 + delta * 2 + attack;
                }
                cached = aspect_for_slot(state, slot);
                if (!cached) return -1;
                if (!cached->valid) {
                    uint8_t source[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
                    const uint8_t *source_pixels = NULL;
                    int source_width = 0, source_height = 0;
                    if (group->creature_type == 10) {
                        if (!csb_v22_fmtowns_mummy_aspect_build(
                                graphics, graphics_size, palette, aspect,
                                source, sizeof(source), &source_width,
                                &source_height)) return -1;
                        source_pixels = source;
                    } else if (group->creature_type == 18) {
                        if (!csb_v22_fmtowns_animated_armour_aspect_build(
                                graphics, graphics_size, palette, armour_aspect,
                                source, sizeof(source), &source_width,
                                &source_height)) return -1;
                        source_pixels = source;
                    } else if (group->creature_type == 19) {
                        if (!csb_v22_fmtowns_zytaz_aspect_build(
                                graphics, graphics_size, palette, zytaz_offset,
                                source, sizeof(source), &source_width, &source_height))
                            return -1;
                        source_pixels = source;
                    } else if (group->creature_type == 25) {
                        /* G669 is transparent. Use the authored C25
                         * materials without projecting the C26 graphic. */
                        if (!csb_v22_fmtowns_lord_order_placeholder_valid(
                                graphics, graphics_size))
                            return -1;
                    }
                    if (!csb_v22_bob_creature_build(group->creature_type,
                            delta, attack, active_palette_rgb6, cached->rgba,
                            sizeof(cached->rgba), source_pixels,
                            source_width, source_height,
                            !!mirror, &cached->mesh)) return -1;
                    if (group->creature_type == 18 &&
                        !csb_v22_bob_armour_surface_detail(cached->rgba,
                            sizeof(cached->rgba), state->armour_detail[slot-276],
                            sizeof(state->armour_detail[slot-276]))) return -1;
                    if (group->creature_type == 10 &&
                        !csb_v22_bob_mummy_surface_detail(cached->rgba,
                            sizeof(cached->rgba), state->mummy_detail[slot],
                            sizeof(state->mummy_detail[slot]))) return -1;
                    cached->width = CSB_V22_BOB_TEXTURE_WIDTH;
                    cached->height = CSB_V22_BOB_TEXTURE_HEIGHT;
                    cached->valid = 1;
                }
                /* DUNGEON.C G0243:712,718 and DEFS.H:1597,1612 give
                 * C18 and C19 quarter-square size. Fit the local copy
                 * only when F0115:5242-5244 does not centre the actor. */
                int packed = (group->creature_type == 18 || group->creature_type == 19) &&
                             group->active_cells != 0xffu;
                CSB_V22_ActorPacket *packet = &state->actor_packets[count];
                if (!viewport_creature_position(group, runtime->party_dir, member,
                        wide, cells, item, &actor_x, &actor_z) ||
                    !csb_v22_actor_packet_from_mummy(&cached->mesh,
                        packed ? 0 : actor_x, packed ? 0 : actor_z, packet)) return -1;
                if (packed) {
                    if (!csb_v22_scene_fit_quarter_copy(packet->vertices,
                                                        packet->vertex_count)) return -1;
                    for (int i = 0; i < packet->vertex_count; ++i) {
                        packet->vertices[i*8] += actor_x;
                        packet->vertices[i*8+2] += actor_z;
                    }
                }
                draws[count].packet = &state->actor_packets[count];
                draws[count].rgba = cached->rgba;
                draws[count].rgba_size = CSB_V22_BOB_TEXTURE_BYTES;
                draws[count].width = cached->width;
                draws[count].height = cached->height;
                draws[count].metallic = group->creature_type == 18 ? 0.65f : 0.0f;
                if (group->creature_type == 18) {
                    draws[count].detail_rgba = state->armour_detail[slot-276];
                    draws[count].detail_size = sizeof(state->armour_detail[slot-276]);
                }
                if (group->creature_type == 25) {
                    draws[count].detail_rgba = state->lord_order_detail;
                    draws[count].detail_size = sizeof(state->lord_order_detail);
                    draws[count].metallic = 0.12f;
                }
                if (group->creature_type == 19) {
                    draws[count].detail_rgba = state->zytaz_detail;
                    draws[count].detail_size = sizeof(state->zytaz_detail);
                }
                if (group->creature_type == 10) {
                    draws[count].detail_rgba = state->mummy_detail[slot];
                    draws[count].detail_size = sizeof(state->mummy_detail[slot]);
                }
                draws[count].actor_key =
                    csb_v22_scene_creature_key(group->handle, member);
                draws[count].dof_subject = 1;
                draws[count].body_shadow_subject = 1;
                if (!viewport_animate_creature(state, count, &draws[count], group,
                        member, runtime, actor_x, actor_z)) return -1;
                ++count;
                continue;
            }
            /* ReDMCSB DUNVIEW.C F0115:5220-5242 reads live C04 cells,
             * directions and aspect; 5319-5394 chooses the source image. */
            if (group->creature_type == 10) {
                if (!csb_v22_mummy_aspect_for_group_pc34(
                        group, runtime->party_dir, member, &aspect,
                        &mirror)) return -1;
                slot = (int)aspect * 2 + !!mirror;
            } else if (group->creature_type == 7) {
                if (!csb_v22_rockpile_aspect_for_group_pc34(
                        group, member, &rock_aspect, &mirror)) return -1;
                slot = mirror ? CSB_V22_VIEWPORT_ROCKPILE_MIRRORED_ATTACK
                              : 8 + (int)rock_aspect;
            } else if (group->creature_type == 6) {
                if (!csb_v22_screamer_aspect_for_group_pc34(
                        group, member, &screamer_aspect, &mirror)) return -1;
                slot = mirror ? CSB_V22_VIEWPORT_SCREAMER_MIRRORED_ATTACK
                              : 99 + (int)screamer_aspect;
            } else if (group->creature_type == 8) {
                if (!csb_v22_ghost_aspect_for_group_pc34(
                        group, member, &ghost_aspect, &mirror)) return -1;
                slot = 101 + (int)ghost_aspect * 2 + !!mirror;
            } else if (group->creature_type == 12) {
                if (!csb_v22_skeleton_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &skeleton_aspect, &mirror)) return -1;
                slot = 105 + (int)skeleton_aspect * 2 + !!mirror;
            } else if (group->creature_type == 9) {
                if (!csb_v22_stone_golem_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &golem_aspect, &mirror)) return -1;
                slot = 113 + (int)golem_aspect * 2 + !!mirror;
            } else if (group->creature_type == 11) {
                if (!csb_v22_black_flame_aspect_for_group_pc34(
                        group, member, &flame_aspect, &mirror)) return -1;
                slot = 121 + (int)flame_aspect * 2 + !!mirror;
            } else if (group->creature_type == 13) {
                if (!csb_v22_couatl_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &couatl_aspect, &mirror)) return -1;
                slot = 125 + (int)couatl_aspect * 2 + !!mirror;
            } else if (group->creature_type == 14) {
                if (!csb_v22_vexirk_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &vexirk_aspect, &mirror)) return -1;
                slot = 133 + (int)vexirk_aspect * 2 + !!mirror;
            } else if (group->creature_type == 15) {
                if (!csb_v22_magenta_worm_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &worm_aspect, &mirror)) return -1;
                slot = 141 + (int)worm_aspect * 2 + !!mirror;
            } else if (group->creature_type == 16) {
                if (!csb_v22_trolin_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &trolin_aspect, &mirror)) return -1;
                slot = 149 + (int)trolin_aspect * 2 + !!mirror;
            } else if (group->creature_type == 17) {
                if (!csb_v22_giant_wasp_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &wasp_aspect, &mirror)) return -1;
                slot = 157 + (int)wasp_aspect * 2 + !!mirror;
            } else if (group->creature_type == 18) {
                if (!csb_v22_animated_armour_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &armour_aspect, &mirror)) return -1;
                slot = 165 + (int)armour_aspect * 2 + !!mirror;
            } else if (group->creature_type == 20) {
                if (!csb_v22_water_elemental_aspect_for_group_pc34(
                        group, member, &water_aspect, &mirror)) return -1;
                slot = 173 + (int)water_aspect * 2 + !!mirror;
            } else if (group->creature_type == 21) {
                if (!csb_v22_oitu_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &oitu_aspect, &mirror)) return -1;
                slot = 177 + (int)oitu_aspect * 2 + !!mirror;
            } else if (group->creature_type == 22) {
                if (!csb_v22_demon_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &demon_aspect, &mirror)) return -1;
                slot = 185 + (int)demon_aspect * 2 + !!mirror;
            } else if (group->creature_type == 23) {
                if (!csb_v22_lord_chaos_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &chaos_aspect, &mirror)) return -1;
                slot = 193 + (int)chaos_aspect * 2 + !!mirror;
            } else if (group->creature_type == 24) {
                if (!csb_v22_red_dragon_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &dragon_aspect, &mirror)) return -1;
                slot = 201 + (int)dragon_aspect * 2 + !!mirror;
            } else if (group->creature_type == 26) {
                if (!csb_v22_grey_lord_aspect_for_group_pc34(
                        group, member, &grey_aspect, &mirror)) return -1;
                slot = 209;
            } else if (group->creature_type == 0) {
                if (!csb_v22_giant_scorpion_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &scorpion_aspect, &mirror)) return -1;
                slot = 210 + (int)scorpion_aspect * 2 + !!mirror;
            } else if (group->creature_type == 1) {
                if (!csb_v22_swamp_slime_aspect_for_group_pc34(
                        group, member, &slime_aspect, &mirror)) return -1;
                slot = 218 + (int)slime_aspect * 2 + !!mirror;
            } else if (group->creature_type == 2) {
                if (!csb_v22_giggler_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &giggler_aspect, &mirror)) return -1;
                slot = 222 + (int)giggler_aspect * 2 + !!mirror;
            } else if (group->creature_type == 3) {
                if (!csb_v22_wizard_eye_aspect_for_group_pc34(
                        group, member, &eye_aspect, &mirror)) return -1;
                slot = 228 + (int)eye_aspect * 2 + !!mirror;
            } else {
                if (!csb_v22_pain_rat_aspect_for_group_pc34(
                        group, runtime->party_dir, member,
                        &rat_aspect, &mirror)) return -1;
                slot = 232 + (int)rat_aspect * 2 + !!mirror;
            }
            cached = aspect_for_slot(state, slot);
            if (!cached) return -1;
            rgba = cached->rgba;
            if (!cached->valid) {
                if (!(group->creature_type == 10
                    ? csb_v22_fmtowns_mummy_aspect_build(
                          graphics, graphics_size, palette, aspect, rgba,
                          sizeof(cached->rgba), &width, &height)
                    : group->creature_type == 7
                    ? csb_v22_fmtowns_rockpile_aspect_build(
                          graphics, graphics_size, palette, rock_aspect,
                          rgba, sizeof(cached->rgba), &width, &height)
                    : group->creature_type == 6
                    ? csb_v22_fmtowns_screamer_aspect_build(
                          graphics, graphics_size, palette,
                          screamer_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 8
                    ? csb_v22_fmtowns_ghost_aspect_build(
                          graphics, graphics_size, palette,
                          ghost_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 12
                    ? csb_v22_fmtowns_skeleton_aspect_build(
                          graphics, graphics_size, palette,
                          skeleton_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 9
                    ? csb_v22_fmtowns_stone_golem_aspect_build(
                          graphics, graphics_size, palette,
                          golem_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 11
                    ? csb_v22_fmtowns_black_flame_aspect_build(
                          graphics, graphics_size, palette,
                          flame_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 13
                    ? csb_v22_fmtowns_couatl_aspect_build(
                          graphics, graphics_size, palette,
                          couatl_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 14
                    ? csb_v22_fmtowns_vexirk_aspect_build(
                          graphics, graphics_size, palette,
                          vexirk_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 15
                    ? csb_v22_fmtowns_magenta_worm_aspect_build(
                          graphics, graphics_size, palette,
                          worm_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 16
                    ? csb_v22_fmtowns_trolin_aspect_build(
                          graphics, graphics_size, palette,
                          trolin_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 17
                    ? csb_v22_fmtowns_giant_wasp_aspect_build(
                          graphics, graphics_size, palette,
                          wasp_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 18
                    ? csb_v22_fmtowns_animated_armour_aspect_build(
                          graphics, graphics_size, palette,
                          armour_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 20
                    ? csb_v22_fmtowns_water_elemental_aspect_build(
                          graphics, graphics_size, palette,
                          water_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 21
                    ? csb_v22_fmtowns_oitu_aspect_build(
                          graphics, graphics_size, palette,
                          oitu_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 22
                    ? csb_v22_fmtowns_demon_aspect_build(
                          graphics, graphics_size, palette,
                          demon_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 23
                    ? csb_v22_fmtowns_lord_chaos_aspect_build(
                          graphics, graphics_size, palette,
                          chaos_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 24
                    ? csb_v22_fmtowns_red_dragon_aspect_build(
                          graphics, graphics_size, palette,
                          dragon_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 26
                    ? csb_v22_fmtowns_grey_lord_aspect_build(
                          graphics, graphics_size, palette,
                          grey_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 0
                    ? csb_v22_fmtowns_giant_scorpion_aspect_build(
                          graphics, graphics_size, palette,
                          scorpion_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 1
                    ? csb_v22_fmtowns_swamp_slime_aspect_build(
                          graphics, graphics_size, palette,
                          slime_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 2
                    ? csb_v22_fmtowns_giggler_aspect_build(
                          graphics, graphics_size, palette,
                          giggler_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : group->creature_type == 3
                    ? csb_v22_fmtowns_wizard_eye_aspect_build(
                          graphics, graphics_size, palette,
                          eye_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)
                    : csb_v22_fmtowns_pain_rat_aspect_build(
                          graphics, graphics_size, palette,
                          rat_aspect, rgba, sizeof(cached->rgba),
                          &width, &height)))
                    return -1;
                if (mirror)
                    for (y = 0; y < height; ++y)
                        for (x = 0; x < width / 2; ++x) {
                            int component;
                            for (component = 0; component < 4; ++component) {
                                size_t left = ((size_t)y * width + x) * 4u +
                                              component;
                                size_t right = ((size_t)y * width +
                                                width - 1 - x) * 4u +
                                               component;
                                uint8_t hold = rgba[left];
                                rgba[left] = rgba[right];
                                rgba[right] = hold;
                            }
                        }
                if (!csb_v22_creature_volume_mesh_build(
                        rgba, (size_t)width * height * 4u, width, height,
                        &cached->mesh)) return -1;
                if (group->creature_type == 7 ||
                    group->creature_type == 6 ||
                    group->creature_type == 8 ||
                    group->creature_type == 12 ||
                    group->creature_type == 9 ||
                    group->creature_type == 11 ||
                    group->creature_type == 13 ||
                    group->creature_type == 14 ||
                    group->creature_type == 15 ||
                    group->creature_type == 16 ||
                    group->creature_type == 17 ||
                    group->creature_type == 18 ||
                    group->creature_type == 20 ||
                    group->creature_type == 21 ||
                    group->creature_type == 22 ||
                    group->creature_type == 23 ||
                    group->creature_type == 24 ||
                    group->creature_type == 26 ||
                    group->creature_type == 0 ||
                    group->creature_type == 1 ||
                    group->creature_type == 2 ||
                    group->creature_type == 3 ||
                    group->creature_type == 4) {
                    int quad, vertex;
                    /* Preserve the decoded source image height relative
                     * to the nominal 82-pixel Mummy base aspect. */
                    float scale = (float)height / 82.0f;
                    for (quad = 0; quad < cached->mesh.quad_count; ++quad)
                        for (vertex = 0; vertex < 4; ++vertex) {
                            CSB_V22_MummyMeshVertex *point =
                                &cached->mesh.quads[quad].vertices[vertex];
                            point->x *= scale;
                            point->y *= scale;
                            point->z *= scale;
                            if (group->creature_type == 17 ||
                                group->creature_type == 3) {
                                /* ReDMCSB DUNVIEW.C G0219:1630,1644
                                 * select coordinate set 2. G0224:1866 puts
                                 * D1C cells 24 source pixels above set 0;
                                 * 0.9 * 24/82 is a bounded 3D lift. */
                                point->y += 0.26f;
                            }
                        }
                }
                cached->width = width;
                cached->height = height;
                cached->valid = 1;
            }
            width = cached->width;
            height = cached->height;
            if (!viewport_creature_position(group, runtime->party_dir, member,
                    wide, cells, item, &actor_x, &actor_z) ||
                !csb_v22_actor_packet_from_mummy(
                    &cached->mesh, actor_x, actor_z,
                    &state->actor_packets[count])) return -1;
            draws[count].packet = &state->actor_packets[count];
            draws[count].rgba = rgba;
            draws[count].rgba_size = (size_t)width * height * 4u;
            draws[count].width = width;
            draws[count].height = height;
            /* ReDMCSB DEFS.H:396-405: low 14 Thing bits identify the
             * group while the high cell bits change with placement. */
            draws[count].actor_key =
                csb_v22_scene_creature_key(group->handle, member);
            draws[count].dof_subject = 1;
                draws[count].body_shadow_subject = 1;
                if (!viewport_animate_creature(state, count, &draws[count], group,
                        member, runtime, actor_x, actor_z)) return -1;
            ++count;
        }
    }
    viewport_lift_thrown(state, draws, thrown_from, count);
    return count;
}

/* G0191 has its own picture of a floor ornament for the squares beside the
 * party's lane, cut off at the edge of the original view. A wide view shows
 * what is beyond that edge, so take the whole picture of the lane ahead. */
static void whole_floor_picture(int depth, int *graphic, int *zone, int *slot,
                                int *mirror)
{
    const int ahead = depth == 3 ? 3 : depth == 2 ? 6 : 9;
    *graphic += csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(ahead) -
        csb_v1_viewport_f0172_floor_ornament_variant_offset_pc34(*slot);
    *slot = ahead;
    *zone = 1500 + ahead;
    *mirror = 0;
}

/* The carved stone models plates, grates and fire pits in place of their graphic
 * (dm1_modern_floor_set). F0108 draws them one to three squares away. Modern keeps them
 * on every square in sight but that of the party. Side 4 is the floor. */
static void list_floor_sets(CSB_V22_GLViewportState *state,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const CSB_V22_WideScene *scene)
{
    const CSB_V1_DungeonData *dungeon = runtime->dungeon_handle;
    const int level = runtime->current_level;
    if (!state->carved_stone || runtime != &profile->runtime || !dungeon ||
        level < 0 || level >= dungeon->level_count) return;
    for (int i = 0; i < scene->cells.count &&
         state->stone_room_count < CSB_V22_GL_MAX_STONE_ROOMS; ++i) {
        const CSB_V22_WideCell *cell = &scene->cells.cells[i];
        if (!cell->depth && !cell->lateral) continue;
        const int ordinal = csb_v1_boot_floor_ornament_ordinal_pc34(
            profile, cell->depth, cell->lateral);
        if (ordinal < 1 || ordinal > 15 ||
            ordinal > dungeon->map_floor_ornament_count[level]) continue;
        const int set = dm1_modern_floor_set(
            dungeon->map_floor_ornament_indices[level][ordinal - 1]);
        if (!set) continue;
        float *room = state->stone_rooms[state->stone_room_count++];
        room[0] = (float)cell->lateral;
        room[1] = (float)-cell->depth;
        room[2] = 4.0f;
        room[3] = (float)set;
    }
}

static int floor_set_listed(const CSB_V22_GLViewportState *state,
                           const CSB_V22_WideCell *cell)
{
    for (int i = 0; i < state->stone_room_count; ++i)
        if (state->stone_rooms[i][2] == 4.0f &&
            state->stone_rooms[i][0] == (float)cell->lateral &&
            state->stone_rooms[i][1] == (float)-cell->depth) return 1;
    return 0;
}

static int prepare_wide_floor_decals(
    CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t palette[16][3],
    const uint8_t *graphics, size_t graphics_size, const CSB_V22_WideScene *scene,
    CSB_V22_GLFloorDecal draws[CSB_V22_GL_MAX_FLOOR_DECALS])
{
    uint8_t indices[CSB_V22_FLOOR_DECAL_PIXELS];
    int count = 0;
    if (state->floor_graphics != graphics ||
        state->floor_graphics_size != graphics_size ||
        memcmp(state->floor_palette, palette, sizeof(state->floor_palette))) {
        memset(state->floor_graphic, 0, sizeof(state->floor_graphic));
        state->floor_graphics = graphics;
        state->floor_graphics_size = graphics_size;
        memcpy(state->floor_palette, palette, sizeof(state->floor_palette));
    }
    for (int i = 0; i < scene->cells.count; ++i) {
        const CSB_V22_WideCell *cell = &scene->cells.cells[i];
        /* F31 F0128 calls F0115 for D4 objects only. No F0108
         * floor ornament or footprint is drawn at this depth. */
        if (cell->depth == 4) continue;
        int raw = cell->raw_square;
        CSB_V22_WideFloorOrnament ornament = {0};
        CSB_V22_WideFloorFootprints footprints;
        if ((raw >> 5) == 0 || ((raw >> 5) == 6 && !(raw & 4)))
            continue; /* ordinary and closed fake walls use wall faces */
        /* F0172 routes pits and teleporters through the floor sensor
         * scan, and open fake walls through the corridor case. F0124
         * explicitly draws ornaments over open pits. Preserve the raw
         * square for the separate field and pit geometry owners. */
        int type = raw >> 5;
        /* F0172 bypasses ordinary ornaments for doors, but permits
         * footprints. F0124/F0121/F0118 draw the front door's floor
         * before the panel; the GPU depth buffer retains panel occlusion.
         * Side-lane door views also draw the floor. Stairs bypass both. */
        if (type == 3) continue;
        if (!(type == 1 || type == 2 || type == 4 || type == 5 ||
              (type == 6 && (raw & 4)))) return -1;
        if (type == 1 && (raw & 7)) return -1;
        if (cell->depth < 1 || cell->depth > 3) continue;
        /* Both F0172 lookups must use the profile's live pose. */
        if (runtime != &profile->runtime) {
            if ((raw & 0x18) || runtime->pc34_party_scents.count) return -1;
            continue;
        }
        if ((type != 4 && !csb_v22_wide_floor_ornament_build(
                profile, &scene->cells, i, &ornament)) ||
            !csb_v22_wide_floor_footprints_build(profile, &scene->cells, i,
                                                 &footprints)) return -1;
        if (floor_set_listed(state, cell)) ornament.present = 0;
        CSB_V22_WideCell lane = *cell;
        if (state->carved_stone && cell->lateral) {
            lane.lateral = 0;
            if (ornament.present)
                whole_floor_picture(cell->depth, &ornament.graphic_index,
                    &ornament.zone_index, &ornament.source_slot, &ornament.mirror);
            if (footprints.present)
                whole_floor_picture(cell->depth, &footprints.graphic_index,
                    &footprints.zone_index, &footprints.source_slot, &footprints.mirror);
        }
        /* F0108 draws the ordinary ornament before its C15 recursion. */
        for (int pass = 0; pass < 2; ++pass) {
            int present = pass ? footprints.present : ornament.present;
            int graphic = pass ? footprints.graphic_index : ornament.graphic_index;
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            if (!present) continue;
            if (count >= CSB_V22_GL_MAX_FLOOR_DECALS || !graphics ||
                !csb_v22_scene_layout(profile)) return -1;
            if (state->floor_graphic[count] != graphic) {
                /* A failed decode must invalidate the previous cache key. */
                state->floor_graphic[count] = 0;
                if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                        (uint16_t)graphic, indices, sizeof(indices),
                        &receipt) || !receipt.width || !receipt.height ||
                    receipt.width > 512 || receipt.height > 512 ||
                    receipt.pixel_count > CSB_V22_FLOOR_DECAL_PIXELS ||
                    receipt.pixel_count != (size_t)receipt.width * receipt.height)
                    return -1;
                if (!state->floor_rgba[count])
                    state->floor_rgba[count] = malloc(CSB_V22_FLOOR_DECAL_PIXELS * 4u);
                if (!state->floor_rgba[count]) return -1;
                for (size_t p = 0; p < receipt.pixel_count; ++p) {
                    unsigned index = indices[p];
                    uint8_t *rgba = state->floor_rgba[count] + p * 4u;
                    if (index >= 16) return -1;
                    for (int c = 0; c < 3; ++c) {
                        if (palette[index][c] > 63) return -1;
                        rgba[c] = (uint8_t)((palette[index][c] * 255u + 31u) / 63u);
                    }
                    rgba[3] = index == 10 ? 0 : 255;
                }
                state->floor_graphic[count] = graphic;
                state->floor_width[count] = receipt.width;
                state->floor_height[count] = receipt.height;
            }
            int width = state->floor_width[count], height = state->floor_height[count];
            int placed = pass ? csb_v22_floor_footprints_world_build(
                csb_v22_scene_layout(profile), csb_v22_scene_layout_size(profile),
                &footprints, &lane, width, height, &state->floor_world[count]) :
                csb_v22_floor_ornament_world_build(csb_v22_scene_layout(profile),
                csb_v22_scene_layout_size(profile), &ornament, &lane, width, height,
                &state->floor_world[count]);
            if (!placed) return -1;
            for (int v = 0; v < 4; ++v)
                state->floor_world[count].position[v][0] += (float)(cell->lateral - lane.lateral);
            draws[count].world = &state->floor_world[count];
            draws[count].rgba = state->floor_rgba[count];
            draws[count].rgba_size = (size_t)width * height * 4u;
            draws[count].width = width;
            draws[count].height = height;
            ++count;
        }
    }
    return count;
}

/* F31 DUNVIEW.C G0194 maps the global wall ornament to its C696
 * coordinate set. G0192 marks alcoves and G0193 marks fountains. F0107
 * draws their native bitmaps through the same F0675/F0791 path as other
 * ornaments. Alcove contents require the additional F0115 pass. */
static const uint8_t f31_wall_coordinate_sets[60] = {
    7,1,1,1,0,0,0,8,0,8,0,2,2,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,1,1,1,1,1,
    4,4,4,5,0,0,1,0,0,0,2,0,0,0,0,2,6,6,6,6
};

/* The Atari ST has its own G0194, for the zones that
 * csb_v22_scene_source_atari.c makes from its G0205. */
static int wall_coordinate_set(const CSB_V1_BootProfile *profile, int global)
{
    return csb_v22_scene_variant_atari((int)profile->variant_id)
        ? csb_atari_st_g0194[global] : f31_wall_coordinate_sets[global];
}

static int wide_wall_slot(const CSB_V22_WideCell *cell, CSB_V22_WallOrnamentFace face)
{
    if (face == CSB_V22_WALL_ORNAMENT_FRONT) {
        if (cell->depth == 3) return cell->lateral < 0 ? 4 : cell->lateral > 0 ? 6 : 5;
        if (cell->depth == 2) return cell->lateral < 0 ? 9 : cell->lateral > 0 ? 11 : 10;
        return 14;
    }
    if (face == CSB_V22_WALL_ORNAMENT_RIGHT && cell->lateral < 0)
        return cell->depth == 3 ? (cell->lateral <= -2 ? 0 : 2) :
               cell->depth == 2 ? 7 : 12;
    if (face == CSB_V22_WALL_ORNAMENT_LEFT && cell->lateral > 0)
        return cell->depth == 3 ? (cell->lateral >= 2 ? 1 : 3) :
               cell->depth == 2 ? 8 : 13;
    return -1;
}

/* F0107 draws C026 after the ornament. Composite in C696 coordinates
 * before projecting the complete wall decal, retaining opaque portrait
 * colour 10 even though that colour masks the frame. */
static int wide_wall_portrait(
    const CSB_V1_BootProfile *profile, const uint8_t palette[16][3],
    const uint8_t *graphics, size_t graphics_size, int portrait,
    int zone, int width, int height, uint8_t *rgba)
{
    uint8_t atlas[256 * 87], viewport[224 * 136];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int x0, y0;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size, 26,
            atlas, sizeof(atlas), &receipt) ||
        receipt.width != 256 || receipt.height != 87 ||
        !csb_v1_media720_f0635_object_origin(csb_v22_scene_layout(profile),
            csb_v22_scene_layout_size(profile), zone, width, height, 0, 0,
            &x0, &y0)) return 0;
    memset(viewport, 0xff, sizeof(viewport));
    if (!csb_v1_fmtowns_f0107_wall_portrait_blit(csb_v22_scene_layout(profile),
            csb_v22_scene_layout_size(profile), portrait, atlas, 256, 87, 256,
            viewport, 224, 136, 224)) return 0;
    for (int y = 0; y < height; ++y) {
        if (y0 + y < 0 || y0 + y >= 136) continue;
        for (int x = 0; x < width; ++x) {
            if (x0 + x < 0 || x0 + x >= 224) continue;
            unsigned index = viewport[(y0 + y) * 224 + x0 + x];
            if (index == 0xff) continue;
            if (index >= 16) return 0;
            uint8_t *pixel = rgba + (y * width + x) * 4;
            for (int c = 0; c < 3; ++c) {
                if (palette[index][c] > 63) return 0;
                pixel[c] = (uint8_t)((palette[index][c] * 255u + 31u) / 63u);
            }
            pixel[3] = 254; /* Tells the shader of the carved stone that this is paint. */
        }
    }
    return 1;
}

/* Load the letters of wall texts once per edition. */
static int load_inscription_font(CSB_V22_GLViewportState *state,
                                 const CSB_V1_BootProfile *profile,
                                 const uint8_t *graphics, size_t graphics_size)
{
    uint8_t indices[CSB_V22_FLOOR_DECAL_PIXELS];
    CSB_V1_FmtownsItemDecodeReceipt font_receipt;
    if (state->inscription_font_variant != (int)profile->variant_id) {
        /* Only F31J prints Japanese. The other editions share
         * the M648 picture alphabet of F31E. */
        if (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) {
            if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                    258, state->inscription_font, sizeof(state->inscription_font),
                    &font_receipt) || font_receipt.height != 8) return 0;
            state->inscription_font_width = font_receipt.width;
            state->inscription_font_size = (size_t)font_receipt.width * 8u;
            state->inscription_plaque_width = 0;
        } else {
            if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                    260, indices, sizeof(indices), &font_receipt)) return 0;
            state->inscription_plaque_width = font_receipt.width;
            if (!csb_v1_fmtowns_graphics_copy_raw_item(graphics, graphics_size,
                    695, state->inscription_font, sizeof(state->inscription_font),
                    &font_receipt) || !font_receipt.valid ||
                font_receipt.stream_byte_count != 768u) return 0;
            state->inscription_font_size = 768u;
            state->inscription_font_width = 0;
        }
        state->inscription_font_variant = (int)profile->variant_id;
    }
    return 1;
}

/* Cut the text of a wall face into the carved stone. Returns zero without a
 * readable text. */
static int cut_wall_text(CSB_V22_GLViewportState *state,
                         const CSB_V1_BootProfile *profile, const uint8_t palette[16][3],
                         const uint8_t *graphics, size_t graphics_size,
                         const CSB_V22_WideCell *cell, CSB_V22_WallOrnamentFace face,
                         int slot, int index)
{
    CSB_V22_InscriptionWorld *text = &state->inscription_world;
    CSB_V22_WallOrnamentWorld *world = &state->wall_world[index];
    unsigned most = 1;
    if (!load_inscription_font(state, profile, graphics, graphics_size) ||
        !csb_v22_inscription_face_build(profile, cell, face,
            state->inscription_font, state->inscription_font_size,
            state->inscription_font_width, state->inscription_plaque_width,
            fmtowns_system_glyph, NULL, text)) return 0;
    const int width = text->right - text->left, height = text->bottom - text->top;
    if ((size_t)width * height > CSB_V22_FLOOR_DECAL_PIXELS) return 0;
    if (!state->wall_rgba[index])
        state->wall_rgba[index] = malloc(CSB_V22_FLOOR_DECAL_PIXELS * 4u);
    if (!state->wall_rgba[index]) return 0;
    state->wall_graphic[index] = 0;
    /* The letters have dark cuts and light edges. */
#define TEXT_LIGHT(c) (54u * (c)[0] + 183u * (c)[1] + 19u * (c)[2])
    for (int c = 0; c < 16; ++c)
        if (TEXT_LIGHT(palette[c]) > most) most = TEXT_LIGHT(palette[c]);
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const unsigned color = text->pixels[(text->top + y) * 224 + text->left + x];
        uint8_t *rgba = state->wall_rgba[index] + ((size_t)y * width + x) * 4u;
        rgba[0] = rgba[1] = rgba[2] = 0;
        rgba[3] = 255;
        /* F31J writes in C02 with a C15 edge, and M653 letters copy their
         * background C13 as well. */
        if (profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA) {
            if (color == 2 || color == 15) rgba[color == 15] = 255;
        } else if (color < 16) rgba[TEXT_LIGHT(palette[color]) > most / 2u] = 255;
    }
#undef TEXT_LIGHT
    memset(world, 0, sizeof(*world));
    world->source_slot = slot;
    world->source_graphic = CSB_V22_WALL_CUT_TEXT;
    world->width = width; world->height = height;
    if (face == CSB_V22_WALL_ORNAMENT_FRONT) world->normal[2] = 1.0f;
    else world->normal[0] = face == CSB_V22_WALL_ORNAMENT_RIGHT ? 1.0f : -1.0f;
    for (int corner = 0; corner < 4; ++corner) {
        memcpy(world->position[corner], text->position[corner],
               sizeof(world->position[corner]));
        world->q[corner] = text->q[corner];
        world->uv[corner][0] = (float)(corner == 1 || corner == 2);
        world->uv[corner][1] = (float)(corner >= 2);
    }
    return csb_v22_wall_ornament_clip(world, cell, face, &state->wall_clips[index]);
}

/* The stone mask, G334, lets a joint of the source wall show through one row.
 * The carved wall has its joints elsewhere, so the row is closed. */
static void close_wall_joint(uint8_t *rgba, int width, int height)
{
    for (int y = 1; y + 1 < height; ++y) {
        uint8_t *row = rgba + (size_t)y * width * 4u;
        const uint8_t *above = row - (size_t)width * 4u, *below = row + (size_t)width * 4u;
        int filled = 0, both = 0;
        for (int x = 0; x < width; ++x) {
            filled += row[x * 4 + 3] != 0;
            both += above[x * 4 + 3] && below[x * 4 + 3];
        }
        if (filled * 10 > width || both * 5 < width * 2) continue;
        for (int x = 0; x < width; ++x)
            if (above[x * 4 + 3] && below[x * 4 + 3]) {
                for (int c = 0; c < 3; ++c)
                    row[x * 4 + c] = (uint8_t)((above[x * 4 + c] + below[x * 4 + c]) / 2);
                row[x * 4 + 3] = 255;
            }
    }
}

/* Keep the place of a fitting that has a model. F0107 puts the front graphic
 * on the wall straight ahead, and the same place on the other walls follows
 * from that. */
static void note_wall_fitting(CSB_V22_GLViewportState *state,
    const CSB_V1_BootProfile *profile, const uint8_t *graphics, size_t graphics_size,
    const CSB_V22_WideCell *cell, int global, const float normal[3], int decal)
{
    static const CSB_V22_WideCell ahead = {.depth = 1};
    const unsigned kind = dm1_modern_fitting_kind(global);
    if (!kind || !state->carved_stone || state->wall_fitting_count >= CSB_V22_GL_MAX_ACTORS ||
        !csb_v22_scan_load_fitting(&state->fitting_scans[kind], kind)) return;
    float *place = state->fitting_place[kind];
    if (!(place[2] > 0.0f)) {
        uint8_t indices[CSB_V22_FLOOR_DECAL_PIXELS];
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        CSB_V22_WallOrnamentWorld world;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                (uint16_t)(260 + 2 * global), indices, sizeof(indices), &receipt) ||
            !receipt.width || !receipt.height ||
            receipt.pixel_count != (size_t)receipt.width * receipt.height ||
            !csb_v22_wall_ornament_world_build(csb_v22_scene_layout(profile),
                csb_v22_scene_layout_size(profile), wall_coordinate_set(profile, global),
                &ahead, CSB_V22_WALL_ORNAMENT_FRONT, receipt.width, receipt.height, 0,
                &world)) return;
        int left = receipt.width, right = -1, top = receipt.height, bottom = -1;
        for (int y = 0; y < receipt.height; ++y)
            for (int x = 0; x < receipt.width; ++x) {
                if (indices[y * receipt.width + x] == 10) continue;
                if (x < left) left = x;
                if (x > right) right = x;
                if (y < top) top = y;
                bottom = y;
            }
        if (right < left) return;
        const float wide = (world.position[1][0] - world.position[0][0]) / receipt.width;
        const float high = (world.position[0][1] - world.position[3][1]) / receipt.height;
        place[0] = world.position[0][0] + 0.5f * wide * (float)(left + right + 1);
        place[1] = world.position[0][1] - 0.5f * high * (float)(top + bottom + 1);
        place[2] = high * (float)(bottom - top + 1);
    }
    const int item = state->wall_fitting_count++;
    state->wall_fittings[item].kind = kind;
    state->wall_fittings[item].decal = decal;
    state->wall_fittings[item].along = place[0];
    state->wall_fittings[item].map_x = cell->map_x;
    state->wall_fittings[item].map_y = cell->map_y;
    /* The manacles are as broad as in DM1 Modern, 0.8 of a wall. */
    state->wall_fittings[item].size =
        fminf(place[2], 0.40f / state->fitting_scans[kind].half_width);
    memcpy(state->wall_fittings[item].normal, normal, 3 * sizeof(float));
    /* Right along the wall is the normal turned a quarter. */
    state->wall_fittings[item].wall[0] =
        (float)cell->lateral + 0.5f * normal[0] + normal[2] * place[0];
    state->wall_fittings[item].wall[1] = place[1];
    state->wall_fittings[item].wall[2] =
        -(float)cell->depth + 0.5f * normal[2] - normal[0] * place[0];
}

/* Leave out the Things that stand behind walls. A scene has room for 32
 * models, and a few groups in the next room can fill it. A body may reach
 * out of its square, so its surroundings count as well. */
static int drop_hidden_things(CSB_V22_WideThings *things, const CSB_V22_WideCells *cells,
                              const float eye[3])
{
    enum { SIDE = 16 };
    uint8_t solid[CSB_V22_WIDE_MAX_DEPTH + 1][2 * SIDE + 1] = {{0}};
    int kept = 0;
    for (int i = 0; i < cells->count; ++i) {
        const CSB_V22_WideCell *cell = &cells->cells[i];
        const int type = (cell->raw_square >> 5) & 7;
        if (cell->depth >= 0 && cell->depth <= CSB_V22_WIDE_MAX_DEPTH &&
            abs(cell->lateral) <= SIDE)
            solid[cell->depth][cell->lateral + SIDE] =
                type == 0 || (type == 6 && !(cell->raw_square & 4));
    }
    for (int i = 0; i < things->count; ++i) {
        const CSB_V22_WideCell *cell = &cells->cells[things->cell_indices[i]];
        int seen = 0;
        for (int sample = 0; sample < 49 && !seen; ++sample) {
            const float x = (float)cell->lateral + 0.25f * (float)(sample % 7 - 3) - eye[0];
            const float z = -(float)cell->depth + 0.25f * (float)(sample / 7 - 3) - eye[2];
            const int steps = (int)(sqrtf(x * x + z * z) * 20.0f) + 1;
            seen = 1;
            for (int step = 1; step < steps && seen; ++step) {
                const float part = (float)step / (float)steps;
                const int depth = (int)lroundf(-(eye[2] + part * z));
                const int lateral = (int)lroundf(eye[0] + part * x);
                /* The sample itself may lie in the wall beside its square. */
                if (depth == cell->depth && lateral == cell->lateral) break;
                if (depth >= 0 && depth <= CSB_V22_WIDE_MAX_DEPTH && abs(lateral) <= SIDE)
                    seen = !solid[depth][lateral + SIDE];
            }
        }
        if (!seen) continue;
        things->items[kept] = things->items[i];
        things->cell_indices[kept++] = things->cell_indices[i];
    }
    const int dropped = things->count - kept;
    things->count = kept;
    return dropped;
}

/* The nearest fittings darken the wall behind them. */
static void note_fitting_shadow(CSB_V22_GLViewportState *state, int item)
{
    const float *normal = state->wall_fittings[item].normal;
    const float *wall = state->wall_fittings[item].wall;
    const float along = state->wall_fittings[item].along;
    /* Back from the middle of the graphic to the middle of the square. */
    const float x = wall[0] - 0.5f * normal[0] - normal[2] * along;
    const float z = wall[2] - 0.5f * normal[2] + normal[0] * along;
    const float entry[8] = {roundf(x), roundf(z),
        normal[2] > 0.5f ? 2.0f : normal[0] > 0.0f ? 1.0f : 3.0f,
        (float)state->wall_fittings[item].kind, along, wall[1],
        state->wall_fittings[item].size,
        dm1_modern_fitting_mesh(state->wall_fittings[item].kind)->depth};
    int at = state->fitting_shadow_count;
    while (at > 0 && state->fitting_shadows[at - 1][0] * state->fitting_shadows[at - 1][0] +
               state->fitting_shadows[at - 1][1] * state->fitting_shadows[at - 1][1] >
           entry[0] * entry[0] + entry[1] * entry[1]) --at;
    if (at == CSB_V22_GL_MAX_STONE_FITTINGS) return;
    if (state->fitting_shadow_count < CSB_V22_GL_MAX_STONE_FITTINGS) ++state->fitting_shadow_count;
    memmove(state->fitting_shadows[at + 1], state->fitting_shadows[at],
            (size_t)(state->fitting_shadow_count - at - 1) * sizeof(entry));
    memcpy(state->fitting_shadows[at], entry, sizeof(entry));
}

/* Add the models of the wall fittings and take away their decals. A decal
 * stays when the scene has no room for the model. */
static int append_wall_fittings(CSB_V22_GLViewportState *state,
    const uint8_t active_palette_rgb6[16][3], CSB_V22_GLActorDraw *draws, int count,
    CSB_V22_GLWallDecal *decals, int *decal_count)
{
    float white = 0.0f;
    for (int c = 0; c < 3; ++c)
        white = fmaxf(white, (float)active_palette_rgb6[15][c] / 63.0f);
    /* From the last, so that the numbers of the other decals hold. */
    for (int i = state->wall_fitting_count - 1; i >= 0 && count < CSB_V22_GL_MAX_ACTORS; --i) {
        const unsigned kind = state->wall_fittings[i].kind;
        const float *normal = state->wall_fittings[i].normal, *wall = state->wall_fittings[i].wall;
        const float size = state->wall_fittings[i].size;
        const int decal = state->wall_fittings[i].decal;
        CSB_V22_Scan *scan = &state->fitting_scans[kind];
        CSB_V22_ActorPacket *packet = &state->actor_packets[count];
        CSB_V22_GLActorDraw *draw = &draws[count];
        float *world = packet->vertices;
        if (!scan->texture_id) {
            if (++state->next_texture_id == 0) return -1;
            scan->texture_id = state->next_texture_id;
        }
        if (scan->vertex_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES) {
            if (!state->scan_world[count])
                state->scan_world[count] = malloc((size_t)CSB_V22_SCAN_MAX_VERTICES *
                                                  8u * sizeof(float));
            world = state->scan_world[count];
            if (!world || scan->vertex_count > CSB_V22_SCAN_MAX_VERTICES) return -1;
        }
        memcpy(world, scan->vertices, (size_t)scan->vertex_count * 8u * sizeof(float));
        for (int v = 0; v < scan->vertex_count; ++v) {
            float *at = world + v * 8;
            const float x = at[0] * size, z = at[2] * size, nx = at[5], nz = at[7];
            at[0] = wall[0] + normal[2] * x + normal[0] * z;
            at[1] = wall[1] + at[1] * size;
            at[2] = wall[2] - normal[0] * x + normal[2] * z;
            at[5] = normal[2] * nx + normal[0] * nz;
            at[7] = normal[2] * nz - normal[0] * nx;
        }
        const unsigned face = normal[2] > 0.5f ? 0u : normal[0] > 0.0f ? 1u : 2u;
        memset(draw, 0, sizeof(*draw));
        packet->vertex_count = scan->vertex_count;
        packet->extended_vertices = world == packet->vertices ? NULL : world;
        packet->extended_shape_id = UINT32_C(0x57460000) + kind * 4u + face;
        draw->packet = packet;
        draw->rgba = scan->color;
        draw->detail_rgba = scan->detail;
        draw->rgba_size = draw->detail_size =
            (size_t)scan->width * CSB_V22_SCAN_TEXTURE_SIZE * 4u;
        draw->width = scan->width;
        draw->height = CSB_V22_SCAN_TEXTURE_SIZE;
        draw->texture_id = scan->texture_id;
        draw->metallic_bands = scan->metallic_bands ? scan->metallic_bands | 16u : 0u;
        draw->sculpt_skin = 1;
        draw->sculpt_light = viewport_linear(white);
        draw->recessed = 1;
        if (kind == DM1_FITTING_MEDUSA) {
            draw->fountain_gain = CSB_V22_FITTING_GAIN * dm1_modern_fitting_mesh(kind)->gain;
            draw->fountain_seconds = csb_v22_sculpt_water();
        }
        draw->actor_key = UINT32_C(0x80000000) | (uint32_t)state->wall_fittings[i].map_x << 16 |
            (uint32_t)state->wall_fittings[i].map_y << 8 | kind << 3 | face << 1 | 1u;
        ++count;
        note_fitting_shadow(state, i);
        memmove(decals + decal, decals + decal + 1,
                (size_t)(*decal_count - decal - 1) * sizeof(*decals));
        memmove(state->wall_clips + decal, state->wall_clips + decal + 1,
                (size_t)(*decal_count - decal - 1) * sizeof(*state->wall_clips));
        --*decal_count;
    }
    return count;
}

/* Hang the front graphic of an ornament on a side wall, in the place that
 * F0107 gives it on the wall straight ahead. The side graphics of F0107 are
 * drawn for one angle and have only a few pixels. The caller has built the
 * world of the side graphic and keeps its slot and normal. */
static int turn_front_ornament(const CSB_V1_BootProfile *profile,
    const CSB_V22_WideCell *cell, int global, int width, int height,
    CSB_V22_WallOrnamentWorld *world)
{
    static const CSB_V22_WideCell ahead = {.depth = 1};
    CSB_V22_WallOrnamentWorld front;
    if (!csb_v22_wall_ornament_world_build(csb_v22_scene_layout(profile),
            csb_v22_scene_layout_size(profile), wall_coordinate_set(profile, global),
            &ahead, CSB_V22_WALL_ORNAMENT_FRONT, width, height, 0, &front)) return 0;
    world->width = front.width;
    world->height = front.height;
    world->mirror = 0;
    for (int v = 0; v < 4; ++v) {
        /* Right along the wall is the normal turned a quarter. */
        world->position[v][0] = (float)cell->lateral + 0.5f * world->normal[0];
        world->position[v][1] = front.position[v][1];
        world->position[v][2] = -(float)cell->depth - world->normal[0] * front.position[v][0];
        memcpy(world->uv[v], front.uv[v], sizeof(world->uv[v]));
        world->q[v] = 1.0f;
    }
    return 1;
}

/* Draw the letters of the readable text right ahead as one decal. F0107 has
 * them only on D1C's front face. Returns -1 when that is not possible. */
static int readable_wall_text(CSB_V22_GLViewportState *state,
                              const CSB_V1_BootProfile *profile, const uint8_t palette[16][3],
                              const uint8_t *graphics, size_t graphics_size,
                              const CSB_V22_WideCell *cell, CSB_V22_WallOrnamentFace face,
                              int slot, int count)
{
    CSB_V22_InscriptionWorld *inscription = &state->inscription_world;
    CSB_V22_WallOrnamentWorld *world;
    int width, height;
    if (slot != DM1_V1_VIEW_WALL_D1C_FRONT_PC34 ||
        face != CSB_V22_WALL_ORNAMENT_FRONT || cell->depth != 1 ||
        count >= CSB_V22_GL_MAX_WALL_DECALS || !graphics) return -1;
    if (!load_inscription_font(state, profile, graphics, graphics_size))
        return -1;
    if (!csb_v22_inscription_world_build(profile, cell,
            state->inscription_font, state->inscription_font_size,
            state->inscription_font_width, state->inscription_plaque_width,
            fmtowns_system_glyph, NULL, inscription)) return -1;
    width = inscription->right - inscription->left;
    height = inscription->bottom - inscription->top;
    if (width <= 0 || height <= 0 ||
        (size_t)width * height > CSB_V22_FLOOR_DECAL_PIXELS) return -1;
    if (!state->wall_rgba[count])
        state->wall_rgba[count] = malloc(CSB_V22_FLOOR_DECAL_PIXELS * 4u);
    if (!state->wall_rgba[count]) return -1;
    state->wall_graphic[count] = 0;
    for (int py = 0; py < height; ++py) for (int px = 0; px < width; ++px) {
        unsigned index = inscription->pixels[
            (inscription->top + py) * 224 + inscription->left + px];
        uint8_t *rgba = state->wall_rgba[count] + ((size_t)py * width + px) * 4u;
        if (index == CSB_V22_INSCRIPTION_CLEAR) {
            memset(rgba, 0, 4);
            continue;
        }
        if (index >= 16) return -1;
        for (int c = 0; c < 3; ++c) {
            if (palette[index][c] > 63) return -1;
            rgba[c] = (uint8_t)((palette[index][c] * 255u + 31u) / 63u);
        }
        rgba[3] = 255;
    }
    world = &state->wall_world[count];
    memset(world, 0, sizeof(*world));
    world->source_slot = slot;
    world->width = width; world->height = height;
    world->normal[2] = 1.0f;
    for (int corner = 0; corner < 4; ++corner) {
        memcpy(world->position[corner], inscription->position[corner],
               sizeof(world->position[corner]));
        world->q[corner] = inscription->q[corner];
        world->uv[corner][0] = (float)(corner == 1 || corner == 2);
        world->uv[corner][1] = (float)(corner >= 2);
    }
    if (!csb_v22_wall_ornament_clip(world, cell, face,
            &state->wall_clips[count])) return -1;
    return state->wall_clips[count].count != 0;
}

static void draw_wall_text(const CSB_V22_GLViewportState *state, int count,
                           CSB_V22_GLWallDecal *draw)
{
    draw->world = &state->wall_world[count];
    draw->rgba = state->wall_rgba[count];
    draw->width = state->wall_world[count].width;
    draw->height = state->wall_world[count].height;
    draw->rgba_size = (size_t)draw->width * draw->height * 4u;
}

/* F0171/F0172 select the ornament independently for each wall face.
 * The existing inscription resolver includes the ordered C02/C03 overrides
 * and random face permissions. F0172 T0172010 treats closed fake walls
 * as walls for explicit C02/C03 assignments, but bypasses F0171 random
 * decoration. The resolver preserves that distinction. */
static int prepare_wide_wall_decals(
    CSB_V22_GLViewportState *state, const CSB_V1_RuntimeProfile *runtime,
    const CSB_V1_BootProfile *profile, const uint8_t palette[16][3],
    const uint8_t *graphics, size_t graphics_size, const CSB_V22_WideScene *scene,
    CSB_V22_GLWallDecal draws[CSB_V22_GL_MAX_WALL_DECALS])
{
    uint8_t indices[CSB_V22_FLOOR_DECAL_PIXELS];
    int count = 0;
    const int japanese = profile->variant_id == CSB_V1_VARIANT_FMTOWNS_JA;
    if (state->wall_graphics != graphics ||
        state->wall_graphics_size != graphics_size ||
        memcmp(state->wall_palette, palette, sizeof(state->wall_palette))) {
        memset(state->wall_graphic, 0, sizeof(state->wall_graphic));
        memset(state->fitting_place, 0, sizeof(state->fitting_place));
        state->inscription_font_variant = 0;
        state->wall_graphics = graphics;
        state->wall_graphics_size = graphics_size;
        memcpy(state->wall_palette, palette, sizeof(state->wall_palette));
    }
    for (int i = 0; i < scene->cells.count; ++i) {
        const CSB_V22_WideCell *cell = &scene->cells.cells[i];
        int type = (cell->raw_square >> 5) & 7;
        if (type != 0 && !(type == 6 && !(cell->raw_square & 4))) continue;
        if (cell->depth < 1 || cell->depth > 3) continue;
        for (int f = 0; f < 3; ++f) {
            CSB_V22_WallOrnamentFace face = (CSB_V22_WallOrnamentFace)f;
            int slot = wide_wall_slot(cell, face), nx, ny, raw, ordinal, global;
            int depth = cell->depth - (face == CSB_V22_WALL_ORNAMENT_FRONT);
            int side = cell->lateral +
                (face == CSB_V22_WALL_ORNAMENT_RIGHT ? 1 :
                 face == CSB_V22_WALL_ORNAMENT_LEFT ? -1 : 0);
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            if (slot < 0) continue;
            if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                    runtime->party_dir, depth, side, runtime->party_x,
                    runtime->party_y, &nx, &ny)) return -1;
            raw = csb_v1_dungeon_f0151_get_square_pc34(
                runtime->dungeon_handle, runtime->current_level, nx, ny);
            if (raw < 0) return -1;
            if ((raw >> 5) == 0 || ((raw >> 5) == 6 && !(raw & 4))) continue;
            int lines = 0, text_width = 0, text_height = 0;
            ordinal = csb_v1_wall_aspect_inscription_ordinal_callback(
                (void *)runtime, cell->map_x, cell->map_y, slot, &lines);
            /* The carved stone shows every text itself. F0107 has a scribble
             * for those on other faces than the one ahead. */
            if (state->carved_stone && !japanese &&
                (ordinal < 0 || (ordinal == 1 && lines > 0)) &&
                runtime == &profile->runtime && graphics &&
                count < CSB_V22_GL_MAX_WALL_DECALS &&
                cut_wall_text(state, profile, palette, graphics, graphics_size,
                              cell, face, slot, count)) {
                if (!state->wall_clips[count].count) continue;
                draw_wall_text(state, count, &draws[count]);
                ++count;
                continue;
            }
            const int readable = ordinal < 0;
            if (readable && !japanese) {
                const int drawn = runtime != &profile->runtime ? -1 :
                    readable_wall_text(state, profile, palette, graphics, graphics_size,
                                       cell, face, slot, count);
                if (drawn < 0) return -1;
                if (drawn) { draw_wall_text(state, count, &draws[count]); ++count; }
                continue;
            }
            /* F31J F0107 puts its text on the plate G260, which the other
             * editions do not have. The plate comes first. */
            if (readable) {
                if (runtime != &profile->runtime) return -1;
                ordinal = 1;
                lines = 0;
            }
            if (!ordinal) continue;
            global = ordinal - 1;
            if (global < 0 || global >= 60) return -1;
            /* Text on a side or distant wall is the unreadable plaque.
             * F0107 cuts it below the last line of its text (G0204). */
            if (global == 0 && lines > 0 && lines < 4 &&
                !csb_v1_unreadable_inscription_shift(slot, lines, 1,
                    &text_width, &text_height)) text_height = 0;
            /* The carved stone hangs the front graphic on side walls too. */
            const int turned = state->carved_stone &&
                (global > 3 || (japanese && global == 0)) &&
                face != CSB_V22_WALL_ORNAMENT_FRONT;
            int graphic = 259 + 2 * global +
                (face == CSB_V22_WALL_ORNAMENT_FRONT || turned);
            if (count >= CSB_V22_GL_MAX_WALL_DECALS || !graphics ||
                !csb_v22_scene_layout(profile)) return -1;
            /* Wide lanes reuse slot 14. Only D1C has the live sensor.
             * Keep the portrait ordinal above the native graphic bits so
             * a consumed sensor invalidates even an unchanged frame. */
            int portrait = slot == 14 && cell->lateral == 0
                ? csb_v1_fmtowns_front_wall_portrait_index(runtime) : -1;
            int cache_key = graphic | ((portrait + 1) << 10);
            if (state->wall_graphic[count] != cache_key) {
                state->wall_graphic[count] = 0;
                if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                        (uint16_t)graphic, indices, sizeof(indices), &receipt) ||
                    !receipt.width || !receipt.height || receipt.width > 160 ||
                    receipt.height > 112 ||
                    receipt.pixel_count > CSB_V22_FLOOR_DECAL_PIXELS ||
                    receipt.pixel_count != (size_t)receipt.width * receipt.height)
                    return -1;
                if (!state->wall_rgba[count])
                    state->wall_rgba[count] = malloc(CSB_V22_FLOOR_DECAL_PIXELS * 4u);
                if (!state->wall_rgba[count]) return -1;
                for (size_t p = 0; p < receipt.pixel_count; ++p) {
                    unsigned index = indices[p];
                    uint8_t *rgba = state->wall_rgba[count] + p * 4u;
                    if (index >= 16) return -1;
                    for (int c = 0; c < 3; ++c) {
                        if (palette[index][c] > 63) return -1;
                        rgba[c] = (uint8_t)((palette[index][c] * 255u + 31u) / 63u);
                    }
                    rgba[3] = index == 10 ? 0 : 255;
                }
                if (state->carved_stone) {
                    /* Ornament 33 is moss. The shader tells its dull green from
                     * the slime of a drain and the gems of a lock. */
                    for (size_t p = 0; global == 33 && p < receipt.pixel_count; ++p) {
                        uint8_t *rgba = state->wall_rgba[count] + p * 4u;
                        if (rgba[1] <= 2u * rgba[0] || rgba[1] <= 2u * rgba[2]) continue;
                        rgba[0] = (uint8_t)(rgba[1] * 64u / 100u);
                        rgba[2] = (uint8_t)(rgba[1] * 10u / 100u);
                    }
                    close_wall_joint(state->wall_rgba[count], receipt.width, receipt.height);
                    /* G260+2n is the front graphic. */
                    if (!(graphic & 1)) {
                        uint8_t *art = state->wall_rgba[count];
                        const int w = receipt.width, h = receipt.height;
                        dm1_modern_mend_plate(art, w, h, global);
                        if (global == 22 || global == 28) dm1_modern_stone_lock(art, w, h);
                        /* Ornament 43 is a mirror: gray glass with its shine in
                         * place of cyan with streaks of white and gray. */
                        for (int p = 0; global == 43 && p < w * h; ++p) {
                            static const uint8_t glass[3] = {62, 76, 112}, shine[3] = {122, 142, 172};
                            uint8_t *c = art + p * 4;
                            if (!c[3] || c[2] < 64u || (c[0] > c[2] + 8u && c[0] > c[1] + 8u)) continue;
                            memcpy(c, c[2] > 2u * c[0] ? glass : shine, 3u);
                        }
                        /* The mirrors have a frame of their own. An iron hook and an
                         * iron ring hang on plates 4 and 6. */
                        if (global != 43 && global != 4 && global != 6 &&
                            !dm1_modern_plain_metal(art, w, h))
                            dm1_modern_turquoise_plate(art, w, h);
                    }
                }
                if (portrait >= 0 && !wide_wall_portrait(profile, palette,
                        graphics, graphics_size, portrait,
                        1004 + 15 * wall_coordinate_set(profile, global) + slot,
                        receipt.width, receipt.height, state->wall_rgba[count]))
                    return -1;
                state->wall_graphic[count] = cache_key;
                state->wall_width[count] = receipt.width;
                state->wall_height[count] = receipt.height;
            }
            int width = state->wall_width[count], height = state->wall_height[count];
            if (!csb_v22_wall_ornament_world_build(csb_v22_scene_layout(profile),
                    csb_v22_scene_layout_size(profile), wall_coordinate_set(profile, global),
                    cell, face, width, height, text_height, &state->wall_world[count]) ||
                state->wall_world[count].source_slot != slot ||
                (turned && !turn_front_ornament(profile, cell, global, width, height,
                    &state->wall_world[count])) ||
                !csb_v22_wall_ornament_clip(&state->wall_world[count], cell, face,
                    &state->wall_clips[count])) return -1;
            if (!state->wall_clips[count].count) continue;
            /* The carved stone opens alcoves behind the wall itself. */
            if (state->carved_stone && global >= 1 && global <= 3 &&
                state->stone_room_count < CSB_V22_GL_MAX_STONE_ROOMS) {
                float *room = state->stone_rooms[state->stone_room_count++];
                room[0] = (float)cell->lateral;
                room[1] = (float)-cell->depth;
                room[2] = face == CSB_V22_WALL_ORNAMENT_FRONT ? 2.0f :
                          face == CSB_V22_WALL_ORNAMENT_RIGHT ? 1.0f : 3.0f;
                room[3] = (float)global;
            } else if (state->eye_open && slot == 14 && !cell->lateral &&
                       cell->depth == 1 && dm1_modern_fitting_kind(global)) {
                /* F0124 puts C041 over the ornament. A fountain or torch lies
                 * inside the ring, and must not stand out of the tunnel. */
                continue;
            } else {
                draws[count].world = &state->wall_world[count];
                draws[count].rgba = state->wall_rgba[count];
                draws[count].rgba_size = (size_t)width * height * 4u;
                draws[count].width = width; draws[count].height = height;
                note_wall_fitting(state, profile, graphics, graphics_size, cell, global,
                                  state->wall_world[count].normal, count);
                ++count;
                if (japanese && global == 0 && runtime == &profile->runtime &&
                    count < CSB_V22_GL_MAX_WALL_DECALS) {
                    /* The letters follow. An unknown one leaves the plate bare. */
                    const int drawn = state->carved_stone ?
                        cut_wall_text(state, profile, palette, graphics, graphics_size,
                                      cell, face, slot, count) :
                        readable ? readable_wall_text(state, profile, palette, graphics,
                                       graphics_size, cell, face, slot, count) : 0;
                    if (drawn > 0 && state->wall_clips[count].count) {
                        draw_wall_text(state, count, &draws[count]);
                        ++count;
                    }
                }
            }
            /* F0107 returns alcove only to the front-wall caller. F0115
             * then traverses C05..C10 on the cell opposite the view direction.
             * Side-wall calls ignore the return value. */
            if (face == CSB_V22_WALL_ORNAMENT_FRONT && global >= 1 && global <= 3) {
                int pile = 0;
                for (int t = 0; t < scene->things.count; ++t) {
                    const CSB_V22_SceneThing *thing = &scene->things.items[t];
                    CSB_V1_F0115AlcovePlan plan;
                    CSB_V22_WideAlcoveObject object;
                    int native, width, height;
                    if (thing->map_x != cell->map_x || thing->map_y != cell->map_y ||
                        thing->cell != ((runtime->party_dir + 2) & 3)) continue;
                    if (thing->type == 4) continue; /* F0115 breaks before creatures. */
                    if (thing->type == 14) continue;
                    if (thing->type == 15) {
                        /* F0115 draws a rebirth only here. The other
                         * explosions have no place in a wall. */
                        const int step = (int)thing->explosion_type - 100;
                        if (step >= 0 && step <= 1 && state->rebirth_count <
                                (int)(sizeof(state->rebirths) / sizeof(state->rebirths[0]))) {
                            const int item = state->rebirth_count++;
                            state->rebirths[item].handle = thing->handle;
                            state->rebirths[item].step = step;
                            state->rebirths[item].x = (float)cell->lateral;
                            state->rebirths[item].plane = 0.5f - (float)cell->depth;
                        }
                        continue;
                    }
                    if (thing->type < 5 || thing->type > 10) return -1;
                    native = csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                        thing->type, thing->object_subtype);
                    if (!csb_v1_viewport_f0115_alcove_plan_pc34(native, slot,
                            runtime->party_dir, pile, &plan) ||
                        count >= CSB_V22_GL_MAX_WALL_DECALS) return -1;
                    if (state->wall_graphic[count] != plan.graphic) {
                        state->wall_graphic[count] = 0;
                        if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                                (uint16_t)plan.graphic, indices, sizeof(indices), &receipt) ||
                            !receipt.width || !receipt.height || receipt.width > 160 ||
                            receipt.height > 112 ||
                            receipt.pixel_count > CSB_V22_FLOOR_DECAL_PIXELS ||
                            receipt.pixel_count != (size_t)receipt.width * receipt.height)
                            return -1;
                        if (!state->wall_rgba[count])
                            state->wall_rgba[count] = malloc(CSB_V22_FLOOR_DECAL_PIXELS * 4u);
                        if (!state->wall_rgba[count]) return -1;
                        for (size_t px = 0; px < receipt.pixel_count; ++px) {
                            unsigned index = indices[px];
                            uint8_t *rgba = state->wall_rgba[count] + px * 4u;
                            if (index >= 16) return -1;
                            for (int c = 0; c < 3; ++c) {
                                if (palette[index][c] > 63) return -1;
                                rgba[c] = (uint8_t)((palette[index][c] * 255u + 31u) / 63u);
                            }
                            rgba[3] = index == 10 ? 0 : 255;
                        }
                        state->wall_graphic[count] = plan.graphic;
                        state->wall_width[count] = receipt.width;
                        state->wall_height[count] = receipt.height;
                    }
                    width = state->wall_width[count];
                    height = state->wall_height[count];
                    if (!csb_v22_wide_alcove_object_build(csb_v22_scene_layout(profile),
                            csb_v22_scene_layout_size(profile), cell, thing,
                            runtime->party_dir, slot, pile++, width, height, &object) ||
                        !csb_v22_wall_ornament_clip(&object.world, cell, face,
                            &state->wall_clips[count])) return -1;
                    if (!state->wall_clips[count].count) continue;
                    if (state->carved_stone && (thing->type != 5 || thing->object_subtype != 2) &&
                        native_scan(state, thing, native) &&
                        plan.graphic == native &&
                        state->alcove_scan_count < CSB_V22_GL_MAX_ACTORS) {
                        const float (*corner)[3] = object.world.position;
                        const int item = state->alcove_scan_count++;
                        state->alcove_scans[item].thing = thing;
                        state->alcove_scans[item].graphic = native;
                        state->alcove_scans[item].mirror = object.mirror;
                        state->alcove_scans[item].layer = pile - 1;
                        state->alcove_scans[item].x = 0.5f * (corner[0][0] + corner[1][0]);
                        state->alcove_scans[item].y = corner[2][1];
                        state->alcove_scans[item].z = corner[2][2];
                        state->alcove_scans[item].scale =
                            (corner[1][0] - corner[0][0]) / (float)width;
                        continue;
                    }
                    state->wall_world[count] = object.world;
                    /* Draw objects in front of their plaque, in F0115 list
                     * order. Clip on the exact wall plane before biasing. */
                    for (int v = 0; v < state->wall_clips[count].count; ++v)
                        state->wall_clips[count].vertex[v].position[2] +=
                            0.0001f * (float)(pile + 1);
                    draws[count].world = &state->wall_world[count];
                    draws[count].rgba = state->wall_rgba[count];
                    draws[count].rgba_size = (size_t)width * height * 4u;
                    draws[count].width = width; draws[count].height = height;
                    ++count;
                }
            }
        }
    }
    return count;
}

/* F31 F0109 composes the map-local ornament on the native D1 panel
 * before F0111 draws it. Its native color 9 is transparent, unlike
 * frame color 10. Each door face carries the part of the ornament that lies
 * on it, so moving and split doors take it along. A destroyed door keeps
 * none. */
static int append_wide_door_ornaments(
    CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t palette[16][3],
    const uint8_t *graphics, size_t graphics_size, const CSB_V22_WideScene *scene,
    CSB_V22_GLWallDecal *draws, int count)
{
    const CSB_V1_DungeonData *d=runtime->dungeon_handle;
    uint8_t indices[96*88];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int built=-1;
    CSB_V22_WideDoorDecor decor;
    state->door_window_count=0;
    for (int n=0;n<scene->mesh.quad_count;++n) {
        const CSB_V22_MeshQuad *quad=&scene->mesh.quads[n];
        const int i=quad->source_square;
        if (quad->surface!=CSB_V22_MESH_DOOR || quad->door_shadow_skip==2 ||
            i<0 || i>=scene->cells.count) continue;
        const CSB_V22_WideCell *cell=&scene->cells.cells[i];
        if ((cell->raw_square>>5)!=4 || cell->depth<1 || cell->depth>3) continue;
        /* Only the side that faces the party. */
        if (!(quad->normal[2]>0.5f ||
              (quad->normal[0]>0.5f && cell->lateral<0) ||
              (quad->normal[0]< -0.5f && cell->lateral>0))) continue;
        if (!d || !graphics || !csb_v22_scene_layout(profile)) return -1;
        if (built!=i) {
            if (!csb_v22_wide_door_decor_build(d,&scene->cells,i,runtime->current_level,
                    graphics,graphics_size,csb_v22_scene_layout(profile),
                    csb_v22_scene_layout_size(profile),&decor)) return -1;
            built=i;
        }
        if (!decor.ornament.present) continue;
        const CSB_V22_DoorDecorRect *r=&decor.ornament;
        /* Corners 0 to 3 run bottom left, bottom right, top right, top left. */
        const CSB_V22_MeshVertex *c=quad->vertices;
        const float u0=c[0].u,u1=c[1].u,v0=c[0].v,v1=c[3].v;
        if (u0==u1 || v0==v1) continue;
        const float x0=fmaxf((float)r->x/96.0f,fminf(u0,u1));
        const float x1=fminf((float)(r->x+r->width)/96.0f,fmaxf(u0,u1));
        const float y0=fmaxf(1.0f-(float)(r->y+r->height)/88.0f,fminf(v0,v1));
        const float y1=fminf(1.0f-(float)r->y/88.0f,fmaxf(v0,v1));
        if (x1-x0<0.002f || y1-y0<0.002f) continue;
        if (count>=CSB_V22_GL_MAX_WALL_DECALS) break;
        /* The openings of the barred windows: columns 3 to 26 and rows 3 to 15
         * of G441, rows 4 to 15 of the arched G445. The Atari ST has these
         * pictures inside one of the whole door, so look for their corner. */
        const int window=r->graphic_index==441 || r->graphic_index==445;
        int left=0,top=0;
        if (window) {
            if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,
                    (uint16_t)r->graphic_index,indices,sizeof(indices),&receipt) ||
                receipt.width!=r->width || receipt.height!=r->height) return -1;
            left=r->width; top=-1;
            for (int j=0;j<r->width*r->height;++j) if (indices[j]!=9) {
                if (top<0) top=j/r->width;
                if (j%r->width<left) left=j%r->width;
            }
            if (top<0) left=top=0;
        }
        if (window && state->door_window_count<CSB_V22_GL_MAX_DOOR_WINDOWS) {
            float *box=state->door_windows[state->door_window_count++];
            const float px[2]={(float)(r->x+left)+3.0f,(float)(r->x+left)+27.0f};
            const float py[2]={(float)(r->y+top)+16.0f,
                (float)(r->y+top)+(r->graphic_index==445 ? 4.0f : 3.0f)};
            float at[2][3];
            for (int k=0;k<2;++k) {
                const float a=(px[k]/96.0f-u0)/(u1-u0), b=(1.0f-py[k]/88.0f-v0)/(v1-v0);
                at[k][0]=c[0].x+(c[1].x-c[0].x)*a;
                at[k][1]=c[0].y+(c[3].y-c[0].y)*b;
                at[k][2]=c[0].z+(c[1].z-c[0].z)*a;
            }
            for (int k=0;k<3;++k) {
                box[k]=fminf(at[0][k],at[1][k]); box[4+k]=fmaxf(at[0][k],at[1][k]);
                /* Through the whole thickness of the door. */
                if (k!=1 && fabsf(quad->normal[k])>0.5f) { box[k]-=0.07f; box[4+k]+=0.07f; }
            }
            box[3]=r->graphic_index==445; box[7]=0.0f;
        }
        int key=-r->graphic_index;
        if (state->wall_graphic[count]!=key) {
            if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,
                    (uint16_t)r->graphic_index,indices,sizeof(indices),&receipt) ||
                receipt.width!=r->width || receipt.height!=r->height) return -1;
            state->wall_graphic[count]=0;
            if (!state->wall_rgba[count])
                state->wall_rgba[count]=malloc(CSB_V22_FLOOR_DECAL_PIXELS*4u);
            if (!state->wall_rgba[count]) return -1;
            for (size_t j=0;j<receipt.pixel_count;++j) {
                unsigned index=indices[j];
                if (index>=16) return -1;
                /* F31 G441's four native grille colors correspond to
                 * grayscale palette entries in the original closed D1C
                 * capture. */
                if (r->graphic_index==441) {
                    if (index==12) index=13;
                    else if (index==13) index=12;
                }
                uint8_t *rgba=state->wall_rgba[count]+j*4;
                for (int k=0;k<3;++k) {
                    if (palette[index][k]>63) return -1;
                    rgba[k]=(uint8_t)((palette[index][k]*255u+31u)/63u);
                }
                /* The original shows the square behind the door in color 10. */
                rgba[3]=index==9 || (window && indices[j]==10) ? 0 : 255;
            }
            state->wall_graphic[count]=key;
            state->wall_width[count]=r->width; state->wall_height[count]=r->height;
        }
        CSB_V22_WallOrnamentWorld *world=&state->wall_world[count];
        CSB_V22_WallClippedOrnament *clip=&state->wall_clips[count];
        memset(world,0,sizeof(*world)); memset(clip,0,sizeof(*clip));
        world->source_slot=14; world->zone_index=2000;
        world->source_graphic=r->graphic_index;
        world->width=r->width; world->height=r->height;
        clip->count=4;
        for (int k=0;k<3;++k) world->normal[k]=clip->normal[k]=quad->normal[k];
        for (int v=0;v<4;++v) {
            /* The ornament stands just ahead of the board relief. */
            const float u=v==1 || v==2 ? x1 : x0, h=v<2 ? y1 : y0;
            const float across=(u-u0)/(u1-u0), up=(h-v0)/(v1-v0);
            world->position[v][0]=c[0].x+(c[1].x-c[0].x)*across+quad->normal[0]*0.018f;
            world->position[v][1]=c[0].y+(c[3].y-c[0].y)*up;
            world->position[v][2]=c[0].z+(c[1].z-c[0].z)*across+quad->normal[2]*0.018f;
            /* Rounding must not leave the picture: the renderer refuses it. */
            world->uv[v][0]=fmaxf(0.0f,fminf(1.0f,
                (u*96.0f-(float)r->x)/(float)r->width));
            world->uv[v][1]=fmaxf(0.0f,fminf(1.0f,
                ((1.0f-h)*88.0f-(float)r->y)/(float)r->height));
            world->q[v]=1.0f;
            memcpy(clip->vertex[v].position,world->position[v],sizeof(world->position[v]));
            memcpy(clip->vertex[v].uv,world->uv[v],sizeof(world->uv[v]));
            clip->vertex[v].q=1.0f;
        }
        draws[count].world=world; draws[count].rgba=state->wall_rgba[count];
        draws[count].rgba_size=(size_t)r->width*r->height*4u;
        draws[count].width=r->width; draws[count].height=r->height;
        ++count;
    }
    return count;
}

/* The frame of the door ahead stands at the near side of its square, where
 * the walls beside it close the gap. Beside the view it stands at the panel
 * and ends at the sides of the square. */
static float wide_frame_z(int depth, int shift)
{
    return shift ? 0.045f-(float)depth : 0.5005f-(float)depth;
}

static float wide_frame_x(float x, int shift)
{
    return shift ? fmaxf(-0.499f,fminf(0.499f,x))+(float)shift : x;
}

static float wide_frame_u(int sx, int width, float w, int right)
{
    const float scale=w/80.0f;
    const float x=((float)(sx+(right?width:0))-112.0f)*scale;
    const float u=(wide_frame_x(x,1)-1.0f-((float)sx-112.0f)*scale)/((float)width*scale);
    return fmaxf(0.0f,fminf(1.0f,u));
}

/* F31 F0118/F0121/F0124 paint front-door frames at the C696
 * depth-specific zones. F0095 loads the wall-set jambs and tops;
 * F1000 mirrors the left jamb for the right side. Shift moves the part
 * that many squares to the right, and away is the depth it stands at. */
static int append_wide_front_frame_part(
    CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const uint8_t palette[16][3], const uint8_t *graphics, size_t graphics_size,
    int graphic, int zone, int mirror, int depth, int away, int shift,
    CSB_V22_GLWallDecal *draws,
    int count)
{
    uint8_t indices[CSB_V22_FLOOR_DECAL_PIXELS];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int sx,sy,width,height,cache_key=mirror ? -graphic : graphic;
    if (count>=CSB_V22_GL_MAX_WALL_DECALS) return -1;
    if (state->wall_graphic[count]==cache_key) {
        width=state->wall_width[count]; height=state->wall_height[count];
    } else {
        if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,(uint16_t)graphic,
                indices,sizeof(indices),&receipt) ||
            !receipt.width || !receipt.height || receipt.pixel_count>sizeof(indices))
            return -1;
        width=receipt.width; height=receipt.height;
        state->wall_graphic[count]=0;
        if (!state->wall_rgba[count])
            state->wall_rgba[count]=malloc(CSB_V22_FLOOR_DECAL_PIXELS*4u);
        if (!state->wall_rgba[count]) return -1;
        for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
            unsigned index=indices[y*width+(mirror ? width-1-x : x)];
            uint8_t *rgba=state->wall_rgba[count]+(y*width+x)*4;
            if (index>=16) return -1;
            /* G86 uses scattered 2/15 over stone 13. Keep the paired
             * joint highlights and let the wall material supply grain. */
            if (graphic==86 && zone==728 && width==32 && height==123 &&
                (index==2 || (index==15 && y!=35 && y!=65 && y!=92)))
                index=13;
            for (int c=0;c<3;++c) {
                if (palette[index][c]>63) return -1;
                rgba[c]=(uint8_t)((palette[index][c]*255u+31u)/63u);
            }
            rgba[3]=index==10 ? 0 : 255;
        }
        state->wall_graphic[count]=cache_key;
        state->wall_width[count]=width; state->wall_height[count]=height;
    }
    if (!csb_v1_media720_f0635_object_origin(csb_v22_scene_layout(profile),
            csb_v22_scene_layout_size(profile),zone,width,height,0,0,&sx,&sy)) return -1;
    CSB_V22_WallOrnamentWorld *world=&state->wall_world[count];
    CSB_V22_WallClippedOrnament *clip=&state->wall_clips[count];
    memset(world,0,sizeof(*world)); memset(clip,0,sizeof(*clip));
    world->source_slot=14; world->zone_index=zone; world->source_graphic=graphic;
    world->width=width; world->height=height; world->normal[2]=1;
    clip->count=4; clip->normal[2]=1;
    const float z=wide_frame_z(away,shift);
    const float w=CSB_V22_PROJECTION_A-CSB_V22_PROJECTION_B*wide_frame_z(depth,shift);
    /* F0116/F0117 paint the panel over the inner part of these jambs. Here
     * the frame stands ahead of the panel, so keep only the face, which is
     * as wide as that of the door three squares ahead. */
    const int face=zone>=718 && zone<=721 && width>10 ? 10 : width;
    const int edge[2]={mirror ? width-face : 0, mirror ? width : face};
    for (int v=0;v<4;++v) {
        int right=v==1 || v==2, bottom=v>=2;
        float nx=2.0f*(float)(sx+edge[right])/224.0f-1.0f;
        float ny=1.0f-2.0f*(float)(sy+(bottom?height:0))/136.0f;
        world->position[v][0]=wide_frame_x(nx*w/(160.0f/224.0f),shift);
        world->position[v][1]=CSB_V22_PROJECTION_EYE_Y+
            (ny-CSB_V22_PROJECTION_HORIZON)*w/(111.0f/136.0f);
        world->position[v][2]=z;
        world->uv[v][0]=shift ? wide_frame_u(sx,width,w,right) :
            (float)edge[right]/(float)width;
        world->uv[v][1]=(float)bottom;
        world->q[v]=CSB_V22_PROJECTION_A-CSB_V22_PROJECTION_B*z;
        memcpy(clip->vertex[v].position,world->position[v],sizeof(world->position[v]));
        memcpy(clip->vertex[v].uv,world->uv[v],sizeof(world->uv[v]));
        clip->vertex[v].q=world->q[v];
    }
    draws[count].world=world; draws[count].rgba=state->wall_rgba[count];
    draws[count].rgba_size=(size_t)width*height*4u;
    draws[count].width=width; draws[count].height=height;
    return count+1;
}

/* F31 F0118/F0121/F0124 and F0110 draw front frame buttons when
 * DOOR.Button is set. Its C696 anchor is independent of door state.
 * Project the native rectangle onto the Modern door plane. */
static int append_wide_front_door_frames(
    CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t palette[16][3],
    const uint8_t *graphics, size_t graphics_size, const CSB_V22_WideScene *scene,
    CSB_V22_GLWallDecal *draws, int count)
{
    const CSB_V1_DungeonData *d=runtime->dungeon_handle;
    const uint8_t *record;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t indices[8*9];
    int type, bytes, thing, raw, sx, sy;
    if (!d || !graphics) return -1;
    for (int i=0;i<scene->cells.count;++i) {
        const CSB_V22_WideCell *cell=&scene->cells.cells[i];
        /* DUNGEON.C F0172:2698-2703 selects C16 for a side view.
         * DUNVIEW.C F0095:2196 and F0127:8185-8235 place the first
         * frame graphic at C728. Keep the Thieves' Eye composite on
         * the source path until its C736 cutout is supported here. */
        if (cell->depth==0 && cell->lateral==0 && (cell->raw_square>>5)==4 &&
            ((cell->raw_square>>3)&1)==(runtime->party_dir&1)) {
            if (runtime->csbwin_character_tail_see_thru_walls ||
                !csb_v22_scene_layout(profile) || runtime->current_level<0 ||
                runtime->current_level>=d->level_count) return -1;
            int set=d->map_wall_set[runtime->current_level];
            if (set<0 || set>15) return -1;
            count=append_wide_front_frame_part(state,profile,palette,graphics,graphics_size,
                                              86+40*set,728,0,0,0,0,draws,count);
            if (count<0) return -1;
            continue;
        }
        /* F0116..F0124 have distinct lateral zones only for the
         * immediate left and right lanes. */
        if (cell->depth<1 || cell->depth>3) continue;
        /* The panorama shows whole doors beside the view, where the source
         * draws no jambs or button. With the carved stone they get those of
         * the nearest door. */
        const int extra=state->carved_stone && cell->lateral!=0 && (cell->depth<3 ||
            cell->lateral< -1 || cell->lateral>1);
        const int shift=extra ? cell->lateral : 0;
        if (!extra && (cell->lateral< -1 || cell->lateral>1)) continue;
        if (extra && count+8>CSB_V22_GL_MAX_WALL_DECALS) continue;
        raw=cell->raw_square;
        /* F0172 chooses C17_DOOR_FRONT when orientation differs
         * from the direction parity. Side doors have no F0110 call. */
        if ((raw>>5)!=4 || ((raw>>3)&1)==(runtime->party_dir&1)) continue;
        thing=csb_v1_dungeon_get_first_thing(d,runtime->current_level,
                                            cell->map_x,cell->map_y);
        if (thing<0 || thing>=0xfffe) return -1;
        record=csb_v1_dungeon_get_thing_record(d,(uint16_t)thing,&type,NULL,&bytes);
        if (!record || type!=0 || bytes<4) return -1;
        if (!csb_v22_scene_layout(profile) ||
            runtime->current_level < 0 || runtime->current_level >= d->level_count)
            return -1;
        int wall_set=d->map_wall_set[runtime->current_level];
        if (wall_set<0 || wall_set>15) return -1;
        int first=86+40*wall_set;
        int lateral=extra ? 0 : cell->lateral, depth=extra ? 1 : cell->depth;
        /* The bitmaps of the nearest door serve every extra one. */
        const int away=cell->depth;
        if (depth<3) {
            /* F0122/F0123 and F0119/F0120 use separate top slices
             * from the same native D1/D2 top bitmap. */
            count=append_wide_front_frame_part(state,profile,palette,graphics,graphics_size,
                                             first+(depth==1 ? 5 : 6),
                                             (depth==1 ? 733 : 730)+lateral,
                                             0,depth,away,shift,draws,count);
            if (count<0) return -1;
        }
        if (depth==3 && lateral!=0) {
            /* STARTUP2.C F0753 aliases G2121/G2122 to G2120.
             * F0116/F0117 draw both jamb slices for the lateral views. */
            int left_zone=lateral<0 ? 718 : 720;
            count=append_wide_front_frame_part(state,profile,palette,graphics,graphics_size,
                                             first+4,left_zone,0,depth,away,shift,draws,count);
            if (count<0) return -1;
            count=append_wide_front_frame_part(state,profile,palette,graphics,graphics_size,
                                             first+4,left_zone+1,1,depth,away,shift,draws,count);
            if (count<0) return -1;
        } else if (lateral==0) {
            count=append_wide_front_frame_part(state,profile,palette,graphics,graphics_size,
                                             first+depth,depth==1 ? 726 :
                                             depth==2 ? 724 : 722,0,depth,away,shift,draws,count);
            if (count<0) return -1;
            count=append_wide_front_frame_part(state,profile,palette,graphics,graphics_size,
                                             first+depth,depth==1 ? 727 :
                                             depth==2 ? 725 : 723,1,depth,away,shift,draws,count);
            if (count<0) return -1;
        }
        /* F0110:4159-4210 uses native G453 at D1 and F0675
         * C21_SCALE_ with G0199 at D2. F0129 uses 6.6 centered
         * sampling (BLTSHRNK.C:1129-1143,150-196). C1952/C1953
         * independently anchor the resulting bitmap. */
        /* Only D3R has a lateral F0110 call (F0117). */
        if (!(record[2]&0x40) || (lateral!=0 && !(depth==3 && lateral==1)))
            continue;
        int width=depth==1 ? 8 : depth==2 ? 5 : 4;
        int height=depth==1 ? 9 : depth==2 ? 6 : 4;
        int zone=depth==3 && lateral==1 ? 1950 : 1954-depth;
        int cache_key=depth==1 ? 453 : depth*10000+453;
        if (!csb_v22_scene_layout(profile) || count>=CSB_V22_GL_MAX_WALL_DECALS ||
            !csb_v1_media720_f0635_object_origin(csb_v22_scene_layout(profile),
                csb_v22_scene_layout_size(profile),zone,width,height,0,0,&sx,&sy)) return -1;
        if (state->wall_graphic[count]!=cache_key) {
            /* F31 G0199 (DUNVIEW.C:1043) is a direct nibble map. */
            static const uint8_t d2_palette[16]={0,12,1,3,4,3,6,7,5,9,10,11,0,2,14,13};
            static const uint8_t d3_palette[16]={0,0,12,3,4,3,0,6,3,9,10,11,0,1,0,2};
            state->wall_graphic[count]=0;
            if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,453,
                    indices,sizeof(indices),&receipt) ||
                receipt.width!=8 || receipt.height!=9 || receipt.pixel_count!=72)
                return -1;
            if (!state->wall_rgba[count])
                state->wall_rgba[count]=malloc(CSB_V22_FLOOR_DECAL_PIXELS*4u);
            if (!state->wall_rgba[count]) return -1;
            for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
                int ix=x,iy=y;
                if (depth>1) {
                    const int dx=(8<<6)/width, dy=(9<<6)/height;
                    ix=((dx>>1)+x*dx)>>6;
                    iy=((dy>>1)+y*dy)>>6;
                }
                unsigned index=indices[iy*8+ix];
                uint8_t *rgba=state->wall_rgba[count]+(y*width+x)*4;
                if (index>=16) return -1;
                /* The model and its light give the shades now: a bronze
                 * button in a dark hole, and a rim of the same stone as the
                 * frame, without the painted highlights. */
                if (state->carved_stone) {
                    static const uint8_t paint[3][3]={{112,68,36},{14,11,9},{150,142,130}};
                    const uint8_t *c=paint[index==3 || index==5 || index==8 ? 0 : index ? 2 : 1];
                    for (int k=0;k<3;++k) rgba[k]=c[k];
                    rgba[3]=index==10 ? 0 : 255;
                    continue;
                }
                if (depth==2) index=d2_palette[index];
                if (depth==3) index=d3_palette[index];
                for (int c=0;c<3;++c) {
                    if (palette[index][c]>63) return -1;
                    rgba[c]=(uint8_t)((palette[index][c]*255u+31u)/63u);
                }
                rgba[3]=index==10 ? 0 : 255;
            }
            state->wall_graphic[count]=cache_key;
            state->wall_width[count]=width; state->wall_height[count]=height;
        }
        CSB_V22_WallOrnamentWorld *world=&state->wall_world[count];
        CSB_V22_WallClippedOrnament *clip=&state->wall_clips[count];
        memset(world,0,sizeof(*world)); memset(clip,0,sizeof(*clip));
        world->source_slot=14; world->zone_index=zone; world->source_graphic=453;
        world->width=width; world->height=height; world->normal[2]=1;
        clip->count=4; clip->normal[2]=1;
        /* Mount on the near face of the frame, ahead of the recessed panel. */
        const float z=wide_frame_z(away,shift)+0.0015f;
        const float w=CSB_V22_PROJECTION_A-
            CSB_V22_PROJECTION_B*(z+(float)(away-depth));
        for (int v=0;v<4;++v) {
            int right=v==1 || v==2, bottom=v>=2;
            float nx=2.0f*(float)(sx+(right?width:0))/224.0f-1.0f;
            float ny=1.0f-2.0f*(float)(sy+(bottom?height:0))/136.0f;
            world->position[v][0]=wide_frame_x(nx*w/(160.0f/224.0f),shift);
            world->position[v][1]=CSB_V22_PROJECTION_EYE_Y+
                (ny-CSB_V22_PROJECTION_HORIZON)*w/(111.0f/136.0f);
            world->position[v][2]=z;
            world->uv[v][0]=shift ? wide_frame_u(sx,width,w,right) : (float)right; world->uv[v][1]=(float)bottom;
            world->q[v]=CSB_V22_PROJECTION_A-CSB_V22_PROJECTION_B*z;
            memcpy(clip->vertex[v].position,world->position[v],sizeof(world->position[v]));
            memcpy(clip->vertex[v].uv,world->uv[v],sizeof(world->uv[v]));
            clip->vertex[v].q=world->q[v];
        }
        draws[count].world=world; draws[count].rgba=state->wall_rgba[count];
        draws[count].rgba_size=(size_t)width*height*4u;
        draws[count].width=width; draws[count].height=height;
        ++count;
    }
    return count;
}

/* ReDMCSB DUNVIEW.C F0093/F0128 changes the active palette without
 * changing the dungeon. Refresh the source material in place so both
 * panoramic and source-framed rendering retain their GL resources. */
static const CSB_V22_LiveMaterialF31 *viewport_refresh_material(
    CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3], const uint8_t *graphics,
    size_t graphics_size)
{
    CSB_V22_LiveMaterialF31 *next = NULL;
    CSB_V22_ViewportMaterialCacheEntry *current =
        &state->material_cache[state->material_cache_current];
    float environment[CSB_V22_ENV_FLOATS];
    int cache_slot = -1, new_material = 0;
    if (current->material && current->graphics == graphics &&
        current->graphics_size == graphics_size &&
        !memcmp(current->palette_rgb6, active_palette_rgb6,
                sizeof(current->palette_rgb6))) return current->material;
    /* G8151..G8156 selects a small set of source dungeon-light rows.
     * F0093 also changes individual registers. Reuse exact palettes. */
    for (int slot = 0; slot < CSB_V22_VIEWPORT_MATERIAL_CACHE_SLOTS; ++slot) {
        const CSB_V22_ViewportMaterialCacheEntry *entry = &state->material_cache[slot];
        if (entry->material && entry->graphics == graphics &&
            entry->graphics_size == graphics_size &&
            !memcmp(entry->palette_rgb6, active_palette_rgb6,
                    sizeof(entry->palette_rgb6))) {
            cache_slot = slot;
            next = entry->material;
            break;
        }
    }
    if (cache_slot < 0) {
        if (!csb_v22_live_material_build_f31(profile, active_palette_rgb6, &next))
            return NULL;
        new_material = 1;
        for (int slot = 0; slot < CSB_V22_VIEWPORT_MATERIAL_CACHE_SLOTS; ++slot)
            if (!state->material_cache[slot].material) {
                cache_slot = slot;
                break;
            }
        if (cache_slot < 0)
            cache_slot = (state->material_cache_current + 1) %
                CSB_V22_VIEWPORT_MATERIAL_CACHE_SLOTS;
    }
    if (!viewport_environment(state, next, environment) ||
        !csb_v22_gl_renderer_update_materials(&state->renderer, next->albedo_rgba,
            sizeof(next->albedo_rgba), next->detail_rgba, sizeof(next->detail_rgba),
            environment, CSB_V22_ENV_FLOATS)) {
        if (new_material) csb_v22_live_material_free_f31(next);
        state->healthy = 0;
        return NULL;
    }
    if (new_material) {
        CSB_V22_ViewportMaterialCacheEntry *entry = &state->material_cache[cache_slot];
        csb_v22_live_material_free_f31(entry->material);
        entry->material = next;
        memcpy(entry->palette_rgb6, active_palette_rgb6, sizeof(entry->palette_rgb6));
        entry->graphics = graphics;
        entry->graphics_size = graphics_size;
    }
    state->material_cache_current = cache_slot;
    /* A palette change is a discontinuity for temporal accumulation. */
    csb_v22_gl_renderer_reset_temporal_aa(&state->renderer);
    return next;
}

/* PANEL.C F0337 selects G0304 from DATA.C G0040's light amounts: 99, 75, 50,
 * 25, 1 and 0. Row 4 covers amounts 1 to 24 with one palette, whose colors
 * are about a fifth as bright as row 0. Its lowest amount, 1, would leave the
 * view almost black, so the row uses 10, which matches that palette. */
static const float viewport_source_light[6] = {
    1.0f, 75.0f / 99.0f, 50.0f / 99.0f, 25.0f / 99.0f, 10.0f / 99.0f, 0.0f
};

/* A step or a turn carries the eye away from its place behind the party. */
static int eye_passing(const float view_projection[16])
{
    float eye[3];
    return csb_v22_projection_eye(view_projection, eye) &&
        (fabsf(eye[0]) > 0.001f || fabsf(view_projection[3]) > 0.0001f ||
         fabsf(eye[2] - CSB_V22_PROJECTION_A / CSB_V22_PROJECTION_B) > 0.01f);
}

/* Doors and creatures go from step to step like the party, and stop with it. */
int csb_v22_gl_viewport_things_moving(void)
{
    return s_doors_moving || (s_walk && s_walk->moving);
}

static uint64_t glide_clock(void)
{
    const char *setting = getenv("FIRESTAFF_CSB_MODERN_GLIDE");
    return setting && !strcmp(setting, "0") ? 0 : csb_v22_sculpt_clock();
}

static int draw_wide_once(
    CSB_V22_GLViewport *viewport, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads, unsigned int *texture)
{
    CSB_V22_GLViewportState *state = viewport ? viewport->state : NULL;
    CSB_V22_GLActorDraw draws[CSB_V22_GL_MAX_ACTORS];
    CSB_V22_GLFloorDecal decals[CSB_V22_GL_MAX_FLOOR_DECALS];
    CSB_V22_GLWallDecal wall_decals[CSB_V22_GL_MAX_WALL_DECALS];
    CSB_V22_WideTeleporters fields;
    const CSB_V22_LiveMaterialF31 *material;
    const uint8_t *graphics;
    size_t graphics_size;
    int count, decal_count, wall_count, level;
    if (!state || !state->healthy || (state->shared_output && !texture) || !profile ||
        !runtime || !runtime->dungeon_handle || !active_palette_rgb6 ||
        !view_projection || (!texture && !output_rgba) || !out_quads) return 0;
    level = runtime->current_level;
    if (level < 0 || level >= runtime->dungeon_handle->level_count ||
        runtime->dungeon_view_palette_index >= 6) return 0;
    graphics = csb_v22_scene_graphics(profile, &graphics_size);
    material = viewport_refresh_material(state, profile, active_palette_rgb6,
                                        graphics, graphics_size);
    if (!material) return 0;
    if (!state->wide_scene)
        state->wide_scene = (CSB_V22_WideScene *)malloc(sizeof(*state->wide_scene));
    state->wide_geometry_cache.carved_stone = state->carved_stone;
    state->wide_geometry_cache.passing = eye_passing(view_projection);
    {
        /* One pace for both: too many late frames give both a rest. */
        CSB_V22_DoorGlide *doors = &state->wide_geometry_cache.doors;
        doors->moving |= state->walk.moving;
        csb_v22_door_glide_frame(doors, glide_clock());
        csb_v22_creature_walk_frame(&state->walk,
                                    doors->clock < doors->rest ? 0 : doors->clock);
        s_walk = &state->walk;
    }
    if (!state->wide_scene || !csb_v22_wide_scene_prepare_frame_cached(runtime,
            state->width, state->height, material->rects,
            state->wide_scene, runtime->dungeon_handle == profile->runtime.dungeon_handle
                ? &profile->f31_doors : NULL, &state->wide_geometry_cache)) return 0;
    s_doors_moving = state->wide_geometry_cache.doors.moving;
    {
        const CSB_V22_WideScene *scene = state->wide_scene;
        /* The standalone visibility proof assumes the original eye. Keep
         * full geometry until it is calibrated for the supplied projection. */
        if (scene->unresolved_groups) return 0;
        state->stone_room_count = 0;
        list_floor_sets(state, profile, runtime, scene);
        decal_count = prepare_wide_floor_decals(state, profile, runtime,
            active_palette_rgb6, graphics, graphics_size, scene, decals);
        if (decal_count < 0) return 0;
        if (!csb_v22_wide_fields_build(&scene->cells, &scene->things,
                state->fluxcages_suppressed, &fields)) return 0;
        if (fields.count && (!state->teleporter_texture_valid ||
            state->teleporter_graphics != graphics ||
            state->teleporter_graphics_size != graphics_size ||
            memcmp(state->teleporter_palette, active_palette_rgb6,
                   sizeof(state->teleporter_palette)))) {
            state->teleporter_texture_valid=0;
            if (!csb_v22_teleporter_texture(graphics,graphics_size,active_palette_rgb6,
                    state->teleporter_rgba)) return 0;
            state->teleporter_graphics=graphics;
            state->teleporter_graphics_size=graphics_size;
            memcpy(state->teleporter_palette,active_palette_rgb6,sizeof(state->teleporter_palette));
            state->teleporter_texture_valid=1;
            state->fluxcage_texture_valid=0;
        }
        int have_flux=0;
        for (int i=0;i<fields.count;++i) have_flux |= fields.fields[i].fluxcage;
        if (have_flux && !state->fluxcage_texture_valid) {
            if (!csb_v22_fluxcage_texture(graphics,graphics_size,active_palette_rgb6,
                    state->fluxcage_rgba)) return 0;
            state->fluxcage_texture_valid=1;
        }
        state->alcove_scan_count = 0;
        state->wall_fitting_count = 0;
        state->fitting_shadow_count = 0;
        state->rebirth_count = 0;
        /* F0172 opens a flight of stairs along the axis of its square. */
        for (int i = 0; state->carved_stone && i < scene->cells.count &&
             state->stone_room_count < CSB_V22_GL_MAX_STONE_ROOMS; ++i) {
            const CSB_V22_WideCell *cell = &scene->cells.cells[i];
            const int across = ((cell->raw_square >> 3) & 1) == (runtime->party_dir & 1);
            if ((cell->raw_square >> 5) != 3 || cell->depth > 3 ||
                (!cell->depth && !across) ||
                (across && !cell->lateral)) continue;
            float *room = state->stone_rooms[state->stone_room_count++];
            room[0] = (float)cell->lateral;
            room[1] = (float)-cell->depth;
            room[2] = !across ? 2.0f : cell->lateral < 0 ? 1.0f : 3.0f;
            room[3] = cell->raw_square & 4 ? 4.0f : 5.0f;
        }
        wall_count = prepare_wide_wall_decals(state, runtime, profile,
            active_palette_rgb6, graphics, graphics_size, scene, wall_decals);
        if (wall_count < 0) return 0;
        wall_count = append_wide_front_door_frames(state, profile, runtime,
            active_palette_rgb6, graphics, graphics_size, scene, wall_decals, wall_count);
        if (wall_count < 0) return 0;
        wall_count = append_wide_door_ornaments(state, profile, runtime,
            active_palette_rgb6, graphics, graphics_size, scene, wall_decals, wall_count);
        if (wall_count < 0) return 0;
        /* Wall Things are handled by F0107/F0115 above. Ordinary walls
         * return without a Thing pass; groups are never drawn in alcoves. */
        CSB_V22_WideThings floor_things = {0};
        CSB_V22_SceneThing near_effects[4];
        int near_count = 0;
        for (int i = 0; i < scene->things.count; ++i) {
            const CSB_V22_SceneThing *thing = &scene->things.items[i];
            if (thing->type == 15 && thing->explosion_type == 50u) continue;
            int ci = scene->things.cell_indices[i];
            if (ci < 0 || ci >= scene->cells.count) return 0;
            /* F31 DUNVIEW.C G2028/G2035 and F0115:5668-5677,
             * 5920-5923 have no D4 object, projectile, explosion or
             * field zone. G2034 still admits creature groups at D4.
             * Keep the original chain for simulation and other poses. */
            if (scene->cells.cells[ci].depth == 4 && thing->type != 4) continue;
            /* F0115:6025-6054 fills the view with an explosion on the
             * party's own square. It surrounds the eye here. */
            if (thing->type == 15 && scene->cells.cells[ci].depth == 0 &&
                scene->cells.cells[ci].lateral == 0 && viewport_volumes_enabled()) {
                if (f31_explosion_aspect(thing->explosion_type) >= 0 &&
                    near_count < (int)(sizeof(near_effects) / sizeof(near_effects[0])))
                    near_effects[near_count++] = *thing;
                continue;
            }
            int raw = scene->cells.cells[ci].raw_square;
            if ((raw >> 5) == 0 || ((raw >> 5) == 6 && !(raw & 4))) continue;
            if (thing->type == 15) {
                /* F0115 ordinary fire, spell, poison and smoke use the
                 * source-scaled C15 aspect. D0C has a separate pattern.
                 * A flat bitmap would cut through special terrain, so only
                 * the volumes are admitted there. */
                int type=raw>>5;
                CSB_V22_WideEffectPlacement placement;
                /* A rebirth shows only in an alcove. */
                if (thing->explosion_type == 100u || thing->explosion_type == 101u)
                    continue;
                if (scene->cells.cells[ci].depth>3 ||
                    !(viewport_volumes_enabled() || type==1 || type==5 ||
                      (type==6 && (raw&4))) ||
                    f31_explosion_aspect(thing->explosion_type)<0 ||
                    !csb_v22_wide_effect_placement(&scene->things,i,&scene->cells,
                        runtime->party_dir,&placement)) return 0;
            } else if (thing->type == 14) {
                /* F0142/G0210 fixed pseudo-Thing aspects. Lightning
                 * depends on source direction and lane, and carried
                 * objects/weapons need their own aspect selection. */
                int slot=thing->projectile_slot;
                int type=raw>>5;
                CSB_V22_WideEffectPlacement placement;
                CSB_V1_RuntimeObjectOverlayInfo object;
                int fixed = slot==0xff80 || slot==0xff83 || slot==0xff84 ||
                    slot==0xff81 || slot==0xff86 || slot==0xff87 ||
                    (slot==0xff82 && viewport_volumes_enabled());
                int carried=0;
                if (!fixed && csb_v22_scene_projectile_object_pc34(
                        thing,runtime,&object)) {
                    int graphic=csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                        object.thing_type,object.subtype_index);
                    carried=(object.thing_type==7 && object.subtype_index==0 && graphic==500) ||
                        (object.thing_type==10 && object.subtype_index==1 && graphic==505) ||
                        (object.thing_type==10 && is_coin_aspect(object.subtype_index, graphic)) ||
                        (object.thing_type==10 && is_amulet(object.subtype_index, graphic)) ||
                        (object.thing_type==10 && is_key_aspect(object.subtype_index, graphic)) ||
                        fixed_item_kind(object.thing_type, object.subtype_index, graphic)>=0 ||
                        (object.thing_type==5 &&
                         ((object.subtype_index==7 && graphic==538) ||
                          (object.subtype_index==25 && graphic==513) ||
                          (object.subtype_index==22 && graphic==532) ||
                          ((object.subtype_index==4 || object.subtype_index==29 ||
                            object.subtype_index==34 ||
                            (object.subtype_index>=37 && object.subtype_index<=39)) &&
                           graphic==510) ||
                          ((object.subtype_index==26 || object.subtype_index==44) &&
                           graphic==544)));
                }
                if (!fixed && !carried && ((slot >> 10) & 15)==5 &&
                    csb_v1_runtime_object_overlay_info(runtime,slot,&object) &&
                    object.thing_type==5) {
                    int graphic, flags;
                    int floor_graphic=csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                        5,object.subtype_index);
                    int lane=thing->lateral < -2 ? -2 :
                        thing->lateral > 2 ? 2 : thing->lateral;
                    if (csb_v22_scene_weapon_projectile_image_lane_pc34(
                            thing,runtime,runtime->party_dir,lane,&graphic,&flags)) {
                        carried=(object.subtype_index==27 || object.subtype_index==28) &&
                            graphic>=454 && graphic<482;
                        /* F0115 selects the dart and throwing star
                         * source aspects before their directional models. */
                        carried |= (object.subtype_index==31 && floor_graphic==547 &&
                                    graphic>=474 && graphic<=476) ||
                                   (object.subtype_index==32 && floor_graphic==548 &&
                                    graphic>=480 && graphic<=481);
                        /* F0115's dagger aspect uses the live projectile
                         * direction and the existing dagger flight model. */
                        carried |= object.subtype_index==8 && floor_graphic==516 &&
                            graphic>=457 && graphic<=459;
                        /* F0115 selects the shared axe aspect for both axe
                         * variants. The flight builder below already handles
                         * its source-selected 460..462 orientation. */
                        carried |= (object.subtype_index==18 || object.subtype_index==19) &&
                            floor_graphic==512 && graphic>=460 && graphic<=462;
                        /* ReDMCSB DUNGEON.C G0237/G0238 and DUNVIEW.C
                         * F0115 select the shared 511 sword object aspect
                         * and 477–479 projectile images, including The
                         * Inquisitor (weapon type 17). */
                        carried |= (object.subtype_index==5 || object.subtype_index==6 ||
                            object.subtype_index==17 ||
                            (object.subtype_index>=9 && object.subtype_index<=15)) &&
                            floor_graphic==511 && graphic>=477 && graphic<=479;
                        /* F0115 selects distinct wood and stone club
                         * images and flip flags for the club flight transform. */
                        carried |= (object.subtype_index==23 && floor_graphic==542 &&
                                    graphic>=471 && graphic<=473) ||
                                   (object.subtype_index==24 && floor_graphic==543 &&
                                    graphic>=468 && graphic<=470);
                    }
                }
                /* Everything else can be thrown too (F0305). */
                if (!fixed && !carried && slot != 0xfffe && slot != 0xffff &&
                    csb_v1_runtime_object_overlay_info(runtime, slot, &object) &&
                    object.thing_type >= 5 && object.thing_type <= 10 &&
                    object.subtype_index >= 0 && object.subtype_index < 128) {
                    CSB_V22_SceneThing *thrown =
                        &floor_things.items[floor_things.count];
                    *thrown = *thing;
                    thrown->handle = (uint16_t)slot;
                    thrown->type = (uint8_t)object.thing_type;
                    thrown->object_subtype = thrown->type == 9
                        ? 0u : (uint8_t)object.subtype_index;
                    floor_things.cell_indices[floor_things.count++] = ci;
                    continue;
                }
                if (scene->cells.cells[ci].depth>3 ||
                    !(carried || viewport_volumes_enabled() || type==1 || type==5 ||
                      (type==6 && (raw&4))) ||
                    !(fixed || carried) ||
                    !csb_v22_wide_effect_placement(&scene->things,i,&scene->cells,
                        runtime->party_dir,&placement)) return 0;
            } else if ((thing->type == 4 && !thing->active_group_resolved) ||
                (thing->type != 4 && (thing->type < 5 || thing->type > 10))) return 0;
            floor_things.items[floor_things.count] = *thing;
            floor_things.cell_indices[floor_things.count++] = ci;
        }
        state->volume_count = 0;
        count = floor_things.count ? prepare_scene_actors(state, profile, runtime,
            active_palette_rgb6, NULL, &floor_things, &scene->cells, draws) : 0;
        if (count < 0 ? state->actors_full
                      : count + state->wall_fitting_count > CSB_V22_GL_MAX_ACTORS) {
            float eye[3] = {0.0f, 0.5f, 0.0f};
            (void)csb_v22_projection_eye(view_projection, eye);
            if (drop_hidden_things(&floor_things, &scene->cells, eye)) {
                state->actors_full = 0;
                state->volume_count = 0;
                count = floor_things.count ? prepare_scene_actors(state, profile, runtime,
                    active_palette_rgb6, NULL, &floor_things, &scene->cells, draws) : 0;
            }
        }
        /* A crowded hall can hold more than the scene has room for. Leave
         * out the farthest Things instead of refusing the whole view. */
        while (count < 0 && state->actors_full && floor_things.count > 1) {
            int farthest = 0, reach = -1;
            for (int i = 0; i < floor_things.count; ++i) {
                const CSB_V22_WideCell *cell =
                    &scene->cells.cells[floor_things.cell_indices[i]];
                const int distance = cell->depth * cell->depth +
                                     cell->lateral * cell->lateral;
                if (distance < reach) continue;
                reach = distance;
                farthest = i;
            }
            --floor_things.count;
            for (int i = farthest; i < floor_things.count; ++i) {
                floor_things.items[i] = floor_things.items[i + 1];
                floor_things.cell_indices[i] = floor_things.cell_indices[i + 1];
            }
            count = prepare_scene_actors(state, profile, runtime,
                active_palette_rgb6, NULL, &floor_things, &scene->cells, draws);
        }
        if (count >= 0)
            count = append_alcove_scans(state, active_palette_rgb6, draws, count);
        if (count >= 0)
            count = append_wall_fittings(state, active_palette_rgb6, draws, count,
                                         wall_decals, &wall_count);
        for (int i = 0; count >= 0 && i < near_count; ++i) {
            uint8_t colors[256][3] = {{0}};
            float eye[3] = {0.0f, 0.5f, 0.0f};
            memcpy(colors, active_palette_rgb6, sizeof(state->actor_palette_rgb6));
            (void)csb_v22_projection_eye(view_projection, eye);
            (void)viewport_spell_volume(state, viewport_explosion_kind(
                f31_explosion_aspect(near_effects[i].explosion_type)),
                explosion_aspect_image(state, graphics, graphics_size, colors,
                    f31_explosion_aspect(near_effects[i].explosion_type)),
                near_effects[i].handle, 2, eye[0], eye[1], eye[2] - 0.60f,
                1.15f, runtime);
        }
        for (int i = 0; count >= 0 && i < state->rebirth_count; ++i) {
            /* DUNVIEW.C F0115: item 696 centers step 1, the lightning, at
             * C3006 (112,70) and step 2, the fire, at C3013 (112,76) with
             * scales 32 and 24. The D1C wall is 160 x 111 pixels from row 9.
             * Fire breaks out of the alcove. The lightning runs between
             * the two contacts of roomTrace. Burst 1 asks for that. */
            const int step = state->rebirths[i].step;
            (void)viewport_spell_volume(state,
                step ? CSB_V22_VOLUME_FIRE : CSB_V22_VOLUME_BOLT, NULL,
                state->rebirths[i].handle, 1, state->rebirths[i].x,
                step ? 0.40f : 0.415f,
                state->rebirths[i].plane + (step ? 0.05f : -0.15f),
                step ? 0.75f : 0.4825f, runtime);
        }
        if (count < 0 ||
            !csb_v22_gl_renderer_set_source_specular_light(&state->renderer,
                viewport_source_light[runtime->dungeon_view_palette_index]) ||
            !csb_v22_gl_renderer_set_source_fog_light(&state->renderer,
                viewport_source_light[runtime->dungeon_view_palette_index]) ||
            !csb_v22_gl_renderer_set_horizontal_source_flip(&state->renderer,
                csb_v22_source_horizontal_flip(runtime->party_x, runtime->party_y,
                                               runtime->party_dir)) ||
            !csb_v22_gl_renderer_set_stone_rooms(&state->renderer,
                (const float (*)[4])state->stone_rooms, state->stone_room_count) ||
            !csb_v22_gl_renderer_set_stone_fittings(&state->renderer,
                (const float (*)[8])state->fitting_shadows, state->fitting_shadow_count) ||
            !csb_v22_gl_renderer_set_door_windows(&state->renderer,
                (const float (*)[8])state->door_windows, state->door_window_count) ||
            !csb_v22_gl_renderer_set_horizontal_map_pose(&state->renderer,
                runtime->party_x,runtime->party_y,runtime->party_dir) ||
            !csb_v22_gl_renderer_set_environment_quarter_turn(&state->renderer,
                state->hdr_active ? runtime->party_dir : 0)) return 0;
        csb_v22_gl_renderer_set_volumes(&state->renderer, state->volumes,
                                        state->volume_count);
        if (texture) {
            unsigned int result = csb_v22_gl_renderer_draw_wide_shared_with_field_layers(
                &state->renderer, &scene->packet, draws, count, decals,
                decal_count, wall_decals, state->wall_clips, wall_count, &fields,
                fields.count ? state->teleporter_rgba : NULL,
                have_flux ? state->fluxcage_rgba : NULL, runtime->tick_count & 31u,
                view_projection);
            if (!result) return 0;
            *texture = result;
        } else if (!csb_v22_gl_renderer_draw_wide_with_field_layers(&state->renderer,
                &scene->packet, draws, count, decals, decal_count,
                wall_decals, state->wall_clips, wall_count, &fields,
                fields.count ? state->teleporter_rgba : NULL,
                have_flux ? state->fluxcage_rgba : NULL, runtime->tick_count & 31u, view_projection,
                output_rgba, output_size, output_stride)) return 0;
        *out_quads = scene->packet.vertex_count / 6;
    }
    return 1;
}

enum { EYE_SCALE = 4, EYE_WALL_X = 64, EYE_WALL_Y = 19, EYE_MAX = 96 * 96 };

/* C041 (wall) and C016's mask (door, item 440) are drawn in the 224x136
 * view. Flesh (10) is the opening and gold (9) is untouched. In C041 the
 * greys are the inside of the wall, dark above and lit below, and cyan (4)
 * glows around them. Enlarge all three smoothly for Modern. */
static int eye_mask_build(CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
    const uint8_t *graphics, size_t graphics_size, int door)
{
    uint8_t indices[EYE_MAX], palette[256][3], *rgba;
    float field[3][EYE_MAX], soft[3][EYE_MAX], light[16];
    CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
    int width, height;
    if (state->eye_graphics != graphics) {
        state->eye_mask_id[0] = state->eye_mask_id[1] = 0;
        state->eye_graphics = graphics;
    }
    if (state->eye_mask_id[door]) return 1;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            door ? 440u : 41u, indices, sizeof(indices), &receipt) ||
        !csb_v22_scene_base_palette_rgb6(profile, 0, palette)) return 0;
    width = receipt.width; height = receipt.height;
    if (width < 8 || height < 8 || width > 96 || height > 96) return 0;
    for (int c = 0; c < 16; ++c) {
        /* Light grey (2) is the brightest part of the tunnel. It lies
         * deeper than the wall face and so stays darker than that. */
        const float top = (float)(palette[2][0] + palette[2][1] + palette[2][2]) + 1.0f;
        const float part = (float)(palette[c][0] + palette[c][1] + palette[c][2]) / top;
        light[c] = fminf(0.8f, 0.8f * part * part);
    }
    for (int i = 0; i < width * height; ++i) {
        const int c = indices[i] & 15;
        field[0][i] = c == 10 ? 1.0f : 0.0f;
        /* Under the opening the tunnel goes on as dark as it ends. */
        field[1][i] = door || c == 9 || c == 4 ? 1.0f : c == 10 ? light[12] : light[c];
        field[2][i] = !door && c == 4 ? 1.0f : 0.0f;
    }
    for (int pass = 0; pass < 2; ++pass) {
        for (int k = 0; k < 3; ++k)
            for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
                static const float weights[3][5] = {
                    {0.1f, 0.24f, 0.32f, 0.24f, 0.1f}, {0.0f, 0.25f, 0.5f, 0.25f, 0.0f},
                    {0.1f, 0.24f, 0.32f, 0.24f, 0.1f}};
                const float *weight = weights[k];
                float sum = 0.0f;
                for (int t = -2; t <= 2; ++t) {
                    const int px = pass ? x : x + t < 0 ? 0 : x + t >= width ? width - 1 : x + t;
                    const int py = !pass ? y : y + t < 0 ? 0 : y + t >= height ? height - 1 : y + t;
                    sum += weight[t + 2] * field[k][py * width + px];
                }
                soft[k][y * width + x] = sum;
            }
        memcpy(field, soft, sizeof(field));
    }
    rgba = malloc((size_t)width * height * EYE_SCALE * EYE_SCALE * 4u);
    if (!rgba) return 0;
    for (int y = 0; y < height * EYE_SCALE; ++y) for (int x = 0; x < width * EYE_SCALE; ++x) {
        const float sx = fmaxf(0.0f, ((float)x + 0.5f) / EYE_SCALE - 0.5f);
        const float sy = fmaxf(0.0f, ((float)y + 0.5f) / EYE_SCALE - 0.5f);
        const int x0 = (int)sx, y0 = (int)sy;
        const int x1 = x0 + 1 < width ? x0 + 1 : x0, y1 = y0 + 1 < height ? y0 + 1 : y0;
        const float fx = sx - (float)x0, fy = sy - (float)y0;
        uint8_t *out = rgba + ((size_t)y * width * EYE_SCALE + x) * 4u;
        float value[3];
        for (int k = 0; k < 3; ++k)
            value[k] = (field[k][y0 * width + x0] * (1.0f - fx) + field[k][y0 * width + x1] * fx) * (1.0f - fy) +
                       (field[k][y1 * width + x0] * (1.0f - fx) + field[k][y1 * width + x1] * fx) * fy;
        value[0] = fminf(1.0f, fmaxf(0.0f, (value[0] - 0.42f) / 0.16f));
        value[0] = value[0] * value[0] * (3.0f - 2.0f * value[0]);
        out[0] = (uint8_t)(value[0] * 255.0f + 0.5f);
        out[1] = (uint8_t)(value[1] * 255.0f + 0.5f);
        out[2] = (uint8_t)(value[2] * 255.0f + 0.5f);
        out[3] = 255;
    }
    free(state->eye_mask[door]);
    state->eye_mask[door] = rgba;
    state->eye_width[door] = width * EYE_SCALE;
    state->eye_height[door] = height * EYE_SCALE;
    if (++state->next_texture_id == 0) return 0;
    state->eye_mask_id[door] = state->next_texture_id;
    return 1;
}

/* The game as it would be with an open square ahead: F0124 draws the hole in
 * a wall (element 0, or a closed false wall), F0111 the one in a door that is
 * closed or moving.
 * Returns 0 when there is no hole, 1 for a wall and 2 for a door. */
static int eye_scene(CSB_V22_GLViewportState *state, const CSB_V1_BootProfile *profile,
                     const CSB_V1_RuntimeProfile *runtime)
{
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const CSB_V1_DungeonData *d = runtime->dungeon_handle;
    const int level = runtime->current_level, turn = runtime->party_dir & 3;
    const int x = runtime->party_x + dx[turn], y = runtime->party_y + dy[turn];
    int square, raw, door;
    if (!runtime->party_state.Event73CountThievesEye || !d || d->square_bytes != 1 ||
        level < 0 || level >= d->level_count || x < 0 || y < 0 ||
        x >= d->level_widths[level] || y >= d->level_heights[level] || d->raw_size <= 0) return 0;
    square = d->level_offsets[level] + x * d->level_heights[level] + y;
    if (square < 0 || square >= d->raw_size) return 0;
    raw = d->raw_data[square];
    door = (raw >> 5) == 4;
    if (door ? (raw & 7) < 1 || (raw & 7) > 4 : (raw >> 5) != 0 && ((raw >> 5) != 6 || (raw & 4))) return 0;
    if (!state->eye_profile && !(state->eye_profile = malloc(sizeof(*state->eye_profile)))) return 0;
    if (state->eye_raw_size < (size_t)d->raw_size) {
        uint8_t *grown = realloc(state->eye_dungeon.raw_data, (size_t)d->raw_size);
        if (!grown) return 0;
        state->eye_dungeon.raw_data = grown;
        state->eye_raw_size = (size_t)d->raw_size;
    }
    {
        uint8_t *copy = state->eye_dungeon.raw_data;
        memcpy(copy, d->raw_data, (size_t)d->raw_size);
        state->eye_dungeon = *d;
        state->eye_dungeon.raw_data = copy;
    }
    /* The floor marks read the runtime that belongs to the profile. */
    *state->eye_profile = *profile;
    if (runtime != &profile->runtime) state->eye_profile->runtime = *runtime;
    state->eye_profile->runtime.dungeon_handle = &state->eye_dungeon;
    /* In a doorway F0127 cuts the same hole in the door post, which stands
     * before the wall. Leave the post out of the view behind. */
    if (runtime->party_x >= 0 && runtime->party_x < d->level_widths[level] &&
        runtime->party_y >= 0 && runtime->party_y < d->level_heights[level]) {
        uint8_t *own = state->eye_dungeon.raw_data + d->level_offsets[level] +
            runtime->party_x * d->level_heights[level] + runtime->party_y;
        if (own < state->eye_dungeon.raw_data + d->raw_size && (*own >> 5) == 4)
            *own = (uint8_t)(0x20 | (*own & 0x10));
    }
    if (door) {
        state->eye_dungeon.raw_data[square] = (uint8_t)(raw & ~7);
        return 2;
    }
    state->eye_dungeon.raw_data[square] = (uint8_t)(0x20 | (raw & 0x10));
    if (raw & 0x10) {
        /* The ornaments and alcove things of the wall belong to the wall.
         * DUNGEON.C F0160 and F0161 find the first Thing of a square; end
         * the list there, so that the lists of other squares stay put. */
        int column = x, at;
        for (int l = 0; l < level; ++l) column += d->level_widths[l];
        at = 44 + d->level_count * 16 + column * 2;
        if (at + 2 > d->raw_size) return 0;
        at = d->raw_data[at] | d->raw_data[at + 1] << 8;
        for (int row = 0; row < y; ++row) at += (d->raw_data[square - y + row] & 0x10) != 0;
        at = d->square_first_thing_base + at * 2;
        if (at < 0 || at + 2 > d->raw_size) return 0;
        state->eye_dungeon.raw_data[at] = 0xfe;
        state->eye_dungeon.raw_data[at + 1] = 0xff;
    }
    return 1;
}

/* DUNVIEW.C F0111 cuts C16 into the 96x88 door bitmap, in the middle, before
 * it draws the panel. So the hole goes with the panel while the door moves,
 * and a split door takes half of it to each side. */
static int open_door_holes(CSB_V22_GLViewportState *state, const float view_projection[16],
                           int width, int height)
{
    const CSB_V22_WideScene *scene = state->wide_scene;
    const float mask[4] = {(float)(48 - width / 2) / 96.0f, (float)(44 - height / 2) / 88.0f,
        (float)(48 - width / 2 + width) / 96.0f, (float)(44 - height / 2 + height) / 88.0f};
    for (int n = 0; n < scene->mesh.quad_count; ++n) {
        const CSB_V22_MeshQuad *quad = &scene->mesh.quads[n];
        /* Corners 0 to 3 run bottom left, bottom right, top right, top left. */
        const CSB_V22_MeshVertex *c = quad->vertices;
        const CSB_V22_WideCell *cell;
        float box[4], cut[4];
        int seen = 1;
        if (quad->surface != CSB_V22_MESH_DOOR || quad->door_shadow_skip == 2 ||
            quad->normal[2] < 0.5f || quad->source_square < 0 ||
            quad->source_square >= scene->cells.count) continue;
        cell = &scene->cells.cells[quad->source_square];
        if (cell->depth != 1 || cell->lateral || c[0].u == c[1].u || c[0].v == c[3].v) continue;
        for (int k = 0; k < 2; ++k) {
            /* Across, then down. The bitmap may be mirrored. */
            const float from = k ? 1.0f - c[3].v : c[0].u, to = k ? 1.0f - c[0].v : c[1].u;
            const float start = k ? c[3].y : c[0].x, end = k ? c[0].y : c[1].x;
            float a = (mask[k] - from) / (to - from), b = (mask[2 + k] - from) / (to - from);
            if (a > b) { const float swap = a; a = b; b = swap; }
            a = fmaxf(a, 0.0f); b = fminf(b, 1.0f);
            if (!k) {
                /* The halves of a split door go in behind the frame, which
                 * is as wide as the closed door. */
                const float half = 0.5f * fabsf((end - start) / (to - from));
                const float one = (-half - start) / (end - start), two = (half - start) / (end - start);
                a = fmaxf(a, one); b = fminf(b, two);
            }
            if (b - a < 0.002f) { seen = 0; break; }
            box[k] = start + (end - start) * a; box[2 + k] = start + (end - start) * b;
            cut[k] = (from + (to - from) * a - mask[k]) / (mask[2 + k] - mask[k]);
            cut[2 + k] = (from + (to - from) * b - mask[k]) / (mask[2 + k] - mask[k]);
        }
        if (seen && !csb_v22_gl_renderer_open_hole(&state->renderer, state->eye_mask[1],
                state->eye_width[1], state->eye_height[1], state->eye_mask_id[1],
                view_projection, box, cut, c[0].z)) return 0;
    }
    return 1;
}

static int draw_wide_contents_internal(
    CSB_V22_GLViewport *viewport, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads, unsigned int *texture)
{
    CSB_V22_GLViewportState *state = viewport ? viewport->state : NULL;
    unsigned int seen = 0;
    int eye = 0, quads = 0;
    if (state && state->healthy && profile && runtime && active_palette_rgb6 &&
        view_projection && out_quads &&
        (texture || (output_rgba && !state->shared_output)) &&
        (eye = eye_scene(state, profile, runtime)) != 0) {
        size_t size = 0;
        const uint8_t *graphics = csb_v22_scene_graphics(profile, &size);
        eye = graphics && eye_mask_build(state, profile, graphics, size, eye - 1) ? eye : 0;
    }
    /* First the view behind the wall, in a picture of its own. */
    if (eye) {
        if (!csb_v22_gl_renderer_begin_behind(&state->renderer)) eye = 0;
        else {
            const int drawn = draw_wide_once(viewport, state->eye_profile,
                &state->eye_profile->runtime,
                active_palette_rgb6, view_projection, NULL, 0, 0, &quads, &seen);
            if (!csb_v22_gl_renderer_end_behind(&state->renderer)) return 0;
            if (!drawn) eye = 0;
        }
    }
    if (!eye) return draw_wide_once(viewport, profile, runtime, active_palette_rgb6,
        view_projection, output_rgba, output_size, output_stride, out_quads, texture);
    {
        /* The front wall ahead is 160x111 pixels from (32,9) and one square
         * wide, half a square ahead of the party. */
        static const float whole[4] = {0.0f, 0.0f, 1.0f, 1.0f};
        const int door = eye - 1;
        const int w = state->eye_width[door] / EYE_SCALE, h = state->eye_height[door] / EYE_SCALE;
        const float box[4] = {(float)(EYE_WALL_X - 32) / 160.0f - 0.5f,
            1.0f - (float)(EYE_WALL_Y - 9) / 111.0f,
            (float)(EYE_WALL_X + w - 32) / 160.0f - 0.5f,
            1.0f - (float)(EYE_WALL_Y + h - 9) / 111.0f};
        int drawn;
        if (!door) {
            /* The glow has the active color 4, and dims with the light. */
            const float glow[3] = {(float)active_palette_rgb6[4][0] / 63.0f,
                (float)active_palette_rgb6[4][1] / 63.0f, (float)active_palette_rgb6[4][2] / 63.0f};
            if (!csb_v22_gl_renderer_set_hole_rim(&state->renderer, state->eye_mask[0],
                    state->eye_width[0], state->eye_height[0], state->eye_mask_id[0],
                    glow, box, -0.5f)) return 0;
        }
        state->eye_open = !door;
        drawn = draw_wide_once(viewport, profile, runtime, active_palette_rgb6,
            view_projection, NULL, 0, 0, out_quads, texture ? texture : &seen);
        state->eye_open = 0;
        if (!drawn) return 0;
        if (door ? !open_door_holes(state, view_projection, w, h) :
            !csb_v22_gl_renderer_open_hole(&state->renderer, state->eye_mask[0],
                state->eye_width[0], state->eye_height[0], state->eye_mask_id[0],
                view_projection, box, whole, -0.5f)) return 0;
    }
    return texture || csb_v22_gl_renderer_read_display(&state->renderer, output_rgba,
                                                       output_size, output_stride);
}

int csb_v22_gl_viewport_draw_wide_contents(
    CSB_V22_GLViewport *viewport, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads)
{
    return draw_wide_contents_internal(viewport, profile, runtime,
        active_palette_rgb6, view_projection, output_rgba, output_size,
        output_stride, out_quads, NULL);
}

unsigned int csb_v22_gl_viewport_draw_wide_contents_shared(
    CSB_V22_GLViewport *viewport, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16], int *out_quads)
{
    unsigned int texture = 0;
    if (!draw_wide_contents_internal(viewport, profile, runtime,
            active_palette_rgb6, view_projection, NULL, 0, 0, out_quads, &texture))
        return 0;
    return texture;
}

int csb_v22_gl_viewport_draw(
    CSB_V22_GLViewport *viewport,
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16],
    uint8_t *output_rgba, size_t output_size, int output_stride,
    int *out_quads)
{
    CSB_V22_GLViewportState *state;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh mesh;
    CSB_V22_DrawPacket packet;
    CSB_V22_SceneThings things;
    CSB_V22_SceneThings drawable_things;
    CSB_V22_SceneThing d0c_effects[CSB_V22_SCENE_MAX_THINGS];
    int d0c_count = 0;
    int d0c_fluxcage = 0;
    int d0c_teleporter, d1c_teleporter, d1c_fluxcage = 0;
    int d1_side_teleporter = 0, d1_side_fluxcage = 0;
    int d1_side_tele_mask = 0, d1_side_flux_mask = 0;
    int d0_side_teleporter = 0, d0_side_fluxcage = 0;
    int d0_side_tele_mask = 0, d0_side_flux_mask = 0;
    int d2c_teleporter, d2c_fluxcage = 0;
    int d2_side_teleporter = 0, d2_side_fluxcage = 0;
    int d2_side_tele_mask = 0, d2_side_flux_mask = 0;
    int d3_teleporter = 0, d3_fluxcage = 0;
    int d3_outer_pair = 0, d3_inner_mask = 0, d3_inner_flux_mask = 0;
    int d3_outer_tele_mask = 0, d3_outer_flux_pair = 0, d3_mixed_fields = 0;
    int d3_outer_flux_mask = 0, d3_mixed_flux = 0, d3_outer_mixed = 0;
    int d3_d1c_wall_occlusion = 0, d3_d2c_wall_disjoint = 0;
    int d3_center_d2_wall_occlusion = 0;
    int d2_outer_teleporters = 0; /* Bits 0 and 1 select D2L2 and D2R2. */
    CSB_V22_GLActorDraw actor_draws[CSB_V22_GL_MAX_ACTORS];
    const CSB_V22_LiveMaterialF31 *material;
    const uint8_t *graphics;
    size_t graphics_size;
    int actor_count;
    state = viewport ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    if (!state ||
        !state->healthy || !profile || !runtime || !active_palette_rgb6 ||
        !view_projection || (!state->shared_output && !output_rgba) || !out_quads ||
        !csb_v22_live_scene_build_pc34(runtime, &snapshot, &mesh))
        return reject_frame(state);
    /* ReDMCSB DUNVIEW.C F0121:7880-7902 draws the frame and F0110
     * button separately. Keep these layers at both aspect ratios. */
    if (csb_v22_scene_layout(profile)) {
        unsigned int texture=0;
        if (draw_wide_contents_internal(viewport,profile,runtime,active_palette_rgb6,
                view_projection,output_rgba,output_size,output_stride,out_quads,
                state->shared_output ? &texture : NULL)) return 1;
    }
    if (!csb_v22_scene_things_collect_pc34(runtime->dungeon_handle,
                                            &snapshot, &things) ||
        !csb_v22_scene_things_filter_wall_groups_pc34(
            &snapshot, &things, &drawable_things) ||
        !csb_v22_scene_things_frame_supported_pc34(
            &snapshot, &drawable_things))
        return reject_frame(state);
    for (int item = 0; item < drawable_things.count; ++item) {
        CSB_V22_SceneThing *thing = &drawable_things.items[item];
        /* ReDMCSB DUNVIEW.C F0115:6199-6213 suppresses only the
         * fluxcage field when ENDGAME.C F0446 sets G0077. */
        if (state->fluxcages_suppressed &&
            thing->type == 15 && thing->explosion_type == 50u) {
            memmove(thing, thing + 1,
                    (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
            --drawable_things.count;
            --item;
            continue;
        }
        /* F0678/F0679 do not invoke F0115 for D2L2/R2. */
        if (thing->view_square == 9 || thing->view_square == 10) {
            memmove(thing, thing + 1,
                    (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
            --drawable_things.count;
            --item;
            continue;
        }
        if (thing->type == 15 && thing->explosion_type == 50u &&
            thing->view_square >= 11 && thing->view_square <= 15) {
            if (thing->view_square >= 14) {
                d3_outer_flux_mask |= 1 << (thing->view_square - 14);
                d3_outer_flux_pair = d3_outer_flux_mask == 3;
            } else {
                d3_inner_flux_mask |= 1 << (thing->view_square - 11);
            }
            if (!d3_fluxcage) d3_fluxcage = thing->view_square;
            memmove(thing, thing + 1,
                    (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
            --drawable_things.count;
            --item;
            continue;
        }
        if (thing->type == 15 && thing->explosion_type == 50u &&
            (thing->view_square == 7 || thing->view_square == 8)) {
            d2_side_fluxcage = thing->view_square;
            d2_side_flux_mask |= 1 << (thing->view_square - 7);
            memmove(thing, thing + 1,
                    (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
            --drawable_things.count;
            --item;
            continue;
        }
        if (thing->type == 15 && thing->explosion_type == 50u &&
            thing->view_square == 6) {
            d2c_fluxcage = 1;
            memmove(thing, thing + 1,
                    (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
            --drawable_things.count;
            --item;
            continue;
        }
        if (thing->type == 15 && thing->explosion_type == 50u &&
            (thing->view_square == 1 || thing->view_square == 2)) {
            d0_side_fluxcage = thing->view_square;
            d0_side_flux_mask |= 1 << (thing->view_square - 1);
            memmove(thing, thing + 1,
                    (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
            --drawable_things.count;
            --item;
            continue;
        }
        if (thing->type == 15 && thing->explosion_type == 50u &&
            (thing->view_square == 4 || thing->view_square == 5)) {
            d1_side_fluxcage = thing->view_square;
            d1_side_flux_mask |= 1 << (thing->view_square - 4);
            memmove(thing, thing + 1,
                    (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
            --drawable_things.count;
            --item;
            continue;
        }
        if (thing->type == 15 && thing->explosion_type == 50u &&
            thing->view_square == 3) {
            d1c_fluxcage = 1;
            memmove(thing, thing + 1,
                    (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
            --drawable_things.count;
            --item;
            continue;
        }
        /* F0115:6006-6013 admits fluxcage fields through depth 3
         * independently of the ordinary explosion-zone visibility table.
         * Only D0C has a field compositor here. Reject other field squares
         * before the ordinary C15 path can silently skip them. */
        if (thing->type == 15 && thing->explosion_type == 50u &&
            thing->view_square != 0 && thing->depth < 4)
            return reject_frame(state);
        if (thing->type != 15 || thing->view_square != 0) continue;
        d0c_effects[d0c_count++] = *thing;
        memmove(thing, thing + 1,
                (size_t)(drawable_things.count - item - 1) * sizeof(*thing));
        --drawable_things.count;
        --item;
    }
    state->volume_count = 0;
    actor_count = drawable_things.count ? prepare_scene_actors(
        state, profile, runtime, active_palette_rgb6, &drawable_things,
        NULL, NULL, actor_draws) : 0;
    if (actor_count < 0) return reject_frame(state);
    /* ReDMCSB DUNVIEW.C F0093:1996-2020 changes active color registers;
     * F0128:2750-2814 draws the current source square view. Do not retain
     * a previous packet across either palette or party-pose changes. */
    graphics = csb_v22_scene_graphics(profile, &graphics_size);
    /* F0127:8294-8308 draws the visible, open D0C teleporter after
     * F0115 and its fluxcage field. F0172 hides closed teleporters. */
    d0c_teleporter = snapshot.cells[0].square_type == 5 &&
        (snapshot.cells[0].raw_square & 12) == 12;
    d2c_teleporter = snapshot.cells[6].square_type == 5 &&
        (snapshot.cells[6].raw_square & 12) == 12;
    d1c_teleporter = snapshot.cells[3].square_type == 5 &&
        (snapshot.cells[3].raw_square & 12) == 12;
    for (int square = 1; square <= 2; ++square)
        if (snapshot.cells[square].square_type == 5 &&
            (snapshot.cells[square].raw_square & 12) == 12) {
            d0_side_teleporter = square;
            d0_side_tele_mask |= 1 << (square - 1);
        }
    if (d0_side_teleporter || d0_side_fluxcage) {
        int side_mask = d0_side_tele_mask | d0_side_flux_mask;
        for (int square = 1; square <= 2; ++square)
            if ((side_mask & (1 << (square - 1))) &&
                snapshot.cells[square].square_type != 1 &&
                snapshot.cells[square].square_type != 5)
                return reject_frame(state);
        for (int square = 0; square < 3; ++square)
            if (!(square >= 1 && (side_mask & (1 << (square - 1)))) &&
                !(square == 0 && d0c_teleporter) &&
                snapshot.cells[square].square_type != 1)
                return reject_frame(state);
        for (int item = 0; item < drawable_things.count; ++item)
            if (drawable_things.items[item].view_square < 3 &&
                !(drawable_things.items[item].view_square >= 1 &&
                  (side_mask & (1 << (drawable_things.items[item].view_square - 1)))))
                return reject_frame(state);
    }
    for (int square = 4; square <= 5; ++square)
        if (snapshot.cells[square].square_type == 5 &&
            (snapshot.cells[square].raw_square & 12) == 12) {
            d1_side_teleporter = square;
            d1_side_tele_mask |= 1 << (square - 4);
        }
    if ((d0_side_teleporter || d0_side_fluxcage) &&
        (d1_side_teleporter || d1_side_fluxcage ||
         d1c_teleporter || d1c_fluxcage))
        return reject_frame(state);
    if (d1_side_teleporter || d1_side_fluxcage) {
        int side_mask = d1_side_tele_mask | d1_side_flux_mask;
        for (int square = 4; square <= 5; ++square)
            if ((side_mask & (1 << (square - 4))) &&
                snapshot.cells[square].square_type != 1 &&
                snapshot.cells[square].square_type != 5)
                return reject_frame(state);
        /* Side fields precede D1C and D0 in source order. The late
         * overlay requires empty corridors in those nearer squares. */
        for (int square = 0; square <= 5; ++square)
            if (!(square >= 4 && (side_mask & (1 << (square - 4)))) &&
                !(square == 3 && (d1c_teleporter || d1c_fluxcage)) &&
                snapshot.cells[square].square_type != 1)
                return reject_frame(state);
        for (int item = 0; item < drawable_things.count; ++item)
            if (drawable_things.items[item].view_square < 6 &&
                !(drawable_things.items[item].view_square >= 4 &&
                  (side_mask & (1 << (drawable_things.items[item].view_square - 4)))))
                return reject_frame(state);
        if (d0c_teleporter)
            return reject_frame(state);
    }
    if (d1c_teleporter || d1c_fluxcage) {
        /* F0124 draws D1C before F0125-F0127. A late screen overlay
         * is safe only when those nearer squares are empty corridors. */
        if (d1c_fluxcage && snapshot.cells[3].square_type != 1 &&
            snapshot.cells[3].square_type != 5)
            return reject_frame(state);
        for (int square = 0; square < 3; ++square)
            if (snapshot.cells[square].square_type != 1)
                return reject_frame(state);
        for (int item = 0; item < drawable_things.count; ++item)
            if (drawable_things.items[item].view_square < 3)
                return reject_frame(state);
    }
    if (d2c_teleporter || d2c_fluxcage) {
        /* F0121 draws D2C before all D1 and D0 squares. */
        if (snapshot.cells[6].square_type != 1 && snapshot.cells[6].square_type != 5)
            return reject_frame(state);
        for (int square = 0; square < 6; ++square)
            if (snapshot.cells[square].square_type != 1)
                return reject_frame(state);
        for (int item = 0; item < drawable_things.count; ++item)
            if (drawable_things.items[item].view_square < 6)
                return reject_frame(state);
        if (d0_side_fluxcage || d1_side_fluxcage || d1c_fluxcage)
            return reject_frame(state);
    }
    for (int square = 7; square <= 8; ++square)
        if (snapshot.cells[square].square_type == 5 &&
            (snapshot.cells[square].raw_square & 12) == 12) {
            d2_side_teleporter = square;
            d2_side_tele_mask |= 1 << (square - 7);
        }
    if (d2_side_teleporter || d2_side_fluxcage) {
        int side_mask = d2_side_tele_mask | d2_side_flux_mask;
        for (int square = 7; square <= 8; ++square)
            if ((side_mask & (1 << (square - 7))) &&
                snapshot.cells[square].square_type != 1 &&
                snapshot.cells[square].square_type != 5)
                return reject_frame(state);
        /* F0119/F0120 precede F0121 and all nearer squares. */
        for (int square = 0; square <= 8; ++square)
            if (!(square >= 7 && (side_mask & (1 << (square - 7)))) &&
                !(square == 6 && (d2c_teleporter || d2c_fluxcage)) &&
                snapshot.cells[square].square_type != 1)
                return reject_frame(state);
        for (int item = 0; item < drawable_things.count; ++item)
            if (drawable_things.items[item].view_square < 9 &&
                !(drawable_things.items[item].view_square >= 7 &&
                  (side_mask & (1 << (drawable_things.items[item].view_square - 7)))))
                return reject_frame(state);
        if (d0c_count || d0c_teleporter || d0_side_teleporter || d0_side_fluxcage ||
            d1c_teleporter || d1c_fluxcage || d1_side_teleporter ||
            d1_side_fluxcage)
            return reject_frame(state);
    }
    for (int square = 9; square <= 10; ++square)
        if (snapshot.cells[square].square_type == 5 &&
            (snapshot.cells[square].raw_square & 12) == 12) {
            d2_outer_teleporters |= 1 << (square - 9);
        }
    if (d2_outer_teleporters) {
        for (int i = 0; i <= 10; ++i)
            if (!(i >= 9 && (d2_outer_teleporters & (1 << (i - 9)))) &&
                snapshot.cells[i].square_type != 1)
                return reject_frame(state);
        for (int i = 0; i < drawable_things.count; ++i)
            if (drawable_things.items[i].view_square <= 10)
                return reject_frame(state);
        if (d0c_count || d0c_teleporter || d0_side_teleporter || d0_side_fluxcage ||
            d1c_teleporter || d1c_fluxcage || d1_side_teleporter || d1_side_fluxcage ||
            d2c_teleporter || d2c_fluxcage || d2_side_teleporter || d2_side_fluxcage ||
            d3_teleporter || d3_fluxcage)
            return reject_frame(state);
    }
    for (int square = 11; square <= 15; ++square)
        if (snapshot.cells[square].square_type == 5 &&
            (snapshot.cells[square].raw_square & 12) == 12) {
            if (square >= 14) d3_outer_tele_mask |= 1 << (square - 14);
            if (d3_teleporter) {
                /* F0676/F0677 draw the outer fields before F0116-F0118. */
                if (d3_teleporter <= 13 && square >= 14 && d3_fluxcage <= 13) {
                    /* F0128 draws F0676/F0677 before F0116-F0118.
                     * Keep the outer fields separate from the inner mask. */
                    d3_mixed_fields = 1;
                    d3_inner_mask |= 1 << (d3_teleporter - 11);
                } else if (d3_mixed_fields && square >= 14) {
                    /* The outer mask already records this field. */
                } else if (d3_teleporter == 14 && square == 15)
                    d3_outer_pair = 1;
                else if (d3_teleporter <= 13 && square <= 13)
                    d3_inner_mask |= (1 << (d3_teleporter - 11)) |
                                     (1 << (square - 11));
                else return reject_frame(state);
            } else {
                d3_teleporter = square;
            }
        }
    /* F0676/F0677 precede F0116-F0118. Outer fluxcages can
     * therefore be composed before inner teleporters and fluxcages. */
    d3_mixed_flux = d3_outer_flux_mask &&
        (d3_inner_flux_mask || (d3_teleporter && d3_teleporter <= 13));
    if (d3_outer_flux_mask && d3_teleporter) {
        if (d3_teleporter <= 13) {
            if (d3_outer_tele_mask) return reject_frame(state);
            d3_inner_mask |= 1 << (d3_teleporter - 11);
        } else {
            if (d3_inner_mask || d3_inner_flux_mask) return reject_frame(state);
            d3_outer_mixed = 1;
            d3_outer_pair = 0;
        }
    }
    if (d3_outer_flux_mask &&
        ((snapshot.cells[14].square_type != 1 && snapshot.cells[14].square_type != 5) ||
         (snapshot.cells[15].square_type != 1 && snapshot.cells[15].square_type != 5)))
        return reject_frame(state);
    if (d3_outer_tele_mask && d3_inner_flux_mask) {
        d3_mixed_fields = 1;
        d3_outer_pair = 0;
    }
    if (d3_mixed_fields) {
        /* The late composite can cover only empty outer squares. Other
         * outer geometry or things may have been drawn between the fields. */
        for (int square = 14; square <= 15; ++square)
            if (!(d3_outer_tele_mask & (1 << (square - 14))) &&
                snapshot.cells[square].square_type != 1)
                return reject_frame(state);
        for (int item = 0; item < drawable_things.count; ++item)
            if (drawable_things.items[item].view_square >= 14 &&
                drawable_things.items[item].view_square <= 15)
                return reject_frame(state);
    }
    if (d3_inner_flux_mask) {
        if (d3_teleporter > 13 && !d3_mixed_fields) return reject_frame(state);
        d3_inner_mask |= d3_inner_flux_mask;
        if (d3_teleporter && d3_teleporter <= 13)
            d3_inner_mask |= 1 << (d3_teleporter - 11);
    }
    for (int square = 11; square <= 13; ++square)
        if ((d3_inner_mask & (1 << (square - 11))) &&
            snapshot.cells[square].square_type != 1 &&
            snapshot.cells[square].square_type != 5)
            return reject_frame(state);
    if (d3_teleporter || d3_fluxcage) {
        int square = d3_teleporter ? d3_teleporter : d3_fluxcage;
        if (d3_mixed_flux || d3_outer_mixed) square = 14;
        if ((!d3_outer_mixed && d3_fluxcage && d3_fluxcage != square && !d3_inner_mask) ||
            (snapshot.cells[square].square_type != 1 &&
             snapshot.cells[square].square_type != 5))
            return reject_frame(state);
        /* F0121/F0124 draw D2C/D1C after F0676/F0677. D2C's
         * C709 wall (x=59..164) is disjoint from the outer field
         * masks (x=0..35 or 188..223). D1C needs source masking,
         * including when D2C is also present. */
        if (((d3_teleporter >= 14 && !d3_fluxcage) ||
             (d3_fluxcage >= 14 && !d3_teleporter)) &&
            !d3_outer_pair && !d3_outer_flux_pair &&
            !d3_mixed_flux && !d3_outer_mixed && !d3_mixed_fields &&
            !d3_inner_mask && !drawable_things.count &&
            runtime->dungeon_handle && runtime->current_level >= 0 &&
            runtime->current_level < runtime->dungeon_handle->level_count &&
            runtime->dungeon_handle->map_wall_set[runtime->current_level] == 0 &&
            runtime->dungeon_handle->map_random_wall_ornament_count[runtime->current_level] == 0) {
            d3_d1c_wall_occlusion = snapshot.cells[3].raw_square == 0;
            d3_d2c_wall_disjoint = snapshot.cells[6].raw_square == 0;
        }
        /* F0121 draws the opaque D2C wall after F0118's center field.
         * F0172 resolves a closed fake wall to the same wall element. */
        if (square == 11 && !d3_fluxcage && !d3_inner_mask &&
            !d3_outer_pair && !d3_outer_flux_pair && !d3_mixed_fields &&
            !d3_mixed_flux && !d3_outer_mixed &&
            runtime->dungeon_handle && runtime->current_level >= 0 &&
            runtime->current_level < runtime->dungeon_handle->level_count &&
            runtime->dungeon_handle->map_wall_set[runtime->current_level] == 0 &&
            (snapshot.cells[6].square_type == 0 ||
             (snapshot.cells[6].square_type == 6 &&
              !(snapshot.cells[6].raw_square & 4))))
            d3_center_d2_wall_occlusion = 1;
        /* F0116-F0118 precede all nearer squares. */
        for (int i = 0; i <= (square >= 14 ? 15 : 13); ++i)
            if (i != square && !(d3_d1c_wall_occlusion && i == 3) &&
                !(d3_d2c_wall_disjoint && i == 6) &&
                /* The opaque D2C wall covers the entire C704 field.
                 * Other D2 geometry cannot expose any of that field. */
                !(d3_center_d2_wall_occlusion && i >= 6 && i <= 8) &&
                /* F0116/F0117 draw D3L/R before F0118's center field. */
                !(square == 11 && !d3_inner_mask && !d3_fluxcage && (i == 12 || i == 13)) &&
                !(d3_outer_pair && i == 15) &&
                !(i >= 14 && (d3_outer_flux_mask & (1 << (i - 14)))) &&
                !((d3_mixed_fields || d3_outer_mixed) && i >= 14 &&
                  (d3_outer_tele_mask & (1 << (i - 14)))) &&
                !(i >= 11 && i <= 13 && (d3_inner_mask & (1 << (i - 11)))) &&
                snapshot.cells[i].square_type != 1)
                return reject_frame(state);
        /* Objects in the first field square precede every field in the
         * composite. Later-square objects require interleaved ownership. */
        int first_inner = (d3_inner_mask & 2) ? 12 :
                          (d3_inner_mask & 4) ? 13 : 11;
        for (int i = 0; i < drawable_things.count; ++i)
            if (drawable_things.items[i].view_square < (square >= 14 ? 16 : 14) &&
                /* The C704 center field lies wholly inside the later
                 * opaque C709 wall. Foreground Things cannot cover it. */
                !(square == 11 && d3_center_d2_wall_occlusion) &&
                !(square == 11 && !d3_inner_mask && !d3_fluxcage &&
                  (drawable_things.items[i].view_square == 12 ||
                   drawable_things.items[i].view_square == 13)) &&
                (d3_outer_pair || d3_outer_flux_pair || d3_mixed_flux ||
                 (d3_outer_mixed && drawable_things.items[i].view_square !=
                  (((d3_outer_flux_mask | d3_outer_tele_mask) & 1) ? 14 : 15)) ||
                 (!d3_outer_mixed && drawable_things.items[i].view_square !=
                    (d3_inner_mask ? first_inner : square))))
                return reject_frame(state);
        if (d0c_count || d0c_teleporter || d0_side_teleporter || d0_side_fluxcage ||
            d1c_teleporter || d1c_fluxcage || d1_side_teleporter || d1_side_fluxcage ||
            d2c_teleporter || d2c_fluxcage || d2_side_teleporter || d2_side_fluxcage ||
            d2_outer_teleporters)
            return reject_frame(state);
    }
    /* These fields are composited from F0133 below. Remove the provisional
     * 3D planes so transparent source pixels reveal the underlying scene. */
    {
        int kept = 0;
        for (int quad = 0; quad < mesh.quad_count; ++quad) {
            const CSB_V22_MeshQuad *current_quad = &mesh.quads[quad];
            if (current_quad->surface == CSB_V22_MESH_TELEPORTER_FIELD &&
                ((d0c_teleporter && current_quad->source_square == 0) ||
                 (current_quad->source_square >= 1 && current_quad->source_square <= 2 &&
                  (d0_side_tele_mask & (1 << (current_quad->source_square - 1)))) ||
                 (d1c_teleporter && current_quad->source_square == 3) ||
                 (current_quad->source_square >= 4 && current_quad->source_square <= 5 &&
                  (d1_side_tele_mask & (1 << (current_quad->source_square - 4)))) ||
                 (d2c_teleporter && current_quad->source_square == 6) ||
                 (current_quad->source_square >= 7 && current_quad->source_square <= 8 &&
                  (d2_side_tele_mask & (1 << (current_quad->source_square - 7)))) ||
                 (d3_teleporter && current_quad->source_square == d3_teleporter) ||
                 (d3_outer_pair && current_quad->source_square == 15) ||
                 ((d3_mixed_fields || d3_outer_mixed) && current_quad->source_square >= 14 &&
                  current_quad->source_square <= 15 &&
                  (d3_outer_tele_mask & (1 << (current_quad->source_square - 14)))) ||
                 (current_quad->source_square >= 11 && current_quad->source_square <= 13 &&
                  (d3_inner_mask & (1 << (current_quad->source_square - 11)))) ||
                 (current_quad->source_square >= 9 && current_quad->source_square <= 10 &&
                  (d2_outer_teleporters & (1 << (current_quad->source_square - 9))))))
                continue;
            mesh.quads[kept++] = *current_quad;
        }
        mesh.quad_count = kept;
    }
    if (d3_center_d2_wall_occlusion) {
        int left, top;
        /* F0121 uses F0765 for the opaque center wall. C704's
         * 70x49 field at (77,25) lies inside C709's 106x74 wall.
         * Its plane was removed above, and no post layer is needed. */
        if (!csb_v1_fmtowns_media720_floorpit_origin(graphics, graphics_size,
                102, 709, 106, 74, &left, &top) || left != 59 || top != 19)
            return reject_frame(state);
        d3_teleporter = 0;
    }
    if (d0c_count || d0c_teleporter || d1c_teleporter || d1c_fluxcage ||
        d1_side_teleporter || d1_side_fluxcage ||
        d0_side_teleporter || d0_side_fluxcage || d2c_teleporter || d2c_fluxcage ||
        d2_side_teleporter || d2_side_fluxcage || d3_teleporter || d3_fluxcage || d2_outer_teleporters) {
        uint8_t palette[256][3] = {{0}};
        memcpy(palette, active_palette_rgb6,
               sizeof(state->actor_palette_rgb6));
        memset(state->d0c_overlay, 0, 224u * 136u * 4u);
        for (int side = 0; side < 2; ++side) if (d2_outer_teleporters & (1 << side)) {
            if (!csb_v22_fmtowns_outer_field_fill(graphics, graphics_size,
                    (const uint8_t (*)[3])palette, 2, 0,
                    side == 0 ? -1 : 1,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u), state->d0c_pattern, 224u * 136u * 4u))
                return reject_frame(state);
            for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                if (state->d0c_pattern[pixel + 3u])
                    memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
        }
        if (d3_outer_mixed) {
            int phase = 0;
            for (int side = 0; side < 2; ++side)
                for (int flux = 1; flux >= 0; --flux) {
                    int mask = flux ? d3_outer_flux_mask : d3_outer_tele_mask;
                    if (!(mask & (1 << side))) continue;
                    if (!csb_v22_fmtowns_outer_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            3, flux, side ? 1 : -1,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + (unsigned)phase++) & 31u),
                            state->d0c_pattern, 224u * 136u * 4u))
                        return reject_frame(state);
                    for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                        if (state->d0c_pattern[pixel + 3u])
                            memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
                }
        }
        if (!d3_outer_mixed && (d3_outer_flux_pair || d3_mixed_flux)) {
            int phase_offset = 0;
            for (int side = 0; side < 2; ++side) {
                if (!(d3_outer_flux_mask & (1 << side))) continue;
                if (!csb_v22_fmtowns_outer_field_fill(
                        graphics, graphics_size, (const uint8_t (*)[3])palette,
                        3, 1, side ? 1 : -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + (unsigned)phase_offset++) & 31u),
                        state->d0c_pattern, 224u * 136u * 4u))
                    return reject_frame(state);
                for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                    if (state->d0c_pattern[pixel + 3u])
                        memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
            }
        }
        if (d3_outer_pair || d3_inner_mask) {
            /* F0676/F0677 draw outer fields left then right. F0116,
             * F0117 and F0118 draw inner squares left, right, center.
             * F0115 draws each fluxcage before its teleporter field. */
            static const int inner_order[] = {12, 13, 11};
            int phase_offset = d3_mixed_flux
                ? ((d3_outer_flux_mask & 1) != 0) + ((d3_outer_flux_mask & 2) != 0)
                : 0;
            if (d3_mixed_fields) {
                for (int side = 0; side < 2; ++side) {
                    if (!(d3_outer_tele_mask & (1 << side))) continue;
                    if (!csb_v22_fmtowns_outer_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            3, 0, side ? 1 : -1,
                            (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + (unsigned)phase_offset) & 31u),
                            state->d0c_pattern, 224u * 136u * 4u))
                        return reject_frame(state);
                    ++phase_offset;
                    for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                        if (state->d0c_pattern[pixel + 3u])
                            memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
                }
            }
            for (int part = 0; part < (d3_outer_pair ? 2 : 3); ++part) {
                int square = inner_order[part];
                int side = d3_outer_pair ? (part ? 1 : -1)
                    : square == 11 ? 0 : square == 12 ? -1 : 1;
                if (!d3_outer_pair && !(d3_inner_mask & (1 << (square - 11))))
                    continue;
                for (int flux = 1; flux >= 0; --flux) {
                    int valid;
                    if (flux && (d3_outer_pair ||
                        !(d3_inner_flux_mask & (1 << (square - 11)))))
                        continue;
                    if (!flux && !d3_outer_pair &&
                        (snapshot.cells[square].square_type != 5 ||
                         (snapshot.cells[square].raw_square & 12) != 12))
                        continue;
                    valid = d3_outer_pair
                        ? csb_v22_fmtowns_outer_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            3, 0, side, (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + (unsigned)phase_offset) & 31u),
                            state->d0c_pattern, 224u * 136u * 4u)
                        : csb_v22_fmtowns_d3_field_fill(
                            graphics, graphics_size, (const uint8_t (*)[3])palette,
                            flux, side, (int)((runtime->tick_count >> 1) & 1u),
                            (int)((runtime->tick_count + (unsigned)phase_offset) & 31u),
                            state->d0c_pattern, 224u * 136u * 4u);
                    if (!valid) return reject_frame(state);
                    ++phase_offset;
                    for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                        if (state->d0c_pattern[pixel + 3u])
                            memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
                }
            }
        }
        if (!d3_outer_pair && !d3_outer_flux_pair && !d3_mixed_flux && !d3_outer_mixed && !d3_inner_mask &&
            (d3_fluxcage || d3_teleporter)) {
            int square = d3_fluxcage ? d3_fluxcage : d3_teleporter;
            int side = square == 11 ? 0 : square == 12 || square == 14 ? -1 : 1;
            if (d3_fluxcage &&
                !(square >= 14 ? csb_v22_fmtowns_outer_field_fill(graphics, graphics_size,
                    (const uint8_t (*)[3])palette, 3, 1, side,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u), state->d0c_overlay, 224u * 136u * 4u) :
                csb_v22_fmtowns_d3_field_fill(graphics, graphics_size,
                    (const uint8_t (*)[3])palette, 1, side,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u), state->d0c_overlay, 224u * 136u * 4u)))
                return reject_frame(state);
            if (d3_teleporter) {
                if (!(square >= 14 ? csb_v22_fmtowns_outer_field_fill(graphics, graphics_size,
                        (const uint8_t (*)[3])palette, 3, 0, side,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + (unsigned)(d3_fluxcage != 0)) & 31u),
                        state->d0c_pattern, 224u * 136u * 4u) :
                    csb_v22_fmtowns_d3_field_fill(graphics, graphics_size,
                        (const uint8_t (*)[3])palette, 0, side,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + (unsigned)(d3_fluxcage != 0)) & 31u),
                        state->d0c_pattern, 224u * 136u * 4u)))
                    return reject_frame(state);
                for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                    if (state->d0c_pattern[pixel + 3u])
                        memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
            }
        }
        /* F0119/F0120 draw D2L then D2R. F0115 draws each fluxcage
         * before the square's teleporter field. */
        for (int part = 0, phase = 0; part < 2; ++part) {
            for (int flux = 1; flux >= 0; --flux) {
                int mask = flux ? d2_side_flux_mask : d2_side_tele_mask;
                if (!(mask & (1 << part))) continue;
                if (!csb_v22_fmtowns_d2_side_field_fill(graphics, graphics_size,
                        (const uint8_t (*)[3])palette, flux, part ? 1 : -1,
                        (int)((runtime->tick_count >> 1) & 1u),
                        (int)((runtime->tick_count + (unsigned)phase) & 31u),
                        state->d0c_pattern, 224u * 136u * 4u))
                    return reject_frame(state);
                ++phase;
                for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                    if (state->d0c_pattern[pixel + 3u])
                        memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
            }
        }
        if (d2c_fluxcage &&
            !csb_v22_fmtowns_d2c_field_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette, 1,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u),
                state->d0c_overlay, 224u * 136u * 4u))
            return reject_frame(state);
        if (d2c_teleporter) {
            if (!csb_v22_fmtowns_d2c_field_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette, 0,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)d2c_fluxcage) & 31u),
                    state->d0c_pattern, 224u * 136u * 4u))
                return reject_frame(state);
            for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                if (state->d0c_pattern[pixel + 3u])
                    memcpy(state->d0c_overlay + pixel,
                           state->d0c_pattern + pixel, 4u);
        }
        /* F0122/F0123 draw D1L and D1R before F0124 draws D1C.
         * Each F0115 fluxcage precedes its square's teleporter. */
        for (int part = 0, phase = 0; part < 2; ++part) {
            for (int flux = 1; flux >= 0; --flux) {
                int mask = flux ? d1_side_flux_mask : d1_side_tele_mask;
                int valid;
                if (!(mask & (1 << part))) continue;
                valid = flux ? csb_v22_fmtowns_fluxcage_d1_side_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette,
                    part ? 1 : -1, (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)phase) & 31u),
                    state->d0c_pattern, 224u * 136u * 4u)
                    : csb_v22_fmtowns_teleporter_d1_side_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette,
                    part ? 1 : -1, (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)phase) & 31u),
                    state->d0c_pattern, 224u * 136u * 4u);
                if (!valid) return reject_frame(state);
                ++phase;
                for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                    if (state->d0c_pattern[pixel + 3u])
                        memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
            }
        }
        if (d1c_fluxcage) {
            if (!csb_v22_fmtowns_fluxcage_d1c_fill(
                graphics, graphics_size, (const uint8_t (*)[3])palette,
                (int)((runtime->tick_count >> 1) & 1u),
                (int)(runtime->tick_count & 31u),
                state->d0c_pattern, 224u * 136u * 4u))
                return reject_frame(state);
            for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                if (state->d0c_pattern[pixel + 3u])
                    memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
        }
        /* F0125/F0126 draw D0L then D0R before F0127 draws D0C. */
        for (int part = 0, phase = 0; part < 2; ++part) {
            for (int flux = 1; flux >= 0; --flux) {
                int mask = flux ? d0_side_flux_mask : d0_side_tele_mask;
                int valid;
                if (!(mask & (1 << part))) continue;
                valid = flux ? csb_v22_fmtowns_fluxcage_d0_side_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette,
                    part ? 1 : -1, (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)phase) & 31u),
                    state->d0c_pattern, 224u * 136u * 4u)
                    : csb_v22_fmtowns_teleporter_d0_side_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette,
                    part ? 1 : -1, (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)phase) & 31u),
                    state->d0c_pattern, 224u * 136u * 4u);
                if (!valid) return reject_frame(state);
                ++phase;
                for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                    if (state->d0c_pattern[pixel + 3u])
                        memcpy(state->d0c_overlay + pixel, state->d0c_pattern + pixel, 4u);
            }
        }
        if (d1c_teleporter) {
            if (!csb_v22_fmtowns_teleporter_d1c_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)d1c_fluxcage) & 31u),
                    state->d0c_pattern, 224u * 136u * 4u))
                return reject_frame(state);
            for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                if (state->d0c_pattern[pixel + 3u])
                    memcpy(state->d0c_overlay + pixel,
                           state->d0c_pattern + pixel, 4u);
        }
        /* F0115 restarts the Thing list for explosions and blits each
         * pattern in list order. Build the combined layer before drawing
         * so an unsupported later effect cannot partially modify output. */
        for (int effect = 0; effect < d0c_count; ++effect) {
            int aspect = f31_explosion_aspect(d0c_effects[effect].explosion_type);
            int pattern_width, pattern_height;
            /* F0115:6199-6219 draws the D0C fluxcage as a field
             * after the other Things. Endgame suppression is not wired. */
            if (d0c_effects[effect].explosion_type == 50u) {
                d0c_fluxcage = 1;
                continue;
            }
            if (aspect < 0 || !csb_v22_fmtowns_explosion_pattern_fill(
                    graphics, graphics_size, palette, aspect,
                    d0c_effects[effect].explosion_attack,
                    87 + (int)(((runtime->tick_count >> 6) + effect) & 3u),
                    (int)((runtime->tick_count + effect * 17u) & 63u),
                    state->d0c_pattern, 224u * 136u * 4u,
                    &pattern_width, &pattern_height) ||
                pattern_width != 224 || pattern_height != 136)
                return reject_frame(state);
            for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                if (state->d0c_pattern[pixel + 3u])
                    memcpy(state->d0c_overlay + pixel,
                           state->d0c_pattern + pixel, 4u);
        }
        if (d0c_fluxcage) {
            if (!csb_v22_fmtowns_fluxcage_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)(runtime->tick_count & 31u),
                    state->d0c_pattern, 224u * 136u * 4u))
                return reject_frame(state);
            for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                if (state->d0c_pattern[pixel + 3u])
                    memcpy(state->d0c_overlay + pixel,
                           state->d0c_pattern + pixel, 4u);
        }
        if (d0c_teleporter) {
            if (!csb_v22_fmtowns_teleporter_fill(
                    graphics, graphics_size, (const uint8_t (*)[3])palette,
                    (int)((runtime->tick_count >> 1) & 1u),
                    (int)((runtime->tick_count + (unsigned)d0c_count + 1u) & 31u),
                    state->d0c_pattern, 224u * 136u * 4u))
                return reject_frame(state);
            for (size_t pixel = 0; pixel < 224u * 136u * 4u; pixel += 4u)
                if (state->d0c_pattern[pixel + 3u])
                    memcpy(state->d0c_overlay + pixel,
                           state->d0c_pattern + pixel, 4u);
        }
    }
    if (d3_d1c_wall_occlusion) {
        uint8_t wall[160u * 111u];
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        int left, top;
        /* F0104/F0124 blits wall-set 0 graphic 97 in C712, with
         * C10_COLOR_FLESH transparent. Preserve the GL wall wherever
         * the original raster covers the earlier field. */
        if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                97u, wall, sizeof(wall), &receipt) ||
            receipt.width != 160 || receipt.height != 111 ||
            !csb_v1_fmtowns_media720_floorpit_origin(graphics, graphics_size,
                97, 712, 160, 111, &left, &top) ||
            left != 32 || top != 9)
            return reject_frame(state);
        for (int y = 0; y < 111; ++y)
            for (int x = 0; x < 160; ++x)
                if (wall[y * 160 + x] != 10u)
                    state->d0c_overlay[((size_t)(top + y) * 224u +
                                        (size_t)(left + x)) * 4u + 3u] = 0;
    }
    material = viewport_refresh_material(state, profile, active_palette_rgb6,
                                        graphics, graphics_size);
    if (!material || !csb_v22_draw_packet_build(&mesh, material->rects, &packet))
        return reject_frame(state);
    /* PANEL.C F0337 selects G0304 from DATA.C G0040's light thresholds.
     * The active RGB6 row already shades albedo. Apply its normalized light
     * floor only to Modern specular and environment reflections, which would
     * otherwise stay bright in a dark source row. This is a Modern estimate,
     * not a physical intensity encoded by the original palette. */
    {
        int row = runtime->dungeon_view_palette_index;
        if (row < 0 || row >= 6 ||
            !csb_v22_gl_renderer_set_source_specular_light(
                &state->renderer, viewport_source_light[row]) ||
            !csb_v22_gl_renderer_set_source_fog_light(
                &state->renderer, viewport_source_light[row]))
            return reject_frame(state);
    }
    /* ReDMCSB DUNGEON.C F0150 defines north/east/south/west as the
     * cardinal directions. The HDR panorama is north-facing at turn zero.
     * Source-derived lighting remains in its original view-relative frame. */
    if (!csb_v22_gl_renderer_set_horizontal_source_flip(&state->renderer,
            csb_v22_source_horizontal_flip(runtime->party_x, runtime->party_y,
                                           runtime->party_dir)) ||
        !csb_v22_gl_renderer_set_horizontal_map_pose(&state->renderer,
            runtime->party_x,runtime->party_y,runtime->party_dir) ||
        !csb_v22_gl_renderer_set_environment_quarter_turn(
            &state->renderer, state->hdr_active ? runtime->party_dir : 0))
        return reject_frame(state);
    /* Source post overlays are composited on the CPU below. Until they have
     * a GPU compositor, reject this path before consuming temporal history. */
    if (state->shared_output && (d0c_count || d0c_teleporter || d1c_teleporter ||
        d1c_fluxcage || d1_side_teleporter || d1_side_fluxcage ||
        d0_side_teleporter || d0_side_fluxcage || d2c_teleporter ||
        d2c_fluxcage || d2_side_teleporter || d2_side_fluxcage ||
        d3_teleporter || d3_fluxcage || d2_outer_teleporters))
        return reject_frame(state);
    csb_v22_gl_renderer_set_volumes(&state->renderer, state->volumes,
                                    state->volume_count);
    if (!(actor_count ? csb_v22_gl_renderer_draw_with_actors(
              &state->renderer, &packet, actor_draws, actor_count,
              view_projection, output_rgba, output_size, output_stride)
          : csb_v22_gl_renderer_draw(
              &state->renderer, &packet, view_projection, output_rgba,
              output_size, output_stride))) {
        state->healthy = 0;
        return reject_frame(state);
    }
    if (d0c_count || d0c_teleporter || d1c_teleporter || d1c_fluxcage ||
        d1_side_teleporter || d1_side_fluxcage ||
        d0_side_teleporter || d0_side_fluxcage || d2c_teleporter || d2c_fluxcage ||
        d2_side_teleporter || d2_side_fluxcage || d3_teleporter || d3_fluxcage ||
        d2_outer_teleporters) {
        /* F31 F0115 draws C004 across the viewport after the square's
         * other Things. This isolated post layer preserves the source
         * opaque/transparent blit; phase is deterministic per game tick
         * until the original render RNG can be matched. */
        /* Invert the nearest-neighbour mapping. Inspect each source
         * pixel once and write only the output pixels it owns. Ceiling
         * division also handles output sizes below the source resolution. */
        for (int sy = 0; sy < 136; ++sy) {
            int y0 = (int)(((int64_t)sy * state->height + 135) / 136);
            int y1 = (int)(((int64_t)(sy + 1) * state->height + 135) / 136);
            for (int sx = 0; sx < 224; ++sx) {
                const uint8_t *source = state->d0c_overlay +
                    ((size_t)sy * 224u + (size_t)sx) * 4u;
                int x0, x1;
                if (!source[3]) continue;
                x0 = (int)(((int64_t)sx * state->width + 223) / 224);
                x1 = (int)(((int64_t)(sx + 1) * state->width + 223) / 224);
                for (int y = y0; y < y1; ++y) {
                    uint8_t *destination = output_rgba +
                        (size_t)y * (size_t)output_stride + (size_t)x0 * 4u;
                    for (int x = x0; x < x1; ++x, destination += 4)
                        memcpy(destination, source, 3u);
                }
            }
        }
    }
    *out_quads = csb_v22_scene_mesh_source_quad_count(&mesh);
    return 1;
}

unsigned int csb_v22_gl_viewport_shared_output(CSB_V22_GLViewport *viewport, int enabled)
{
    CSB_V22_GLViewportState *state = viewport ? (CSB_V22_GLViewportState *)viewport->state : NULL;
    if (!state) return 0;
    state->shared_output = !!enabled;
    return csb_v22_gl_renderer_shared_output(&state->renderer, enabled);
}

uint64_t csb_v22_gl_viewport_dragon_material_builds(
    const CSB_V22_GLViewport *viewport)
{
    const CSB_V22_GLViewportState *state =
        viewport ? (const CSB_V22_GLViewportState *)viewport->state : NULL;
    return state ? state->red_dragon_builds : 0;
}
