#ifndef NEXUS_V1_SCENE_FACE_MATERIAL_H
#define NEXUS_V1_SCENE_FACE_MATERIAL_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t node_override;
    uint16_t face_flags, face_material;
    const uint8_t *remap_bytes;
    size_t remap_size;
} Nexus_V1_SceneFaceMaterialInput;

typedef struct {
    uint32_t material_control;
    uint16_t projection_mode, state_pmod, palette_mode;
    uint16_t replacement_flags, replacement_material;
    int write_back, continue_candidate;
} Nexus_V1_SceneFaceMaterial;

/* Resolve SH-2 0x0608f1e4..0x0608f27c. The optional remap view begins
 * at the original 0x060747a8 table and uses 16-byte big-endian entries.
 * Write-back values describe the original side effect without mutating
 * the caller's face. A continuing candidate still requires draw admission.
 * Output is unchanged on invalid input or an unavailable remap entry. */
int nexus_v1_scene_face_material(const Nexus_V1_SceneFaceMaterialInput *input,
                                 Nexus_V1_SceneFaceMaterial *output);
/* Resolve 0608F1E4 from live Saturn records. The node override is at +44,
 * the face words at +8/+10, and the remap table at 060747A8. Apply the
 * source's conditional face write-back. Failure leaves RAM and output intact.
 * The caller establishes the preceding visibility and clipping gates. */
int nexus_v1_scene_face_material_apply(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t face_address, Nexus_V1_SceneFaceMaterial *output);
#endif
