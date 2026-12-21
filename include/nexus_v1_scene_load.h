#ifndef NEXUS_V1_SCENE_LOAD_H
#define NEXUS_V1_SCENE_LOAD_H
#include "nexus_v1_loader_bases.h"
#include "nexus_v1_scene_texture_upload.h"
#include <stddef.h>
#include <stdint.h>
/* Load the descriptor stream using the caller's live resource header and
 * initialized VRAM free list. Descriptors are returned in source order and
 * belong at material_base in the caller's descriptor table. The caller owns
 * the palette VRAM address, resource provenance and allocation lifetime.
 * All outputs remain unchanged on failure. Buffers must be distinct. */
int nexus_v1_scene_load(const uint8_t *dgn, size_t dgn_size, int verified,
    const uint8_t *header, size_t header_size, uint32_t palette_vram_base,
    uint8_t *vram, size_t vram_size, uint32_t *head,
    uint8_t *descriptors, size_t descriptor_size,
    Nexus_V1_GridTextureFlags *flags, Nexus_V1_LoaderBases *bases);
/* Apply the loader to live high work RAM and an initialized VDP1 free list.
 * The caller establishes the scene header, descriptor table and VRAM state.
 * RAM and VRAM are unchanged on failure. Buffers must be distinct. */
int nexus_v1_scene_load_work_ram(const uint8_t *dgn, size_t dgn_size, int verified,
    uint8_t *ram, size_t ram_size, uint8_t *vram, size_t vram_size);
#endif
