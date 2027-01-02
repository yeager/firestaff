#ifndef FIRESTAFF_CSB_V22_GL_RENDERER_H
#define FIRESTAFF_CSB_V22_GL_RENDERER_H

#include "csb_v22_draw_packet.h"
#include "csb_v22_wide_draw_packet.h"
#include "csb_v22_actor_packet.h"
#include "csb_v22_source_environment.h"
#include "csb_v22_floor_ornament_world.h"
#include "csb_v22_wall_ornament_world.h"
#include "csb_v22_wall_ornament_clip.h"
#include "csb_v22_wide_teleporter.h"

#include <stddef.h>
#include <stdint.h>

struct CSB_V22_GLRenderer;
/* Borrowed display texture. Enable only in a context-sharing session. */
unsigned int csb_v22_gl_renderer_shared_output(struct CSB_V22_GLRenderer *renderer, int enabled);

struct CSB_V22_GLVolume;

typedef struct CSB_V22_GLRenderer {
    void *state;
} CSB_V22_GLRenderer;

enum {
    CSB_V22_ROCKPILE_STONE = 1,
    CSB_V22_GOLEM_STONE = 2,
    CSB_V22_GOLEM_ATTACK_STONE = 3
};

typedef struct CSB_V22_GLActorDraw {
    const CSB_V22_ActorPacket *packet;
    const uint8_t *rgba;
    size_t rgba_size;
    int width, height;
    uint32_t actor_key; /* source Thing type/index plus member; zero if unknown */
    float metallic; /* Modern material metalness, from zero to one */
    const uint8_t *detail_rgba; /* Optional linear normal RGB and roughness A */
    size_t detail_size;
    /* Optional nonzero identity for immutable color and detail bytes.
     * The caller must change it whenever either image changes and must
     * keep identities unique within the renderer's lifetime. Zero uses
     * exact byte comparison. */
    uint64_t texture_id;
    /* Optional four-band material mask for textures laid out in quarters.
     * Zero keeps the uniform metallic value for the entire actor. */
    /* Bits 0 to 3 mark quarters of the page as bare metal. Bit 4 dulls
     * them and needs at least one of them. */
    unsigned metallic_bands;
    /* Optional emissive material bands in the same UV quarters.
     * Strength is linear HDR radiance relative to the albedo. */
    unsigned emissive_bands;
    float emissive_strength;
    /* Optional warm-white core on emissive geometry, from zero to one. */
    float emissive_core;
    /* Optional Modern point light in world coordinates. Zero intensity
     * disables it. The bounded light has a warm spectrum and finite range. */
    float torch_light_position[3];
    /* Positive intensity enables a torch light. Continuous intensity and
     * associated emission changes retain temporal history. */
    float torch_light_intensity;
    /* Optional linear RGB for this light. All zero selects the warm
     * torch spectrum. Components must be finite and in [0,1]. */
    float torch_light_color[3];
    /* A creature may supply the cinematic focus point. Other Thing classes
     * remain ordinary scene geometry. */
    int dof_subject;
    /* A creature with an independent body proxy. Held equipment and
     * projectiles leave this zero because their owner is not known here. */
    int body_shadow_subject;
    /* Positive values select a one-based cell in a 4-column, 3-row atlas.
     * Negative values select a one-based column in a 4-column atlas.
     * Zero and hidden eye cells use the upper-body proxy. */
    int dof_eye_slot;
    /* Optional object-space projection for Rockpile and Stone Golem.
     * The basis reverses the source pose rotation and optional X reflection. */
    int rock_surface;
    float rock_origin[2], rock_basis[3];
    /* Optional indexed submission of an expanded packet. indices has one
     * entry per corner, representatives maps each unique vertex to a corner.
     * Invalid or nonidentical attributes fall back to the expanded draw. */
    const uint16_t *indices, *representatives;
    int indexed_vertex_count;
    /* Optional stable expanded-corner topology identity for deforming actors.
     * Requires a unique nonzero actor_key. Change this when corner order,
     * UVs or topology changes, even if the vertex count stays the same.
     * Zero retains rigid motion and existing indexed submission behavior. */
    uint64_t deformation_id;
    /* Project subtle timber grain onto the chest's nonmetallic surfaces. */
    int chest_wood;
    /* A jointed body from csb_v22_gl_sculpt.h. detail_rgba holds two slopes,
     * occlusion and roughness, and albedo alpha carries the glow. */
    int sculpt_skin;
    /* Linear brightness of the live palette. The maps are full daylight. */
    float sculpt_light;
    /* Vertices from veil_start on let the scene behind them through. Zero
     * opacity means that there are none. veil_hem holds the heights where
     * the cloth is gone and where it is whole. Glass has no hem and sets
     * CSB_V22_GL_GLASS_HEM there, which also keeps its shine whole. */
    int veil_start;
    float veil_opacity, veil_hem[2];
    /* Lies in a wall alcove, so it casts no shadow on the wall below. */
    int recessed;
    /* The gain of the modelled fountain's colors, or zero for any other
     * actor, and the clock of its water in seconds, below 20 pi. */
    float fountain_gain, fountain_seconds;
} CSB_V22_GLActorDraw;

