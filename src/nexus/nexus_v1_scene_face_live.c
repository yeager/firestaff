#include "nexus_v1_scene_face_live.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_scene_texture_context.h"

#include <limits.h>
#include <string.h>

static uint16_t live_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t live_long(const uint8_t *p)
{
    return ((uint32_t)live_word(p) << 16) | live_word(p + 2);
}

static int32_t live_signed(uint32_t v)
{
    return v <= INT32_MAX ? (int32_t)v : -1 - (int32_t)(UINT32_MAX - v);
}

static void live_reject(uint8_t *p)
{
    p[0] = p[1] = p[2] = p[3] = 0xffu;
}

static void live_store_long(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

static void live_store_word(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v;
}

static int live_overlap(size_t a, size_t an, size_t b, size_t bn)
{
    return a < b + bn && b < a + an;
}

static int live_coordinate(uint16_t v)
{
    return v < 0x8000u ? (int)v : (int)v - 65536;
}

static int live_span(uint32_t address, uint64_t offset, size_t length,
    unsigned alignment, size_t *result)
{
    const uint32_t base = UINT32_C(0x06000000);
    uint64_t start;
    if (address < base || address % alignment || length > 0x100000u ||
        offset > 0x100000u) return 0;
    start = (uint64_t)(address - base) + offset;
    if (start > 0x100000u - length || start % alignment) return 0;
    *result = (size_t)start;
    return 1;
}

int nexus_v1_scene_face_prepare_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count,
    Nexus_V1_LiveFace *output)
{
    Nexus_V1_LiveFace result = {0};
    size_t node, face, visibility, screen[4], camera[4];
    uint32_t face_base, visibility_base, screen_base, camera_base, mode;
    int32_t bounds[4], maximum;
    int outside[4] = {1,1,1,1};
    if (!verified || !ram || size != 0x100000u || !output || !vertex_count ||
        !live_span(node_address, 0, 48, 4, &node) ||
        face_index >= live_long(ram + node) || face_index > 0x100000u / 12u)
        return 0;
    face_base = live_long(ram + node + 4);
    visibility_base = live_long(ram + node + 8);
    if (!live_span(face_base, (uint64_t)face_index * 12u, 12, 2, &face) ||
        !live_span(visibility_base, (uint64_t)face_index * 4u, 4, 4, &visibility)) return 0;
    result.face_address = UINT32_C(0x06000000) + (uint32_t)face;
    result.visibility = live_long(ram + visibility);
    mode = live_long(ram + 0x96880 + 48);
    if ((result.visibility & UINT32_C(0x80000000)) && !(mode & 0x1000u)) {
        result.stage = NEXUS_V1_LIVE_FACE_VISIBILITY;
        *output = result;
        return 1;
    }
    camera_base = live_long(ram + 0x96880 + 40);
    screen_base = live_long(ram + 0x96880 + 44);
    for (unsigned i = 0; i < 4; ++i) {
        uint16_t index = live_word(ram + face + i * 2u);
        if (index >= vertex_count ||
            !live_span(screen_base, (uint64_t)index * 4u, 4, 4, &screen[i]) ||
            !live_span(camera_base, (uint64_t)index * 12u, 12, 4, &camera[i])) return 0;
        result.corners[i] = live_long(ram + screen[i]);
    }
    for (unsigned i = 0; i < 4; ++i)
        bounds[i] = live_signed(live_long(ram + 0x97450 + i * 4u));
    for (unsigned i = 0; i < 4; ++i) {
        int x = live_coordinate((uint16_t)(result.corners[i] >> 16));
        int y = live_coordinate((uint16_t)result.corners[i]);
        if (x >= bounds[0]) outside[0] = 0;
        if (x <= bounds[1]) outside[1] = 0;
        if (y >= bounds[2]) outside[2] = 0;
        if (y <= bounds[3]) outside[3] = 0;
    }
    if (outside[0] || outside[1] || outside[2] || outside[3]) {
        result.stage = NEXUS_V1_LIVE_FACE_SCREEN;
        live_reject(ram + visibility);
        *output = result;
        return 1;
    }
    maximum = INT32_MIN;
    for (unsigned i = 0; i < 4; ++i) {
        result.depths[i] = live_signed(live_long(ram + camera[i] + 8));
        if (result.depths[i] > maximum) maximum = result.depths[i];
    }
    if (maximum >= 0) {
        result.stage = NEXUS_V1_LIVE_FACE_DEPTH;
        live_reject(ram + visibility);
        *output = result;
        return 1;
    }
    if (!nexus_v1_scene_face_material_apply(ram, size, 1, node_address,
            result.face_address, &result.material)) return 0;
    if (!result.material.continue_candidate) live_reject(ram + visibility);
    result.stage = NEXUS_V1_LIVE_FACE_MATERIAL;
    *output = result;
    return 1;
}

