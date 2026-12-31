/* Scene nodes: the tree of visible things (iwa/clist.c). */

#include "nexus_v1_play_internal.h"

/*
 * 200 nodes of 0x34 bytes, and one eight-byte link record for each:
 * +0 kind and index, +3 parent, +4 next, +5 first child, +6 top parent,
 * +7 serial number.
 */
enum {
    NODES = 0x06067634, LINKS = 0x06069ed4, NODE_SIZE = 0x34, NODE_COUNT = 0xc8,
    FIRST_ITEM = 0x060675f0, ITEM_COUNT = 0x060675f4, END_ITEM = 0x060675f8,
    NEXT_FREE = 0x060675e8, NEXT_ITEM = 0x060675ec, ITEMS_HIDDEN = 0x06067630,
    KIND_SERIAL = 0x06067604, KIND_COUNT = 0x06067614,
    MODELS = 0x0606ccc4, MODEL_NEXT = 0x0606ce34, MODELS_USED = 0x06067600
};

static u32 link_of(u32 i) { return LINKS + (i & 0xffu) * 8u; }
static u32 node_at(u32 i) { return NODES + i * NODE_SIZE; }

/* 060168FC, 060176EE */
u32 nx_node(u32 i) { return NODES + (u32)sx(i * NODE_SIZE); }
u32 nx_top_node(u32 i) { return node_at(r8u(i * 8u + LINKS + 6u)); }

/* 06016DD4: forget every node. */
void nx_nodes_clear(void)
{
    u32 i, l = LINKS;
    for (i = 0; i < NODE_COUNT; i++, l += 8u) {
        w16(l, 0); w8(l + 4u, 0xffu); w8(l + 5u, 0xffu); w8(l + 3u, 0xffu); w8(l + 6u, 0xffu);
    }
    for (i = 0; i < 7u; i++) { w32(KIND_COUNT + i * 4u, 0); w16(KIND_SERIAL + i * 2u, 0); }
    w32(NEXT_FREE, 1u);
    w32(NEXT_ITEM, r32(FIRST_ITEM));
}

/* 06017464: forget the model blocks made for flat pictures. */
void nx_models_clear(void)
{
    u32 i;
    for (i = 0; i < 50u; i++) w8(r32(MODELS + i * 4u), 0xffu);
    w32(MODEL_NEXT, 0); w32(MODELS_USED, 0);
}

/* 06017146: model block; 0 takes a free one, others are fixed. */
u32 nx_model_block(s32 which)
{
    u32 m, i, start;
    if (which >= r32s(FIRST_ITEM)) return r32(0x0606cd94u + (u32)(which - r32s(FIRST_ITEM)) * 4u);
    if (which) {
        add32(MODELS_USED, NX_NONE);
        m = r32(MODELS + (u32)(which + 0x31) * 4u);
    } else {
        i = start = r32(MODEL_NEXT);
        while (r8u(r32(MODELS + i * 4u)) != 0xffu) {
            if (++i > 0x31u) i = 0;
            if (i == start) { nx_failed(); return 0; }
        }
        m = r32(MODELS + i * 4u);
        w16(m, r16u(m) & 0xffu);
        w32(MODEL_NEXT, i + 1u > 0x31u ? 0u : i + 1u);
    }
    add32(MODELS_USED, 1u);
    return m;
}

/* 06016844: number the nodes once. */
void nx_nodes_init(void)
{
    u32 i;
    w32(FIRST_ITEM, 0xa0u); w32(ITEM_COUNT, 0x28u); w32(END_ITEM, NODE_COUNT);
    for (i = 0; i < NODE_COUNT; i++) {
        u32 n = node_at(i);
        w8(LINKS + i * 8u + 2u, i);
        nx_fill(n + 2u, 0, 8u); nx_fill(n + 12u, 0, 12u);
        w32(n + 0x24u, 0); w32(n + 0x28u, 0); w32(n + 0x2cu, 0); w32(n + 0x30u, 0);
        w16(n, i);
    }
    nx_nodes_clear();
    nx_models_init();
}

/* 06016E3C: next free ordinary node. */
s32 nx_free_node(void)
{
    s32 start = r32s(NEXT_FREE), i = start, end = r32s(FIRST_ITEM);
    u32 l = LINKS + (u32)start * 8u;
    do {
        if (!r16u(l)) { w32(NEXT_FREE, i + 1 < end ? (u32)i + 1u : 1u); return i; }
        if (++i >= end) { i = 1; l = LINKS; }
        l += 8u;
    } while (i != start);
    nx_failed();
    return -1;
}

/* 0601709C: node showing a floor item. */
u32 nx_find_item_node(s32 item, u32 out)
{
    u32 i, n = r32(FIRST_ITEM);
    s32 left = r32s(0x0606761cu);
    for (i = 0; (s32)i < r32s(ITEM_COUNT); i++) {
        if (!r16u(LINKS + (n + i) * 8u)) continue;
        if (r32s(node_at(n + i) + 0x30u) == item) { if (out) w32(out, n + i); return 1; }
        if (!--left) return 0;
    }
    return 0;
}