/* ReDMCSB DUNVIEW.C F0115:4547-4579 traverses visible Thing chains
 * without an eight-actor cap. Keep draw capacity separate from the
 * smaller per-frame lighting and shadow budgets. */
#define CSB_V22_GL_MAX_ACTORS 32
/* Below every floor: see veil_hem. */
#define CSB_V22_GL_GLASS_HEM (-3000.0f)

/* Fire, embers and rifts for the next draw, blended over the opaque scene.
 * The renderer copies them. The list is empty again after that draw. */
void csb_v22_gl_renderer_set_volumes(CSB_V22_GLRenderer *renderer,
                                     const struct CSB_V22_GLVolume *volumes, int count);

/* Requires a current OpenGL 3.3 core context. Owns only GPU resources and a
 * bounded readback buffer; the caller owns source media and game state. */
int csb_v22_gl_renderer_create(
    CSB_V22_GLRenderer *renderer, int width, int height,
    const uint8_t *albedo_rgba, size_t albedo_size,
    const uint8_t *detail_rgba, size_t detail_size,
    const float *environment_rgb, size_t environment_count);

/* Render the HDR scene at 0.5..1.0 of the output dimensions. The display
 * pass still writes the full output size. The native constructor uses 1.0. */
int csb_v22_gl_renderer_create_scaled(
    CSB_V22_GLRenderer *renderer, int width, int height, float scene_scale,
    const uint8_t *albedo_rgba, size_t albedo_size,
    const uint8_t *detail_rgba, size_t detail_size,
    const float *environment_rgb, size_t environment_count);

/* Resize only the HDR scene targets. The output size stays fixed.
 * Requires the renderer's current context. Failure retains the old targets.
 * Successful changes discard temporal history. */
/* Optional horizontal planar reflection on structural source floor surfaces
 * within 0.002 world units of height. Actors and decals do not receive it.
 * Strength 0 disables the extra scene
 * pass. Allocates a half-output-resolution HDR target on first enable.
 * Requires the renderer's current GL context. No water geometry is created. */
int csb_v22_gl_renderer_set_planar_reflection(
    CSB_V22_GLRenderer *renderer, float height, float strength);

/* Optional reflection distortion. Amplitude is a normalized screen-space
 * displacement bounded to [0, 0.01]; zero keeps the default flat reflection.
 * Phase is in radians and is supplied by the caller each frame. Ripples
 * affect only the enabled reflection plane. No clock or GL context needed.
 * Ripple pixels reject temporal history because their shading moves independently.
 */
int csb_v22_gl_renderer_set_planar_ripples(
    CSB_V22_GLRenderer *renderer, float amplitude, float phase);

int csb_v22_gl_renderer_set_scene_scale(
    CSB_V22_GLRenderer *renderer, float scene_scale);

/* Optional Modern art study. Loads the shared dungeon PBR pack from its
 * maps directory. Failure leaves the existing source materials active. */
int csb_v22_gl_renderer_load_shared_dungeon(
    CSB_V22_GLRenderer *renderer, const char *maps_directory,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT]);
/* Draw walls, floor, ceiling, shafts and frames as the carved stone of DM1
 * Modern, lit by one warm light at the party. `side` is the tile size, a
 * power of two from 256 to 4096. On failure the earlier materials stay. */
int csb_v22_gl_renderer_set_carved_stone(CSB_V22_GLRenderer *renderer, int side);
void csb_v22_gl_renderer_unload_shared_dungeon(CSB_V22_GLRenderer *renderer);
/* Returns the loaded texture width, or zero when no shared pack is active.
 * 4K output requests 2048px maps with a 1024px fallback. Set
 * FIRESTAFF_CSB_PBR_RESOLUTION to 1024 or 2048 to override the request. */