int nexus_v1_scene_face_bucket_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count,
    Nexus_V1_LiveFaceBucket *output)
{
    Nexus_V1_LiveFaceBucket result = {0};
    uint32_t count, mode;
    int32_t near_depth, shift;
    size_t node, face;
    uint16_t flags;
    if (!verified || !ram || size != 0x100000u || !output ||
        !live_span(node_address, 0, 48, 4, &node)) return 0;
    count = live_long(ram + 0x96888);
    if (!count || count > 32768u) return 0;
    mode = live_long(ram + node + 40);
    near_depth = live_signed(live_long(ram + 0x96880));
    shift = live_signed(live_long(ram + 0x96884));
    if (!nexus_v1_scene_face_prepare_live(ram, size, verified, node_address,
            face_index, vertex_count, &result.face)) return 0;
    if (result.face.stage == NEXUS_V1_LIVE_FACE_MATERIAL &&
        result.face.material.continue_candidate) {
        int32_t selected;
        face = result.face.face_address - UINT32_C(0x06000000);
        flags = live_word(ram + face + 8);
        /* 0608F2F4..0608F302 retains the selected depth extrema on the node. */
        if (!nexus_v1_scene_depth_select(result.face.depths, flags, mode, &selected)) return 0;
        if (selected < live_signed(live_long(ram + node + 12)))
            live_store_long(ram + node + 12, (uint32_t)selected);
        if (selected > live_signed(live_long(ram + node + 16)))
            live_store_long(ram + node + 16, (uint32_t)selected);
        /* The visibility gate has already accepted the face. */
        result.has_bucket = nexus_v1_scene_depth_bucket(result.face.depths,
            result.face.visibility, 1, flags, mode, near_depth, shift, count,
            &result.bucket);
    }
    *output = result;
    return 1;
}

int nexus_v1_scene_face_texture_live(const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_LiveFaceBucket *bucket, Nexus_V1_LiveFaceTexture *output)
{
    Nexus_V1_LiveFaceTexture result = {0};
    Nexus_V1_SceneTextureCommandFields fields;
    Nexus_V1_SceneClipBounds bounds;
    int32_t edges[4];
    uint32_t control, table_address;
    size_t table;
    if (!verified || !ram || size != 0x100000u || !bucket || !output) return 0;
    /* Renderer modes zero, 0x100 and 0x200 each have a textured path. */
    uint32_t mode = live_long(ram + 0x96880 + 48) & 0x300u;
    if (!bucket->has_bucket || bucket->face.stage != NEXUS_V1_LIVE_FACE_MATERIAL ||
        bucket->face.material.projection_mode != 1 ||
        (mode != 0 && mode != 0x100u && mode != 0x200u)) {
        *output = result;
        return 1;
    }
    for (unsigned i = 0; i < 4; ++i) {
        edges[i] = live_signed(live_long(ram + 0x97450 + i * 4u));
        if (edges[i] < INT16_MIN || edges[i] > INT16_MAX) return 0;
    }
    bounds.left = (int16_t)edges[0]; bounds.right = (int16_t)edges[1];
    bounds.top = (int16_t)edges[2]; bounds.bottom = (int16_t)edges[3];
    if (!nexus_v1_scene_clip_face(bucket->face.corners, bounds,
            result.command.corners, &control)) return 0;
    if (bucket->face.material.projection_mode == 1)
        control ^= bucket->face.material.material_control;
    else control = bucket->face.material.material_control;
    table_address = live_long(ram + 0x96880 + 32);
    if (!live_span(table_address, 0, 8, 2, &table) ||
        !nexus_v1_scene_texture_context(ram + 0x96880, size - 0x96880,
            ram + table, size - table, table_address, control,
            bucket->face.material.state_pmod, bucket->face.material.palette_mode, &fields) ||
        !nexus_v1_scene_texture_command(&fields, &result.command.words)) return 0;
    /* The unlit 0608F83C path does not force the PMOD bit at 0608F550. */
    if (!mode) result.command.words.pmod = (uint16_t)((fields.state_pmod & ~UINT32_C(0x38)) |
        fields.descriptor[2] | fields.context_pmod);
    result.command.descriptor_index = (uint16_t)(control & 0x7ffu);
    result.textured = 1;
    *output = result;
    return 1;
}

