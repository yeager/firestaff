/* Inspect the same static DM1 item imports as the CPU and GL renderers.
 * This is a geometry audit, independent of placement and live media. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_creature_transform.h"
#include "dm1_v1_viewport_floor_ceiling_items_pc34_compat.h"
#include "../src/dm1/dm1_v1_object_aspects_pc34.inc"

#include <stdio.h>
#include <stdlib.h>

enum { MAX_BINDINGS = 2*180+1 };
static const DM1ModernItemImport *seen[MAX_BINDINGS];
static unsigned count;

static int in_range(float x)
{
    return isfinite(x) && x >= 0 && x <= 1;
}

static int unit(float x, float y, float z)
{
    return fabsf(x*x+y*y+z*z-1.0f) <= 0.01f;
}

static int degenerate(const DM1ModernCreatureMesh *m, unsigned i)
{
    const DM1ModernCreatureVertex *a = &m->vertices[m->indices[i]];
    const DM1ModernCreatureVertex *b = &m->vertices[m->indices[i+1]];
    const DM1ModernCreatureVertex *c = &m->vertices[m->indices[i+2]];
    double x = b->x-a->x, y = b->y-a->y, z = b->z-a->z;
    double u = c->x-a->x, v = c->y-a->y, w = c->z-a->z;
    return y*w == z*v && z*u == x*w && x*v == y*u;
}

/* Measure the surface the renderers draw. Its geometry owner is the
 * authored mesh, which several finishes can share. */
static void measure(const DM1ModernItemImport *asset, const DM1ModernItemImport *authored,
                    unsigned id)
{
    const DM1ModernCreatureMesh *m = asset->rest;
    unsigned bad_normals = 0, collapsed = 0, unused = 0;
    unsigned char used[DM1_MODERN_CREATURE_MAX_VERTICES] = {0};
    int colors = 1, response = 1, tint_changes = 0, finish_changes = 0;
    const DM1ModernCreatureSurface *first = &asset->surfaces[asset->corners[0]];
    float lo[3] = {INFINITY, INFINITY, INFINITY};
    float hi[3] = {-INFINITY, -INFINITY, -INFINITY};
    for (unsigned i = 0; i < m->indexCount; ++i) {
        const DM1ModernCreatureVertex *v = &m->vertices[m->indices[i]];
        const DM1ModernCreatureSurface *s = &asset->surfaces[asset->corners[i]];
        used[m->indices[i]] = 1;
        if (i%3 == 0) collapsed += degenerate(m, i);
        const float xyz[] = {v->x, v->y, v->z};
        for (unsigned c = 0; c < 3; ++c) {
            lo[c] = fminf(lo[c], xyz[c]);
            hi[c] = fmaxf(hi[c], xyz[c]);
            colors &= in_range(s->baseColor[c]);
            tint_changes |= fabsf(s->baseColor[c]-first->baseColor[c]) > 0.01f;
        }
        response &= in_range(s->roughness) && in_range(s->metallic);
        finish_changes |= fabsf(s->roughness-first->roughness) > 0.01f ||
                          fabsf(s->metallic-first->metallic) > 0.01f;
        /* Older imports have no corner normals and use vertex normals. */
        const float *n = s->normal;
        bad_normals += n[0] || n[1] || n[2] ? !unit(n[0],n[1],n[2]) :
                                               !unit(v->nx,v->ny,v->nz);
    }
    for (unsigned i = 0; i < m->vertexCount; ++i) unused += !used[i];
    int volume = hi[0] > lo[0] && hi[1] > lo[1] && hi[2] > lo[2];
    unsigned geometry = id;
    for (unsigned i = 0; i < id; ++i)
        if (seen[i]->rest == authored->rest) { geometry = i; break; }
    printf("{\"asset\":%u,\"geometry\":%u,\"vertices\":%u,\"faces\":%u,"
           "\"unused\":%u,\"collapsed\":%u,\"extent\":%d,\"bad_normals\":%u,"
           "\"colors\":%d,\"response\":%d,\"tint_changes\":%d,\"finish_changes\":%d}\n",
           id, geometry, m->vertexCount, m->indexCount/3, unused, collapsed,
           volume, bad_normals, colors, response, tint_changes, finish_changes);
}