static u32 release_link(u32 l)
{
    static const uint8_t kind_slot[9] = { 9, 9, 0, 1, 2, 3, 4, 5, 6 };
    u32 kind = r16u(l) & 0xff00u, k = kind >> 8;
    if (k >= 3u && k <= 7u) {
        u32 m = r32(node_at(r8u(l + 2u)) + 0x18u);
        if (m && r16u(m) < 0x32u) { w16(m, r16u(m) | 0xff00u); add32(MODELS_USED, NX_NONE); }
    }
    w16(l, 0); w8(l + 4u, 0xffu); w8(l + 5u, 0xffu); w8(l + 3u, 0xffu); w8(l + 6u, 0xffu);
    if (k >= 2u && k <= 8u) add32(KIND_COUNT + kind_slot[k] * 4u, NX_NONE);
    return kind;
}

/* 06016CD0: free one node record. */
u32 nx_release_link(u32 l) { return release_link(l); }

/* 06016C66: free a node, its followers and their children. */
void nx_release_chain(u32 i)
{
    for (;;) {
        u32 l = LINKS + i * 8u, next;
        if (r8u(l + 5u) != 0xffu && r16u(l) < 0x800u) nx_release_chain(r8u(l + 5u));
        next = r8u(l + 4u);
        release_link(l);
        if (next == 0xffu) break;
        i = next;
    }
}

/* 06016B8A: take a node out of the scene. */
void nx_remove_node(s32 i)
{
    u32 l = (u32)i * 8u + LINKS, parent = r8u(l + 3u), pl = link_of(parent), after = 0;
    if (r8u(l + 4u) != 0xffu) {
        w8(link_of(r8u(l + 4u)) + 3u, parent);
        after = node_at(r8u(l + 4u));
    }
    if (r8u(pl + 4u) == r8u(l + 2u)) { w8(pl + 4u, r8u(l + 4u)); w32(node_at(parent) + 0x1cu, after); }
    else if (r8u(pl + 5u) == r8u(l + 2u)) { w8(pl + 5u, r8u(l + 4u)); w32(node_at(parent) + 0x20u, after); }
    else nx_failed();
    if (r8u(l + 5u) != 0xffu) nx_release_chain(r8u(l + 5u));
    release_link(l);
}

/* 06016F98: make room for an item by hiding the one furthest away. */
s32 nx_steal_item_node(s32 keep)
{
    u32 t = nx_push(12), n;
    s32 best = -1, pick = -1, i, first = r32s(FIRST_ITEM);
    nx_scene_position(r32(0x06064564u), t);
    n = nx_node((u32)first);
    for (i = 0; i < r32s(ITEM_COUNT); i++, n += NODE_SIZE) {
        s32 dx, dz, d;
        if (!r16u(LINKS + (u32)(first + i) * 8u)) nx_failed();
        if (first + i == keep) continue;
        dx = r32s(n + 12u) - r32s(t); dz = r32s(n + 20u) - r32s(t + 8u);
        d = fxmul(dx, dx) + fxmul(dz, dz);
        if (d > 0x2a0000) { pick = i; break; }
        if (d > best) { pick = i; best = d; }
    }
    nx_pop(12);
    if (pick == -1) nx_failed();
    nx_remove_node(pick + first);
    return pick + first;
}

/* 06016F04: free node for a floor item. */
s32 nx_free_item_node(s32 parent)
{
    s32 start, i;
    if (r32s(0x0606761cu) < r32s(ITEM_COUNT)) {
        i = start = r32s(NEXT_ITEM);
        do {
            if (!r16u(LINKS + (u32)i * 8u)) {
                w32(NEXT_ITEM, i + 1 < r32s(END_ITEM) ? (u32)i + 1u : r32(FIRST_ITEM));
                return i;
            }
            if (++i >= r32s(END_ITEM)) i = r32s(FIRST_ITEM);
        } while (i != start);
        nx_failed();
        return -1;
    }
    i = nx_steal_item_node(parent);
    w32(NEXT_ITEM, r32(FIRST_ITEM));
    add32(ITEMS_HIDDEN, 1u);
    return i;
}

/* 06017552: remove what belongs to the map, keep moving things. */
void nx_nodes_clear_map(void)
{
    s32 i;
    for (i = 1; i < (s32)NODE_COUNT; i++) {
        u32 kind = r16u(LINKS + (u32)i * 8u);
        if (kind && kind < 0x600u) nx_remove_node(i);
    }
}

/* 0601690E: new node. Kinds: 100 root, 200 column, 300 fixture, 400 item,
 * 500 part, 600 effect, 700 missile, 800 creature. chain 1 puts it directly
 * after the given node, otherwise it becomes the node's last child. */