int nexus_v1_scene_face_palette_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t shade_index, Nexus_V1_LiveFacePalette *output)
{
    Nexus_V1_LiveFacePalette result = {0};
    size_t node, pointer, destination, entry;
    uint32_t workspace, target, table, count;
    uint16_t color;
    if (!verified || !ram || size != 0x100000u || !output ||
        !live_span(node_address, 0, 40, 4, &node)) return 0;
    workspace = live_long(ram + 0x96880 + 52);
    if (!workspace) {
        result.gouraud = (uint16_t)(shade_index + live_long(ram + 0x96880 + 56));
        *output = result;
        return 1;
    }
    if (!live_span(workspace, 0, 4, 4, &pointer)) return 0;
    table = live_long(ram + pointer);
    target = live_long(ram + node + 32);
    count = live_long(ram + node + 36);
    if (!live_span(target, 0, 8, 2, &destination) ||
        !live_span(table, (uint64_t)shade_index * 2u, 2, 2, &entry) ||
        (destination < node + 40 && node + 32 < destination + 8) ||
        (entry < node + 40 && node + 32 < entry + 2)) return 0;
    color = live_word(ram + entry);
    live_store_long(ram + node + 36, count + 1u);
    live_store_long(ram + node + 32, target + 8u);
    for (unsigned i = 0; i < 4; ++i) {
        ram[destination + 2u*i] = (uint8_t)(color >> 8);
        ram[destination + 2u*i + 1] = (uint8_t)color;
    }
    result.gouraud = (uint16_t)count;
    result.palette_written = 1;
    *output = result;
    return 1;
}