int csb_v22_gl_renderer_shared_resolution(const CSB_V22_GLRenderer *renderer);

/* Re-upload a complete source-derived material set after the active dungeon
 * palette changes. Requires the same current context as create/draw. */
int csb_v22_gl_renderer_update_materials(
    CSB_V22_GLRenderer *renderer,
    const uint8_t *albedo_rgba, size_t albedo_size,
    const uint8_t *detail_rgba, size_t detail_size,
    const float *environment_rgb, size_t environment_count);

/* Linear HDR clear color for uncovered scene pixels. Resets temporal history.
 * The default is the renderer's neutral blue background. */
int csb_v22_gl_renderer_set_background(
    CSB_V22_GLRenderer *renderer, float red, float green, float blue);

/* Beer-Lambert distance attenuation in scene-linear light. Zero disables it;
 * the scattered light color is sampled from the source-image environment. */
int csb_v22_gl_renderer_set_atmosphere(
    CSB_V22_GLRenderer *renderer, float density);
/* Scale shadow-aware torch scattering independently of distance extinction.
 * Zero disables the scattering pass. The default is one. */
int csb_v22_gl_renderer_set_volumetric_strength(
    CSB_V22_GLRenderer *renderer, float strength);

/* Scale wall-shadowed single scattering from live torch lights. Zero
 * disables shafts while retaining distance haze. Range 0..2. */
int csb_v22_gl_renderer_set_volumetric_scattering(
    CSB_V22_GLRenderer *renderer, float strength);

/* Rotate the equirectangular lighting around the vertical axis. The CSB
 * viewport uses the party's cardinal direction for world-locked HDR light. */
/* Select the F31 floor/ceiling raster orientation. A change resets
 * temporal history. The caller derives this from the source party pose. */
int csb_v22_gl_renderer_set_horizontal_source_flip(
    CSB_V22_GLRenderer *renderer, int flipped);

/* Anchor horizontal PBR detail to the source map. The source raster tint
 * remains view-relative. Coordinates are map squares and direction is
 * north/east/south/west (0–3). */
/* The nearest modelled wall fittings, which darken the carved wall behind
 * them: its square, the side of it (1 +X, 2 +Z, 3 -X) and the kind, then the
 * middle along the wall and above the floor, the size and the depth. */
enum { CSB_V22_GL_MAX_STONE_FITTINGS = 8 };
int csb_v22_gl_renderer_set_stone_fittings(CSB_V22_GLRenderer *renderer,
    const float (*fittings)[8], int count);
/* Alcoves with real depth, for the carved stone: the wall square in party
 * space (x, z), the side that faces the room (0 -Z, 1 +X, 2 +Z, 3 -X) and the
 * kind of G0192 (1 square, 2 Vi altar, 3 arched). */
enum { CSB_V22_GL_MAX_STONE_ROOMS = 40 };
int csb_v22_gl_renderer_set_stone_rooms(CSB_V22_GLRenderer *renderer,
                                        const float (*rooms)[4], int count);
/* Openings through door panels, each a box in party space: the low corner and
 * 1 for an arched top or 0, then the high corner. Panels are not drawn there. */
enum { CSB_V22_GL_MAX_DOOR_WINDOWS = 12 };
int csb_v22_gl_renderer_set_door_windows(CSB_V22_GLRenderer *renderer,
                                         const float (*windows)[8], int count);
int csb_v22_gl_renderer_set_horizontal_map_pose(
    CSB_V22_GLRenderer *renderer, int map_x, int map_y, int direction);

int csb_v22_gl_renderer_set_environment_quarter_turn(
    CSB_V22_GLRenderer *renderer, int direction);

/* Scale Modern non-emissive specular lighting when source albedo already
 * includes a dungeon-light palette. Diffuse and local torch light are unchanged.
 * Defaults to one. Changing the value invalidates temporal history. */
int csb_v22_gl_renderer_set_source_specular_light(
    CSB_V22_GLRenderer *renderer, float strength);

/* Scale ambient light scattered by the dungeon medium. Local torch
 * scattering remains independent. Defaults to one. */
int csb_v22_gl_renderer_set_source_fog_light(
    CSB_V22_GLRenderer *renderer, float strength);

