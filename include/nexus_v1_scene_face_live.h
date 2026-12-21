#ifndef NEXUS_V1_SCENE_FACE_LIVE_H
#define NEXUS_V1_SCENE_FACE_LIVE_H

#include "nexus_v1_scene_face_material.h"
#include "nexus_v1_scene_texture_face.h"
#include "nexus_v1_scene_vdp1_packet.h"

typedef enum {
    NEXUS_V1_LIVE_FACE_VISIBILITY,
    NEXUS_V1_LIVE_FACE_SCREEN,
    NEXUS_V1_LIVE_FACE_DEPTH,
    NEXUS_V1_LIVE_FACE_MATERIAL
} Nexus_V1_LiveFaceStage;

typedef struct {
    Nexus_V1_LiveFaceStage stage;
    uint32_t face_address, visibility, corners[4];
    int32_t depths[4];
    Nexus_V1_SceneFaceMaterial material;
} Nexus_V1_LiveFace;

typedef struct {
    Nexus_V1_LiveFace face;
    uint32_t bucket;
    int has_bucket;
} Nexus_V1_LiveFaceBucket;

typedef struct {
    int textured;
    Nexus_V1_SceneTextureFace command;
} Nexus_V1_LiveFaceTexture;

typedef struct {
    uint16_t gouraud;
    int palette_written;
} Nexus_V1_LiveFacePalette;

typedef struct {
    int textured;
    uint8_t bytes[NEXUS_V1_VDP1_PACKET_BYTES];
} Nexus_V1_LiveFacePacket;

typedef struct {
    uint16_t control, pmod, colour, gouraud;
} Nexus_V1_LiveFlatFields;

typedef struct {
    int flat;
    uint8_t bytes[NEXUS_V1_VDP1_PACKET_BYTES];
} Nexus_V1_LiveFlatPacket;

typedef struct {
    int submitted;
    uint32_t command_address, bucket;
} Nexus_V1_LiveFaceSubmission;

typedef struct {
    uint32_t processed, submitted;
} Nexus_V1_LiveNodeSubmission;

/* Execute the face gates at 0608F098..0608F1D4 and, when admitted,
 * the material stores at 0608F1E4. The node supplies the face and
 * visibility arrays. The live renderer context supplies the projected
 * screen and camera arrays. vertex_count bounds both arrays.
 * A culled face is a successful result. Screen, depth and remapped-material
 * rejection mark the visibility word -1 as in the source. Failure leaves
 * RAM and output unchanged. Command construction follows separately. */
int nexus_v1_scene_face_prepare_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count,
    Nexus_V1_LiveFace *output);

/* Continue through the depth selection using the live node mode, updated
 * face flags and renderer depth state. has_bucket indicates a valid bucket,
 * including bucket zero. A skipped material retains its source write-back.
 * The caller still owns command construction and bucket insertion. */
int nexus_v1_scene_face_bucket_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count,
    Nexus_V1_LiveFaceBucket *output);

/* Resolve the textured command fields after a live bucket operation.
 * The bucket and RAM must belong to the same face and renderer state.
 * A non-textured path succeeds with textured == 0. This does not allocate
 * a command or link it into a bucket. Failure leaves output unchanged. */
int nexus_v1_scene_face_texture_live(const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_LiveFaceBucket *bucket, Nexus_V1_LiveFaceTexture *output);

/* Execute the textured path's palette workspace stores at 0608F4F2..0608F522.
 * shade_index is the live R11 value from the depth lighting calculation.
 * The returned Gouraud word belongs at command offset 28. Failure leaves
 * RAM and output unchanged. Call only for the selected textured path. */
int nexus_v1_scene_face_palette_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t shade_index, Nexus_V1_LiveFacePalette *output);

/* Compose the textured packet and its palette workspace stores for a live
 * bucket. The caller binds the node, lighting index and link state to the
 * same traversal. The Gouraud field is replaced by the palette result.
 * Non-textured paths succeed without a packet. Failure
 * leaves RAM and output unchanged. Allocation and linking remain separate. */
int nexus_v1_scene_face_packet_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, const Nexus_V1_LiveFaceBucket *bucket,
    uint32_t shade_index, const Nexus_V1_SceneVdp1PacketState *state,
    Nexus_V1_LiveFacePacket *output);

/* Resolve flat polygon fields for renderer modes zero, 0x100 and 0x200.
 * The material and R11 index must belong to this face. Mode 0x200 obtains
 * Gouraud data through the separate per-vertex operation. Corners, command
 * allocation and linking are handled separately. */
int nexus_v1_scene_face_flat_fields(const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneFaceMaterial *material, uint32_t shade_index,
    Nexus_V1_LiveFlatFields *output);

/* Apply the four per-vertex Gouraud words at 0608F658..0608F72A for
 * renderer mode 0x200. The face and node addresses refer to live records.
 * visibility selects the source's front or back lighting path. The returned
 * word belongs at command offset 28. Invalid spans leave RAM unchanged. */
int nexus_v1_scene_face_gouraud_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t face_address, uint32_t visibility,
    uint16_t *gouraud);

/* Apply the flat path to an existing command template. Link, texture words
 * and the final reserved word are retained. The template must be separate
 * from RAM. Failure leaves RAM and output unchanged. */
int nexus_v1_scene_face_flat_packet_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, const Nexus_V1_LiveFaceBucket *bucket, uint32_t shade_index,
    const uint8_t *command_template, size_t template_size, Nexus_V1_LiveFlatPacket *output);

/* Allocate and link the command at 0608F322..0608F35E. The returned
 * address identifies the existing 32-byte command slot for subsequent stores.
 * Failure leaves RAM and the address unchanged. */
int nexus_v1_scene_face_command_allocate(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, const Nexus_V1_LiveFaceBucket *bucket, uint32_t *command_address);

/* Execute one face on a caller-owned staging image. On failure the image
 * may have changed and must be discarded by the caller. A culled face
 * succeeds with submitted == 0. The caller publishes the completed image. */
int nexus_v1_scene_face_submit_staged(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count, int32_t depth_bias,
    Nexus_V1_LiveFaceSubmission *output);

/* Execute the retail face loop in source order for one processing node.
 * As with the single-face operation, discard the image on failure. */
int nexus_v1_scene_node_submit_staged(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t vertex_count, int32_t depth_bias,
    Nexus_V1_LiveNodeSubmission *output);
#endif