int nexus_v1_scene_face_packet_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, const Nexus_V1_LiveFaceBucket *bucket,
    uint32_t shade_index, const Nexus_V1_SceneVdp1PacketState *state,
    Nexus_V1_LiveFacePacket *output)
{
    Nexus_V1_LiveFacePacket result = {0};
    Nexus_V1_LiveFaceTexture texture;
    Nexus_V1_LiveFacePalette palette;
    Nexus_V1_SceneVdp1PacketState packet_state;
    uint8_t node_before[8], destination_before[8] = {0};
    size_t node, destination = 0;
    int workspace, lighting;
    if (!verified || !ram || size != 0x100000u || !bucket || !state || !output ||
        !live_span(node_address, 0, 40, 4, &node)) return 0;
    uint32_t mode = live_long(ram + 0x96880 + 48) & 0x300u;
    if (!bucket->has_bucket || bucket->face.stage != NEXUS_V1_LIVE_FACE_MATERIAL ||
        bucket->face.material.projection_mode != 1 ||
        (mode != 0 && mode != 0x100u && mode != 0x200u)) {
        *output = result;
        return 1;
    }
    lighting = mode != 0;
    workspace = mode == 0x200u || (lighting && live_long(ram + 0x96880 + 52) != 0);
    memcpy(node_before, ram + node + 32, sizeof(node_before));
    if (workspace) {
        if (!live_span(live_long(ram + node + 32), 0, 8, 2, &destination)) return 0;
        memcpy(destination_before, ram + destination, sizeof(destination_before));
    }
    if (mode == 0x200u) {
        if (!nexus_v1_scene_face_gouraud_live(ram, size, 1, node_address,
                bucket->face.face_address, bucket->face.visibility, &palette.gouraud)) return 0;
    } else if (lighting) {
        if (!nexus_v1_scene_face_palette_live(ram, size, 1, node_address, shade_index, &palette)) return 0;
    } else palette.gouraud = 0;
    packet_state = *state;
    packet_state.gouraud = palette.gouraud;
    if (!nexus_v1_scene_face_texture_live(ram, size, 1, bucket, &texture) ||
        !texture.textured || !nexus_v1_scene_vdp1_packet(&texture.command, &packet_state,
            result.bytes, sizeof(result.bytes))) {
        if (workspace) {
            memcpy(ram + node + 32, node_before, sizeof(node_before));
            memcpy(ram + destination, destination_before, sizeof(destination_before));
        }
        return 0;
    }
    result.textured = 1;
    *output = result;
    return 1;
}

int nexus_v1_scene_face_flat_fields(const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneFaceMaterial *material, uint32_t shade_index,
    Nexus_V1_LiveFlatFields *output)
{
    Nexus_V1_LiveFlatFields result = {0};
    uint32_t colour, context_mode;
    if (!verified || !ram || size != 0x100000u || !material || !output ||
        material->projection_mode == 1) return 0;
    context_mode = live_long(ram + 0x96880 + 48);
    if ((context_mode & 0x300u) == 0) {
        colour = material->material_control;
        if (material->palette_mode == 8u)
            colour = (colour << 2) + live_long(ram + 0x96880 + 60);
        result.control = (context_mode & 0xc000u) ? 0x1005u : 0x1004u;
        result.pmod = (uint16_t)(material->state_pmod | live_long(ram + 0x96880 + 16));
        result.colour = (uint16_t)colour;
        *output = result;
        return 1;
    }
    if ((context_mode & 0x300u) == 0x200u) {
        colour = material->material_control;
        if (material->palette_mode == 8u)
            colour = (colour << 2) + live_long(ram + 0x96880 + 60);
        result.control = (context_mode & 0xc000u) ? 0x1005u : 0x1004u;
        result.pmod = (uint16_t)(material->state_pmod | live_long(ram + 0x96880 + 16) | 4u);
        result.colour = (uint16_t)colour;
        *output = result;
        return 1;
    }
    if ((context_mode & 0x300u) != 0x100u) return 0;
    if (material->projection_mode == 2) {
        size_t pointer, entry;
        uint32_t table = live_long(ram + 0x96880 + 52), colours;
        if (!live_span(table, (uint64_t)material->material_control * 4u, 4, 4, &pointer)) return 0;
        colours = live_long(ram + pointer);
        if (!live_span(colours, (uint64_t)shade_index * 2u, 2, 2, &entry)) return 0;
        colour = live_word(ram + entry);
    } else {
        uint32_t rgb = material->material_control;
        uint32_t red = ((rgb & 31u) * shade_index) >> 5;
        uint32_t green = (((rgb & 0x3e0u) >> 5) * shade_index) & 0x3e0u;
        uint32_t blue = (((rgb & 0x7c00u) >> 10) * shade_index) & 0x3e0u;
        colour = 0x8000u + red + green + (blue << 5);
    }
    if (material->palette_mode == 8u)
        colour = (colour << 2) + live_long(ram + 0x96880 + 60);
    result.control = (context_mode & 0xc000u) ? 0x1005u : 0x1004u;
    result.pmod = (uint16_t)(material->state_pmod | live_long(ram + 0x96880 + 16));
    result.colour = (uint16_t)colour;
    *output = result;
    return 1;
}