u32 nx_new_node(u32 kind, u32 at, u32 chain)
{
    u32 l, al, n, k, s;
    s32 i;
    if (kind == 0x100u) {
        if (r32(0x06067624u) + r32(0x06067628u) + r32(0x0606762cu) == 0) {
            nx_nodes_clear(); nx_models_clear();
            w16(LINKS, kind);
            w32(NODES + 0x1cu, 0); w32(NODES + 0x20u, 0);
        } else nx_nodes_clear_map();
        w32(ITEMS_HIDDEN, 0);
        return NODES;
    }
    i = kind == 0x400u ? nx_free_item_node((s32)at) : nx_free_node();
    if (i < 0) nx_failed();
    al = at * 8u + LINKS; l = (u32)i * 8u + LINKS; n = node_at((u32)i);
    w16(n + 10u, 0); w16(n + 2u, 0); w32(n + 0x2cu, 0); w32(n + 0x28u, 0); w32(n + 0x30u, 0);
    if (chain == 1u) {
        w8(al + 4u, (u32)i); w8(l + 3u, r8u(al + 2u)); w8(l + 6u, r8u(al + 6u));
        w32(node_at(at) + 0x1cu, n);
    } else if (r8u(al + 5u) == 0xffu) {
        w8(al + 5u, (u32)i); w8(l + 3u, r8u(al + 2u)); w8(l + 6u, r8u(al + 2u));
        w32(node_at(at) + 0x20u, n);
    } else {
        u32 p = link_of(r8u(al + 5u));
        while (r8u(p + 4u) != 0xffu) p = link_of(r8u(p + 4u));
        w8(p + 4u, (u32)i); w8(l + 3u, r8u(p + 2u)); w8(l + 6u, r8u(p + 6u));
        w32(node_at(r8u(p + 2u)) + 0x1cu, n);
    }
    w32(n + 0x1cu, 0); w32(n + 0x20u, 0);
    if (kind < 0x200u || kind > 0x800u || (kind & 0xffu)) { nx_failed(); return n; }
    k = (kind >> 8) - 2u;
    w16(l, (kind & 0xffffu) | r8u(l + 2u));
    s = r16u(KIND_SERIAL + k * 2u);
    w16(KIND_SERIAL + k * 2u, s + 1u);
    w8(l + 7u, s);
    add32(KIND_COUNT + k * 4u, 1u);
    return n;
}

/* 0601748E: turn flat pictures towards the viewer. */
void nx_face_viewer(void)
{
    s32 left = sx(r16u(0x0606761eu) + r16u(0x06067622u)), i;
    u32 l = LINKS, n = NODES;
    if (!left) return;
    for (i = 0; i < (s32)NODE_COUNT; i++, l += 8u, n += NODE_SIZE) {
        u32 kind = r16u(l) & 0xff00u;
        if (kind != 0x400u && kind != 0x500u) continue;
        left--;
        if ((r16u(n + 10u) & 15u) == 2u) {
            u32 a = r16u(r32(0x0606455cu) + 14u);
            if (kind != 0x400u) a -= r16u(node_at(r8u(l + 6u)) + 6u);
            w16(n + 6u, a + 0x8000u);
        }
        if (!left) return;
    }
    nx_failed();
}

/* 06017630: node with this thing number. */
s32 nx_thing_node(s32 thing)
{
    s32 i;
    for (i = 1; i < (s32)NODE_COUNT; i++) {
        u32 kind = r16u(LINKS + (u32)i * 8u) & 0xff00u;
        if (kind >= 0x300u && kind <= 0x500u && r32s(node_at((u32)i) + 0x30u) == thing) return i;
    }
    return -1;
}

/* 06017690: nearest ancestor of a kind. */
u32 nx_ancestor(u32 i, u32 kind)
{
    u32 l = i * 8u + LINKS;
    do {
        if (r8u(l + 3u) == 0xffu) { nx_failed(); return 0; }
        l = link_of(r8u(l + 3u));
    } while ((r16u(l) & 0xff00u) != (kind & 0xffffu));
    return node_at(r8u(l + 2u));
}

static u32 lay_out_model(u32 m, u32 number, u32 points, u32 faces, u32 normals)
{
    w16(m, number);
    w32(m + 8u, points); w32(m + 0x10u, faces); w32(m + 0x14u, normals);
    w32(m + 0x24u, 0);
    return m;
}

/* 060171F0: reserve the floor model, the shadow model and 90 flat models. */
void nx_models_init(void)
{
    u32 m = 0x0606a514u, i;
    w32(MODELS + 0xc8u, lay_out_model(m, 0x32u, 0x0606ce38u, 0x0606ee48u, 0x060700b4u));
    m += 0x28u;
    w32(MODELS + 0xccu, lay_out_model(m, 0x33u, 0x0606ce38u, 0x06071320u, 0x0607267cu));
    m += 0x28u;
    for (i = 0; i < 0x5au; i++) {
        w32(i < 0x32u ? MODELS + i * 4u : 0x0606cd94u + (i - 0x32u) * 4u, m);
        w16(m + 4u, 4u); w16(m + 6u, 1u); w32(m + 12u, 0);
        m = lay_out_model(m, i, m + 0x28u, m + 0x58u, m + 0x64u) + 0x70u;
    }
    w32(MODEL_NEXT, 0); w32(MODELS_USED, 0);
}
