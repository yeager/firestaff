#ifndef NEXUS_V1_FLAT_GRID_GEOMETRY_H
#define NEXUS_V1_FLAT_GRID_GEOMETRY_H
#include <stddef.h>
#include <stdint.h>

typedef struct { int32_t x, y, z; } Nexus_V1_GridVertex;
typedef struct { uint16_t vertex[4]; int32_t normal[3]; } Nexus_V1_GridFace;
typedef struct { uint16_t flags, selector; } Nexus_V1_GridMaterial;

/* Decode the four source vertices of one terrain cell, including the
 * directional height step selected by its shape bits. The caller verifies
 * the DGN. Output changes only on success. */
int nexus_v1_grid_cell_vertices(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, Nexus_V1_GridVertex vertices[4]);

/* Resolve a cell-centered entity position. The source height at zero
 * within-cell offsets averages selected adjacent heights at half the
 * terrain vertex scale per SH-2 0601ac76..0601ad9a. The caller supplies
 * the independently owned vertical offset. Output is unchanged on failure. */
int nexus_v1_grid_center_position(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, int32_t vertical_offset, int32_t position[3]);

/* Resolve the same actor center from a complete live grid. */
int nexus_v1_grid_center_position_live(const uint8_t *grid, size_t grid_size,
    uint32_t x, uint32_t z, int32_t vertical_offset, int32_t position[3]);

/* Resolve the terrain height written at placement +16 by SH-2 0601ac76.
 * The first 16 bytes are a normalized Saturn placement. The caller owns
 * the separate vertical offset. Output is unchanged on failure. */
int nexus_v1_grid_placement_height(const uint8_t *dgn, size_t size,
    const uint8_t *placement, size_t placement_size, int32_t *height);

/* Generate the flat, zero-height title grid geometry in source cell order.
 * Each cell emits four vertices and one face. Face material and command
 * state are separate. The rectangle must have all four corner cells inside
 * the 64x64 grid. The caller authenticates the DGN. Failure leaves outputs
 * unchanged. */
int nexus_v1_flat_grid_geometry(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    Nexus_V1_GridVertex *vertices, size_t vertex_capacity,
    Nexus_V1_GridFace *faces, size_t face_capacity);
/* Generate source-ordered terrain quads including directional steps.
 * The caller authenticates the DGN. Unsupported arithmetic ranges fail.
 * Scratch outputs may change on failure. */
int nexus_v1_grid_geometry(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    Nexus_V1_GridVertex *vertices, size_t vertex_capacity,
    Nexus_V1_GridFace *faces, size_t face_capacity);
/* Generate the same geometry from a bounded live 64-by-64 grid. */
int nexus_v1_grid_geometry_live(const uint8_t *grid, size_t grid_size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    Nexus_V1_GridVertex *vertices, size_t vertex_capacity,
    Nexus_V1_GridFace *faces, size_t face_capacity);

/* Resolve material words independently of the directional height flags. */
int nexus_v1_grid_material(const uint8_t *cell, size_t cell_size,
    uint16_t selector_base, const uint16_t render_flags[32],
    Nexus_V1_GridMaterial *output);

/* Resolve the material words for a flat grid cell. The selector base and
 * 32 render flags must come from the same loaded texture state. The cell
 * view contains the eight source bytes. Output is unchanged on failure. */
int nexus_v1_flat_grid_material(const uint8_t *cell, size_t cell_size,
    uint16_t selector_base, const uint16_t render_flags[32],
    Nexus_V1_GridMaterial *output);
/* Return success only for a bounded flat window with no ceiling cells.
 * The level header supplies the ceiling textures selected by the cell.
 * The flat check also requires flat adjoining terrain corners. */
int nexus_v1_flat_grid_empty_ceiling(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height);
/* Return success when the source ceiling pass emits no faces in the window.
 * Windows containing ceiling cells require the separate ceiling mesh path. */
int nexus_v1_grid_empty_ceiling(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height);
#endif