int nexus_v1_scene_face_gouraud_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t face_address, uint32_t visibility,
    uint16_t *gouraud)
{
    size_t node, face, destination, lighting, table, pointer = 0;
    uint32_t target, count, workspace, colours, values;
    uint16_t words[4];
    if (!verified || !ram || size != 0x100000u || !gouraud ||
        (live_long(ram + 0x96880 + 48) & 0x300u) != 0x200u ||
        !live_span(node_address, 0, 40, 4, &node) ||
        !live_span(face_address, 0, 8, 2, &face)) return 0;
    target = live_long(ram + node + 32);
    count = live_long(ram + node + 36);
    workspace = live_long(ram + 0x96880 + 52);
    values = live_long(ram + 0x96880 + 36);
    colours = UINT32_C(0x0608f8fc);
    if (workspace) {
        if (!live_span(workspace, 0, 4, 4, &pointer)) return 0;
        colours = live_long(ram + pointer);
        if (live_overlap(pointer, 4, node + 32, 8)) return 0;
    }
    if (!live_span(target, 0, 8, 2, &destination) ||
        live_overlap(destination, 8, node + 32, 8) ||
        live_overlap(face, 8, node + 32, 8) || live_overlap(face, 8, destination, 8) ||
        live_overlap(0x96880 + 36, 20, node + 32, 8) ||
        live_overlap(0x96880 + 36, 20, destination, 8) ||
        (workspace && live_overlap(pointer, 4, destination, 8))) return 0;
    for (unsigned i = 0; i < 4; ++i) {
        uint32_t index = live_word(ram + face + i*2u), level;
        if (!live_span(values, (uint64_t)index * 4u, 4, 4, &lighting) ||
            live_overlap(lighting, 4, node + 32, 8) || live_overlap(lighting, 4, destination, 8)) return 0;
        level = live_long(ram + lighting);
        if (visibility & UINT32_C(0x80000000)) level = 31u - level;
        if (!live_span(colours, (uint32_t)(level << 1), 2, 2, &table) ||
            live_overlap(table, 2, node + 32, 8) || live_overlap(table, 2, destination, 8)) return 0;
        words[i] = live_word(ram + table);
    }
    live_store_long(ram + node + 36, count + 1u);
    live_store_long(ram + node + 32, target + 8u);
    for (unsigned i = 0; i < 4; ++i) {
        ram[destination + 2u*i] = (uint8_t)(words[i] >> 8);
        ram[destination + 2u*i + 1] = (uint8_t)words[i];
    }
    *gouraud = (uint16_t)count;
    return 1;
}

