#include "nexus_v1_title_menu_layout.h"
#include "nexus_v1_retail_title_menu.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_vdp1_bank.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_pinned(const char *path, uint8_t *bytes, size_t size, const char *sha)
{
    char actual[65];
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(bytes, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok && !firestaff_x68k_media_receipt_sha256_hex(bytes, size, actual,
        sizeof(actual)) && !strcmp(actual, sha);
}

static int check_command_prefixes(const uint8_t *dm, size_t size)
{
    const char *work_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_WORK_RAM");
    const char *vram_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_VRAM");
    static uint8_t work[0x100000], vram[0x80000];
    Nexus_V1_TitleMenuLayoutSprite sprites[5];
    uint8_t prefix[16], saved[16];
    size_t i;
    if (!work_path && !vram_path) return 1;
    if (!work_path || !vram_path ||
        !read_pinned(work_path, work, sizeof(work),
            "ef2f5b6a35488d092ba9e2dbc5f74633ea8f60946f3f2f00628b13e6546d7a48") ||
        !read_pinned(vram_path, vram, sizeof(vram),
            "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a") ||
        !nexus_v1_title_menu_layout(dm, size, 0, 8, sprites, 5))
        return 0;
    for (i = 0; i < 5; ++i) {
        const uint8_t *packet = vram + 0x1560U + i * 32U;
        const uint8_t *descriptor = work + 0x4be44U + sprites[i].sprite_id * 10U;
        uint16_t link = (uint16_t)(((0x1560U + (i + 1U) * 32U) >> 3U));
        if (!nexus_v1_title_menu_command_prefix(&sprites[i], descriptor, 10, 1,
                link, prefix, sizeof(prefix)) || memcmp(prefix, packet, 16))
            return 0;
        memcpy(saved, prefix, sizeof(saved));
        if (nexus_v1_title_menu_command_prefix(&sprites[i], descriptor, 10, 0,
                link, prefix, sizeof(prefix)) || memcmp(saved, prefix, sizeof(saved)) ||
            nexus_v1_title_menu_command_prefix(&sprites[i], descriptor, 9, 1,
                link, prefix, sizeof(prefix)) || memcmp(saved, prefix, sizeof(saved)))
            return 0;
    }
    return 1;
}

static int check_palette_uploads(void)
{
    const char *work_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_WORK_RAM");
    const char *cram_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_CRAM");
    const char *vram_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_VRAM");
    const char *title_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    static uint8_t work[0x100000], cram[0x1000], output[0x1000], title[112216];
    static uint8_t vram[0x80000], texture_output[0x80000];
    unsigned id;
    if (!cram_path) return 1;
    if (!work_path || !title_path || !vram_path ||
        !read_pinned(work_path, work, sizeof(work),
            "ef2f5b6a35488d092ba9e2dbc5f74633ea8f60946f3f2f00628b13e6546d7a48") ||
        !read_pinned(cram_path, cram, sizeof(cram),
            "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de") ||
        !read_pinned(title_path, title, sizeof(title),
            "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3") ||
        !read_pinned(vram_path, vram, sizeof(vram),
            "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a"))
        return 0;
    {
        uint32_t head = ((uint32_t)work[0x95248] << 24) |
            ((uint32_t)work[0x95249] << 16) | ((uint32_t)work[0x9524a] << 8) |
            work[0x9524b];
        size_t node;
        if (head < 0x25c00000U || head - 0x25c00000U > sizeof(vram) - 32U)
            return 0;
        node = head - 0x25c00000U;
        if (vram[node] || vram[node+1] || vram[node+2] || vram[node+3])
            return 0;
    }
    for (id = 0x330; id <= 0x344; ++id) {
        const uint8_t *desc = work + 0x4be44U + id * 10U;
        uint8_t generated[10], saved[10];
        uint16_t address_word = (uint16_t)(((unsigned)desc[0] << 8) | desc[1]);
        uint16_t colour_word = (uint16_t)(((unsigned)desc[6] << 8) | desc[7]);
        size_t bank = (size_t)((((unsigned)desc[6] << 8) | desc[7]) & 0x3f0U) * 2U;
        size_t texture = (size_t)(((unsigned)desc[0] << 8) | desc[1]) * 8U;
        size_t bytes = (size_t)(((unsigned)desc[8] << 8) | desc[9]) * 8U;
        if (!nexus_v1_title_menu_describe_sprite((uint16_t)id, address_word,
                colour_word, generated, sizeof(generated)) ||
            memcmp(generated, desc, sizeof(generated))) return 0;
        memcpy(saved, generated, sizeof(saved));
        if (nexus_v1_title_menu_describe_sprite((uint16_t)id, 0xffffU,
                colour_word, generated, sizeof(generated)) ||
            nexus_v1_title_menu_describe_sprite((uint16_t)id, address_word,
                0U, generated, sizeof(generated)) ||
            memcmp(saved, generated, sizeof(saved))) return 0;
        memcpy(output, cram, sizeof(output));
        memset(output + bank, 0, 32);
        if (nexus_v1_title_menu_upload_palette((uint16_t)id, desc, 10, 0,
                title, sizeof(title), output, sizeof(output)) ||
            !nexus_v1_title_menu_upload_palette((uint16_t)id, desc, 10, 1,
                title, sizeof(title), output, sizeof(output)) ||
            memcmp(output, cram, sizeof(output)) ||
            texture > sizeof(vram) || bytes > sizeof(vram) - texture) return 0;
        memcpy(texture_output, vram, sizeof(vram));
        memset(texture_output + texture, 0, bytes);
        if (nexus_v1_title_menu_upload_texture((uint16_t)id, desc, 10, 0,
                title, sizeof(title), texture_output, sizeof(texture_output)) ||
            !nexus_v1_title_menu_upload_texture((uint16_t)id, desc, 10, 1,
                title, sizeof(title), texture_output, sizeof(texture_output)) ||
            memcmp(texture_output, vram, sizeof(vram))) return 0;
        {
            uint32_t head = ((uint32_t)work[0x95248] << 24) |
                ((uint32_t)work[0x95249] << 16) |
                ((uint32_t)work[0x9524a] << 8) | work[0x9524b];
            size_t node = head - 0x25c00000U;
            unsigned blocks = ((unsigned)vram[node+4] << 8) | vram[node+5];
            unsigned request = ((unsigned)desc[8] << 8) | desc[9];
            size_t expected;
            if (blocks <= request) return 0;
            expected = (node + (blocks - request) * 32U) / 8U;
            memcpy(texture_output, vram, sizeof(vram));
            if (!nexus_v1_title_menu_allocate_sprite((uint16_t)id, colour_word,
                    texture_output, sizeof(texture_output), &head, generated, 10) ||
                head != node + 0x25c00000U ||
                (((unsigned)generated[0] << 8) | generated[1]) != expected ||
                memcmp(generated + 2, desc + 2, 8) ||
                (((unsigned)texture_output[node+4] << 8) | texture_output[node+5]) !=
                    blocks - request ||
                memcmp(texture_output, vram, node + 4U) ||
                memcmp(texture_output + node + 6U, vram + node + 6U,
                       sizeof(vram) - node - 6U)) return 0;
            if (nexus_v1_title_menu_release_sprite((uint16_t)id, generated, 10, 0,
                    texture_output, sizeof(texture_output), &head)) return 0;
            if (!nexus_v1_title_menu_release_sprite((uint16_t)id, generated, 10, 1,
                    texture_output, sizeof(texture_output), &head)) {
                fprintf(stderr, "menu sprite release rejected for %u, head %08x\n", id, head);
                return 0;
            }
            if (head != node + 0x25c00000U || memcmp(texture_output, vram, sizeof(vram))) {
                size_t k;
                for (k = 0; k < sizeof(vram) && texture_output[k] == vram[k]; ++k) {}
                fprintf(stderr, "menu pool differs for %u at %zu, head %08x\n", id, k, head);
                return 0;
            }
            if (nexus_v1_title_menu_release_sprite((uint16_t)id, generated, 10, 1,
                    texture_output, sizeof(texture_output), &head)) return 0;
        }
        {
            uint32_t head = ((uint32_t)work[0x95248] << 24) |
                ((uint32_t)work[0x95249] << 16) |
                ((uint32_t)work[0x9524a] << 8) | work[0x9524b];
            uint32_t original_head = head;
            size_t destination;
            memcpy(texture_output, vram, sizeof(vram));
            memcpy(output, cram, sizeof(cram));
            memset(output + bank, 0, 32);
            if (!nexus_v1_title_menu_build_sprite((uint16_t)id, colour_word,
                    title, sizeof(title), texture_output, sizeof(texture_output),
                    &head, output, sizeof(output), generated, sizeof(generated)) ||
                head != original_head || memcmp(generated + 2, desc + 2, 8) ||
                memcmp(output, cram, sizeof(output))) return 0;
            destination = (size_t)(((unsigned)generated[0] << 8) | generated[1]) * 8U;
            if (destination > sizeof(vram) || bytes > sizeof(vram) - destination ||
                memcmp(texture_output + destination, vram + texture, bytes)) return 0;
            title[0] ^= 1U;
            if (nexus_v1_title_menu_build_sprite((uint16_t)id, colour_word,
                    title, sizeof(title), texture_output, sizeof(texture_output),
                    &head, output, sizeof(output), generated, sizeof(generated))) return 0;
            title[0] ^= 1U;
        }
    }
    return 1;
}

static int check_assembled_menu(const uint8_t *dm, size_t dm_size)
{
    const char *work_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_WORK_RAM");
    const char *vram_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_VRAM");
    const char *cram_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_CRAM");
    const char *title_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    static uint8_t work[0x100000], captured[0x80000], vram[0x80000], saved_vram[0x80000];
    static uint8_t captured_cram[0x1000], cram[0x1000], title[112216];
    static uint8_t fbs[0x80000], display_vram[0x80000];
    const char *fbs_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_FBS");
    const char *display_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_DISPLAY_VRAM");
    static Nexus_V1_SceneVdp1WordSurface actual, reference, batched, saved_batch;
    Nexus_V1_TitleMenuLayoutSprite sprites[5];
    Nexus_V1_SceneVdp1RasterState state = {0};
    Nexus_V1_SceneVdp1RasterReceipt receipt;
    uint32_t head, initial_head;
    uint16_t colours[5];
    uint8_t descriptors[50], invalid[50];
    size_t i;
    if (!cram_path) return !fbs_path && !display_path;
    if ((fbs_path || display_path) && (!fbs_path || !display_path ||
        !read_pinned(fbs_path, fbs, sizeof(fbs),
            "36aa629d944a26934138377b92ecd33607b42e89152e81e6c57563a842f7f8b4") ||
        !read_pinned(display_path, display_vram, sizeof(display_vram),
            "ab689a754073922e123ad1ae49e128423be6cfe9d55c4278d97c07df9620c61c"))) return 0;
    if (!work_path || !vram_path || !title_path ||
        !read_pinned(work_path, work, sizeof(work),
            "ef2f5b6a35488d092ba9e2dbc5f74633ea8f60946f3f2f00628b13e6546d7a48") ||
        !read_pinned(vram_path, captured, sizeof(captured),
            "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a") ||
        !read_pinned(cram_path, captured_cram, sizeof(captured_cram),
            "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de") ||
        !read_pinned(title_path, title, sizeof(title),
            "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3") ||
        !nexus_v1_title_menu_layout(dm, dm_size, 0, 8, sprites, 5)) return 0;
    head = ((uint32_t)work[0x95248] << 24) | ((uint32_t)work[0x95249] << 16) |
        ((uint32_t)work[0x9524a] << 8) | work[0x9524b];
    memcpy(vram, captured, sizeof(vram));
    memcpy(cram, captured_cram, sizeof(cram));
    initial_head = head;
    for (i = 0; i < 5; ++i)
        colours[i] = (uint16_t)(((unsigned)captured[0x1560U + i * 32U + 6U] << 8) |
                                captured[0x1560U + i * 32U + 7U]);
    memset(descriptors, 0xa5, sizeof(descriptors));
    memcpy(invalid, descriptors, sizeof(invalid));
    colours[4] = 0;
    if (nexus_v1_title_menu_build_layout(sprites, 5, colours, title, sizeof(title),
            vram, sizeof(vram), &head, cram, sizeof(cram), descriptors, sizeof(descriptors)) ||
        head != initial_head || memcmp(vram, captured, sizeof(vram)) ||
        memcmp(cram, captured_cram, sizeof(cram)) || memcmp(descriptors, invalid, sizeof(invalid))) return 0;
    colours[4] = (uint16_t)(((unsigned)captured[0x1560U + 4U * 32U + 6U] << 8) |
                            captured[0x1560U + 4U * 32U + 7U]);
    if (!nexus_v1_title_menu_build_layout(sprites, 5, colours, title, sizeof(title),
            vram, sizeof(vram), &head, cram, sizeof(cram), descriptors, sizeof(descriptors))) return 0;
    memset(&actual, 0, sizeof(actual));
    memset(&reference, 0, sizeof(reference));
    for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
        actual.command_owner[i] = reference.command_owner[i] = UINT16_MAX;
    state.state_verified = state.single_density = 1;
    state.sys_clip_h = NEXUS_FB_W - 1;
    state.sys_clip_v = NEXUS_FB_H - 1;
    for (i = 0; i < 5; ++i) {
        const uint8_t *packet = captured + 0x1560U + i * 32U;
        uint16_t link = (uint16_t)(((unsigned)packet[2] << 8) | packet[3]);
        const uint8_t *desc = descriptors + i * 10u;
        uint8_t generated[32];
        Nexus_V1_TitleMenuSource source;
        if (!nexus_v1_title_menu_sprite_source(sprites[i].sprite_id, &source)) return 0;
        memcpy(generated, packet, sizeof(generated));
        if (!nexus_v1_title_menu_command_prefix(&sprites[i], desc, 10,
                1, link, generated, 16)) return 0;
        state.command_index = (uint16_t)i;
        if (!nexus_v1_title_vdp1_bank_words(&actual, generated, sizeof(generated),
                title, sizeof(title), source.image_offset, 1, &state, &receipt) ||
            !nexus_v1_title_vdp1_bank_words(&reference, packet, 32, title,
                sizeof(title), source.image_offset, 1, &state, &receipt) ||
            memcmp(&actual, &reference, sizeof(actual))) return 0;
    }
    {
        Nexus_V1_SceneVdp1BatchReceipt batch = {0}, unchanged;
        size_t last_palette = ((((unsigned)descriptors[46] << 8U) |
                                descriptors[47]) & 0x03f0U) * 2U;
        state.command_index = 0;
        memset(&batched, 0, sizeof(batched));
        for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
            batched.command_owner[i] = UINT16_MAX;
        if (!nexus_v1_title_menu_vdp1_draw_words(&batched, sprites, 5,
                descriptors, sizeof(descriptors), 1, title, sizeof(title),
                cram, sizeof(cram), &state, &batch) || batch.commands != 5 ||
            memcmp(&actual, &batched, sizeof(actual))) return 0;
        saved_batch = batched;
        unchanged = batch;
        cram[last_palette] ^= 1U;
        if (nexus_v1_title_menu_vdp1_draw_words(&batched, sprites, 5,
                descriptors, sizeof(descriptors), 1, title, sizeof(title),
                cram, sizeof(cram), &state, &batch) ||
            memcmp(&batched, &saved_batch, sizeof(batched)) ||
            memcmp(&batch, &unchanged, sizeof(batch))) return 0;
        memcpy(cram, captured_cram, sizeof(cram));
        descriptors[48] ^= 1U;
        if (nexus_v1_title_menu_vdp1_draw_words(&batched, sprites, 5,
                descriptors, sizeof(descriptors), 1, title, sizeof(title),
                cram, sizeof(cram), &state, &batch) ||
            memcmp(&batched, &saved_batch, sizeof(batched))) return 0;
        descriptors[48] ^= 1U;
    }
    if (memcmp(cram, captured_cram, sizeof(cram))) return 0;
    memcpy(saved_vram, vram, sizeof(vram));
    memcpy(invalid, descriptors, sizeof(invalid));
    memcpy(invalid, invalid + 10, 10);
    {
        uint32_t saved_head = head;
        if (nexus_v1_title_menu_release_layout(sprites, 5, invalid, sizeof(invalid), 1,
                vram, sizeof(vram), &head) || head != saved_head ||
            memcmp(vram, saved_vram, sizeof(vram))) return 0;
    }
    if (!nexus_v1_title_menu_release_layout(sprites, 5, descriptors, sizeof(descriptors), 1,
            vram, sizeof(vram), &head) || head != initial_head) return 0;
    {
        unsigned int row, frame;
        for (row = 0; row < 3; ++row) for (frame = 0; frame < 15; ++frame) {
            Nexus_V1_SceneVdp1BatchReceipt batch;
            if (!nexus_v1_title_menu_layout(dm, dm_size, row, frame, sprites, 5)) return 0;
            memcpy(vram, captured, sizeof(vram));
            memcpy(cram, captured_cram, sizeof(cram));
            head = initial_head;
            for (i = 0; i < 5; ++i) {
                unsigned int id = sprites[i].sprite_id;
                if (id >= 0x336U && id <= 0x344U) {
                    colours[i] = (uint16_t)(((unsigned)captured[0x1566] << 8) | captured[0x1567]);
                } else if (id >= 0x330U && id <= 0x335U) {
                    size_t off = 0x1560U + (2U + (id - 0x330U) / 2U) * 32U + 6U;
                    colours[i] = (uint16_t)(((unsigned)captured[off] << 8) | captured[off+1]);
                } else return 0;
            }
            if (fbs_path && row == 0 && frame == 5) {
                for (i = 0; i < 5; ++i) {
                    size_t packet = 0x1560U + i * 32U;
                    colours[i] = (uint16_t)(((unsigned)display_vram[packet+6] << 8) | display_vram[packet+7]);
                }
            }
            if (!nexus_v1_title_menu_build_layout(sprites, 5, colours, title, sizeof(title),
                    vram, sizeof(vram), &head, cram, sizeof(cram), descriptors,
                    sizeof(descriptors))) return 0;
            memset(&actual, 0, sizeof(actual));
            memset(&batched, 0, sizeof(batched));
            for (i = 0; i < NEXUS_FB_W * NEXUS_FB_H; ++i)
                actual.command_owner[i] = batched.command_owner[i] = UINT16_MAX;
            state.command_index = 0;
            for (i = 0; i < 5; ++i) {
                Nexus_V1_TitleMenuSource source;
                uint8_t packet[32] = {0};
                if (!nexus_v1_title_menu_sprite_source(sprites[i].sprite_id, &source) ||
                    !nexus_v1_title_menu_command_prefix(&sprites[i], descriptors + i * 10U,
                        10, 1, 0, packet, 16)) return 0;
                state.command_index = (uint16_t)i;
                if (!nexus_v1_title_vdp1_bank_words(&actual, packet, sizeof(packet), title,
                        sizeof(title), source.image_offset, 1, &state, &receipt)) return 0;
            }
            state.command_index = 0;
            if (!nexus_v1_title_menu_vdp1_draw_words(&batched, sprites, 5, descriptors,
                    sizeof(descriptors), 1, title, sizeof(title), cram, sizeof(cram),
                    &state, &batch) || batch.commands != 5 ||
                memcmp(&actual, &batched, sizeof(actual))) return 0;
            if (fbs_path && row == 0 && frame == 5) {
                size_t p, owned = 0, marker_owned = 0;
                for (i = 0; i < 5; ++i) {
                    Nexus_V1_TitleMenuSource source;
                    uint8_t prefix[16];
                    const uint8_t *packet = display_vram + 0x1560U + i * 32U;
                    size_t texture = (size_t)(((unsigned)packet[8] << 8) | packet[9]) * 8U;
                    if (!nexus_v1_title_menu_sprite_source(sprites[i].sprite_id, &source) ||
                        !nexus_v1_title_menu_command_prefix(&sprites[i], descriptors + i * 10U,
                            10, 1, 0, prefix, sizeof(prefix))) return 0;
                    if (memcmp(prefix, packet, 2) || memcmp(prefix + 4, packet + 4, 4) ||
                        memcmp(prefix + 10, packet + 10, 6) || texture > sizeof(display_vram) ||
                        (size_t)source.width * source.height / 2U > sizeof(display_vram) - texture ||
                        memcmp(display_vram + texture, title + source.image_offset,
                            (size_t)source.width * source.height / 2U)) return 0;
                }
                for (p = 0; p < NEXUS_FB_W * NEXUS_FB_H; ++p) {
                    size_t off = 0x40000U + ((p / NEXUS_FB_W) * 512U + p % NEXUS_FB_W) * 2U;
                    if (batched.command_owner[p] >= 5U) continue;
                    ++owned;
                    marker_owned += batched.command_owner[p] < 2U;
                    if (batched.words[p] != (uint16_t)(((unsigned)fbs[off] << 8) | fbs[off+1])) {
                        fprintf(stderr, "word mismatch %zu: %04x %02x%02x owner %u\n", p,
                            batched.words[p], fbs[off], fbs[off+1], batched.command_owner[p]); return 0;
                    }
                }
                if (owned != 1451U || marker_owned != 382U) return 0;
                printf("Menu VDP1 capture: %zu source-owned words match, including %zu marker words\n",
                    owned, marker_owned);
            }
            if (!nexus_v1_title_menu_release_layout(sprites, 5, descriptors, sizeof(descriptors),
                    1, vram, sizeof(vram), &head) || head != initial_head) return 0;
        }
    }
    return 1;
}

static uint32_t expected_nbg_colour(const uint8_t *word);

static int check_marker_renderer(const uint8_t *dm, size_t dm_size)
{
    const char *path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    static uint8_t source[112216];
    static uint8_t bitmap[NEXUS_V1_TITLE_NBG0_BITMAP_BYTES];
    static Nexus_TitleScreen title;
    static Nexus_Framebuffer framebuffer;
    Nexus_V1_RetailTitleMenuState state;
    char sha[65];
    FILE *f;
    unsigned frame, x, y;
    if (!path) return 1;
    f = fopen(path, "rb");
    if (!f) return 0;
    if (fread(source, 1, sizeof(source), f) != sizeof(source) || fgetc(f) != EOF) {
        fclose(f); return 0;
    }
    fclose(f);
    if (firestaff_x68k_media_receipt_sha256_hex(source, sizeof(source), sha, sizeof(sha)) ||
        strcmp(sha, "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3"))
        return 0;
    memset(&title, 0, sizeof(title));
    title.retail_menu_source_bytes = source;
    title.retail_menu_source_size = sizeof(source);
    title.retail_menu_source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    if (!nexus_v1_title_menu_layout(dm, dm_size, 0, 0, title.retail_menu_layout[0], 5))
        return 0;
    nexus_v1_retail_title_menu_init(&state);
    state.menu_active = 1;
    memset(&framebuffer, 0x5a, sizeof(framebuffer));
    if (nexus_v1_retail_title_menu_render(&title, &state, &framebuffer, 0))
        return 0;
    for (x = 0; x < sizeof(framebuffer); ++x)
        if (((const unsigned char *)&framebuffer)[x] != 0x5a) return 0;
    title.retail_menu_layout_valid = 1;
    /* A Japanese layout without its authenticated background cannot draw. */
    if (nexus_v1_retail_title_menu_render(&title, &state, &framebuffer, 0))
        return 0;
    for (x = 0; x < sizeof(framebuffer); ++x)
        if (((const unsigned char *)&framebuffer)[x] != 0x5a) return 0;
    if (!nexus_v1_title_nbg0_build_bitmap(source, sizeof(source), bitmap, sizeof(bitmap)))
        return 0;
    title.retail_menu_nbg0_bitmap = bitmap;
    {
        uint16_t flags = title.retail_menu_layout[0][0].control_flags;
        title.retail_menu_layout[0][0].control_flags = 0xffffU;
        if (nexus_v1_retail_title_menu_render(&title, &state, &framebuffer, 0))
            return 0;
        for (x = 0; x < sizeof(framebuffer); ++x)
            if (((const unsigned char *)&framebuffer)[x] != 0x5a) return 0;
        title.retail_menu_layout[0][0].control_flags = flags;
    }
    for (frame = 0; frame < 15; ++frame) {
        size_t image = 0xb76U + frame * 0x150U;
        state.marker_clock.frame = (uint16_t)frame;
        memset(&framebuffer, 0, sizeof(framebuffer));
        if (!nexus_v1_retail_title_menu_render(&title, &state, &framebuffer, 0))
            return 0;
        for (y = 0; y < 24; ++y) {
            for (x = 0; x < 24; ++x) {
                unsigned pixel = y * 24 + x;
                unsigned packed = source[image + pixel / 2];
                unsigned texel = pixel & 1 ? packed & 15U : packed >> 4;
                unsigned side;
                for (side = 0; side < 2; ++side) {
                    unsigned sx = side ? 191U + x : 104U + x;
                    unsigned sample = side ? y * 24U + 23U - x : pixel;
                    unsigned colour = side ?
                        (source[image + sample / 2U] >> ((sample & 1U) ? 0U : 4U)) & 15U : texel;
                    unsigned bg = bitmap[(144U + y) * 512U + sx];
                    uint32_t expected = colour ? expected_nbg_colour(source + image - 32U + colour * 2U) :
                        (bg ? expected_nbg_colour(source + 0x2326U + bg * 2U) : UINT32_C(0xff000000));
                    size_t dst = (144U + y) * NEXUS_FB_W + sx;
                    /* The label is submitted after the right marker and
                     * covers its first two columns. */
                    if (side && x < 2U) continue;
                    if (framebuffer.palette[framebuffer.color_buffer[dst]] != expected) return 0;
                }
            }
        }
    }
    return 1;
}

static uint32_t expected_nbg_colour(const uint8_t *word)
{
    unsigned v = ((unsigned)word[0] << 8) | word[1];
    unsigned r = (((v & 31U) << 3U) * 31U) >> 5U;
    unsigned g = ((((v >> 5U) & 31U) << 3U) * 31U) >> 5U;
    unsigned b = ((((v >> 10U) & 31U) << 3U) * 31U) >> 5U;
    return UINT32_C(0xff000000) | (r << 16U) | (g << 8U) | b;
}

/* Compare every host pixel against the independently rendered sprite mask
 * and the authenticated NBG0 bitmap and CRAM source. */
static int check_indexed_nbg0_menu(const uint8_t *dm, size_t dm_size)
{
    const char *path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    static uint8_t source[112216], bitmap[NEXUS_V1_TITLE_NBG0_BITMAP_BYTES];
    static Nexus_Framebuffer composed;
    static uint32_t expected[NEXUS_FB_W * NEXUS_FB_H];
    Nexus_TitleScreen title;
    Nexus_V1_RetailTitleMenuState state;
    unsigned row, frame, x, y;
    if (!path) return 1;
    if (!read_pinned(path, source, sizeof(source),
            "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3") ||
        !nexus_v1_title_nbg0_build_bitmap(source, sizeof(source), bitmap, sizeof(bitmap)))
        return 0;
    memset(&title, 0, sizeof(title));
    title.retail_menu_source_bytes = source;
    title.retail_menu_source_size = sizeof(source);
    title.retail_menu_source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    for (row = 0; row < 3; ++row)
        if (!nexus_v1_title_menu_layout(dm, dm_size, row, 0,
                                         title.retail_menu_layout[row], 5)) return 0;
    title.retail_menu_layout_valid = 1;
    title.retail_menu_nbg0_bitmap = bitmap;
    nexus_v1_retail_title_menu_init(&state);
    state.menu_active = 1;
    for (row = 0; row < 3; ++row) {
        state.selection = (Nexus_V1_RetailTitleMenuSelection)row;
        for (frame = 0; frame < 15; ++frame) {
            state.marker_clock.frame = (uint16_t)frame;
            memset(&composed, 0, sizeof(composed));
            if (!nexus_v1_retail_title_menu_render(&title, &state, &composed, 0))
                return 0;
            for (y = 0; y < NEXUS_FB_H; ++y) {
                for (x = 0; x < NEXUS_FB_W; ++x) {
                    size_t p = (size_t)y * NEXUS_FB_W + x;
                    uint8_t bg = bitmap[(size_t)y * 512U + x];
                    expected[p] = bg ? expected_nbg_colour(source + 0x2326U + bg * 2U) :
                                       UINT32_C(0xff000000);
                }
            }
            /* Build the reference directly from retail packed texels. This
             * also checks sprite order, transparency and the mirrored marker. */
            {
                size_t i;
                for (i = 0; i < NEXUS_V1_TITLE_MENU_SPRITE_COUNT; ++i) {
                    const Nexus_V1_TitleMenuLayoutSprite *s = &title.retail_menu_layout[row][i];
                    Nexus_V1_TitleMenuSource asset;
                    uint16_t id = s->sprite_id;
                    if (id >= 0x336U && id <= 0x344U) id = (uint16_t)(0x336U + frame);
                    if (!nexus_v1_title_menu_sprite_source(id, &asset)) return 0;
                    for (y = 0; y < s->height; ++y) for (x = 0; x < s->width; ++x) {
                        int dx = s->x + (int)x, dy = s->y + (int)y;
                        size_t sample = (size_t)y * s->width +
                            ((s->control_flags & 0x10U) ? s->width - 1U - x : x);
                        unsigned texel = (source[asset.image_offset + sample / 2U] >>
                                          ((sample & 1U) ? 0U : 4U)) & 15U;
                        if (texel && dx >= 0 && dx < NEXUS_FB_W && dy >= 0 && dy < NEXUS_FB_H)
                            expected[(size_t)dy * NEXUS_FB_W + (size_t)dx] =
                                expected_nbg_colour(source + asset.palette_offset + texel * 2U);
                    }
                }
            }
            for (x = 0; x < NEXUS_FB_W * NEXUS_FB_H; ++x)
                if (composed.palette[composed.color_buffer[x]] != expected[x]) return 0;
        }
    }
    return 1;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    static uint8_t dm[555144];
    static const int label_x[] = {129, 128, 109};
    static const int label_y[] = {153, 165, 177};
    static const int marker_x[] = {104, 104, 85};
    static const int marker_y[] = {144, 156, 168};
    static const int marker_right[] = {191, 191, 211};
    static const int label_width[] = {64, 64, 104};
    Nexus_V1_TitleMenuLayoutSprite sprites[5], saved[5];
    char sha[65];
    FILE *f;
    unsigned row, frame;
    size_t i, n;
    if (!path) return 77;
    f = fopen(path, "rb");
    if (!f) return 1;
    n = fread(dm, 1, sizeof(dm), f);
    if (n != sizeof(dm) || fgetc(f) != EOF) { fclose(f); return 1; }
    fclose(f);
    if (firestaff_x68k_media_receipt_sha256_hex(dm, sizeof(dm), sha, sizeof(sha)) ||
        strcmp(sha, "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"))
        return 1;
    {
        Nexus_V1_RetailTitleMenuState state;
        for (row = 0; row < 3; ++row) {
            unsigned target;
            int marker_tested = 0;
            if (!nexus_v1_title_menu_layout(dm, sizeof(dm), row, 0, sprites, 5))
                return 1;
            for (target = 0; target < 3; ++target) {
                Nexus_V1_RetailTitleMenuResult result;
                nexus_v1_retail_title_menu_init(&state);
                state.menu_active = 1;
                state.selection = (Nexus_V1_RetailTitleMenuSelection)row;
                result = nexus_v1_retail_title_menu_select_layout_pointer(
                    &state, sprites, 5, label_x[target] + label_width[target] - 1,
                    label_y[target] + 7);
                if (state.selection != (Nexus_V1_RetailTitleMenuSelection)target ||
                    result != (row == target ? NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED :
                        NEXUS_V1_RETAIL_TITLE_MENU_RESULT_SELECTION_CHANGED)) return 1;
                state.selection = (Nexus_V1_RetailTitleMenuSelection)row;
                if (nexus_v1_retail_title_menu_select_layout_pointer(
                        &state, sprites, 5, label_x[target], label_y[target] + 8) !=
                    NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT ||
                    state.selection != (Nexus_V1_RetailTitleMenuSelection)row) return 1;
            }
            /* Corrupt one label into another label's bounds. */
            for (i = 0; i < 5; ++i) if (sprites[i].sprite_id == 0x332U + (row == 1)) {
                sprites[i].x = (int16_t)label_x[0];
                sprites[i].y = (int16_t)label_y[0];
            }
            state.selection = (Nexus_V1_RetailTitleMenuSelection)row;
            if (nexus_v1_retail_title_menu_select_layout_pointer(
                    &state, sprites, 5, label_x[0], label_y[0]) !=
                NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT ||
                state.selection != (Nexus_V1_RetailTitleMenuSelection)row) return 1;
            if (!nexus_v1_title_menu_layout(dm, sizeof(dm), row, 0, sprites, 5))
                return 1;
            for (i = 0; i < 5; ++i) {
                if (sprites[i].sprite_id >= 0x336U && sprites[i].sprite_id <= 0x344U &&
                    sprites[i].control_flags == 0x10U) {
                    Nexus_V1_TitleMenuLayoutSprite saved = sprites[i];
                    sprites[i].control_flags = 0;
                    if (nexus_v1_retail_title_menu_select_layout_pointer(
                            &state, sprites, 5, label_x[0], label_y[0]) !=
                        NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT ||
                        state.selection != (Nexus_V1_RetailTitleMenuSelection)row) return 1;
                    sprites[i] = saved;
                    sprites[i].sprite_id = saved.sprite_id == 0x344U ? 0x343U : saved.sprite_id + 1U;
                    if (nexus_v1_retail_title_menu_select_layout_pointer(
                            &state, sprites, 5, label_x[0], label_y[0]) !=
                        NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT) return 1;
                    sprites[i] = saved;
                    sprites[i].width = 23;
                    if (nexus_v1_retail_title_menu_select_layout_pointer(
                            &state, sprites, 5, label_x[0], label_y[0]) !=
                        NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT) return 1;
                    marker_tested = 1;
                }
            }
            if (!marker_tested) return 1;
        }
        for (frame = 0; frame < NEXUS_V1_TITLE_MENU_MARKER_FRAMES; ++frame) {
            for (row = 0; row < 3; ++row) {
                nexus_v1_retail_title_menu_init(&state);
                state.menu_active = 1;
                state.selection = (Nexus_V1_RetailTitleMenuSelection)row;
                if (!nexus_v1_title_menu_layout(dm, sizeof(dm), row, frame, sprites, 5) ||
                    nexus_v1_retail_title_menu_select_layout_pointer(
                        &state, sprites, 5, label_x[row], label_y[row]) !=
                        NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNCHANGED ||
                    state.selection != (Nexus_V1_RetailTitleMenuSelection)row) return 1;
                for (i = 0; i < 5; ++i) {
                    Nexus_V1_TitleMenuLayoutSprite saved = sprites[i];
                    if (saved.sprite_id < 0x330U || saved.sprite_id > 0x335U) continue;
                    ++sprites[i].width;
                    if (nexus_v1_retail_title_menu_select_layout_pointer(
                            &state, sprites, 5, label_x[row], label_y[row]) !=
                        NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT) return 1;
                    sprites[i] = saved;
                    --sprites[i].height;
                    if (nexus_v1_retail_title_menu_select_layout_pointer(
                            &state, sprites, 5, label_x[row], label_y[row]) !=
                        NEXUS_V1_RETAIL_TITLE_MENU_RESULT_UNVERIFIED_INPUT ||
                        state.selection != (Nexus_V1_RetailTitleMenuSelection)row) return 1;
                    sprites[i] = saved;
                }
            }
        }
    }
    {
        /* Frame boundaries observed in the continuous Ymir command trace. */
        static const int starts[] = {
            7980,7982,7985,7987,7990,7992,7995,7997,
            8000,8002,8005,8007,8010,8012,8015,8017
        };
        Nexus_V1_TitleMenuMarkerClock clock = {1, 4};
        int frame;
        size_t step = 0, image, palette;
        for (frame = 7980; frame < 8020; ++frame) {
            if (step + 1 < sizeof(starts)/sizeof(starts[0]) &&
                frame == starts[step + 1]) ++step;
            if (clock.frame != (1U + step) % 15U ||
                !nexus_v1_title_menu_marker_span(clock.frame, &image, &palette) ||
                image != 0xb76U + clock.frame * 0x150U || palette + 32U != image ||
                !nexus_v1_title_menu_marker_advance(&clock, 2)) return 1;
        }
        clock.frame = 14; clock.timer = 1;
        if (!nexus_v1_title_menu_marker_advance(&clock, 2) ||
            clock.frame != 0 || clock.timer != 4 ||
            nexus_v1_title_menu_marker_advance(&clock, 6) ||
            clock.frame != 0 || clock.timer != 4 ||
            nexus_v1_title_menu_marker_span(15, &image, &palette)) return 1;
    }
    if (!check_marker_renderer(dm, sizeof(dm)) ||
        !check_command_prefixes(dm, sizeof(dm)) || !check_palette_uploads() ||
        !check_assembled_menu(dm, sizeof(dm)) ||
        !check_indexed_nbg0_menu(dm, sizeof(dm))) return 1;
    for (row = 0; row < 3; ++row) {
        for (frame = 0; frame < NEXUS_V1_TITLE_MENU_MARKER_FRAMES; ++frame) {
            if (!nexus_v1_title_menu_layout(dm, sizeof(dm), row, frame, sprites, 5))
                return 1;
            n = 0;
            for (i = 0; i < 3; ++i) {
                if (i == row) {
                    const Nexus_V1_TitleMenuLayoutSprite *a = &sprites[n++];
                    const Nexus_V1_TitleMenuLayoutSprite *b = &sprites[n++];
                    if (a->sprite_id != 0x336 + frame || b->sprite_id != a->sprite_id ||
                        a->x != marker_x[i] || b->x != marker_right[i] ||
                        a->y != marker_y[i] || b->y != marker_y[i] ||
                        a->width != 24 || a->height != 24 ||
                        a->control_flags != 0 || b->control_flags != 0x10)
                        return 1;
                }
                if (sprites[n].sprite_id != 0x330 + 2*i + (i == row ? 1U : 0U) ||
                    sprites[n].x != label_x[i] || sprites[n].y != label_y[i] ||
                    sprites[n].width != label_width[i] || sprites[n].height != 8 ||
                    sprites[n].control_flags != 0) return 1;
                ++n;
            }
            if (n != 5) return 1;
        }
    }
    memcpy(saved, sprites, sizeof(saved));
    {
        static const size_t offsets[] = {0x316,0x446,0x576,0x6a6,0x7d6,0x9a6};
        Nexus_V1_TitleMenuSource asset, before;
        for (i = 0; i < 6; ++i) {
            if (!nexus_v1_title_menu_sprite_source((uint16_t)(0x330U + i), &asset) ||
                asset.image_offset != offsets[i] || asset.palette_offset != 0x2f6U ||
                asset.width != (i < 4 ? 64U : 104U) || asset.height != 8U)
                return 1;
        }
        for (i = 0; i < 15; ++i) {
            if (!nexus_v1_title_menu_sprite_source((uint16_t)(0x336U + i), &asset) ||
                asset.image_offset != 0xb76U + i * 0x150U ||
                asset.palette_offset + 32U != asset.image_offset ||
                asset.width != 24U || asset.height != 24U) return 1;
        }
        before = asset;
        if (nexus_v1_title_menu_sprite_source(0x345U, &asset) ||
            memcmp(&before, &asset, sizeof(asset))) return 1;
    }
    if (nexus_v1_title_menu_layout(dm, sizeof(dm), 3, 0, sprites, 5) ||
        nexus_v1_title_menu_layout(dm, sizeof(dm), 0, 15, sprites, 5) ||
        nexus_v1_title_menu_layout(dm, sizeof(dm), 0, 0, sprites, 4) ||
        memcmp(saved, sprites, sizeof(saved))) return 1;
    dm[0] ^= 1;
    if (nexus_v1_title_menu_layout(dm, sizeof(dm), 0, 0, sprites, 5) ||
        memcmp(saved, sprites, sizeof(saved))) return 1;
    puts("PASS: Japanese DM.BIN menu layout, three selections and 15 marker frames");
    return 0;
}