/* Linear exposure multiplier before the filmic display curve. */
int csb_v22_gl_renderer_set_exposure(
    CSB_V22_GLRenderer *renderer, float exposure);

/* Small-radius HDR highlight bloom shared by walls and actors. Zero
 * disables it; the default is 0.04 and the accepted range is 0..0.25. */
int csb_v22_gl_renderer_set_bloom(
    CSB_V22_GLRenderer *renderer, float strength);

/* Scale roughness-dependent environment reflection blur. One is the normal
 * filtered path; zero samples the sharp source environment for diagnosis. */
int csb_v22_gl_renderer_set_reflection_blur(
    CSB_V22_GLRenderer *renderer, float strength);

/* Scale cosine-convolved source-environment diffuse light. One is the
 * default; zero disables this component for diagnostic comparison. */
int csb_v22_gl_renderer_set_diffuse_ibl(
    CSB_V22_GLRenderer *renderer, float strength);

/* Interpolate between a direct Fresnel diagnostic and the default
 * view/roughness-integrated GGX environment response. */
int csb_v22_gl_renderer_set_integrated_reflection(
    CSB_V22_GLRenderer *renderer, float strength);

/* Optional subpixel-jittered temporal HDR resolve. The default is disabled
 * until a live owner can manage mode switches and camera lifetime. */
int csb_v22_gl_renderer_set_temporal_aa(
    CSB_V22_GLRenderer *renderer, int enabled);
int csb_v22_gl_renderer_set_temporal_weight(
    CSB_V22_GLRenderer *renderer, float weight);
int csb_v22_gl_renderer_reset_temporal_aa(CSB_V22_GLRenderer *renderer);

/* Camera and source-actor motion blur of resolved HDR, with depth
 * rejection and an eight-pixel maximum radius. Requires temporal history.
 * Nonzero deformation IDs also reproject matching expanded actor corners.
 * Unidentified shape changes and long jumps invalidate history. */
int csb_v22_gl_renderer_set_motion_blur(
    CSB_V22_GLRenderer *renderer, float strength);

/* Ambient contact at source wall and horizontal-plane joins. */
int csb_v22_gl_renderer_set_wall_vertical_contact(
    CSB_V22_GLRenderer *renderer, float strength);

/* Apply material occlusion to environment specular reflections. */
int csb_v22_gl_renderer_set_specular_occlusion(
    CSB_V22_GLRenderer *renderer, float strength);

/* Blend rough diffuse response into direct light, from Lambert (0)
 * to Oren-Nayar (1). */
int csb_v22_gl_renderer_set_rough_diffuse(
    CSB_V22_GLRenderer *renderer, float strength);

/* Approximate flame radius for GGX highlights, in dungeon cells.
 * Zero selects point-source specular lighting. */
int csb_v22_gl_renderer_set_torch_specular_radius(
    CSB_V22_GLRenderer *renderer, float radius);

/* Diffuse floor bounce from local flames, in the range 0 to 1. */
int csb_v22_gl_renderer_set_torch_floor_bounce(
    CSB_V22_GLRenderer *renderer, float strength);

/* Approximate the finite flame radius for solid wall penumbrae, in
 * dungeon cells. Zero selects hard shadows. Source door masks remain exact. */
int csb_v22_gl_renderer_set_torch_shadow_radius(
    CSB_V22_GLRenderer *renderer, float radius);

/* Enable the actor proxy contribution to torch shadows. */
int csb_v22_gl_renderer_set_torch_actor_shadows(
    CSB_V22_GLRenderer *renderer, int enabled);

/* Enable actor proxy shadows from the camera-space key light. */
int csb_v22_gl_renderer_set_key_actor_shadows(
    CSB_V22_GLRenderer *renderer, int enabled);

/* Strength of the floor contact profile under grounded actors. */
int csb_v22_gl_renderer_set_actor_contact_strength(
    CSB_V22_GLRenderer *renderer, float strength);

/* Small-radius screen-space contact occlusion from the shared scene depth.
 * This is a local ambient darkening term, not a light-space shadow map. */
int csb_v22_gl_renderer_set_contact_occlusion(
    CSB_V22_GLRenderer *renderer, float strength);
/* Filter unresolved world-space floor normal slopes at grazing angles. */
int csb_v22_gl_renderer_set_floor_normal_filter(
    CSB_V22_GLRenderer *renderer, int enabled);