int nexus_v1_scene_face_flat_packet_live(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, const Nexus_V1_LiveFaceBucket *bucket, uint32_t shade_index,
    const uint8_t *command_template, size_t template_size, Nexus_V1_LiveFlatPacket *output)
{
    Nexus_V1_LiveFlatPacket result = {0};
    Nexus_V1_LiveFlatFields fields;
    Nexus_V1_SceneClipBounds bounds;
    int32_t edges[4];
    uint32_t corners[4], control, mode;
    uint8_t node_before[8], destination_before[8];
    size_t node = 0, destination = 0;
    uint16_t gouraud = 0;
    if (!verified || !ram || size != 0x100000u || !bucket || !command_template ||
        template_size < NEXUS_V1_VDP1_PACKET_BYTES || !output) return 0;
    mode = live_long(ram + 0x96880 + 48) & 0x300u;
    if (!bucket->has_bucket || bucket->face.stage != NEXUS_V1_LIVE_FACE_MATERIAL ||
        bucket->face.material.projection_mode == 1 || mode == 0x300u) {
        *output = result;
        return 1;
    }
    for (unsigned i = 0; i < 4; ++i) {
        edges[i] = live_signed(live_long(ram + 0x97450 + i*4u));
        if (edges[i] < INT16_MIN || edges[i] > INT16_MAX) return 0;
    }
    bounds.left = (int16_t)edges[0]; bounds.right = (int16_t)edges[1];
    bounds.top = (int16_t)edges[2]; bounds.bottom = (int16_t)edges[3];
    if (!nexus_v1_scene_clip_face(bucket->face.corners, bounds, corners, &control)) return 0;
    if (mode == 0x200u) {
        if (!live_span(node_address, 0, 40, 4, &node) ||
            !live_span(live_long(ram + node + 32), 0, 8, 2, &destination)) return 0;
        memcpy(node_before, ram + node + 32, 8);
        memcpy(destination_before, ram + destination, 8);
        if (!nexus_v1_scene_face_gouraud_live(ram, size, 1, node_address,
                bucket->face.face_address, bucket->face.visibility, &gouraud)) return 0;
    }
    if (!nexus_v1_scene_face_flat_fields(ram, size, 1, &bucket->face.material,
            shade_index, &fields)) {
        if (mode == 0x200u) {
            memcpy(ram + node + 32, node_before, 8);
            memcpy(ram + destination, destination_before, 8);
        }
        return 0;
    }
    memcpy(result.bytes, command_template, sizeof(result.bytes));
    live_store_word(result.bytes, fields.control);
    live_store_word(result.bytes + 4, fields.pmod);
    live_store_word(result.bytes + 6, fields.colour);
    for (unsigned i = 0; i < 4; ++i) live_store_long(result.bytes + 12 + i*4u, corners[i]);
    live_store_word(result.bytes + 28, gouraud);
    result.flat = 1;
    *output = result;
    return 1;
}

int nexus_v1_scene_face_command_allocate(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, const Nexus_V1_LiveFaceBucket *bucket, uint32_t *command_address)
{
    size_t node, record, slot, previous = 0;
    uint32_t table, commands, count, bucket_count;
    uint16_t head, tail;
    if (!verified || !ram || size != 0x100000u || !bucket || !bucket->has_bucket ||
        !command_address || !live_span(node_address, 0, 32, 4, &node)) return 0;
    bucket_count = live_long(ram + 0x96888);
    if (!bucket_count || bucket_count > 32768u || bucket->bucket >= bucket_count) return 0;
    table = live_long(ram + node + 20);
    commands = live_long(ram + node + 24);
    count = live_long(ram + node + 28);
    if (count > INT16_MAX || !live_span(table, (uint64_t)bucket->bucket * 4u, 4, 2, &record) ||
        !live_span(commands, (uint64_t)count * 32u, 32, 4, &slot) ||
        live_overlap(node + 28, 4, record, 4) || live_overlap(node + 28, 4, slot, 32) ||
        live_overlap(record, 4, slot, 32)) return 0;
    head = live_word(ram + record);
    if (head != 0xffffu) {
        tail = live_word(ram + record + 2);
        if (head >= count || tail >= count ||
            !live_span(commands, (uint64_t)tail * 32u, 32, 4, &previous) ||
            live_overlap(previous + 2, 2, node + 28, 4) ||
            live_overlap(previous + 2, 2, record, 4)) return 0;
    }
    live_store_long(ram + node + 28, count + 1u);
    if (head == 0xffffu) live_store_word(ram + record, (uint16_t)count);
    else live_store_word(ram + previous + 2, (uint16_t)count);
    live_store_word(ram + record + 2, (uint16_t)count);
    *command_address = UINT32_C(0x06000000) + (uint32_t)slot;
    return 1;
}