static int stable(const DM1ModernItemImport *asset, Dm1ModernPrimitive p)
{
    /* Match draw_creature_mesh's static item orientation handoff. */
    p.height = 1.8f;
    const DM1ModernCreatureMesh *m = asset->rest;
    for (unsigned heading = 0; heading < 4; ++heading) {
        p.sourceCreatureFacing = p.sourceItemFacing = heading;
        p.sourceItemCompassDirection = heading;
        Dm1ModernPrimitive other = p;
        other.creaturePhase = 1.57079633f;
        other.creatureAttack = 1;
        if (dm1_modern_item_pose(&other) != asset) return 0;
        for (unsigned i = 0; i < m->vertexCount; ++i) {
            float a[3], b[3], na[3], nb[3];
            dm1_creature_transform(&p, m->vertices+i, 1, a, na);
            dm1_creature_transform(&other, m->vertices+i, 1, b, nb);
            for (unsigned c = 0; c < 3; ++c)
                if (!isfinite(a[c]) || a[c] != b[c] || na[c] != nb[c]) return 0;
        }
    }
    if (p.sourceItemType == THING_TYPE_JUNK && p.sourceItemSubtype == 0 &&
        p.sourceItemDisplayTilt) {
        /* The display compass is a static case with a direction-sensitive needle. */
        int moved = 0;
        for (unsigned i = 0; i < m->vertexCount; ++i) {
            float a[3], b[3], normal[3];
            p.sourceItemCompassDirection = 0;
            dm1_creature_transform(&p, m->vertices+i, 1, a, normal);
            p.sourceItemCompassDirection = 2;
            dm1_creature_transform(&p, m->vertices+i, 1, b, normal);
            for (unsigned c = 0; c < 3; ++c) {
                if (a[c] == b[c]) continue;
                if (m->vertices[i].material != 2) return 0;
                moved = 1;
            }
        }
        if (!moved) return 0;
    }
    return 1;
}

static void record(Dm1ModernPrimitive p, unsigned subtype, const char *role,
                   unsigned graphic, const DM1ModernItemImport *asset)
{
    if (!asset) return;
    if (!dm1_modern_item_import_valid(asset) || count >= MAX_BINDINGS) {
        fprintf(stderr, "Invalid import %u/%u %s\n", p.sourceItemType, p.sourceItemSubtype, role);
        exit(1);
    }
    unsigned id = 0;
    while (id < count && seen[id] != asset) ++id;
    if (id == count) {
        seen[count++] = asset;
        const DM1ModernItemImport *drawn = dm1_modern_item_pose(&p) == asset ?
            dm1_modern_item_drawn_pose(&p) :
            dm1_modern_worn_item(p.sourceItemType, p.sourceItemSubtype, 0, asset);
        measure(drawn, asset, id);
    }
    printf("{\"binding\":%u,\"type\":%u,\"subtype\":%u,\"role\":\"%s\","
           "\"graphic\":%u,\"resolved\":%d,\"stable\":%d}\n",
           id, (unsigned)p.sourceItemType, subtype, role, graphic,
           dm1_modern_item_pose(&p) == asset, stable(asset, p));
}

int main(void)
{
    /* F7019 and G0237 enumerate 180 PC34 object identities. */
    for (unsigned t = THING_TYPE_WEAPON; t <= THING_TYPE_JUNK; ++t) {
        for (unsigned s = 0; s <= DUNGEON_ARMOUR_TYPE_MAX; ++s) {
            unsigned graphic = dm1_item_sprite_index(t, s);
            if (!graphic) continue;
            Dm1ModernPrimitive p = {0};
            p.kind = DM1_MODERN_ITEM;
            p.sourceItemMesh = 1;
            p.sourceItemType = t;
            p.sourceItemSubtype = s;
            p.sourceItemDisplayTilt = 1;
            const DM1ModernItemImport *display = dm1_modern_item_import_checked(t,s);
            record(p, s, "display", graphic, display);
            if (t == THING_TYPE_ARMOUR)
                p.sourceItemSubtype = dm1_modern_folded_twin((int)graphic, s);
            p.sourceItemDisplayTilt = t == THING_TYPE_ARMOUR && s == 3 ?
                DM1_MODERN_SANDAL_FLOOR_TILT :
                (t == THING_TYPE_JUNK && dm1_modern_floor_find_icon(s) >= 0);
            if (t == THING_TYPE_ARMOUR && dm1_modern_floor_armour_import(s))
                p.sourceItemDisplayTilt = DM1_MODERN_SCAN_FLOOR_TILT;
            p.sourceItemGreavesFloor = t == THING_TYPE_ARMOUR && (s == 41 || s == 46 || s == 51);
            const DM1ModernItemImport *floor = dm1_modern_item_pose(&p);
            record(p, s, "floor", graphic, floor);
            if (!display && !floor)
                printf("{\"missing\":[%u,%u,%u]}\n", t,s,graphic);
        }
    }
    /* G272 is a fixture with a wall visibility mask, outside G0237. */
    Dm1ModernPrimitive ring = {0};
    unsigned char mask[4] = {255,255,255,255};
    ring.sourceWallRing = ring.sourceItemMesh = 1;
    ring.kind = DM1_MODERN_ITEM;
    ring.materialId = 12;
    if (dm1_modern_item_pose(&ring)) return 1;
    ring.sourceVisibility.rgba8 = mask;
    record(ring, 0, "wall", 272, dm1_modern_item_pose(&ring));
    return ferror(stdout) ? 1 : 0;
}
