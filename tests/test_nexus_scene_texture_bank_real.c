#include "nexus_v1_scene_texture_bank.h"
#include "nexus_v1_scene_load.h"
#include "nexus_v1_scene_texture_upload.h"
#include "nexus_v1_scene_vram_pool.h"
#include "nexus_v1_scene_vram_init.h"
#include <stdio.h>
#include <string.h>
static uint16_t word(const uint8_t *p) { return (uint16_t)((p[0]<<8)|p[1]); }
static uint32_t lng(const uint8_t *p) { return ((uint32_t)word(p)<<16)|word(p+2); }
static void put_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}
static void put_long(uint8_t *p, uint32_t value)
{
    put_word(p, (uint16_t)(value >> 16));
    put_word(p + 2, (uint16_t)value);
}
static int load(const char *path, uint8_t *p, size_t n)
{
    FILE *f=fopen(path,"rb"); int ok;
    if (!f) return 0;
    ok=fread(p,1,n,f)==n && fgetc(f)==EOF;
    fclose(f); return ok;
}
static int verify_new_game(const char *ram_path, const char *dgn_path, const char *vram_path)
{
    static uint8_t ram[1048576], dgn[280576], captured[0x80000], v[0x80000];
    uint8_t descriptor[10];
    uint32_t palette;
    size_t i, section, first;
    unsigned palettes = 0;
    if (!load(ram_path, ram, sizeof(ram)) || !load(dgn_path, dgn, sizeof(dgn)) ||
        !load(vram_path, captured, sizeof(captured))) return 1;
    if (lng(ram + 0x951b4) != 0x0604be44u || word(ram + 0x49b0c) != 122) return 1;
    palette = lng(ram + 0x95218) - 0x25c00000u;
    first = word(ram + 0x49b0a);
    section = (size_t)word(dgn + 0x14) * 2048u;
    memcpy(v, captured, sizeof(v));
    for (i = 0; i < 122; ++i) {
        const uint8_t *source = dgn + section + i * 20u;
        const uint8_t *expected = ram + 0x4be44 + (first + i) * 10u;
        size_t image = (size_t)word(expected) * 8u;
        size_t bytes = (size_t)word(source + 6) * word(source + 8);
        int indexed = word(source + 2) == 8;
        size_t clut = (size_t)palette + (size_t)word(expected + 6) * 32u;
        bytes = indexed ? bytes / 2u : bytes * 2u;
        if (image > sizeof(v) || bytes > sizeof(v) - image ||
            (indexed && (clut > sizeof(v) || 32u > sizeof(v) - clut))) return 1;
        memset(v + image, 0, bytes);
        if (indexed) { memset(v + clut, 0, 32); ++palettes; }
        /* The capture supplies the allocated address. Allocation history
         * preceding this endpoint is not established by the snapshot. */
        if (!nexus_v1_scene_texture_upload(dgn, sizeof(dgn), 1, (uint16_t)i,
                (uint32_t)image, palette, word(ram + 0x49b06),
                v, sizeof(v), descriptor) || memcmp(descriptor, expected, 10) ||
            memcmp(v + image, captured + image, bytes) ||
            (indexed && memcmp(v + clut, captured + clut, 32))) {
            fprintf(stderr, "LEV01 upload differs at descriptor %zu\n", i);
            return 1;
        }
    }
    if (palettes != 119) return 1;
    {
        uint8_t descriptors[122 * 10], expected[122 * 10], replay[122 * 10], header[10] = {0};
        Nexus_V1_GridTextureFlags flags = {{0}, 0, 0, 0};
        Nexus_V1_LoaderBases bases;
        uint32_t head = lng(ram + 0x95248);
        uint32_t loaded_head;
        memcpy(expected, ram + 0x4be44 + first * 10u, sizeof(expected));
        memcpy(header + 4, ram + 0x49b06, 2);
        memcpy(header + 8, ram + 0x49b0a, 2);
        memcpy(v, captured, sizeof(v));
        if (!nexus_v1_scene_texture_bank_release(v, sizeof(v), &head,
                expected, sizeof(expected), 122)) {
            fputs("LEV01 captured allocator release failed\n", stderr);
            return 1;
        }
        if (!nexus_v1_scene_load(dgn, sizeof(dgn), 1, header, sizeof(header),
                palette, v, sizeof(v), &head, descriptors, sizeof(descriptors),
                &flags, &bases)) {
            fputs("LEV01 captured allocator reload failed\n", stderr);
            return 1;
        }
        /* The endpoint does not retain the allocation order before the bank
         * was loaded. Releasing it exposes additional free spans, so test
         * deterministic reuse of this reconstructed pool separately. */
        loaded_head = head;
        memcpy(replay, descriptors, sizeof(replay));
        for (i = 0; i < 122; ++i) {
            const uint8_t *source = dgn + section + i * 20u;
            size_t image = (size_t)word(descriptors + i * 10u) * 8u;
            size_t bytes = (size_t)word(source + 6) * word(source + 8);
            bytes = word(source + 2) == 8 ? bytes / 2u : bytes * 2u;
            if (image > sizeof(v) || bytes > sizeof(v) - image ||
                memcmp(v + image, dgn + section + lng(source + 12), bytes)) return 1;
        }
        if (!nexus_v1_scene_texture_bank_release(v, sizeof(v), &head,
                descriptors, sizeof(descriptors), 122) ||
            !nexus_v1_scene_load(dgn, sizeof(dgn), 1, header, sizeof(header),
                palette, v, sizeof(v), &head, descriptors, sizeof(descriptors),
                &flags, &bases) ||
            head != loaded_head || memcmp(descriptors, replay, sizeof(replay))) return 1;
        /* The captured allocations form one descending contiguous span.
         * Reconstruct only that span to test the allocator's placement rule.
         * This does not establish the other free nodes during startup. */
        {
            uint8_t config[26] = {0};
            uint32_t upper = (uint32_t)word(expected) * 8u +
                             (uint32_t)word(expected + 8) * 32u;
            uint32_t lower = (uint32_t)word(expected + 121u * 10u) * 8u;
            uint32_t cursor = upper;
            if (upper > sizeof(v) || lower >= upper || ((upper - lower) & 31u))
                return 1;
            for (i = 0; i < 122; ++i) {
                uint32_t position = (uint32_t)word(expected + i * 10u) * 8u;
                uint32_t length = (uint32_t)word(expected + i * 10u + 8) * 32u;
                if (position > cursor || cursor - position != length) return 1;
                cursor = position;
            }
            if (cursor != lower || (upper - lower) / 32u > UINT16_MAX) return 1;
            put_long(config + 20, UINT32_C(0x25c00000) + lower);
            put_word(config + 24, (uint16_t)((upper - lower) / 32u));
            memcpy(v, captured, sizeof(v));
            if (!nexus_v1_scene_vram_init(v, sizeof(v), config, sizeof(config), &head) ||
                !nexus_v1_scene_load(dgn, sizeof(dgn), 1, header, sizeof(header),
                    palette, v, sizeof(v), &head, descriptors, sizeof(descriptors),
                    &flags, &bases) || head || memcmp(descriptors, expected, sizeof(expected)))
                return 1;
        }
    }
    puts("PASS: 122 LEV01 descriptors and images, 119 indexed palettes uploaded");
    return 0;
}