int nexus_v1_scene_face_submit_staged(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t face_index, size_t vertex_count,
    Nexus_V1_LiveFaceSubmission *output)
{
    Nexus_V1_LiveFaceSubmission result = {0};
    Nexus_V1_LiveFaceBucket bucket;
    Nexus_V1_LiveFacePacket texture;
    Nexus_V1_LiveFlatPacket flat;
    Nexus_V1_SceneVdp1PacketState state;
    uint8_t command_template[NEXUS_V1_VDP1_PACKET_BYTES];
    uint32_t mode, shade, address;
    size_t node, slot, palette;
    if (!verified || !ram || size != 0x100000u || !output ||
        !live_span(node_address, 0, 48, 4, &node)) return 0;
    mode = live_long(ram + 0x96880 + 48) & 0x300u;
    if (mode == 0x300u) return 0;
    if (!nexus_v1_scene_face_bucket_live(ram, size, 1, node_address, face_index,
            vertex_count, &bucket)) return 0;
    if (!bucket.has_bucket) {
        *output = result;
        return 1;
    }
    /* 0608F2D8 loads the lighting bias from the retail literal at 0608F450. */
    if (!nexus_v1_scene_shade_index(bucket.face.visibility, bucket.face.depths,
            live_signed(live_long(ram + 0x8f450)), &shade) ||
        !nexus_v1_scene_face_command_allocate(ram, size, 1, node_address, &bucket, &address) ||
        !live_span(address, 0, NEXUS_V1_VDP1_PACKET_BYTES, 4, &slot)) return 0;
    if (live_overlap(slot, 32, node, 48) ||
        live_overlap(slot, 32, bucket.face.face_address - UINT32_C(0x06000000), 12) ||
        live_overlap(slot, 32, 0x96880, 64)) return 0;
    if (mode == 0x200u || (mode == 0x100u && live_long(ram + 0x96880 + 52))) {
        if (!live_span(live_long(ram + node + 32), 0, 8, 2, &palette) ||
            live_overlap(slot, 32, palette, 8)) return 0;
    }
    if (bucket.face.material.projection_mode == 1) {
        state.link = live_word(ram + slot + 2);
        state.gouraud = live_word(ram + slot + 28);
        state.reserved = live_word(ram + slot + 30);
        if (!nexus_v1_scene_face_packet_live(ram, size, 1, node_address, &bucket,
                shade, &state, &texture) || !texture.textured) return 0;
        memcpy(ram + slot, texture.bytes, sizeof(texture.bytes));
    } else {
        memcpy(command_template, ram + slot, sizeof(command_template));
        if (!nexus_v1_scene_face_flat_packet_live(ram, size, 1, node_address, &bucket,
                shade, command_template, sizeof(command_template), &flat) || !flat.flat) return 0;
        memcpy(ram + slot, flat.bytes, sizeof(flat.bytes));
    }
    result.submitted = 1;
    result.command_address = address;
    result.bucket = bucket.bucket;
    *output = result;
    return 1;
}

int nexus_v1_scene_node_submit_staged(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, size_t vertex_count,
    Nexus_V1_LiveNodeSubmission *output)
{
    Nexus_V1_LiveNodeSubmission result = {0};
    size_t node, faces, visibility;
    uint32_t count;
    if (!verified || !ram || size != 0x100000u || !output ||
        !live_span(node_address, 0, 48, 4, &node)) return 0;
    count = live_long(ram + node);
    if (!count) { *output = result; return 1; }
    if (!vertex_count || count > 0x100000u / 12u ||
        !live_span(live_long(ram + node + 4), 0, (size_t)count * 12u, 2, &faces) ||
        !live_span(live_long(ram + node + 8), 0, (size_t)count * 4u, 4, &visibility) ||
        live_overlap(faces, (size_t)count * 12u, visibility, (size_t)count * 4u) ||
        live_overlap(faces, (size_t)count * 12u, node, 48) ||
        live_overlap(visibility, (size_t)count * 4u, node, 48)) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        Nexus_V1_LiveFaceSubmission face;
        if (!nexus_v1_scene_face_submit_staged(ram, size, 1, node_address, i,
                vertex_count, &face)) return 0;
        result.submitted += (uint32_t)face.submitted;
    }
    result.processed = count;
    *output = result;
    return 1;
}
