#ifndef NEXUS_V1_FLOOR_DECORATION_PLACEMENT_H
#define NEXUS_V1_FLOOR_DECORATION_PLACEMENT_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t record_index, structure3_index;
    int32_t position[3];
    uint16_t angles[3];
} Nexus_V1_FloorDecorationPlacement;

/* Decode a source Structure1F floor decoration on flat ground.
 * The caller authenticates the DGN. Output is unchanged on failure. */
int nexus_v1_floor_decoration_placement(
    const uint8_t *dgn, size_t size, uint32_t record_index,
    Nexus_V1_FloorDecorationPlacement *output);

/* Decode a live 20-byte S1F slot and its 8-byte grid cell. The caller
 * supplies the slot index and authenticates the work RAM. */
int nexus_v1_floor_decoration_live(const uint8_t slot[20], const uint8_t cell[8],
    uint32_t index, Nexus_V1_FloorDecorationPlacement *output);

typedef struct {
    uint32_t record_index;
    uint8_t grid_x, grid_z, offset_x, offset_z;
    uint8_t image_id, rotation, width, height;
} Nexus_V1_FloorTexturePlacement;

/* Read a texture-backed Structure1Fb record. Offsets and rotation retain
 * their source bytes. The image ID refers to the Structure2 descriptor.
 * This does not establish a projected quad or draw command. */
int nexus_v1_floor_texture_placement(const uint8_t *dgn, size_t size,
    uint32_t record_index, Nexus_V1_FloorTexturePlacement *output);

/* Read placement, image selection and extents from a live S1F slot.
 * The caller validates slot ownership and the live RAM snapshot. */
int nexus_v1_floor_texture_live(const uint8_t *dgn, size_t size,
    uint32_t record_index, const uint8_t slot[20],
    Nexus_V1_FloorTexturePlacement *output);

/* Initialize the retail 24-byte temporary texture record from an S1F slot.
 * The two signed offsets come from the live resource and texture bases.
 * The destination's word at +20 must be zero. Failure preserves it. */
int nexus_v1_floor_texture_node_initialize(const uint8_t slot[20],
    int16_t resource_offset, int16_t texture_offset, uint8_t node[24]);

/* Initialize a Structure1F type-0x12 temporary record for procedural kinds
 * 0, 1 and 2. The caller supplies the live resource offsets and a destination
 * whose word at +20 is zero. Unsupported kinds leave the output unchanged. */
int nexus_v1_structure1f12_initialize(const uint8_t slot[20],
    int16_t resource_offset, int16_t texture_offset, uint8_t node[24]);
/* Initialize from an authenticated high work-RAM slot and its live offsets.
 * The caller establishes the slot's scene ownership. */
int nexus_v1_structure1f12_from_work_ram(const uint8_t *ram, size_t size,
    int verified, uint32_t slot_address, uint8_t node[24]);

/* Resolve a kind-three type-0x12 record to its Structure3 directory index.
 * A selector of 255 follows a different path and is rejected. */
int nexus_v1_structure1f12_mesh_index(const uint8_t record[16], uint32_t mesh_count,
    uint32_t *index);
/* Decode the position and rotation fields of a kind-three node. The mesh
 * pointer is represented by its directory index, not written into the node. */
int nexus_v1_structure1f12_mesh_fields(const uint8_t slot[20], uint32_t mesh_count,
    uint8_t temporary[24], uint32_t *index);
/* Resolve the slot and resource offsets in an authenticated 1 MiB high
 * work-RAM snapshot. Addresses use the Saturn 06000000 base. */
int nexus_v1_floor_texture_node_from_work_ram(const uint8_t *ram, size_t size,
    int verified, uint32_t slot_address, uint8_t node[24]);
/* Resolve the horizontal 16.16 coordinates of a type-two temporary record.
 * The caller supplies the owning grid cell. Height is resolved separately. */
int nexus_v1_floor_texture_node_position_xz(const uint8_t node[24],
    unsigned grid_x, unsigned grid_z, int32_t xz[2]);
/* Resolve the flat branch of the node builder. The caller supplies the
 * selected 48-byte terrain bound and must establish that the alternate
 * height mode is clear. Sloped cells are rejected. Coordinates are 16.16. */
int nexus_v1_floor_texture_node_position_flat(const uint8_t node[24],
    unsigned grid_x, unsigned grid_z, const uint8_t cell[8],
    const uint8_t bound[48], int32_t xyz[3]);
/* Follow the retail scene parent's terrain-bound table in verified high RAM.
 * The caller supplies the parent address and linear grid cell index. */
int nexus_v1_floor_texture_bound_from_work_ram(const uint8_t *ram, size_t size,
    int verified, uint32_t parent_address, unsigned cell_index, uint8_t bound[48]);

/* Resolve the parent selected by the retail floor-texture builder's index-zero
 * call. The caller authenticates DM.BIN and the work-RAM snapshot. */
