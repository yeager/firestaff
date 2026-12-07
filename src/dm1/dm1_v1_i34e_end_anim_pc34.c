/* ANIM.C main:1970-2135, explicit MEDIA707 I34E/I34M control policy.
 * VM emits source operations; it does not pretend to implement F8288,
 * F8302, actual PIT pacing, input interruption or device presentation. */
#include "dm1_v1_i34e_end_anim_pc34.h"
#include <string.h>
#define TAG(a, b) ((uint16_t)(((unsigned)(a) << 8) | (unsigned)(b)))
static uint16_t be16(const uint8_t *p) {
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}
static int record(const DM1_V1I34EEndAnimPc34 *v, size_t p, size_t *end) {
    if (p > v->size || v->size - p < 6)
        return 0;
    size_t n = be16(v->data + p + 2);
    if (n > v->size - p - 6)
        return 0;
    *end = p + 6 + n;
    return 1;
}
static void emit(DM1_V1I34EEndAnimPc34 *v, DM1_V1I34EEndEventKindPc34 kind,
                 uint16_t tag, uint16_t a, size_t p, const uint8_t *bytes,
                 size_t n) {
    DM1_V1I34EEndEventPc34 *e = &v->events[v->queued++];
    memset(e, 0, sizeof(*e));
    e->kind = kind;
    e->tag = tag;
    e->attribute = a;
    e->offset = p;
    e->bytes = bytes;
    e->byte_count = n;
}
int dm1_v1_i34e_end_anim_pc34_init(DM1_V1I34EEndAnimPc34 *v,
                                   const uint8_t *data, size_t size,
                                   uint32_t budget, int start, int end,
                                   int hold) {
    if (!v)
        return 0;
    memset(v, 0, sizeof(*v));
    if (!data || size < 14 || size > DM1_V1_I34E_END_ANIM_MAX_BYTES ||
        !budget || budget > DM1_V1_I34E_END_ANIM_MAX_TRANSITIONS ||
        be16(data) != TAG('A', 'N') || be16(data + 2) != 8 ||
        be16(data + 6) != 320 || be16(data + 8) != 200 || be16(data + 10) != 4)
        return 0;
    v->data = data;
    v->size = size;
    v->budget = budget;
    v->pending_jump = SIZE_MAX;
    size_t p = 0, next;
    while (p < size) {
        if (!record(v, p, &next))
            return 0;
        p = next;
    }
    v->valid = 1;
    v->start_erase = !!start;
    v->end_erase = !!end;
    v->hold_palette = !!hold;
    v->palette_cache[0] = 255; /* ANIM.C:1757 G8212={255,0}. */
    if (start)
        emit(v, DM1_V1_I34E_END_ERASE, 0, 0, 0, NULL, 0);
    emit(v, DM1_V1_I34E_END_CURTAIN, 0, 0, 0, NULL, 0);
    emit(v, DM1_V1_I34E_END_CLEAR, 0, 0, 0, NULL, 0);
    return 1;
}
static int parse(DM1_V1I34EEndAnimPc34 *v) {
    size_t p = v->offset, next, n;
    uint16_t t, a;
    const uint8_t *b;
    if (v->transitions >= v->budget || !record(v, p, &next))
        return 0;
    t = be16(v->data + p);
    a = be16(v->data + p + 4);
    b = v->data + p + 6;
    n = next - p - 6;
    v->transitions++;
    emit(v, DM1_V1_I34E_END_RECORD, t, a, p, b, n);
    switch (t) {
    case TAG('B', 'R'):
        v->break_allowed = a != 0;
        emit(v, DM1_V1_I34E_END_BREAK_POLICY, t, a, p, NULL, 0);
        break;
    case TAG('W', 'A'):
        if (a == 1)
            emit(v, DM1_V1_I34E_END_WAIT_SOUND, t, a, p, NULL, 0);
        break;
    case TAG('T', 'D'):
    case TAG('S', 'D'): {
        if (v->resource_count == DM1_V1_I34E_END_ANIM_MAX_RESOURCES)
            return 0;
        DM1_V1I34EEndResourcePc34 *r = &v->resources[v->resource_count];
        memset(r, 0, sizeof(*r));
        r->tag = t;
        r->attribute = a;
        if (t == TAG('S', 'D')) {
            if (n < 2 || be16(b) > n - 2)
                return 0;
            r->sample_count = be16(b);
            r->samples = b + 2;
            r->byte_count = r->sample_count;
        }
        v->resource_count++;
        emit(v, DM1_V1_I34E_END_RESOURCE, t, a, p, r->samples, r->byte_count);
        DM1_V1I34EEndEventPc34 *e = &v->events[v->queued - 1];
        e->resource_id = (uint16_t)v->resource_count;
        e->graphics_entry = t == TAG('T', 'D') ? a : 0;
        e->sample_count = r->sample_count;
        e->signed_pcm = t == TAG('S', 'D');
        break;
    }
    case TAG('S', 'O'): {
        if (!a || a > v->resource_count)
            return 0;
        const DM1_V1I34EEndResourcePc34 *r = &v->resources[a - 1];
        emit(v, DM1_V1_I34E_END_SOUND, t, a, p, r->samples, r->byte_count);
        DM1_V1I34EEndEventPc34 *e = &v->events[v->queued - 1];
        e->resource_id = a;
        e->graphics_entry = r->tag == TAG('T', 'D') ? r->attribute : 0;
        e->sample_count = r->sample_count;
        e->signed_pcm = r->tag == TAG('S', 'D');
        e->volume = 3;
        e->requested_rate = 5000;
        break;
    }
    case TAG('E', 'N'):
    case TAG('D', 'L'): {
        size_t prefix = n >= 2 && b[0] == 255 && b[1] == 129 ? 2 : 0;
        if (n - prefix < 5)
            return 0;
        emit(v, DM1_V1_I34E_END_FRAME, t, a, p, b + prefix, n - prefix);
        v->events[v->queued - 1].frame_index = ++v->frames;
        emit(v, DM1_V1_I34E_END_CURTAIN, t, 1, p, NULL, 0);
        v->events[v->queued - 1].curtain_visible = 1;
        emit(v, DM1_V1_I34E_END_WAIT_COUNTER, t, a, p, NULL, 0);
        if (v->pending_jump != SIZE_MAX) {
            next = v->pending_jump;
            v->pending_jump = SIZE_MAX;
        }
        break;
    }
    case TAG('P', '8'):
        if (n < 16)
            return 0;
        emit(v, DM1_V1_I34E_END_CURTAIN, t, 0, p, NULL, 0);
        emit(v, DM1_V1_I34E_END_PALETTE_P8, t, a, p, b, 16);
        break;
    case TAG('P', 'L'): {
        if (n < 66)
            return 0;
        for (unsigned i = 0; i < 16; i++)
            if (b[2 + 4 * i] >= 16 || b[3 + 4 * i] > 15 || b[4 + 4 * i] > 15 ||
                b[5 + 4 * i] > 15)
                return 0;
        int changed = memcmp(v->palette_cache, b + 2, 64) != 0;
        memcpy(v->palette_cache, b + 2, 64);
        if (changed) {
            emit(v, DM1_V1_I34E_END_CURTAIN, t, 0, p, NULL, 0);
            emit(v, DM1_V1_I34E_END_PALETTE_PL, t, a, p, b + 2, 64);
        }
        break;
    }
    case TAG('F', 'O'): {
        size_t target;
        if (v->depth == DM1_V1_I34E_END_ANIM_MAX_LOOPS ||
            !record(v, next, &target))
            return 0;
        v->loops[v->depth++] = (DM1_V1I34EEndLoopPc34){a, target};
        break;
    }
    case TAG('N', 'E'): {
        if (!v->depth)
            return 0;
        DM1_V1I34EEndLoopPc34 *loop = &v->loops[v->depth - 1];
        loop->remaining = (uint16_t)(loop->remaining - 1u);
        if (loop->remaining > 0 && loop->remaining < 10)
            v->pending_jump = loop->target;
        else {
            v->depth--;
            if (!record(v, next, &next))
                return 0;
        }
        break;
    }
    /* AN,BN,DO and other unknown tags use original switch default skip.
     * In particular DO is NOT an EOF/return opcode in this controller. */
    default:
        break;
    }
    v->offset = next;
    return 1;
}
int dm1_v1_i34e_end_anim_pc34_next(DM1_V1I34EEndAnimPc34 *v,
                                   DM1_V1I34EEndEventPc34 *out) {
    if (!v || !out || !v->valid)
        return -1;
    if (v->cursor < v->queued) {
        *out = v->events[v->cursor++];
        return 1;
    }
    if (v->finished)
        return 0;
    DM1_V1I34EEndAnimPc34 staged = *v;
    staged.queued = staged.cursor = 0;
    if (staged.offset == staged.size) {
        if (staged.depth || staged.pending_jump != SIZE_MAX) {
            v->valid = 0;
            return -1;
        }
        if (staged.finishing) {
            staged.finished = 1;
            *v = staged;
            return 0;
        }
        staged.finishing = 1;
        if (staged.end_erase)
            emit(&staged, DM1_V1_I34E_END_ERASE, 0, 1, staged.size, NULL, 0);
        if (!staged.hold_palette)
            emit(&staged, DM1_V1_I34E_END_CURTAIN, 0, 0, staged.size, NULL, 0);
        emit(&staged, DM1_V1_I34E_END_DONE, 0, 0, staged.size, NULL, 0);
    } else if (!parse(&staged)) {
        v->valid = 0;
        return -1;
    }
    *v = staged;
    *out = v->events[v->cursor++];
    return 1;
}