/* Filter unresolved ceiling slopes in direct and planar views. */
int csb_v22_gl_renderer_set_ceiling_normal_filter(
    CSB_V22_GLRenderer *renderer, int enabled);

/* Linear HDR output for a capable compositor. Zero restores SDR; otherwise
 * headroom is 1..16 times SDR white. Draw using shared output, then read
 * RGBA floats in top-down, linear Rec.709 order. The current GL context must
 * own the renderer. The compositor performs display gamut and PQ encoding. */
int csb_v22_gl_renderer_set_hdr_output(CSB_V22_GLRenderer *renderer, float headroom);
int csb_v22_gl_renderer_read_hdr(CSB_V22_GLRenderer *renderer,
                                float *rgba, size_t count);
/* Count is in binary16 components. */
int csb_v22_gl_renderer_read_hdr_half(CSB_V22_GLRenderer *renderer, uint16_t *rgba, size_t count);

/* Subtle depth-aware display blur around the nearest visible creature's
 * upper body. Zero disables it. Does not affect scene depth or HUD. */
int csb_v22_gl_renderer_set_depth_of_field(
    CSB_V22_GLRenderer *renderer, float strength);

/* Draw a source packet to HDR, apply the display curve, and return a
 * top-left-origin RGBA8 image. No gameplay or source palette is modified. */
int csb_v22_gl_renderer_draw(
    CSB_V22_GLRenderer *renderer, const CSB_V22_DrawPacket *packet,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride);

/* Composite one original-media actor packet into the same depth/HDR lighting
 * pass as the source scene. The viewport path uses the multi-actor entry below. */
int csb_v22_gl_renderer_draw_with_actor(
    CSB_V22_GLRenderer *renderer, const CSB_V22_DrawPacket *packet,
    const CSB_V22_ActorPacket *actor,
    const uint8_t *actor_rgba, size_t actor_rgba_size,
    int actor_width, int actor_height,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride);

/* Draw up to sixteen live source actors in one shared depth/HDR pass. The caller
 * owns the original aspect images and source-positioned packets. */
int csb_v22_gl_renderer_draw_with_actors(
    CSB_V22_GLRenderer *renderer, const CSB_V22_DrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride);

/* Standalone bounded wide submission. The caller owns the packet and its
 * projection. This does not enable a gameplay viewport or change HUD layout.
 * The same source atlas, lighting, shadow and output conventions apply. */
int csb_v22_gl_renderer_draw_wide(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride);
int csb_v22_gl_renderer_draw_wide_with_actors(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride);

/* A source-art floor decal. RGBA is top-down, with source color 10
 * transparent. The world helper supplies the homogeneous UV weights.
 * The caller owns all inputs for the duration of the draw. */
typedef struct CSB_V22_GLFloorDecal {
    const CSB_V22_FloorOrnamentWorld *world;
    const uint8_t *rgba;
    size_t rgba_size;
    int width, height;
} CSB_V22_GLFloorDecal;

#define CSB_V22_GL_MAX_FLOOR_DECALS 16

/* Standalone wide submission. Decals share scene depth and lighting, use
 * source-pixel-linear homogeneous UVs, and appear in planar reflections
 * when above the reflection plane.
 * This entry point does not activate the gameplay presenter. */
int csb_v22_gl_renderer_draw_wide_with_floor_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *decals, int decal_count,
    const float projection[16], uint8_t *rgba, size_t size, int stride);

/* Shared display output for the floor-decal submission above. The returned
 * texture has the same ownership and synchronization contract as
 * draw_wide_shared. Returns zero on rejection and preserves the persistent
 * shared-output setting. */
unsigned int csb_v22_gl_renderer_draw_wide_shared_with_floor_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *decals, int decal_count,
    const float projection[16]);

/* Source wall artwork and projected wall quad. Inputs are borrowed for the
 * draw. Wall and floor decals share the scene shader and depth buffer. */
typedef struct CSB_V22_GLWallDecal {
    const CSB_V22_WallOrnamentWorld *world;
    const uint8_t *rgba;
    size_t rgba_size;
    int width, height;
} CSB_V22_GLWallDecal;
#define CSB_V22_GL_MAX_WALL_DECALS 32

int csb_v22_gl_renderer_draw_wide_with_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, int wall_count,
    const float projection[16], uint8_t *rgba, size_t size, int stride);

/* Borrowed display texture, with the same lifetime and synchronization
 * contract as draw_wide_shared. Zero indicates rejection. */