int main(int argc, char **argv)
{
    static uint8_t ram[1048576], dgn[147456], captured[0x80000], v[0x80000], before[0x80000];
    static uint8_t released[0x80000];
    uint8_t captured_descriptors[82 * 10], invalid_descriptors[82 * 10];
    uint8_t desc[830], old[830], header[10] = {0};
    Nexus_V1_GridTextureFlags flags = {{0},0,0,0};
    Nexus_V1_LoaderBases bases;
    uint32_t head, offset, palette;
    size_t i, section;
    if (argc == 5 && !strcmp(argv[1], "--new-game"))
        return verify_new_game(argv[2], argv[3], argv[4]);
    if (argc!=4) return 77;
    if (!load(argv[1],ram,sizeof(ram)) || !load(argv[2],dgn,sizeof(dgn)) ||
        !load(argv[3],captured,sizeof(captured))) return 1;
    if (lng(ram+0x951b4)!=0x0604be44u || lng(ram+0x95218)!=0x25c18720u ||
        word(ram+0x9521c)!=0x30e4u) return 1;
    palette=lng(ram+0x95218)-0x25c00000u;
    section=(size_t)word(dgn+0x14)*2048u;
    memcpy(v,captured,sizeof(v));
    head=lng(ram+0x95248);
    /* Release exactly the captured 82 allocations to reconstruct the pre-bank
     * free span. Other allocations remain as captured. */
    for (i=0;i<82;++i) {
        const uint8_t *d=ram+0x4be44+(0x14cu+i)*10u;
        if (!nexus_v1_scene_vram_release(v,sizeof(v),&head,(uint32_t)word(d)*8u,word(d+8)))
            return 1;
    }
    /* Compare the production bank retirement with the independent
     * per-allocation release above, using the captured descriptor table. */
    memcpy(captured_descriptors, ram + 0x4be44 + 0x14cu * 10u,
           sizeof(captured_descriptors));
    memcpy(invalid_descriptors, captured_descriptors, sizeof(invalid_descriptors));
    memcpy(invalid_descriptors, invalid_descriptors + 10, 10);
    memcpy(released, captured, sizeof(released));
    offset = lng(ram + 0x95248);
    if (nexus_v1_scene_texture_bank_release(released, sizeof(released), &offset,
            invalid_descriptors, sizeof(invalid_descriptors), 82) ||
        offset != lng(ram + 0x95248) || memcmp(released, captured, sizeof(released)))
        return 1;
    if (!nexus_v1_scene_texture_bank_release(released, sizeof(released), &offset,
            captured_descriptors, sizeof(captured_descriptors), 82) || offset != head)
        return 1;
    memcpy(v, released, sizeof(v));
    memcpy(before,v,sizeof(v)); memset(desc,0xa5,sizeof(desc)); memcpy(old,desc,sizeof(desc));
    offset=head;
    /* The final requested ID is the source terminator. */
    if (nexus_v1_scene_texture_bank_load(dgn,sizeof(dgn),1,0,83,palette,0x2a,
            v,sizeof(v),&head,desc,sizeof(desc)) ||
        head!=offset || memcmp(v,before,sizeof(v)) || memcmp(desc,old,sizeof(desc))) return 1;
    /* The original scene header was overwritten. Recover its two words
     * from the retained loader globals in this capture. */
    memcpy(header+4,ram+0x49b06,2);
    memcpy(header+8,ram+0x49b0a,2);
    memset(&bases,0xa5,sizeof(bases));
    {
        Nexus_V1_LoaderBases old_bases = bases;
        Nexus_V1_GridTextureFlags old_flags = flags;
        if (nexus_v1_scene_load(dgn,sizeof(dgn),1,header,9,palette,
                v,sizeof(v),&head,desc,sizeof(desc),&flags,&bases) ||
            head!=offset || memcmp(v,before,sizeof(v)) || memcmp(desc,old,sizeof(desc)) ||
            memcmp(&flags,&old_flags,sizeof(flags)) || memcmp(&bases,&old_bases,sizeof(bases)))
            return 1;
    }
    if (!nexus_v1_scene_load(dgn,sizeof(dgn),1,header,sizeof(header),palette,
            v,sizeof(v),&head,desc,sizeof(desc),&flags,&bases)) return 1;
    if (bases.palette_base != word(ram+0x49b06) ||
        bases.palette_count != word(ram+0x49b08) ||
        bases.material_base != word(ram+0x49b0a) ||
        bases.descriptor_count != word(ram+0x49b0c) ||
        bases.next_material != word(ram+0x64622) ||
        flags.descriptor_count != 82 || flags.allocated_count != 80) return 1;
    for (i=0;i<82;++i) {
        const uint8_t *expected=ram+0x4be44+(0x14cu+i)*10u;
        const uint8_t *source=dgn+section+i*20u;
        size_t image=(size_t)word(expected)*8u, bytes=(size_t)word(source+6)*word(source+8);
        bytes=word(source+2)==8 ? bytes/2u : bytes*2u;
        if (memcmp(desc+i*10u,expected,10) || memcmp(v+image,captured+image,bytes)) return 1;
        if (word(source+2)==8) {
            size_t clut=palette+(size_t)word(expected+6)*32u;
            if (memcmp(v+clut,captured+clut,32)) return 1;
        }
    }
    if (head!=lng(ram+0x95248)) return 1;
    /* A scene transition must be able to retire and reload the same source
     * bank without changing its descriptor or allocation results. */
    memcpy(old, desc, sizeof(desc));
    if (!nexus_v1_scene_texture_bank_release(v, sizeof(v), &head, desc,
            sizeof(desc), bases.descriptor_count) ||
        !nexus_v1_scene_load(dgn, sizeof(dgn), 1, header, sizeof(header), palette,
            v, sizeof(v), &head, desc, sizeof(desc), &flags, &bases) ||
        head != lng(ram + 0x95248) || memcmp(desc, old, sizeof(desc))) return 1;
    for (i = 0; i < bases.descriptor_count; ++i) {
        const uint8_t *source = dgn + section + i * 20u;
        size_t image = (size_t)word(desc + i * 10u) * 8u;
        size_t bytes = (size_t)word(source + 6) * word(source + 8);
        bytes = word(source + 2) == 8 ? bytes / 2u : bytes * 2u;
        if (memcmp(v + image, captured + image, bytes)) return 1;
    }
    puts("PASS: 82 source-order bank descriptors, images and CLUTs match captured VRAM; rollback verified");
    return 0;
}