int nexus_v1_floor_texture_default_parent(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t *parent_address);
/* Resolve the builder's signed slope angle from a selected terrain bound.
 * The retail DM.BIN supplies the integer arctangent table. Only sloped cells
 * are accepted. The caller authenticates the binary and the bound. */
int nexus_v1_floor_texture_slope_angle(const uint8_t *dm, size_t size,
    const uint8_t cell[8], const uint8_t bound[48], uint16_t *angle);
/* Resolve the sloped builder position and its rotation word. The caller
 * establishes that the alternate height flag is clear. Flag 0x10 selects
 * rotation at node offset 4 and the Z coordinate, otherwise offset 8 and X. */
int nexus_v1_floor_texture_node_position_slope(const uint8_t *dm, size_t size,
    const uint8_t node[24], unsigned grid_x, unsigned grid_z,
    const uint8_t cell[8], const uint8_t bound[48], int32_t xyz[3], uint16_t *angle);
/* Resolve the special terrain height tested before the ordinary builder
 * path. A successful lookup reports whether the cell has such a height.
 * The caller supplies the cell address in the authenticated RAM snapshot. */
int nexus_v1_floor_cell_special_height(const uint8_t *ram, size_t size, int verified,
    uint32_t cell_address, int *present, int32_t *height);
/* Apply the builder's camera-height proximity gate to the special height.
 * The returned height is meaningful when active is set. */
int nexus_v1_floor_height_override(const uint8_t *ram, size_t size, int verified,
    uint32_t cell_address, int *active, int32_t *height);

typedef struct {
    int32_t xyz[3];
    uint16_t rotation;
    uint8_t rotation_offset;
} Nexus_V1_FloorTexturePosition;

/* Resolve the shared terrain-bound position for a procedural type-0x12
 * temporary record. Kinds 0, 1 and 2 use the same position calculation. */
int nexus_v1_structure1f12_position_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t size, int verified, uint32_t parent_address,
    const uint8_t node[24], unsigned grid_x, unsigned grid_z,
    Nexus_V1_FloorTexturePosition *output);

/* Resolve the builder's grid lookup, bound, height gate and position from
 * one authenticated snapshot. The caller supplies the scene parent and the
 * initialized temporary node. rotation_offset is 4 or 8 for a slope, zero
 * when no slope rotation is stored. Failure leaves output unchanged. */
int nexus_v1_floor_texture_position_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t size, int verified, uint32_t parent_address,
    const uint8_t node[24], unsigned grid_x, unsigned grid_z,
    Nexus_V1_FloorTexturePosition *output);
/* Encode bytes 4 through 23 of the scene node. The scene allocator owns
 * the header, auxiliary record and resource binding. */
int nexus_v1_floor_texture_scene_node_fields(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePosition *position, uint8_t fields[20]);
/* Encode the procedural node fields. Only kind two sets the texture marker
 * in the node's kind word. Failure preserves the output. */
int nexus_v1_structure1f12_scene_node_fields(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePosition *position, uint8_t fields[20]);

typedef struct {
    int32_t vertices[4][3];
    uint16_t face[6];
} Nexus_V1_FloorTextureGeometry;

/* Build the local four vertices and face words for a type-two texture.
 * The scene transform and resource allocation remain the caller's responsibility. */
int nexus_v1_floor_texture_geometry(const uint8_t temporary[24],
    Nexus_V1_FloorTextureGeometry *geometry);

typedef struct {
    uint16_t flags, vertex_count, face_count;
    int32_t auxiliary[3];
    Nexus_V1_FloorTextureGeometry geometry;
} Nexus_V1_FloorTextureCache;

/* Reconstruct the local quad and normal for a kind-zero type-0x12 record.
 * Allocation and scene transforms remain the caller's responsibility. */
int nexus_v1_structure1f12_ground_cache(const uint8_t temporary[24],
    Nexus_V1_FloorTextureCache *cache);

/* Reconstruct the vertical quad and normal for a kind-one procedural record.
 * The caller owns allocation and scene transformation. */
int nexus_v1_structure1f12_vertical_cache(const uint8_t temporary[24],
    Nexus_V1_FloorTextureCache *cache);

/* Reconstruct the type-two cache payload after allocation. Pointer fields
 * remain owned by the caller's allocator. Failure leaves output unchanged. */
int nexus_v1_floor_texture_cache(const uint8_t temporary[24],
    Nexus_V1_FloorTextureCache *cache);

/* Match a captured node to exactly one source floor decoration.
 * Duplicate matches and unsupported records are rejected. */
int nexus_v1_floor_decoration_match(
    const uint8_t *dgn, size_t size, uint32_t structure3_index,
    const int32_t position[3], const uint16_t angles[3],
    Nexus_V1_FloorDecorationPlacement *output);

#endif