unsigned int csb_v22_gl_renderer_draw_wide_shared_with_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, int wall_count,
    const float projection[16]);

/* Optional face-clipped wall polygons, one per wall decal in the same order.
 * The original decal APIs retain their uncut quad behavior. The caller owns
 * the polygons for the duration of the draw. */
int csb_v22_gl_renderer_draw_wide_with_clipped_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const float projection[16], uint8_t *rgba, size_t size, int stride);
unsigned int csb_v22_gl_renderer_draw_wide_shared_with_clipped_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const float projection[16]);

/* Wide teleporter fields are translucent, depth-tested and drawn after
 * opaque geometry and actors. The source texture and field list are borrowed.
 * tick drives the animation and is independent of the display frame rate. */
int csb_v22_gl_renderer_draw_wide_with_fields(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const CSB_V22_WideTeleporters *fields,
    const uint8_t *field_rgba, unsigned tick,
    const float projection[16], uint8_t *rgba, size_t size, int stride);
unsigned int csb_v22_gl_renderer_draw_wide_shared_with_fields(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const CSB_V22_WideTeleporters *fields,
    const uint8_t *field_rgba, unsigned tick, const float projection[16]);

/* Extended field pass. Fluxcages use the separate source graphic 77;
 * the ordered field list may interleave them with teleporter graphic 76. */
int csb_v22_gl_renderer_draw_wide_with_field_layers(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const CSB_V22_WideTeleporters *fields,
    const uint8_t *tele_rgba, const uint8_t *flux_rgba, unsigned tick,
    const float projection[16], uint8_t *rgba, size_t size, int stride);
/* DUNVIEW.C F0124 C00, Thieves' Eye: frames drawn between begin and end are
 * kept aside. open_hole then shows them inside the mask, over the last frame.
 * The mask has the opening in red, the shade of the wall's inside in green
 * and the glow around it in blue. box is left, top, right and bottom on the
 * plane, and cut the part of the mask there, 0 to 1 from the top left.
 * set_hole_rim gives the next frame the shade and the glow, behind the clouds
 * and the things that are nearer than the wall. */
int csb_v22_gl_renderer_begin_behind(CSB_V22_GLRenderer *renderer);
int csb_v22_gl_renderer_end_behind(CSB_V22_GLRenderer *renderer);
int csb_v22_gl_renderer_open_hole(CSB_V22_GLRenderer *renderer,
    const uint8_t *mask_rgba, int mask_width, int mask_height, uint64_t mask_id,
    const float view_projection[16], const float box[4], const float cut[4], float plane);
int csb_v22_gl_renderer_set_hole_rim(CSB_V22_GLRenderer *renderer,
    const uint8_t *mask_rgba, int mask_width, int mask_height, uint64_t mask_id,
    const float glow[3], const float box[4], float plane);
int csb_v22_gl_renderer_read_display(CSB_V22_GLRenderer *renderer,
                                     uint8_t *rgba, size_t size, int stride);

unsigned int csb_v22_gl_renderer_draw_wide_shared_with_field_layers(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const CSB_V22_WideTeleporters *fields,
    const uint8_t *tele_rgba, const uint8_t *flux_rgba, unsigned tick,
    const float projection[16]);

/* Draw the same wide scene directly into the renderer's display texture.
 * The renderer must have been created at the full drawable extent and
 * projection must match that extent. Returns a borrowed RGBA8 GL_TEXTURE_2D
 * in SDL display orientation, or zero on failure. No CPU readback occurs.
 * The texture remains owned by the renderer until destruction. The caller
 * owns context sharing and GPU synchronization before consuming or reusing
 * it. This call leaves the persistent shared-output setting unchanged. */
unsigned int csb_v22_gl_renderer_draw_wide_shared(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const float projection[16]);

/* Number of actor aspect uploads after creation; repeated source images use
 * the renderer's bounded, exact-byte GPU texture cache. */
uint64_t csb_v22_gl_renderer_actor_upload_count(
    const CSB_V22_GLRenderer *renderer);

/* Number of static scene vertex uploads, including changes to the same packet.
 * Planar and primary passes share the uploaded geometry. */
uint64_t csb_v22_gl_renderer_scene_upload_count(
    const CSB_V22_GLRenderer *renderer);

void csb_v22_gl_renderer_destroy(CSB_V22_GLRenderer *renderer);

#endif