static unsigned le16(const uint8_t *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}

int dm1_v1_i34e_end_anim_pc34_request_break(DM1_V1I34EEndAnimPc34 *v) {
    if (!v || !v->valid || !v->break_allowed || !v->transitions ||
        v->cursor < v->queued || v->finishing || v->finished) return 0;
    v->offset = v->size;
    v->depth = 0;
    v->pending_jump = SIZE_MAX;
    return 1;
}

int dm1_v1_i34e_end_resources_pc34_init(DM1_V1I34EEndResourcesPc34 *out,
                                        const uint8_t *bytes, size_t size) {
    size_t offset, i;
    unsigned count;
    if (!out)
        return 0;
    memset(out, 0, sizeof(*out));
    if (!bytes || size < 4 || size > DM1_V1_I34E_END_GRAPHICS_MAX_BYTES ||
        le16(bytes) != 0x8001u)
        return 0;
    count = le16(bytes + 2);
    if (!count || count > DM1_V1_I34E_END_GRAPHICS_MAX_ENTRIES)
        return 0;
    offset = 4u + 8u * count;
    if (offset > size)
        return 0;
    /* ANIM.C F8304:1710-1752, PC34: four directory tables occupy
     * 8*count bytes; physical offsets accumulate the stored-size table. */
    for (i = 0; i < count; ++i) {
        size_t stored = le16(bytes + 4u + 2u * i);
        if (stored > size - offset)
            return 0;
        offset += stored;
    }
    if (offset != size)
        return 0;
    out->bytes = bytes;
    out->size = size;
    out->count = (uint16_t)count;
    return 1;
}

int dm1_v1_i34e_end_resources_pc34_pcm(
    const DM1_V1I34EEndResourcesPc34 *resources, unsigned index,
    DM1_V1I34EEndPcmPc34 *out) {
    size_t offset, stored, samples;
    unsigned i;
    DM1_V1I34EEndResourcesPc34 checked;
    if (!out)
        return 0;
    memset(out, 0, sizeof(*out));
    if (!resources ||
        !dm1_v1_i34e_end_resources_pc34_init(&checked, resources->bytes,
                                             resources->size) ||
        checked.count != resources->count || index >= checked.count)
        return 0;
    offset = 4u + 8u * checked.count;
    for (i = 0; i < index; ++i)
        offset += le16(checked.bytes + 4u + 2u * i);
    stored = le16(checked.bytes + 4u + 2u * index);
    if (stored < 2u)
        return 0;
    samples = be16(checked.bytes + offset);
    if (samples > stored - 2u)
        return 0;
    out->samples = checked.bytes + offset + 2u;
    out->count = samples;
    out->requested_rate = 5000u;
    out->timer_divisor = 1193180u / 5000u;
    out->volume = 3u;
    return 1;
}
