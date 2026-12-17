#include "nexus_v1_scene_texture_bank.h"
#include "nexus_v1_scene_texture_upload.h"
#include "nexus_v1_scene_vram_pool.h"
#include <stdlib.h>
#include <string.h>
static uint16_t read_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}
static uint32_t read_long(const uint8_t *p)
{
    return ((uint32_t)read_word(p) << 16) | read_word(p+2);
}
int nexus_v1_scene_texture_bank_load(const uint8_t *dgn, size_t size,
    int verified, uint16_t first, size_t count, uint32_t palette_base,
    uint16_t palette_index_base, uint8_t *vram, size_t vram_size,
    uint32_t *head, uint8_t *descriptors, size_t descriptor_size)
{
    size_t section, useful, i;
    uint8_t *staged_vram = NULL, *staged_desc = NULL;
    uint32_t staged_head;
    int success = 0;
    if (!verified || !dgn || size < 0x20 || !vram || vram_size != 0x80000u ||
        !head || !descriptors || !count || count > 65536u - (size_t)first ||
        count > descriptor_size / 10u) return 0;
    section = (size_t)read_word(dgn+0x14) * 2048u;
    useful = read_long(dgn+0x18);
    if (!section || section > size || useful > size-section) return 0;
    staged_vram = malloc(vram_size);
    staged_desc = malloc(count*10u);
    if (!staged_vram || !staged_desc) goto done;
    memcpy(staged_vram,vram,vram_size);
    staged_head = *head;
    for (i=0;i<count;++i) {
        size_t id = (size_t)first+i, p, bytes;
        uint16_t encoding, width, height, blocks;
        uint32_t offset;
        if (id >= useful/20u) goto done;
        p = section+id*20u;
        if (read_word(dgn+p) != id) goto done;
        encoding = read_word(dgn+p+2);
        width = read_word(dgn+p+6);
        height = read_word(dgn+p+8);
        if (!width || (width&7u) || width>504u || !height || height>255u ||
            (encoding!=8u && encoding!=40u)) goto done;
        bytes = (size_t)width*height;
        bytes = encoding==8u ? bytes/2u : bytes*2u;
        blocks = (uint16_t)((bytes+31u)/32u);
        if (!nexus_v1_scene_vram_allocate(staged_vram,vram_size,&staged_head,
                                           blocks,&offset) ||
            !nexus_v1_scene_texture_upload(dgn,size,verified,(uint16_t)id,offset,
                palette_base,palette_index_base,staged_vram,vram_size,staged_desc+i*10u) ||
            read_word(staged_desc+i*10u+8) != blocks) goto done;
    }
    memcpy(vram,staged_vram,vram_size);
    memcpy(descriptors,staged_desc,count*10u);
    *head = staged_head;
    success = 1;
done:
    free(staged_desc);
    free(staged_vram);
    return success;
}

int nexus_v1_scene_texture_bank_release(uint8_t *vram, size_t vram_size,
    uint32_t *head, const uint8_t *descriptors, size_t descriptor_size,
    size_t count)
{
    uint8_t *staged;
    uint32_t staged_head;
    size_t i;
    if (!vram || vram_size != 0x80000u || !head || !descriptors ||
        !count || count > descriptor_size / 10u) return 0;
    staged = malloc(vram_size);
    if (!staged) return 0;
    memcpy(staged, vram, vram_size);
    staged_head = *head;
    for (i = count; i > 0; --i) {
        const uint8_t *descriptor = descriptors + (i - 1u) * 10u;
        uint32_t offset = (uint32_t)read_word(descriptor) * 8u;
        uint16_t blocks = read_word(descriptor + 8);
        if (!nexus_v1_scene_vram_release(staged, vram_size, &staged_head,
                                         offset, blocks)) {
            free(staged);
            return 0;
        }
    }
    memcpy(vram, staged, vram_size);
    *head = staged_head;
    free(staged);
    return 1;
}
