#include "nexus_v1_scene_depth_bucket.h"
/* SH-2 SHAR, including the shift helper's negative and >=32 cases. */
static uint32_t shar(uint32_t value, int32_t count)
{
    if (count < 0 || !count) return value;
    if (count >= 32) return (value & UINT32_C(0x80000000)) ? UINT32_MAX : 0;
    return (value >> count) |
        ((value & UINT32_C(0x80000000)) ? (UINT32_MAX << (32-count)) : 0);
}
static int64_t signed_word(uint32_t x)
{
    return (x & UINT32_C(0x80000000)) ? (int64_t)x - INT64_C(0x100000000) : x;
}

static uint32_t context_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

static void context_store(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

int nexus_v1_scene_bounds_context_initialize(uint8_t *ram, size_t size, int verified)
{
    static const unsigned sources[] = {0x970ac, 0x970a4, 0x970a8, 0x970a0, 0x970b0};
    static const uint32_t work[] = {0x06096880u, 0x060968ccu, 0x060968f8u,
                                    0x06096924u, 0x06096954u};
    if (!verified || !ram || size != 0x100000u) return 0;
    /* 06089190..060891C8 publishes the scene pointers, then the five
     * bounds work records. The values at 060970A0..060970B0 are live. */
    context_store(ram + 0x97058, 1);
    for (size_t i = 0; i < sizeof(sources) / sizeof(sources[0]); ++i)
        context_store(ram + 0x969ac + 4*i, context_long(ram + sources[i]));
    for (size_t i = 0; i < sizeof(work) / sizeof(work[0]); ++i)
        context_store(ram + 0x969c0 + 4*i, work[i]);
    return 1;
}

int nexus_v1_scene_select_render_pool(uint8_t *ram, size_t ram_size,
    uint8_t *vram, size_t vram_size, uint16_t argument, int verified)
{
    uint32_t selector, table, address, offset;
    uintptr_t r = (uintptr_t)ram, v = (uintptr_t)vram;
    if (!verified || !ram || ram_size != 0x100000u || !vram || vram_size != 0x80000u ||
        (r <= v && v - r < ram_size) || (v < r && r - v < vram_size)) return 0;
    selector = context_long(ram + 0x95204);
    if (selector > 1u) return 0;
    selector ^= 1u;
    table = 0x95228u + selector * 16u;
    address = context_long(ram + table);
    if (address < UINT32_C(0x25c00000) ||
        address - UINT32_C(0x25c00000) > vram_size - 130u || (address & 1u)) return 0;
    offset = address - UINT32_C(0x25c00000);
    /* 06083572..060835D8 selects the alternate record and initializes
     * the command buffer. Word stores preserve the low halves of 060951D0 and 06095250. */
    context_store(ram + 0x951b0, 1);
    context_store(ram + 0x95204, selector);
    context_store(ram + 0x951c0, 5);
    context_store(ram + 0x951c4, argument);
    ram[0x951d0] = ram[table + 4];
    ram[0x951d1] = ram[table + 5];
    context_store(ram + 0x951cc, address);
    ram[0x95250] = ram[table + 12];
    ram[0x95251] = ram[table + 13];
    context_store(ram + 0x95254, context_long(ram + table + 8));
    context_store(ram + 0x951f8, context_long(ram + 0x951d8));
    context_store(ram + 0x951fc, context_long(ram + 0x951e4));
    context_store(ram + 0x951dc, 0);
    context_store(ram + 0x951e8, 0);
    vram[offset + 128u] = 0x40;
    vram[offset + 129u] = 0;
    return 1;
}

int nexus_v1_scene_render_prepare_shade(uint8_t *ram, size_t size, int verified)
{
    uint32_t selector, base;
    if (!ram || size != 0x100000u || !verified) return 0;
    /* 060894E0..06089514 consumes the pending allocation flag. */
    if (!context_long(ram + 0x951b0)) return 1;
    selector = context_long(ram + 0x95204);
    if (selector > 1u) return 0;
    /* 06083498 selects the word at 06095234 + 16 * selector. */
    base = ((uint32_t)ram[0x95234u + selector * 16u] << 8) |
        ram[0x95235u + selector * 16u];
    context_store(ram + 0x951b0, 0);
    context_store(ram + 0x968b8, base);
    context_store(ram + 0x96944, context_long(ram + 0x97108));
    context_store(ram + 0x96948, base + 32u);
    context_store(ram + 0x96974, context_long(ram + 0x9710c));
    context_store(ram + 0x96978, context_long(ram + 0x97104) + base + 32u);
    return 1;
}

int nexus_v1_scene_depth_begin(uint8_t *ram, size_t size, int verified)
{
    uint16_t count, shifted;
    uint32_t shift = 0;
    if (!verified || !ram || size != 0x100000u) return 0;
    count = (uint16_t)context_long(ram + 0x951bc);
    shifted = count;
    /* The source tests the sign bit after shifting the word. */
    for (unsigned i = 0; i < 16; ++i) {
        shifted = (uint16_t)(shifted << 1);
        if (shifted & 0x8000u) break;
        ++shift;
    }
    ram[0x970d0] = (uint8_t)(count >> 8);
    ram[0x970d1] = (uint8_t)count;
    context_store(ram + 0x970c0, UINT32_C(0xfff60000));
    context_store(ram + 0x970c4, 0);
    context_store(ram + 0x970d4, 0);
    context_store(ram + 0x970d8, shift);
    return 1;
}

static int bounds_span(uint32_t address, size_t length, size_t *offset)
{
    if ((address & 3u) || address < UINT32_C(0x06000000) ||
        address - UINT32_C(0x06000000) > 0x100000u - length) return 0;
    *offset = address - UINT32_C(0x06000000);
    return 1;
}

int nexus_v1_scene_bounds_face_modes_initialize(uint8_t *ram, size_t size,
    int verified, uint32_t node_address)
{
    size_t node;
    uint16_t flags;
    uint32_t mode = 0, callback = 0;
    if (!verified || !ram || size != 0x100000u ||
        !bounds_span(node_address, 12, &node)) return 0;
    flags = (uint16_t)(((unsigned)ram[node + 10] << 8) | ram[node + 11]);
    if (flags & 0x8000u) mode = (flags & 0x3000u) + 1u;
    if (flags & 0x0800u)
        callback = context_long(ram + 0x96800u + 4u * ((flags >> 5) & 63u));
    /* The two work records receive identical mode and callback fields. */
    context_store(ram + 0x96924u + 40u, mode);
    context_store(ram + 0x96954u + 40u, mode);
    context_store(ram + 0x96924u + 44u, callback);
    context_store(ram + 0x96954u + 44u, callback);
    return 1;
}

int nexus_v1_scene_bounds_call_from_work_ram(const uint8_t *ram, size_t size,
    int verified, Nexus_V1_SceneBoundsCall *call)
{
    Nexus_V1_SceneBoundsCall result;
    size_t offset;
    unsigned byte_offset;
    int32_t displacement;
    if (!ram || size != 0x100000u || !verified || !call) return 0;
    /* MOV.B, XOR #1, multiply by 48, EXTS.B at both call sites. */
    byte_offset = ((unsigned)(ram[0x971d7] ^ 1u) * 48u) & 255u;
    displacement = byte_offset < 128u ? (int32_t)byte_offset : (int32_t)byte_offset - 256;
    result.node = context_long(ram + 0x97110);
    result.argument5 = (uint32_t)(INT32_C(0x06097114) + displacement);
    result.argument6 = (uint32_t)(INT32_C(0x06097174) + displacement);
    if (!bounds_span(result.node, 32, &offset) ||
        !bounds_span(result.argument5, 48, &offset) ||
        !bounds_span(result.argument6, 48, &offset)) return 0;
    *call = result;
    return 1;
}

int nexus_v1_scene_bounds_register_batch(uint8_t *ram, size_t size, int verified,
    uint32_t preparation_context, int face_flags, Nexus_V1_SceneBoundsBatch *batch)
{
    size_t context, direct, callback;
    Nexus_V1_SceneBoundsBatch result;
    if (!ram || size != 0x100000u || !verified || !batch ||
        (face_flags != 0 && face_flags != 1) ||
        !bounds_span(preparation_context, 40, &context)) return 0;
    result.direct_node = context_long(ram + context + 24);
    result.callback_node = context_long(ram + context + 28);
    if (!bounds_span(result.direct_node, 44, &direct) ||
        !bounds_span(result.callback_node, 44, &callback) || direct == callback ||
        (direct < callback + 44 && callback < direct + 44) ||
        (direct < 0x9746cu && direct + 44 > 0x97460u) ||
        (callback < 0x9746cu && callback + 44 > 0x97460u) ||
        (context < 0x9746cu && context + 40 > 0x97460u)) return 0;
    result.target = face_flags ? UINT32_C(0x0608a376) : UINT32_C(0x0608a308);
    result.notification = 0xffffU;
    /* 0608D318 stores the callback and its argument before notifying
     * 21000000. Delivery of that hardware write belongs to the caller. */
    context_store(ram + 0x97460, result.target);
    context_store(ram + 0x97468, result.callback_node);
    *batch = result;
    return 1;
}

int nexus_v1_scene_bounds_register_face_work(uint8_t *ram, size_t size,
    int verified, Nexus_V1_SceneBoundsBatch *batch)
{
    Nexus_V1_SceneBoundsBatch result = {UINT32_C(0x0608f040),
        UINT32_C(0x06096924), UINT32_C(0x06096954), 0xffffu};
    if (!verified || !ram || size != 0x100000u || !batch) return 0;
    /* Register the second work record as the interrupt argument. */
    context_store(ram + 0x97460, result.target);
    context_store(ram + 0x97468, result.callback_node);
    *batch = result;
    return 1;
}

int nexus_v1_scene_bounds_prepare(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address, uint32_t argument5,
    uint32_t argument6)
{
    size_t offsets[7];
    static const size_t lengths[7] = {32, 40, 76, 44, 44, 12, 12};
    uint8_t *node, *context, *meta, *a, *b, *c, *d;
    uint32_t x, z, xhalf, zhalf, origin[4], base[4], tag;
    if (!verified || !ram || size != 0x100000u ||
        !bounds_span(node_address, lengths[0], &offsets[0]) ||
        !bounds_span(context_address, lengths[1], &offsets[1])) return 0;
    context = ram + offsets[1];
    for (size_t i = 2; i < 7; ++i)
        if (!bounds_span(context_long(context + 20 + (i - 2) * 4),
                lengths[i], &offsets[i])) return 0;
    for (size_t i = 0; i < 7; ++i)
        for (size_t j = i + 1; j < 7; ++j)
            if (offsets[i] < offsets[j] + lengths[j] &&
                offsets[j] < offsets[i] + lengths[i]) return 0;
    node = ram + offsets[0];
    meta = ram + offsets[2];
    a = ram + offsets[3]; b = ram + offsets[4];
    c = ram + offsets[5]; d = ram + offsets[6];
    tag = ((uint32_t)node[2] << 8) | node[3];
    x = ((uint32_t)node[4] << 8) | node[5];
    z = ((uint32_t)node[6] << 8) | node[7];
    xhalf = x >> 1; zhalf = z >> 1;
    for (size_t i = 0; i < 4; ++i) origin[i] = context_long(node + 8 + 4*i);
    for (size_t i = 0; i < 4; ++i) base[i] = context_long(context + 4 + 4*i);
    /* 06089EAC..06089FE4 constructs the two local nodes before
     * processing the source face groups. All additions wrap at 32 bits. */
    context_store(meta + 48, tag);
    context_store(meta + 52, context_long(node + 28));
    context_store(meta + 68, argument5);
    context_store(meta + 72, argument6);
    context_store(a, xhalf); context_store(b, x - xhalf);
    context_store(a + 4, zhalf); context_store(b + 4, z - zhalf);
    context_store(c, zhalf); context_store(d, z - zhalf);
    context_store(a + 8, origin[2]); context_store(b + 8, origin[2] + 12*zhalf);
    context_store(c + 4, origin[2]); context_store(d + 4, origin[2] + 12*zhalf);
    context_store(a + 12, origin[0]); context_store(b + 12, origin[0] + 12*xhalf);
    context_store(a + 16, origin[3]); context_store(b + 16, origin[3] + 12*zhalf);
    context_store(a + 20, 0); context_store(b + 20, 0);
    context_store(a + 24, base[0]); context_store(b + 24, base[0] + 12*xhalf);
    context_store(a + 28, base[1]); context_store(b + 28, base[1] + 4*xhalf);
    context_store(a + 32, base[2]); context_store(b + 32, base[2] + 4*zhalf);
    context_store(c + 8, base[2]); context_store(d + 8, base[2] + 4*zhalf);
    context_store(a + 36, 0); context_store(b + 36, 4*xhalf);
    context_store(a + 40, base[3]);
    context_store(b + 40, base[3] ? base[3] + 12*xhalf : 0);
    return 1;
}

int nexus_v1_scene_bounds_dispatch(const uint8_t *ram, size_t size, int verified,
    uint32_t context_address, uint32_t frame_address, uint32_t stack_word,
    Nexus_V1_SceneBoundsDispatch *dispatch)
{
    size_t context_offset, frame_offset;
    uint32_t target, mode;
    Nexus_V1_SceneBoundsDispatch result = {0};
    if (!verified || !ram || size != 0x100000u || !dispatch ||
        !bounds_span(context_address, 52, &context_offset)) return 0;
    target = context_long(ram + context_offset + 44);
    mode = context_long(ram + context_offset + 48) & UINT32_C(0xff000000);
    if (target && (mode == 0 || mode == UINT32_C(0x01000000))) {
        result.invoke = 1;
        result.target = target;
        result.argument4 = context_address;
        if (mode == 0) {
            if (!bounds_span(frame_address, 16, &frame_offset)) return 0;
            result.argument5 = context_long(ram + frame_offset + 8);
            result.argument6 = context_long(ram + frame_offset + 4);
            result.argument7 = context_long(ram + frame_offset + 12);
        } else {
            result.argument5 = stack_word;
        }
    }
    *dispatch = result;
    return 1;
}

int nexus_v1_scene_depth_store_endpoints(uint8_t *ram, size_t size, int verified,
    int32_t lower_a, int32_t lower_b, int32_t upper_a, int32_t upper_b)
{
    if (!verified || !ram || size != 0x100000u) return 0;
    /* 06089E32..06089E3E selects the smaller lower endpoint.
     * 06089E44..06089E8C selects the larger upper endpoint. */
    context_store(ram + 0x970c0, (uint32_t)(lower_a < lower_b ? lower_a : lower_b));
    context_store(ram + 0x970c4, (uint32_t)(upper_a > upper_b ? upper_a : upper_b));
    return 1;
}

int nexus_v1_scene_depth_store_node_endpoints(uint8_t *ram, size_t size, int verified)
{
    int32_t lower_a, lower_b, upper_a, upper_b;
    if (!verified || !ram || size != 0x100000u) return 0;
    /* 06089E2E reads the two transformed records at +12. The
     * corresponding +16 words supply the upper endpoint at 06089E40. */
    lower_a = (int32_t)signed_word(context_long(ram + 0x96930));
    lower_b = (int32_t)signed_word(context_long(ram + 0x96960));
    upper_a = (int32_t)signed_word(context_long(ram + 0x96934));
    upper_b = (int32_t)signed_word(context_long(ram + 0x96964));
    return nexus_v1_scene_depth_store_endpoints(ram, size, verified,
        lower_a, lower_b, upper_a, upper_b);
}

int nexus_v1_scene_context_initialize(uint8_t *ram, size_t size, int verified)
{
    static const unsigned copied[][2] = {
        {0x0c, 0x970e4}, {0x10, 0x970e8}, {0x20, 0x951b4},
        {0x24, 0x970ac}, {0x28, 0x970a4}, {0x2c, 0x970a8}
    };
    uint8_t *context;
    int32_t minimum, maximum, base, shift;
    if (!verified || !ram || size != 0x100000u) return 0;
    minimum = (int32_t)signed_word(context_long(ram + 0x970c8));
    maximum = (int32_t)signed_word(context_long(ram + 0x970cc));
    base = (int32_t)signed_word(context_long(ram + 0x970d8));
    if (!nexus_v1_scene_depth_shift(minimum, maximum, base, &shift)) return 0;
    /* 060899BC..060899C0 resets the depth accumulator after its bounds
     * have been copied to 060970C8/CC. 060899C6..060899F0 computes
     * the shift. 060899F2..06089A40
     * copies the working values and pointers into the renderer context. */
    context_store(ram + 0x970c0, UINT32_C(0x7fffffff));
    context_store(ram + 0x970c4, UINT32_C(0x80000000));
    context_store(ram + 0x970dc, (uint32_t)shift);
    context = ram + 0x96880;
    context_store(context, (uint32_t)minimum);
    context_store(context + 4, (uint32_t)shift);
    context_store(context + 8, ((uint32_t)ram[0x970d0] << 8) | ram[0x970d1]);
    for (size_t i = 0; i < sizeof(copied) / sizeof(copied[0]); ++i)
        context_store(context + copied[i][0], context_long(ram + copied[i][1]));
    context_store(context + 0x14, UINT32_C(0x060970ec));
    context_store(context + 0x18, UINT32_C(0x060970f4));
    context_store(context + 0x1c, UINT32_C(0x060970fc));
    context_store(context + 0x3c, ((uint32_t)ram[0x951ec] << 8) | ram[0x951ed]);
    context_store(context + 0x40, UINT32_C(0x06097070));
    /* 06089A42..06089A78 initializes the direct and interrupt face
     * work records from the live depth accumulators and pool pointers. */
    for (size_t i = 0; i < 2; ++i) {
        uint8_t *work = ram + (i ? 0x96954u : 0x96924u);
        unsigned pool = i ? 0x951e0u : 0x951d4u;
        context_store(work + 12, context_long(ram + 0x970c0));
        context_store(work + 16, context_long(ram + 0x970c4));
        for (size_t j = 0; j < 3; ++j)
            context_store(work + 20 + 4*j, context_long(ram + pool + 4*j));
    }
    return 1;
}

int nexus_v1_scene_context_finalize(uint8_t *ram, size_t size, int verified)
{
    int32_t minimum, maximum, base, shift;
    uint32_t bounds;
    if (!verified || !ram || size != 0x100000u) return 0;
    /* A nonzero 060970D4 selects the saved pair at 060970B8/BC. */
    bounds = context_long(ram + 0x970d4) ? 0x970b8u : 0x970c0u;
    minimum = (int32_t)signed_word(context_long(ram + bounds));
    maximum = (int32_t)signed_word(context_long(ram + bounds + 4));
    base = (int32_t)signed_word(context_long(ram + 0x970d8));
    if (!nexus_v1_scene_depth_shift(minimum, maximum, base, &shift)) return 0;
    context_store(ram + 0x970c8, (uint32_t)minimum);
    context_store(ram + 0x970cc, (uint32_t)maximum);
    return nexus_v1_scene_context_initialize(ram, size, verified);
}
int nexus_v1_scene_depth_shift(int32_t minimum, int32_t maximum,
    int32_t base, int32_t *shift)
{
    uint32_t span;
    int32_t count = 0, value;
    if (!shift || minimum > maximum || base < 0 || base > 31) return 0;
    /* SH-2 060899c6..060899f0 shifts the wrapped difference until
     * its sign bit is set, then clamps the resulting shift at zero. */
    span = ((uint32_t)maximum - (uint32_t)minimum) << 1;
    while (!(span & UINT32_C(0x80000000)) && count < 32) {
        span <<= 1;
        ++count;
    }
    value = base + 17 - count;
    *shift = value < 0 ? 0 : value;
    return 1;
}
int nexus_v1_scene_depth_select(const int32_t depths[4], uint16_t face_flags,
    uint32_t mode, int32_t *output)
{
    int32_t lo, hi;
    uint32_t sum = 0, selected, choice;
    unsigned i;
    if (!depths || !output) return 0;
    lo = hi = depths[0];
    for (i = 0; i < 4; ++i) {
        if (depths[i] < lo) lo = depths[i];
        if (depths[i] > hi) hi = depths[i];
        sum += (uint32_t)depths[i];
    }
    if (mode) choice = mode == 1 ? 1 : mode == 0x1001u ? 2 : 3;
    else if ((face_flags & 0x3000u) == 0) choice = 1;
    else if ((face_flags & 0x3000u) == 0x1000u) choice = 2;
    else choice = 3;
    selected = choice == 1 ? (uint32_t)lo : choice == 2 ? (uint32_t)hi : shar(sum, 2);
    *output = (int32_t)signed_word(selected);
    return 1;
}
int nexus_v1_scene_depth_bucket(const int32_t depths[4], uint32_t visibility,
    int backfaces_enabled, uint16_t face_flags, uint32_t mode,
    int32_t near_depth, int32_t shift, uint32_t count, uint32_t *bucket)
{
    int32_t hi, selected_depth;
    uint32_t selected, delta, result;
    unsigned i;
    if (!depths || !bucket || !count || count > 32768u) return 0;
    if ((visibility & UINT32_C(0x80000000)) && !backfaces_enabled) return 0;
    hi=depths[0];
    for (i=0;i<4;++i) {
        if (depths[i]>hi) hi=depths[i];
    }
    /* 0608f1d2 branches to the visible path only for negative max Z. */
    if (hi>=0) return 0;
    /* 0608f29c: batch modes 1/0x1001 override the face's 0x3000 bits.
     * With no override, 0 selects min, 0x1000 max, others mean. */
    if (!nexus_v1_scene_depth_select(depths, face_flags, mode, &selected_depth)) return 0;
    selected=(uint32_t)selected_depth;
    /* 0608f304..322 uses signed comparison and wrapping subtraction.
     * 06041e64 is an arithmetic shift dispatch, not integer division. */
    delta=signed_word(selected)>near_depth ? selected-(uint32_t)near_depth : 0;
    result=shar(delta,shift);
    if (result>=count) result=count-1;
    *bucket=result;
    return 1;
}
int nexus_v1_scene_face_depth_bucket(const Nexus_V1_DgnStructure3Face *face,
    const Nexus_V1_DgnStructure3Vector *camera, size_t vertex_count,
    uint32_t visibility, int backfaces_enabled, uint32_t mode,
    int32_t near_depth, int32_t shift, uint32_t count, uint32_t *bucket)
{
    int32_t depths[4];
    unsigned i;
    if (!face || !camera) return 0;
    for (i=0;i<4;++i) {
        size_t index=face->vertex_indexes[i];
        if (index>=vertex_count) return 0;
        depths[i]=camera[index].z;
    }
    return nexus_v1_scene_depth_bucket(depths,visibility,backfaces_enabled,
        (uint16_t)(((uint16_t)face->flags<<8)|face->raw_byte_9),mode,
        near_depth,shift,count,bucket);
}
int nexus_v1_scene_bucket_append(int16_t *heads, int16_t *tails,
    size_t buckets, int16_t *links, size_t commands, uint32_t bucket, uint32_t command)
{
    int16_t tail;
    if (!heads || !tails || !links || bucket>=buckets || command>=commands ||
        command>INT16_MAX) return 0;
    if (heads[bucket]==-1) heads[bucket]=(int16_t)command;
    else {
        tail=tails[bucket];
        if (tail<0 || (size_t)tail>=commands || tail>=(int32_t)command) return 0;
        links[tail]=(int16_t)command;
    }
    tails[bucket]=(int16_t)command;
    return 1;
}

int nexus_v1_scene_draw_queue_init(Nexus_V1_SceneDrawQueue *q,
    int16_t *heads, int16_t *tails, size_t buckets, int16_t *links,
    Nexus_V1_SceneQueuedFace *faces, size_t capacity)
{
    size_t i;
    if (!q || !heads || !tails || !links || !faces || !buckets ||
        buckets > 32768u || !capacity || capacity > 32768u) return 0;
    for (i = 0; i < buckets; ++i) heads[i] = tails[i] = -1;
    for (i = 0; i < capacity; ++i) links[i] = -1;
    q->heads = heads; q->tails = tails; q->links = links; q->faces = faces;
    q->bucket_count = buckets; q->capacity = capacity; q->count = 0;
    return 1;
}

int nexus_v1_scene_draw_queue_append(Nexus_V1_SceneDrawQueue *q,
    uint32_t node_index, size_t vertices, size_t faces,
    const Nexus_V1_SceneNodeProjectionBuffers *p,
    const Nexus_V1_SceneFaceCandidate *candidates, int backfaces_enabled,
    uint32_t mode, int32_t near_depth, int32_t shift)
{
    size_t i, needed = 0;
    uint32_t bucket;
    unsigned pass, j;
    if (!q || !q->heads || !q->tails || !q->links || !q->faces ||
        !q->bucket_count || q->bucket_count > 32768u || q->capacity > 32768u ||
        q->count > q->capacity || !p || !candidates || !p->faces ||
        !p->camera || !p->flags || p->face_capacity < 0 || p->vertex_capacity < 0 ||
        faces > (size_t)p->face_capacity || vertices > (size_t)p->vertex_capacity ||
        faces > p->projected_face_capacity || vertices > p->projected_vertex_capacity ||
        faces > UINT32_MAX) return 0;
    /* A later node's first pass can precede an earlier node's second pass,
     * so linked indices need not be numerically increasing. Validate the
     * existing chains before changing any of them. */
    for (i = 0; i < q->bucket_count; ++i) {
        if (q->heads[i] == -1) {
            if (q->tails[i] != -1) return 0;
        } else {
            int index = q->heads[i], last = -1;
            size_t steps = 0;
            unsigned previous_pass = 0;
            while (index != -1) {
                if (index < 0 || (size_t)index >= q->count || ++steps > q->count ||
                    q->faces[index].submission_pass > 1 ||
                    q->faces[index].submission_pass < previous_pass) return 0;
                previous_pass = q->faces[index].submission_pass;
                last = index;
                index = q->links[index];
            }
            if (last != q->tails[i]) return 0;
        }
    }
    for (pass = 0; pass < 2; ++pass) {
        for (i = 0; i < faces; ++i) {
            if (candidates[i].path != NEXUS_V1_FACE_TEXTURED &&
                candidates[i].path != NEXUS_V1_FACE_FLAT) continue;
            /* Keep zero-area commands only when the source resolver requests them. */
            if (candidates[i].texture.corners[0] == UINT32_C(0xffffff80) &&
                candidates[i].texture.corners[1] == UINT32_C(0xffffff80) &&
                candidates[i].texture.corners[2] == UINT32_C(0xffffff80) &&
                candidates[i].texture.corners[3] == UINT32_C(0xffffff80) &&
                !candidates[i].clipped_submission) continue;
            for (j = 0; j < 4; ++j)
                if (p->faces[i].vertex_indexes[j] >= vertices) return 0;
            if (!nexus_v1_scene_face_depth_bucket(&p->faces[i], p->camera, vertices,
                    p->flags[i], backfaces_enabled, mode, near_depth, shift,
                    (uint32_t)q->bucket_count, &bucket)) continue;
            if (!pass) {
                if (++needed > q->capacity - q->count) return 0;
            } else {
                size_t index = q->count++;
                Nexus_V1_SceneQueuedFace *entry = &q->faces[index];
                entry->node_index = node_index; entry->face_index = (uint32_t)i;
                /* DM.BIN 06089eda..06089ee8 divides the mesh face count
                 * between two projection passes. The first pass of every
                 * node precedes the second pass within a depth bucket. */
                entry->submission_pass = i >= faces / 2u;
                entry->generated_grid = 0;
                entry->floor_texture = 0;
                entry->flat = candidates[i].path == NEXUS_V1_FACE_FLAT;
                entry->clipped_submission = candidates[i].clipped_submission;
                entry->face = p->faces[i]; entry->texture = candidates[i].texture;
                entry->visibility = p->flags[i];
                for (j = 0; j < 4; ++j)
                    entry->camera_depths[j] = p->camera[p->faces[i].vertex_indexes[j]].z;
                q->links[index] = -1;
                if (!entry->submission_pass && q->tails[bucket] >= 0 &&
                    q->faces[q->tails[bucket]].submission_pass) {
                    int current = q->heads[bucket], previous = -1;
                    while (current >= 0 && !q->faces[current].submission_pass) {
                        previous = current;
                        current = q->links[current];
                    }
                    q->links[index] = (int16_t)current;
                    if (previous < 0) q->heads[bucket] = (int16_t)index;
                    else q->links[previous] = (int16_t)index;
                } else {
                    /* Existing tails were validated and all new indices
                     * exceed every previously allocated index. */
                    nexus_v1_scene_bucket_append(q->heads, q->tails, q->bucket_count,
                        q->links, q->capacity, bucket, (uint32_t)index);
                }
            }
        }
    }
    return 1;
}

static int32_t scene_signed_word(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value : -1 - (int32_t)(UINT32_MAX - value);
}

int nexus_v1_scene_shade_index(uint32_t visibility, const int32_t depths[4],
    int32_t depth_bias, uint32_t *index)
{
    uint32_t sum = 0, lighting, shifted;
    int32_t average, depth;
    int64_t product;
    unsigned i;
    if (!depths || !index) return 0;
    for (i = 0; i < 4; ++i) sum += (uint32_t)depths[i];
    /* SH-2 arithmetic right shift of the wrapped sum. */
    average = scene_signed_word((sum >> 2) | ((sum & UINT32_C(0x80000000)) ?
                                UINT32_C(0xc0000000) : 0));
    depth = scene_signed_word((uint32_t)depth_bias + (uint32_t)average);
    lighting = visibility & 255u;
    if (visibility & UINT32_C(0x80000000)) lighting = 31u - lighting;
    lighting = shar(lighting, 1) + 17u;
    if (depth > 0) {
        shifted = (uint32_t)depth >> 3;
        product = (int64_t)scene_signed_word(lighting) * shifted;
        *index = (uint32_t)((uint64_t)product >> 16);
    } else *index = 0;
    return 1;
}

int nexus_v1_scene_shade_table(uint32_t visibility, const int32_t depths[4],
    const Nexus_V1_SceneShadeState *state, uint16_t *table)
{
    uint32_t shade;
    if (!state || !table || !nexus_v1_scene_shade_index(visibility, depths,
            state->depth_bias, &shade)) return 0;
    if (shade > UINT16_MAX - (uint32_t)state->table_base) return 0;
    *table = (uint16_t)(state->table_base + shade);
    return 1;
}
