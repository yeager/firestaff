#ifndef NEXUS_V1_TITLE_SCENE_GRAPH_H
#define NEXUS_V1_TITLE_SCENE_GRAPH_H
#include "nexus_v1_scene_placement_list.h"

typedef struct {
    uint32_t x, z, width, height;
} Nexus_V1_SceneWindow;

typedef enum {
    NEXUS_V1_SCENE_RETAIL_MESH = 0,
    NEXUS_V1_SCENE_BUILTIN_MESH = 1,
    NEXUS_V1_SCENE_UNRESOLVED_RESOURCE = 2
} Nexus_V1_SceneMeshSource;

typedef struct {
    uint32_t mesh_source, mesh_index, first_child, next;
    /* Retail source identity and transform. For built-in nodes only the
     * position and angles are meaningful. Flat placements retain the
     * complete source key in placement.resource_key. */
    Nexus_V1_ScenePlacement placement;
} Nexus_V1_TitleSceneNode;

/* Clamp the inclusive radius window to the level grid. */
int nexus_v1_scene_window(int32_t center_x, int32_t center_z, uint32_t radius,
    uint32_t width, uint32_t height, Nexus_V1_SceneWindow *output);

/* Construct the supported title hierarchy from source placements. The built-in
 * mesh indices identify the runtime-generated pool, whose geometry is supplied
 * separately. UINT32_MAX marks null links. The center must be inside the grid
 * and the inclusive window is clipped to its bounds.
 *
 * The caller authenticates the DGN and supplies the active center and radius.
 * Query the count with NULL output and zero capacity. Output is unchanged on
 * failure. This does not establish live scene selection or draw admission. */
int nexus_v1_title_scene_graph(const uint8_t *dgn, size_t size,
    int32_t center_x, int32_t center_z, uint32_t radius,
    Nexus_V1_TitleSceneNode *output, size_t capacity, size_t *count);

/* Build placements from verified high work RAM, retaining DGN model records. */
int nexus_v1_title_scene_graph_from_work_ram(const uint8_t *dgn, size_t size,
    const uint8_t *ram, size_t ram_size, int verified,
    int32_t center_x, int32_t center_z, uint32_t radius,
    Nexus_V1_TitleSceneNode *output, size_t capacity, size_t *count);

/* Materialize the supported fresh title hierarchy in 0x34-byte traversal
 * records. Mesh addresses must be resolved by the caller in graph order,
 * including the two built-in meshes. The observed fresh allocation uses
 * consecutive node header indices. Output is unchanged on failure. */
int nexus_v1_title_scene_build_pool(const Nexus_V1_TitleSceneNode *nodes,
    size_t count, const uint32_t *mesh_addresses, uint8_t *pool,
    size_t pool_size, uint32_t base);

/* Copy the retail static scene root and bind its child to a constructed
 * pool. The source root is at 0x06049b10 in the Japanese DM.BIN image.
 * Output is one 36-byte traversal node and remains unchanged on failure. */
int nexus_v1_title_scene_link_root(const uint8_t *dm_bin, size_t dm_size,
    uint32_t pool_base, uint8_t *root, size_t root_size);

/* Relocate the retail mesh directory and publish the fresh title traversal
 * pool and static root in high work RAM. The caller owns the three allocation
 * ranges and supplies the two already initialized built-in mesh addresses.
 * Failure leaves RAM unchanged. */
int nexus_v1_title_scene_publish_graph(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, int verified, int32_t center_x, int32_t center_z,
    uint32_t pool_base, uint32_t directory_base, const uint32_t builtin_meshes[2],
    uint8_t *ram, size_t ram_size);

typedef struct {
    uint32_t floor_header, ceiling_header, vertices, faces, normals;
    uint32_t ceiling_faces, ceiling_normals;
} Nexus_V1_TitleGridMeshLayout;

/* Read the title's fixed grid geometry addresses from authenticated DM.BIN.
 * The ceiling header follows the floor header by 40 bytes. */
int nexus_v1_title_grid_mesh_layout(const uint8_t *dm, size_t dm_size,
    Nexus_V1_TitleGridMeshLayout *output);
/* Resolve the static traversal pool used by 0601690E from retail DM.BIN. */
int nexus_v1_title_scene_pool_base(const uint8_t *dm, size_t dm_size,
    uint32_t *output);
/* Resolve the relocated mesh directory immediately after the level's
 * work-RAM section, using the authenticated DGN header. */
int nexus_v1_title_scene_directory_base(const uint8_t *dgn, size_t size,
    uint32_t level_address, uint32_t *output);

/* Generate the title's floor and ceiling mesh headers and geometry.
 * The caller owns the listed allocations and has loaded the material flags
 * and material base into work RAM. Ceiling allocations are required when
 * the live level selects ceiling faces.
 * Failure leaves RAM unchanged. */
int nexus_v1_title_scene_publish_grid_meshes(const uint8_t *dgn, size_t dgn_size,
    int verified, int32_t center_x, int32_t center_z,
    const Nexus_V1_TitleGridMeshLayout *layout, uint8_t *ram, size_t ram_size);

typedef struct {
    uint32_t face_index, cell_x, cell_z;
    int ceiling;
    uint16_t flags, selector;
} Nexus_V1_TitleGridFaceOwner;

/* Bind a live floor or ceiling face to its generating level cell. Rebuild
 * the authenticated title grid in private RAM and compare the mesh and
 * selected face before publishing the owner. This establishes procedural
 * geometry ownership, not a Structure3 or texture-bank join. */
int nexus_v1_title_scene_grid_face_bind(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, int verified, const uint8_t *ram, size_t ram_size,
    uint32_t scene_node, uint32_t face_address, Nexus_V1_TitleGridFaceOwner *output);

/* Publish the grid meshes, relocated directory and traversal graph together.
 * The center is derived from the live title position at 06097088. The caller
 * owns the allocation addresses and has loaded the scene material state. */
int nexus_v1_title_scene_publish_live_graph(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, int verified, uint32_t pool_base,
    uint32_t directory_base, const Nexus_V1_TitleGridMeshLayout *layout,
    uint8_t *ram, size_t ram_size);
#endif
