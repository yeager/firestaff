#include "csb_v22_shared_creature.h"
#include "dm1_modern_creature_mesh.h"
#include "csb_v22_ant_man.inc"
#include "csb_v22_couatl_profile.inc"
#include "csb_v22_dragon_attack.inc"
#include "csb_v22_flying_eye.inc"
#include "csb_v22_giggler_profile.inc"
#include "csb_v22_grey_lord.inc"
#include "csb_v22_hellhound.inc"
#include "csb_v22_lord_chaos_profile.inc"
#include "csb_v22_lord_chaos_strike.inc"
#include "csb_v22_muncher.inc"
#include "csb_v22_oitu_profile.inc"
#include "csb_v22_oitu_stance.inc"
#include "csb_v22_rive_idle.inc"
#include "csb_v22_rive_burst.inc"
#include "csb_v22_scorpion_profile.inc"
#include "csb_v22_slime_devil.inc"
#include "csb_v22_viper_demon.inc"
#include "csb_v22_vexirk_cast.inc"
#include "csb_v22_worm_front.inc"
#include "csb_v22_worm_rear.inc"
#include "csb_v22_worm_strike.inc"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* F31 front heights and DAC indices for body, accent, dark and light.
 * The models are shared, while these colors follow the active CSB map. */
static const struct {
    int type, height;
    uint8_t colors[4];
} shared_creatures[CSB_V22_SHARED_CREATURE_COUNT] = {
    {0, 84, {9,5,0,15}}, {1, 64, {7,6,10,0}},
    {2, 48, {4,14,0,15}}, {3, 61, {9,10,0,8}},
    {4, 64, {0,12,8,11}}, {6, 60, {3,6,6,11}},
    {7, 43, {1,12,0,13}}, {8, 93, {13,15,0,8}},
    {11, 80, {0,12,5,8}},
    {13, 96, {6,14,0,4}},
    {14, 49, {1,8,0,11}}, {15, 59, {10,5,0,15}},
    {16, 80, {9,10,0,14}}, {17, 34, {3,5,0,8}},
    {20, 80, {9,14,10,15}},
    {21, 77, {10,9,0,2}}, {22, 87, {5,3,12,0}},
    {23, 97, {12,1,0,9}}, {24, 94, {9,15,0,11}},
    {26, 90, {13,2,0,15}}
};

int csb_v22_shared_creature_index(int type)
{
    for (int i = 0; i < CSB_V22_SHARED_CREATURE_COUNT; ++i)
        if (shared_creatures[i].type == type) return i;
    return -1;
}

typedef struct {
    const float (*points)[6];
    const unsigned short (*indices)[4];
    size_t faces;
} CSB_SlotMesh;

#define SLOT_MESH(name) {name##_points, name##_faces, sizeof(name##_faces) / sizeof(name##_faces[0])}

/* ReDMCSB DUNVIEW.C G0219:1628 and DEFS.H:2392 give the Slime
 * Devil G588/589. DUNGEON.C G0243:675 (0xA625) and F0115:5321-5346
 * allow the raised hands and open mouth from every direction. */
static const CSB_SlotMesh slime_devil[] = {
    SLOT_MESH(slime_devil), SLOT_MESH(slime_devil_attack)
};

/* ReDMCSB DUNVIEW.C G0219:1630 and DEFS.H:2392 select G594-595.
 * F0115:5321-5346 and DUNGEON.C G0243:682 (0xB225) select a
 * single frontal view and attack. G595 has one clear bottom row. */
static const CSB_SlotMesh flying_eye[] = {
    SLOT_MESH(flying_eye), SLOT_MESH(flying_eye_attack)
};

/* ReDMCSB DEFS.H:2392 and DUNVIEW.C G0219:1635, F0115:5315-5394
 * select M618+23 for C08 at rest. F31E/J G607 is 64x13 with only
 * 61 white and 11 grey pixels. F0115:5337 selects G608 in attack.
 * F31 G608 has four yellow eyes around a white-edged black fissure.
 * DUNGEON.C G0243:691 sets GraphicInfo 0x5225. Neither pose has a
 * side or rear view (F0115:5321-5331). The viewport still applies
 * the explicit mirror bit for both poses (F0115:5466-5468). */
static const CSB_SlotMesh rive[] = {SLOT_MESH(rive), SLOT_MESH(rive_burst)};

/* G0219:1644 and M618+55 give G639-642, three jaws and a hooked
 * tail in CSB rather than the DM1 Giant Wasp. G0243:711 (0xF23D)
 * selects these poses. DUNVIEW.C F0115:5321-5346 gives G641 priority
 * over G642 at delta zero. The viewport handles F0115:5465-5468. */
static const CSB_SlotMesh muncher[] = {
    SLOT_MESH(muncher), SLOT_MESH(muncher_walk),
    SLOT_MESH(muncher_back), SLOT_MESH(muncher_attack)
};

/* ReDMCSB DUNVIEW.C G0219:1643 identifies C16 as Ant Man in CSB.
 * M618+51 through +54 show an antennate head and a descending club.
 * G0243:710 (0xA038) allows side and attack reflection only. */
static const CSB_SlotMesh ant_man[] = {
    SLOT_MESH(ant_man), SLOT_MESH(ant_man_walk),
    SLOT_MESH(ant_man_rear), SLOT_MESH(ant_man_attack)
};

/* ReDMCSB DUNVIEW.C G0219:1631 identifies C04 as Hellhound in CSB.
 * M618+12 through +15 have a dark coat, a side view 109 pixels wide
 * and a fire jet. G0243:683 (0xA3B8) reflects the side and attack. */
static const CSB_SlotMesh hellhound[] = {
    SLOT_MESH(hellhound), SLOT_MESH(hellhound_walk),
    SLOT_MESH(hellhound_rear), SLOT_MESH(hellhound_attack)
};

/* G0219:1649 and M618+73 give G657-660. The CSB Demon has a
 * coiled lower body and spiked tail. G0243:722 gives 0x53BD. */
static const CSB_SlotMesh viper_demon[] = {
    SLOT_MESH(viper_demon), SLOT_MESH(viper_demon_walk),
    SLOT_MESH(viper_demon_rear), SLOT_MESH(viper_demon_attack)
};

static int slot_mesh_build(const CSB_SlotMesh *mesh, int type, float *vertices,
                           size_t capacity, int *vertex_count)
{
    int rows = type == 3 || type == 16 || type == 22 ? 3 : 2;
    size_t faces = mesh->faces;
    if (faces * 3u > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        capacity < faces * 3u * 8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        const unsigned short *face = mesh->indices[i];
        for (int j = 0; j < 3; ++j) {
            const float *v = mesh->points[face[j]];
            float *out = vertices + (i*3u + j)*8u;
            out[0] = v[0];
            out[1] = v[1];
            out[2] = v[2];
            out[3] = ((face[3] % 4) + 0.5f) * 0.25f;
            out[4] = (face[3] / 4 + 0.5f) / rows;
            if (type == 1) {
                out[3] += v[0] * 0.32f;
                out[4] += (0.36f - v[1]) * 0.60f;
            } else if (type == 3) {
                out[3] += v[0] * 0.32f;
                out[4] += (0.335f - v[1]) * 0.44f;
            } else if (type == 4) {
                /* Leave a margin even across the 109-pixel G597 side. */
                out[3] += v[0] * 0.18f;
                out[4] += (0.35f - v[1]) * 0.57f;
            } else if (type == 22 && mesh == viper_demon) {
                /* G657 uses both sides of the sculpt. Here face[3]
                 * selects a projection, not a material slot. */
                const float unit = 0.9f/82;
                out[3] = (48 + face[3]*288 + 3*(32+v[0]/unit))/576;
                out[4] = (61 + 3*(87-v[1]/unit))/384;
            } else if (type == 22) {
                out[3] += v[0] * 0.32f;
                out[4] += (0.495f - v[1]) * 0.298f;
            } else if (type == 14) {
                /* G630's discharge straddles the open hands. */
                out[2] += 10*0.9f/82;
            } else if (type == 16) {
                /* C16 uses a local projection within each material tile.
                 * Keep the outer pixels free for filtering. */
                out[3] += v[0] * 0.25f;
                out[4] += (0.44f - v[1]) / 3;
            }
            out[5] = v[3];
            out[6] = v[4];
            out[7] = v[5];
        }
    }
    *vertex_count = (int)(faces * 3u);
    return 1;
}

static int rebuild_part_normals(DM1ModernCreatureMesh *mesh, unsigned begin, unsigned end,
                                unsigned start, unsigned limit)
{
    if (end > mesh->vertexCount || limit > mesh->indexCount || (limit-start)%3)
        return 0;
    for (unsigned i = start; i < limit; ++i)
        if (mesh->indices[i] < begin || mesh->indices[i] >= end) return 0;
    /* Rebuild area-weighted normals on the moved Bob parts.
     * Each part has its own indices. */
    for (unsigned i = begin; i < end; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        v->nx = v->ny = v->nz = 0;
    }
    for (unsigned i = start; i < limit; i += 3) {
        unsigned first = mesh->indices[i];
        DM1ModernCreatureVertex *a = mesh->vertices + first;
        DM1ModernCreatureVertex *b = mesh->vertices + mesh->indices[i+1];
        DM1ModernCreatureVertex *c = mesh->vertices + mesh->indices[i+2];
        float x = (b->y-a->y)*(c->z-a->z) - (b->z-a->z)*(c->y-a->y);
        float y = (b->z-a->z)*(c->x-a->x) - (b->x-a->x)*(c->z-a->z);
        float z = (b->x-a->x)*(c->y-a->y) - (b->y-a->y)*(c->x-a->x);
        for (int j = 0; j < 3; ++j) {
            DM1ModernCreatureVertex *v = mesh->vertices + mesh->indices[i+j];
            v->nx += x;
            v->ny += y;
            v->nz += z;
        }
    }
    for (unsigned i = begin; i < end; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        float len = sqrtf(v->nx*v->nx + v->ny*v->ny + v->nz*v->nz);
        if (!(len > 0)) return 0;
        v->nx /= len;
        v->ny /= len;
        v->nz /= len;
    }
    return 1;
}

/* The shared 13-couatl.pipe profile is the s=-1 sample. Part offsets
 * follow tools/bake_dm1_bob_creatures.py. Each wing has a spar, five
 * vanes and seven coverts. Move the entire assembly about its root. */
static int couatl_joint(unsigned i)
{
    if (i < 2183) return -1;
    if (i < 2303) return i >= 2243; /* wings */
    if (i < 2383) return i >= 2343; /* spars */
    if (i < 2623) return i >= 2503; /* vanes */
    if (i < 2674) return 2;         /* forked fin */
    if (i < 2782) return -1;        /* teeth and lips */
    return i >= 3020;               /* coverts */
}

/* ReDMCSB DUNVIEW.C G0219:1640, F0115:5313-5331,5356-5359,
 * 5387-5394,5465-5468 and DUNGEON.C G0243:706 give G623 for the
 * resting front, G624 for the profile and G625 for the rear even
 * with the attack bit set. G626 bites only at delta two and leaves
 * five rows for the painted shadow. Only the rear uses all 96 rows.
 * Turn its X and Z axes to read Bob's offsets in view coordinates. */
static int couatl_pose(DM1ModernCreatureMesh *mesh, float centre, float width,
                       int delta, int attack)
{
    const int side = delta == 3, rear = delta == 0;
    const float sign = rear ? -1 : 1;
    const float columns = side ? 111 : 64, rows = rear ? 96 : side ? 88 : attack ? 85 : 87;
    const float column = width/columns, row = 1.8f/rows, depth = 1.8f/96;
    const float (*sections)[3] = rear ? couatl_rear_sections :
                                 side ? couatl_sections :
                                 attack ? couatl_bite_sections : couatl_front_sections;
    const float (*joints)[2][4] = rear ? couatl_rear_joints :
                                  side ? couatl_joints :
                                  attack ? couatl_bite_joints : couatl_front_joints;
    if (mesh->vertexCount != 3258 || mesh->indexCount != 18876) return 0;
    for (unsigned i = 0; i < DM1_MODERN_COUATL_COIL; i += 16) {
        const float *k = sections[i/16];
        DM1ModernCreatureVertex *ring = mesh->vertices + i;
        float x = 0, y = 0, z = 0;
        for (int j = 0; j < 16; ++j) {
            x += ring[j].x;
            y += ring[j].y;
            z += ring[j].z;
        }
        for (int j = 0; j < 16; ++j) {
            ring[j].x += (ring[j].x - x/16)*(k[2]-1);
            ring[j].y += (ring[j].y - y/16)*(k[2]-1) - k[1]*row;
            ring[j].z += (ring[j].z - z/16)*(k[2]-1) + (side ? k[0]*column : 0);
            if (!side) ring[j].x += sign*k[0]*column;
        }
    }
    for (unsigned i = DM1_MODERN_COUATL_COIL; i < mesh->vertexCount; ++i) {
        int joint = couatl_joint(i);
        if (side && joint < 0) {
            /* G624 keeps the closed mouth behind the lips. The
             * socket follows the eye, the palate follows the snout. */
            if (i < 1127) joint = 8; /* tongue and fork */
            else if (i < 1211) joint = 9; /* eyes */
            else if (i >= 1727 && i < 1811) joint = 6; /* sockets */
            else if (i < 1339 || (i >= 2674 && i < 2722)) joint = 7;
            else if (i >= 1811 && i < 1895) joint = 4; /* nostrils */
            else if ((i >= 1895 && i < 2057) || (i >= 2141 && i < 2183)) joint = 5;
            else if ((i >= 1501 && i < 1663) || (i >= 2099 && i < 2141) ||
                     i >= 2722) joint = 3;
            else continue;
        } else if (joint < 0) {
            /* Both frontal poses use separate tongue and fork pieces. */
            joint = rear ? 3 : i < 1082 ? 4 : i < 1127 ? 5 : 3;
            if (!rear && !attack) {
                if ((i >= 1211 && i < 1339) || (i >= 2674 && i < 2722)) joint = 6;
                else if (i >= 1895 && i < 2057) joint = 7; /* lower jaw */
                else if (i >= 1501 && i < 1663) joint = 8; /* snout */
                else if (i >= 1127 && i < 1211) joint = i < 1169 ? 9 : 10; /* eyes */
                else if (i >= 2722 && i < 2782) joint = i < 2752 ? 11 : 12; /* lips */
            }
            if (attack && i >= 1211 && i < 1259) joint = 6; /* upper fangs */
            if (attack && i >= 1307 && i < 1339) joint = 7; /* lower teeth */
            if (attack && i >= 2088 && i < 2099) joint = 8; /* throat */
        }
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        float *axis = side ? &v->z : &v->x;
        float x = columns*0.5f + (sign*(*axis)-centre)/column, y = rows - v->y/row;
        float z = (side ? -v->x : sign*v->z)/depth;
        /* G625 fans out the end rings of the fork below its shared web. */
        if (rear && joint == 2 && y > 93) joint = 4;
        const float *a = joints[joint][0], *b = joints[joint][1];
        *axis += sign*column*(a[0]*x + a[1]*y + a[2]*z + a[3]);
        v->y -= row*(b[0]*x + b[1]*y + b[2]*z + b[3]);
        if (side) v->x *= couatl_depth[joint];
        else if (!rear && !attack) v->z += depth*couatl_front_depth[joint];
    }
    return rebuild_part_normals(mesh, 0, mesh->vertexCount, 0, mesh->indexCount);
}

/* F31E/J G625 exposes the dark back, the yellow turn low on the
 * left and cyan wing vanes bordered in blue. Keep the bands attached
 * to the 16-point rings of 13-couatl.pipe as the spine turns. */
static unsigned couatl_rear_slot(unsigned i, const DM1ModernCreatureVertex *v)
{
    if (i < DM1_MODERN_COUATL_COIL) {
        const unsigned ring = i/16, scale = i%16, band = (2*ring + scale)%7;
        if (ring >= 7 && ring <= 12 && (scale < 4 || scale >= 14))
            return scale == 14 || !(ring%3) ? 10 : 7;
        /* Small grey scales at the upper bend and on the neck. */
        if (ring == 48 && scale == 13) return 12;
        if ((ring == 49 || ring == 50) && (scale == 12 || scale == 3)) return 13;
        if ((ring == 54 || ring == 60) && scale == 14) return 11;
        if (ring >= 20) {
            if ((scale == 2 || scale == 11) && v->nz > -0.7f) return 9;
            if (band == 2 || band == 4 || band == 6 ||
                ((scale == 6 || scale >= 14) && band != 1)) return 2;
        }
        return !band ? 9 : band == 1 && !(ring%3) ? 8 : 0;
    }
    if (i < 2183) return v->ny < -0.85f ? 7 : 9;
    if (i < 2303) {
        unsigned edge = (i - 2183)%12;
        if (i < 2243) {
            if (v->nx > 0.76f && v->ny > 0.1f) return 0;
            return !edge || edge == 11 || v->nx < -0.16f ? 1 : 3;
        }
        if (v->nx < -0.3f && edge >= 8) return 0;
        return edge <= 5 || v->nx > 0.65f ? 1 : 3;
    }
    if (i < 2383) return 0; /* spars */
    if (i < 2623) return 3; /* vanes */
    if (i < 2674) return v->ny < -0.77f ? 1 : 3; /* fork */
    if (i < 2782) return 9;
    return 1; /* coverts */
}

/* G625 has a tapering green ray and a pair of blue chevrons.
 * Measure up from the bottom of the fin in native pixels. */
static void couatl_fin_ink(float x, float y, const uint8_t palette[16][3], uint8_t *rgb)
{
    float stem = fmaxf(0, y - 5);
    float d = fabsf(x - 0.5f + 0.019f*stem*stem);
    float rib = fminf(0.35f + 0.055f*y - d, y - 4.1f);
    float mark = fminf(0.75f - fabsf(d - 4.2f - 0.084f*(7-y)*(7-y)),
                       6.8f - y - 0.5f*fabsf(d - 4.2f));
    float edge = fmaxf(mark, 3.2f - 0.19f*d - y);
    float green = fminf(1, fmaxf(0, 0.5f + 1.8f*rib));
    float blue = fminf(1, fmaxf(0, 0.5f + 1.6f*edge));
    for (int c = 0; c < 3; ++c) {
        float cyan = palette[4][c]*(1-green) + palette[6][c]*green;
        rgb[c] = (uint8_t)((cyan*(1-blue) + palette[14][c]*blue)*(255.0f/63.0f));
    }
}

/* G624 shows two gold arcs, one under the wings and the shorter one
 * on the low loop. Between them the black bands turn with the spine.
 * Each section of the shared Bob tube has sixteen samples. */
static unsigned couatl_profile_scale(unsigned ring, unsigned edge)
{
    /* G624's black bands cross the descending coil between the green
     * scales. The three-ring spacing follows the turn of the Bob tube. */
    if (ring >= 26 && ring <= 42 && ring % 3 == 2 && edge == 6) return 2;
    if (ring >= 47 && edge >= (ring >= 52 && ring <= 56 ? 5u : 6u) && edge <= 10)
        return ring % 4 == 0 ? 10 : 7;
    if (ring >= 16 && ring <= 25 && edge >= (ring < 19 ? 8u : 9u) && edge <= 14)
        return ring % 5 == 0 ? 10 : 7;

    /* The outer bend darkens into a stripe with a scalloped edge.
     * Light green scales follow the inner edge. */
    unsigned phase = ring % 6;
    if (ring >= 28 && ring < 50) {
        if (ring >= 32 && edge <= (phase < 3 ? 3u : 4u))
            return edge == 2 && phase < 2 ? 9 : 2;
        if (ring >= 37 && edge == 5 && phase == 4) return 11;
        if (edge == 5 && phase < 2) return 8;
        if (edge == 8 || (edge == 7 && phase < 2)) return 9;
    } else if (ring < 28) {
        if (ring >= 20 && ring <= 24 && edge == 7 && !(ring % 2)) return 11;
        if (edge == 6 && phase < 3) return 8;
        if (edge == 5 || (ring < 16 && edge < 3)) return 2;
    } else if (ring == 57 || ring == 58) {
        return edge == 3 ? 8 : 9;
    }
    return 0;
}

/* Bob part boundaries are checked by bake_dm1_bob_creatures.py for
 * 13-couatl.pipe. Keep each triangle inside one CSB palette tile. */
static unsigned couatl_slot(const DM1ModernCreatureMesh *mesh, unsigned i,
                            int delta, int attack)
{
    const unsigned index = mesh->indices[i];
    const DM1ModernCreatureVertex *v = &mesh->vertices[index];
    if (delta == 0) return couatl_rear_slot(index, v);
    const int front = delta == 2 && !attack;
    if (index < DM1_MODERN_COUATL_COIL) {
        /* G626 turns the gold belly towards the party on the rising
         * arch. The returning loop keeps its green scales. */
        const unsigned ring = index / 16;
        if (delta == 3) return couatl_profile_scale(ring, index % 16);
        int raised = attack && ring >= 25 && ring < 56;
        float underside = -0.86f;
        if (front) {
            /* The gold bands in G623 widen on the low loop and at
             * the far elbow. The arch above the wings stays green. */
            underside = -0.61f;
            if (ring >= 47) underside = -1;
            else if (ring >= 42 || (ring >= 21 && ring < 36)) underside = -0.18f;
            else if (ring >= 15 && ring < 21) underside = -0.4f;
        }
        if (raised ? v->nz > 0.64f : v->ny < underside)
            return ring % 3 == 0 ? 10 : 7;
        unsigned patch = (ring + index%16/2) % 6;
        /* G623 has 58 grey marks on the scales. */
        if (front && patch == 2 && !(ring % 2)) return 11;
        return patch == 0 ? 9 : patch == 1 && ring%2 ? 8 : 0;
    }
    if (delta == 3) {
        /* The two white glints frame a dark pupil in G624. The lower
         * jaw is dark green. A grey cheek borders the brown lip. */
        if (index >= 1895 && index < 2057) return v->ny < -0.7f ? 2 : 9;
        if (index >= 2722 && index < 2782) {
            unsigned ridge = (index-2722)%30;
            if (ridge >= 18 && ridge < 24 && v->ny < -0.3f) return 5;
            if (ridge < 12 && v->ny < 0.7f) return 11;
        }
        if (index >= 1663 && index < 1727) return v->ny > 0 ? 0 : 9;
    }
    if (index < 1127) return delta == 2 ? 6 : 2; /* forked tongue */
    if (index < 1339 || (index >= 2674 && index < 2722)) return 4;
    if (attack) {
        /* G626 has dark grey cheeks, grey edges on both green brow
         * shields and a brown rim around a recessed black throat. */
        if (index < 1501) return v->nz > 0.1f ? 13 : 9;
        /* The underside of the open muzzle continues the palate. */
        if (index < 1663 && v->ny < -0.5f) return 5;
        if (index >= 1663 && index < 1727) {
            unsigned ridge = (index-1663)%32;
            if (ridge >= 8 && ridge < 17 && v->ny < -0.5f) return 11;
            return ridge < 24 ? 9 : 0;
        }
        if (index >= 1895 && index < 2057) return v->ny < -0.5f ? 9 : 0;
        if (index >= 2057 && index < 2088)
            return v->ny > 0.4f ? 10 : 5;
        if (index >= 2099 && index < 2183) return v->nz > 0.7f ? 10 : 5;
        if (index >= 2183 && index < 2303) {
            /* The inner two edges of each wing are green. */
            unsigned edge = (index-2183)%12;
            if (index >= 2243) edge = (17-edge)%12;
            if (edge < 2) return 0;
            return edge == 2 && v->ny < 0 ? 1 : 3;
        }
    }
    if (v->material == 3) return front ? 9 : 7;
    if (v->material != 1) return v->material;
    /* G624 shows the blue face of the near wing and the cyan face
     * of the far wing. The leading ridges are green. */
    if (delta == 3) {
        int joint = couatl_joint(index);
        if (joint == 2) return v->ny > 0.3f ? 1 : 3;
        if (index >= 2183 && index < 2303 && v->ny > (joint ? 0.65f : 0.1f))
            return 0;
        return joint == 1 && v->ny > -0.3f ? 3 : 1;
    }
    /* G623 banks the right wing towards us. G626 shows
     * the cyan upper surfaces with a narrow blue trailing edge. */
    if (index >= 2623 && index < 2674) return 3;
    if (front) {
        /* Each of the two wing tubes has five 12-point rings. A green
         * leading edge and a cyan fold border the raised blue wing. */
        if (index >= 2183 && index < 2243) return v->nx < -0.55f ? 1 : 3;
        if (index >= 2243 && index < 2303) {
            unsigned edge = (index - 2243) % 12;
            return !edge ? 0 : edge == 11 ? 3 : 1;
        }
        if (index >= 2383 && index < 2623) return index < 2503 ? 0 : 3;
        return v->x > 0 ? 1 : 3;
    }
    if (index >= 2383 && index < 2623 && (index-2383)%24 >= 16) return 1;
    if (attack) return index >= 2782 && (index-2782)%34 < 17 ? 1 : 3;
    return index >= 2383 && index < 2623 ? 1 : 3;
}

/* ReDMCSB DUNVIEW.C G0219:1627, F0115:5313-5343,5356-5359,
 * 5387-5394,5465-5468 and DUNGEON.C G0243:673 select G584 or the
 * G587 strike at delta two, G585 for both sides and G586 at delta
 * zero even during an attack. Only the side pose uses Z/Y instead
 * of X/Y. The viewport handles reflection, including the strike. */
static void scorpion_joint(const ScorpionJoint *joint, float *axis, float *normal,
                           DM1ModernCreatureVertex *v)
{
    const float *h = joint->h, *y = joint->y;
    const float det = h[0]*y[1] - h[1]*y[0];
    const float p = *axis, n = *normal;
    *axis = h[0]*p + h[1]*v->y + h[2];
    v->y = y[0]*p + y[1]*v->y + y[2];
    /* Inverse transpose of the joint transform. */
    *normal = (y[1]*n - y[0]*v->ny)/det;
    v->ny = (h[0]*v->ny - h[1]*n)/det;
}

/* DUNVIEW.C G0219:1627 and M618 select F31E/J G584..587. The shared
 * 00-giant-scorpion.pipe rig has four pairs of legs starting at 947,
 * arms at 1689, pincers at 1873 and six tail plates at 2329.
 * Pose in the rig's local axes before turning the model. */
static void scorpion_pose(DM1ModernCreatureMesh *mesh, int delta, int attack)
{
    const int side = delta == 3, rear = delta == 0;
    float left = INFINITY, right = -INFINITY, back = INFINITY, front = -INFINITY;
    const ScorpionJoint *joint = side ? scorpion_profile : rear ? scorpion_rear :
                                 attack ? scorpion_strike : scorpion_front;
    float top = -INFINITY, bottom = INFINITY;
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = &mesh->vertices[i];
        if (i == joint->end) ++joint;
        if (side) scorpion_joint(joint, &v->z, &v->nz, v);
        else scorpion_joint(joint, &v->x, &v->nx, v);
        top = fmaxf(top, v->y);
        bottom = fminf(bottom, v->y);
        left = fminf(left, v->x);
        right = fmaxf(right, v->x);
        back = fminf(back, v->z);
        front = fmaxf(front, v->z);
    }
    /* DUNGEON.C G0243:673 gives C00 one full square. Keep the legs,
     * tail and both claw tips clear of neighboring walls. */
    const float sx = 0.98f/(right-left), sz = 0.98f/(front-back);
    const float sy = (0.9f/82)*(attack ? 83 : rear ? 70 : 84)/(top-bottom);
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = &mesh->vertices[i];
        v->x = (v->x - (left+right)*0.5f)*sx;
        v->y = (v->y - bottom)*sy;
        v->z = (v->z - (back+front)*0.5f)*sz;
        v->nx /= sx;
        v->ny /= sy;
        v->nz /= sz;
    }
}

/* G603/604 show the same dome above a moving root fan. Keep the shared
 * Tripo offsets and Bob attack rig. Open the yellow collar to columns
 * 10..47 and move the crown over its centre, near column 28. */
static void screamer_pose(DM1ModernCreatureMesh *mesh)
{
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = &mesh->vertices[i];
        if (v->material == 3) {
            v->x *= 1.14f;
            v->z *= 1.14f;
            v->y = 1.22f + (v->y - 1.22f)*1.14f;
            v->x -= 0.045f;
        } else if (v->material) {
            v->x -= 0.06f;
        } else {
            /* The roots branch out below row 41. Broaden the bend
             * without moving the leading root tip off the floor. */
            float t = v->y/0.55f;
            if (t >= 1) continue;
            float width = 1 + 0.28f*sinf(3.14159265f*t);
            float slope = (0.28f*3.14159265f/0.55f)*cosf(3.14159265f*t);
            v->nx /= width;
            v->ny -= slope*v->x*v->nx;
            v->x *= width;
        }
    }
}

/* G661 and G664 show the two crown points above the torn mantle.
 * Adjust only the local copy of 23-lord-chaos.pipe. Each dark fray
 * or wisp has 48 points. accent_crown starts at its left tip. */
static void chaos_front(DM1ModernCreatureMesh *mesh, int attack)
{
    const DM1ModernCreatureVertex tip = mesh->vertices[2438];
    const float bend = (1.8f - tip.y - 0.05f)/(tip.x*tip.x);
    for (unsigned i = 442; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = &mesh->vertices[i];
        if (i < 644 && v->y > 1) {
            v->y = 1 + (v->y - 1)*0.90f;
            v->ny /= 0.90f;
        } else if ((i >= 980 && i < 1028) || (i >= 1508 && i < 1604)) {
            v->y -= (i >= 1556 ? 0.28f : 0.14f)*(attack ? 0.65f : 1);
        } else if (i >= 2438 && i < 2530) {
            /* Apply the inverse transpose to the normals. */
            v->y += 0.05f + bend*v->x*v->x;
            v->nx = (v->nx - 2*bend*v->x*v->ny)/1.13f;
            v->x *= 1.13f;
        } else if (v->material == 3) {
            v->y += 0.029f;
        }
    }
}

/* G661, DUNVIEW.C G0219:1650 and F0115:5313-5331. Fit the shared
 * front folds in hundredths of a native pixel from the floor centre. */
static int chaos_welt_pose(DM1ModernCreatureMesh *mesh, float centre, float width)
{
    if (mesh->vertexCount != 2782 || mesh->indexCount != 15900) return 0;
    for (unsigned i = 2150; i < 2314; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        const int16_t *p = chaos_welts[i-2150];
        v->x = centre + width/5400*p[0];
        v->y = 1.8f/9700*p[1];
        v->z = 1.8f/9700*p[2];
    }
    return rebuild_part_normals(mesh, 2150, 2314, 12264, 13224);
}

/* G663, DUNVIEW.C G0219:1650 and F0115:5313-5331,5356-5359.
 * The rear silhouette is entirely black. The ten dark_mantle rings
 * bulge on alternate sides, and the two edges curl independently.
 * The rear view reverses X. Preserve the shared ring depths. */
static int chaos_rear(DM1ModernCreatureMesh *mesh, float width)
{
    const float column = width/64, row = 1.8f/96;
    if (mesh->vertexCount != 2782 || mesh->indexCount != 15900 || width <= 0)
        return 0;
    for (unsigned i = 443; i < 643; ++i) {
        const float *ring = chaos_rear_mantle[(i-443)/20];
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        v->x = ring[0]*v->x - ring[1]*column;
    }
    if (!rebuild_part_normals(mesh, 442, 644, 2640, 3840)) return 0;
    /* Each fray or wisp has four six-point rings in 23-lord-chaos.pipe.
     * Stretch and tilt about the first ring, carrying its normals along. */
    for (unsigned i = 0; i < 40; ++i) {
        const float *tip = chaos_rear_edges[i/2] + 2*(i%2);
        DM1ModernCreatureVertex *v = mesh->vertices + 644 + 24*i;
        float root = 0, slope = (i%2 ? 1 : -1)*tip[1]*row/column;
        for (unsigned j = 0; j < 6; ++j) root += v[j].x/6;
        for (unsigned j = 0; j < 24; ++j) {
            float reach = v[j].x - root;
            v[j].x += (tip[0]-1)*reach;
            v[j].y += slope*reach;
            v[j].nx = (v[j].nx - slope*v[j].ny)/tip[0];
        }
    }
    return 1;
}

/* G662, DUNVIEW.C G0219:1650 and F0115:5321-5324,5465-5468.
 * The crown points overlap in a strict side view. Turn the cowl,
 * cheek guards and eyes together towards the party. Use the existing
 * Bob part boundaries in 23-lord-chaos.pipe on the CSB copy only. */
static int chaos_profile(DM1ModernCreatureMesh *mesh, float centre, float width)
{
    const float column = width/64, row = 1.8f/94, depth = 1.8f/97;
    const unsigned last = sizeof(chaos_cloak)/sizeof(chaos_cloak[0])-1;
    const ChaosJoint *joint = chaos_mask;
    float left = INFINITY, right = -INFINITY;
    if (mesh->vertexCount != 2782 || mesh->indexCount != 15900) return 0;
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        float x = 32 + (v->z-centre)/column, y = 94 - v->y/row;
        if (i < 2396) {
            /* The hem still sets both horizontal limits. */
            unsigned k = 1;
            while (k < last && y > chaos_cloak[k][0]) ++k;
            const float *a = chaos_cloak[k-1], *b = chaos_cloak[k];
            float t = (y-a[0])/(b[0]-a[0]);
            float back = a[1]+t*(b[1]-a[1]), front = a[2]+t*(b[2]-a[2]);
            x += back + fminf(1, fmaxf(0, (x-6)/39))*(front-back);
            left = fminf(left, x);
            right = fmaxf(right, x);
            v->z = x;
        } else {
            if (i == joint->end) ++joint;
            const float *a = joint->x, *b = joint->y, *c = joint->z;
            float z = -v->x/depth;
            v->z = centre + column*(a[0]*x + a[1]*y + a[2]*z + a[3] - 32);
            v->y = row*(94 - (b[1]*y + b[2]*z + b[3] + joint->bend*z*z));
            v->x = -depth*(c[0]*x + c[2]*z + c[3]);
        }
    }
    if (!(right > left)) return 0;
    for (unsigned i = 0; i < 2396; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        float x = 64*(v->z-left)/(right-left);
        /* Sweep the two high frays away from the crown. The far
         * wisp follows the narrow black arc above the right point. */
        if ((i >= 980 && i < 1028) || (i >= 1556 && i < 1604)) x -= 4.5f;
        if ((i >= 1004 && i < 1028) || (i >= 1580 && i < 1604)) x -= 1.5f;
        if (i >= 442 && i < 644 && 94-v->y/row < 16) x -= 2;
        if (i >= 1076 && i < 1508) v->y += row*0.36f*(fabsf(v->x)/depth-15);
        if (i >= 1556 && i < 1580) {
            float reach = v->x/depth - 14.7f;
            x += 1.8f*reach;
            v->y -= row*0.12f*reach;
        }
        v->z = centre + column*(x-32);
    }
    return rebuild_part_normals(mesh, 0, mesh->vertexCount, 0, mesh->indexCount);
}

/* G664, DUNVIEW.C G0219:1650 and F0115:5321-5346. The four claws
 * fan out from a grey glove across the breast. The Bob guides use
 * thousandths of a native pixel relative to (29.5,40). */
static int chaos_strike(DM1ModernCreatureMesh *mesh, float centre, float width)
{
    const float column = width/59, row = 1.8f/95, depth = 1.8f/97;
    if (mesh->vertexCount != 2782 || mesh->indexCount != 15900) return 0;
    for (unsigned i = 1604; i < 2102; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        const int16_t *point;
        if (i < 1734) point = chaos_sleeve[i-1604];
        else if (i >= 1864 && i < 1898) point = chaos_cuff[i-1864];
        else if (i >= 2006) point = chaos_claws[i-2006];
        else if (i >= 1964) {
            /* Rotate the shared glove from its centre into the cuff. */
            float x = (v->x-centre)/column + 2.55f;
            float y = 57.62f - v->y/row;
            v->x = centre + column*(0.99f*x + 0.52f*y - 1.5f);
            v->y = row*(54.4f + 0.48f*x - 1.08f*y);
            v->z += depth*1.74f;
            continue;
        } else continue;
        v->x = centre + column*(point[0]*0.001f);
        v->y = row*(55 + point[1]*0.001f);
        v->z = depth*(point[2]*0.001f);
    }
    /* Only these disjoint parts move. Keep the shared normals on
     * the far arm and the existing CSB crown and eye adjustments. */
    return rebuild_part_normals(mesh, 1604, 1734, 9120, 9888) &&
           rebuild_part_normals(mesh, 1864, 1898, 10656, 10848) &&
           rebuild_part_normals(mesh, 1964, 2102, 11220, 11988);
}

/* G662's broad near cloak panel has three curved inked folds. The Bob
 * guides follow their centres in native columns and rows. Cubic tangents
 * keep the reconstructed creases continuous between the source landmarks. */
static float chaos_fold_column(unsigned fold, float row)
{
    const float (*p)[2] = chaos_profile_folds[fold];
    unsigned i = 0;
    while (i < 6 && row > p[i+1][0]) ++i;
    float span = p[i+1][0] - p[i][0];
    float t = fminf(1, fmaxf(0, (row-p[i][0])/span));
    unsigned a = i ? i-1 : i, b = i+2 < 8 ? i+2 : i+1;
    float m0 = (p[i+1][1]-p[a][1])/(p[i+1][0]-p[a][0])*span;
    float m1 = (p[b][1]-p[i][1])/(p[b][0]-p[i][0])*span;
    return (2*t*t*t-3*t*t+1)*p[i][1] + (t*t*t-2*t*t+t)*m0 +
           (-2*t*t*t+3*t*t)*p[i+1][1] + (t*t*t-t*t)*m1;
}

static void chaos_profile_ink(float column, float row, int dark_cloth,
                              const uint8_t palette[16][3], uint8_t *rgba)
{
    float shade = 0, ridge = 0;
    for (unsigned i = 0; i < 3; ++i) {
        const float (*p)[2] = chaos_profile_folds[i];
        float fade = fminf(1, fmaxf(0, fminf(row-p[0][0], p[7][0]-row)/3));
        float dx = column - chaos_fold_column(i, row);
        float trough = expf(-2.2f*dx*dx);
        float shoulder = expf(-0.65f*(dx-1.6f)*(dx-1.6f));
        shade = fmaxf(shade, fade*trough);
        ridge = fmaxf(ridge, fade*shoulder);
    }
    for (unsigned c = 0; c < 3; ++c) {
        float cloth = palette[dark_cloth ? 1 : 12][c];
        if (!dark_cloth) cloth += 0.10f*ridge*(palette[1][c]-cloth);
        float color = cloth*(1-shade) + palette[0][c]*shade;
        rgba[c] = (uint8_t)(color*(255.0f/63.0f) + 0.5f);
    }
    rgba[3] = 255;
}

static unsigned chaos_slot(const DM1ModernCreatureVertex *v, unsigned index,
                           int delta, int attack)
{
    if (delta == 2 && !attack) {
        /* G661 has a narrow red binding on the forward ridge of each
         * fold. The mirrored loft starts each face one ring higher. */
        if (index >= 2150 && index < 2314) {
            unsigned k = (index-2150)%82;
            if (!k || k == 81) return 2;
            unsigned ring = (k-1)/10, edge = (k-1)%10;
            if (index >= 2232 && ring) --ring;
            if (edge == 7 && (ring == 1 || ring == 2 || ring == 4 || ring == 5 || ring == 6))
                return ring == 6 && index < 2232 ? 3 : 7;
            return edge == 6 ? 1 : edge == 8 ? 0 : 2;
        }
        if (index < 442 || (index >= 1604 && index < 1864))
            return v->nz > 0.83f ? 0 : 2;
    }
    /* G663 is entirely black, including the hem and every fold. */
    if (!delta) return 2;
    if (delta == 3) {
        /* G662 has grey folds between the black edge of the cloak
         * and the sleeve. The topmost wisp is entirely black. */
        if (index < 442) return v->nz > 0.30f ? 2 : v->ny > 0.14f ? 1 : 0;
        if (index < 644) {
            if (v->y > 1.28f || v->nz < -0.5f) return 2;
            return v->nz > 0.16f || v->ny < -0.15f ? 1 : 0;
        }
        if (index >= 1028 && index < 1604) {
            /* Each wisp has four six-point rings. The red creases run
             * under the lower folds and turn up at the shoulder. */
            unsigned edge = (index-1028)%6, ring = (index-1028)%24/6;
            if (index >= 1220 && index < 1460 && edge == 3) return 3;
            if (index >= 1076 && index < 1316 && edge == 5) return 7;
            if (index >= 1316 && index < 1412 && ring == 1 && edge >= 4) return 7;
            return index < 1220 && edge == 4 ? 0 : 2;
        }
        if (index >= 1604 && index < 1864)
            return v->nz < -0.25f ? 1 : v->nz > 0.3f ? 2 : 0;
        if (index >= 2150 && index < 2314) return v->ny > 0.12f ? 0 : 2;
        if (index >= 2396 && index < 2438 && v->ny < -0.15f) return 0;
        /* Brown streak on the nose guard just below the single eye. */
        if (index >= 2682 && index < 2690 && fabsf(v->nz) < 0.15f) return 9;
    }
    if (attack) {
        if (index >= 1864 && index < 1898) return 2;
        if (index >= 1964 && index < 2006) return 0;
        /* The first ring of each claw is dark red under a silver tip. */
        if (index >= 2006 && index < 2102) return (index-2006)%24 < 6 ? 3 : 6;
    }
    if (v->material == 3) return attack ? 5 : 4;
    if (v->material == 1) {
        if (index >= 2006 && index < 2102) return 1;
        return v->ny > 0.48f ? 8 : v->ny < -0.5f ? 0 : 1;
    }
    if (v->material == 2) {
        if (index < 644 || index >= 1604) return 2;
        /* G661/662 have scattered flecks. G664 lights the outer tips
         * in bright red. Map 0 sets 9/A to two deeper reds. */
        if (attack) return fabsf(v->x) > 0.39f ? 4 : 3;
        return v->ny > 0.80f ? 3 : v->ny > 0.57f ? 7 : 2;
    }
    if (attack && index >= 1604 && index < 1932 && fabsf(v->x) > 0.31f)
        return v->nz > 0.35f ? 3 : 7;
    /* The hanging front folds, bindings and collar catch more light
     * than the panels behind them. */
    if ((index >= 1864 && index < 1964) || index >= 2150) return 1;
    return attack && index < 442 && fabsf(v->x) < 0.20f ? 2 : 0;
}

/* The Giggler's shared import has one material and independent
 * corner colors. Choose one F31 palette band per triangle, so an
 * interpolated UV never crosses into another part of the body. */
static unsigned giggler_slot(const DM1ModernCreatureImport *model,
                              unsigned first, int delta)
{
    float r = 0, g = 0, b = 0, forward = 0;
    for (unsigned i = first; i < first + 3; ++i) {
        const DM1ModernCreatureSurface *s = &model->surfaces[model->corners[i]];
        r += s->baseColor[0];
        g += s->baseColor[1];
        b += s->baseColor[2];
        forward += model->rest->vertices[model->rest->indices[i]].z;
    }
    if (b > r && b > g) return g > 0.45f ? 1 : 0;
    if (g > r) return g > 0.49f ? 5 : 4;
    if (delta && forward > (delta == 3 ? 0.53f : 0.77f)) return 6;
    return r > 0.46f ? 3 : 2;
}

/* G590 and G592 bring the knees under the head, G591 opens the
 * stride to the right. Blend over the hips in native 48-row units
 * and use the inverse transpose for the same shear and taper. */
static void giggler_fit(int delta, float *out, float *nx, float *ny)
{
    const float unit = 0.9f/82;
    float row = 48 - out[1]/unit;
    float t = fminf(1, fmaxf(0, (row - 20)/12));
    float weight = t*t*(3 - 2*t);
    float dw = -6*t*(1-t)/(12*unit);
    float taper = delta == 3 ? 0 : -0.21f;
    float shift = delta == 3 ? 6*unit : 0;
    float sx = 1 + taper*weight;
    *nx /= sx;
    *ny -= *nx*(taper*out[0] + shift)*dw;
    /* G592 shifts left to leave room for the painted shadow. */
    out[0] = sx*out[0] + shift*weight - (delta == 0 ? 3 : 0)*unit;
}

/* ReDMCSB DUNVIEW.C G0219:1629, F0115:5321-5332,5356-5359,
 * 5465-5468 and DUNGEON.C G0243:680 select G592 at delta zero
 * and G590 at delta two even on attack. Only G591 is reflected by
 * the viewport at delta one.
 * The Bob controls use native columns, rows and depth, after the hip
 * shift above. Pin the grounded foot and high elbow in the last five
 * rows at either end. Apply the inverse transpose to the normals. */
static int giggler_pose_vertex(float *v, const CSB_GigglerGuide *pose, int delta)
{
    const CSB_GigglerControl *guide = pose->points;
    const float radius2 = pose->radius2;
    const float unit = 0.9f/82;
    float x = (delta == 2 ? 23.5f : 24) + v[0]/unit;
    float row = 48 - v[1]/unit, depth = v[2]/unit;
    float edge = fminf(row, 48-row);
    float t = fmaxf(0, fminf(1, edge/5));
    float pin = t*t*(3-2*t), slope = 6*t*(1-t)*(row < 24 ? 0.2f : -0.2f);
    float dx = 0, dy = 0, xx = 1, xy = 0, xz = 0, yx = 0, yy = 0, yz = 0;
    for (size_t j = 0; j < pose->count; ++j) {
        float a = x - guide[j].x;
        float b = row - guide[j].row;
        float c = depth - guide[j].depth;
        float inv = 1/(radius2 + a*a + b*b + c*c);
        float wx = radius2*inv*guide[j].dx;
        float wy = radius2*inv*guide[j].dy;
        dx += wx; dy += wy;
        wx *= -2*inv; wy *= -2*inv;
        xx += wx*a; xy += wx*b; xz += wx*c;
        yx += wy*a; yy += wy*b; yz += wy*c;
    }
    yx *= pin; yy = 1 + yy*pin + dy*slope; yz *= pin;
    float det = xx*yy - xy*yx;
    if (!(det > 0)) return 0;
    /* Rows point down. Only G591 reflects depth to put the high elbow
     * in front and reveal the mouth. The caller reverses its winding. */
    float nx = (yy*v[5] + yx*v[6])/det;
    float ny = (xy*v[5] + xx*v[6])/det;
    float nz = xz*nx - yz*ny - v[7];
    if (delta == 2) {
        /* Bob jaw() for G590. Drop the chin in front of the chest.
         * Carry the normal through the vertical shear in scene axes.
         * nz is still reflected here, as it is for the heel below. */
        float offset = x + dx - 22;
        float u = fminf(1, fmaxf(0, (6 - fabsf(offset))/4));
        float w = fminf(1, fmaxf(0, (row+dy*pin-15)/6));
        float h = fminf(1, fmaxf(0, (depth-8)/6));
        float a = u*u*(3-2*u), b = w*w*(3-2*w), c = h*h*(3-2*h);
        float sx = -copysignf(3.75f*u*(1-u)*b*c, offset);
        float sy = 2.5f*w*(1-w)*a*c, sz = 2.5f*h*(1-h)*a*b;
        ny /= 1 + sy;
        nx += sx*ny;
        nz -= sz*ny;
        v[1] -= 2.5f*a*b*c*unit;
    } else if (delta == 3) {
        /* G591: curl the free heel four rows up and four columns
         * back. Fall off before the knee or the hanging fingers.
         * Carry the normal through this last bend in scene axes. */
        float u = fminf(1, fmaxf(0, (12 - (x+dx))/6));
        float w = fminf(1, fmaxf(0, (row+dy*pin-24)/8));
        float a = u*u*(3-2*u), b = w*w*(3-2*w);
        float sx = 4*u*(1-u)*b, sy = -3*w*(1-w)*a;
        float area = 1 + sx + sy;
        float normal = ((1+sy)*nx + sx*ny)/area;
        ny = (sy*nx + (1+sx)*ny)/area;
        nx = normal;
        v[0] -= 4*a*b*unit;
        v[1] += 4*a*b*unit;
    }
    float length = sqrtf(nx*nx + ny*ny + nz*nz);
    if (!(length > 0) || !isfinite(length)) return 0;
    v[0] += dx*unit;
    v[1] -= dy*pin*unit;
    if (delta == 3) v[2] = -v[2];
    v[5] = nx/length;
    v[6] = ny/length;
    v[7] = (delta == 3 ? nz : -nz)/length;
    return 1;
}

/* Fit once per shared vertex. Keep the corner UVs at material seams. */
static int giggler_pose(const DM1ModernCreatureMesh *mesh, float *vertices, int delta)
{
    const CSB_GigglerGuide *pose = delta == 0 ? &giggler_rear_guide :
                                  delta == 2 ? &giggler_front_guide : &giggler_profile_guide;
    enum { points = 2667 };
    uint16_t first[points] = {0};
    if (mesh->vertexCount != points || mesh->indexCount > UINT16_MAX) return 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        unsigned index = mesh->indices[i];
        unsigned corner = delta == 2 ? i : i - i%3 + (2 - i%3);
        float *v = vertices + corner*8;
        if (!first[index]) {
            if (!giggler_pose_vertex(v, pose, delta)) return 0;
            first[index] = (uint16_t)(corner + 1);
        } else {
            const float *prev = vertices + (first[index]-1)*8;
            for (int c = 0; c < 3; ++c) {
                v[c] = prev[c];
                v[c+5] = prev[c+5];
            }
        }
        if (delta == 2 && v[3] >= 0.5f && v[4] >= 0.5f) {
            /* The face occupies the last two atlas tiles. The two
             * pupils in G590 straddle column 22.5 in the 47-wide
             * frame. Reproject the eyes and mouth after posing. */
            const float unit = 0.9f/82;
            float x = v[0]/unit + 0.5f, y = 31 - v[1]/unit;
            v[3] = (432.5f + 14*fminf(10, fmaxf(-10, x)))/576;
            v[4] = (288.5f + 9*fminf(10, fmaxf(-10, y)))/384;
        }
    }
    return 1;
}

/* G670 has a high arch above the brows and a pointed white beard.
 * Replace the cowl rim, beard and whiskers in the local mesh copy.
 * Keep the shared face, pupils, hood backing and motion spans intact. */
static int grey_lord_trim(DM1ModernCreatureMesh *mesh)
{
    if (mesh->vertexCount != 3931 || mesh->indexCount != 23274) return 0;
    for (unsigned i = 0; i < 453; ++i) {
        unsigned index = i < 331 ? 1992+i : 3027+(i-331);
        DM1ModernCreatureVertex *v = mesh->vertices + index;
        /* Hundredths of a sample, 90 samples over 1.8 model units. */
        v->x = grey_trim[i][0]/5000.0f;
        v->y = grey_trim[i][1]/5000.0f;
        v->z = grey_trim[i][2]/5000.0f;
    }
    for (unsigned i = 0; i < 1938; ++i)
        mesh->indices[11856+i] = 1992 + grey_indices[i];
    for (unsigned i = 0; i < 720; ++i)
        mesh->indices[17946+i] = 3027 + grey_indices[1938+i] - 331;
    /* G670's gold border dips at the front. Reverse the tilt of
     * the shared hem ring and pin its lowest point to the floor. */
    float floor = INFINITY;
    for (unsigned i = 3397; i < 3541; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        v->y -= 0.28f*v->z;
        v->nz += 0.28f*v->ny;
        floor = fminf(floor, v->y);
    }
    for (unsigned i = 3397; i < 3541; ++i) mesh->vertices[i].y -= floor;
    return rebuild_part_normals(mesh, 1992, 2323, 11856, 13794) &&
           rebuild_part_normals(mesh, 3027, 3149, 17946, 18666);
}

/* 26-grey-lord.pipe and the part bounds in bake_dm1_bob_creatures.py.
 * The 90 rows of G670 put the blue eyes at (28,10) and (34,10).
 * Both hands reach the edges of the image, above the hanging cuffs.
 * Keep the hem on the floor and transform the normals with the pose. */
static void grey_lord_vertex(unsigned index, float *out, float *nx, float *ny, float nz)
{
    const float unit = 0.9f/82;
    const int hand = index >= 1092 && index < 1778;
    const int lapel = index >= 3541 && index < 3613;
    const int eye = dm1_modern_creature_eye(26, index);
    const int cuff = (index >= 2939 && index < 3027) ||
                     (index >= 3205 && index < 3397);
    float sx = 1, sy = 1;
    if (hand) {
        sx = 1.09f;
        sy = 1.19f;
        out[1] = (out[1] - 47*unit)*sy + 46*unit;
        out[2] += 2*unit;
    } else if (index >= 1910 && index < 1992) {
        /* Round out G670's crown above the temples. The upper hood
         * widens independently of the face and its separate trim. */
        float h = fmaxf(0, out[1]/unit - 79);
        sx = 1.04f + 0.045f*h;
        if (h > 0) *ny -= 0.045f*out[0]/(unit*sx)*(*nx);
        out[0] -= 0.5f*unit/sx;
    } else if (index < 1910 || (index >= 2323 && index < 2365)) {
        sx = eye ? 1.16f : 1.12f;
        out[0] -= 0.5f*unit/sx;
        out[1] += (index >= 1862 && index < 1910 ? 2.8f : 2)*unit;
        if (eye) out[2] += unit;
    } else if (index < 2323) {
        /* The replacement trim is authored in final G670 coordinates. */
    } else if (cuff || (index >= 2767 && index < 2939)) {
        sx = 1.13f;
        if (cuff) out[1] -= 2*unit;
    } else if (index < 2767) {
        /* Raise the shoulder yoke into the cowl, leaving the belt fixed. */
        sx = 1.06f;
        if (out[1] > 45*unit) {
            sy = 1.22f;
            out[1] = (out[1] - 45*unit)*sy + 45*unit;
        }
    } else if ((index >= 3397 && index < 3541) || index >= 3653) {
        sx = 1.06f;
    } else if (lapel || (index >= 3613 && index < 3653) ||
               (index >= 3149 && index < 3205)) {
        /* Lift the V to the base of the beard. Taper the lapel
         * adjustment to zero at the belt and keep it over the robe. */
        if (lapel) {
            out[2] += 0.4f*unit;
            if (out[1] < 24*unit) {
                sy = 1.13f;
                out[1] = (out[1]-24*unit)*sy + 24*unit;
            }
            if (out[1] > 42*unit) {
                sy = 1.20f;
                out[1] = (out[1] - 42*unit)*sy + 42*unit;
            }
        } else {
            sx = 1.12f;
            out[1] += 3.6f*unit;
            out[2] += 1.5f*unit;
        }
    }
    out[0] *= sx;
    *nx /= sx;
    *ny /= sy;

    unsigned band;
    if (index < 1778) band = 2;      /* Face and palms */
    else if (eye) band = 3;
    else if (index < 1910 || (index >= 2323 && index < 2365)) band = 4;
    else if (index < 2323) band = 1; /* White hood and beard */
    else if (index < 2939) band = 0; /* Grey robe and sleeves */
    else if (index < 3149) band = 7; /* Cuffs and hem */
    else if (index < 3205) band = 0; /* Collar */
    else if (index < 3653) band = 5; /* Gold binding */
    else band = 6;                   /* Belt, knot and cord */
    float light = 0.55f*(*ny) + 0.72f*nz;
    if (band == 1) {
        /* Keep the direction of the locks in face space. */
        light = (out[0]/unit + 0.5f)/12;
    }
    out[3] = (band%4 + 0.50f + 0.47f*light)/4;
    float v = band == 5 && !lapel ? 0 : 1 - out[1]/(90*unit);
    out[4] = (band/4 + 0.04f + 0.92f*v)/2;
}

/* 20-water-elemental.pipe has nine 42-vertex accent_drops
 * after the three sets of crests and five jets. G652 shows a pair
 * of dark splashes at the foot of the column, near (14,62) and
 * (70,63). Reuse the two low drops hidden behind the column. */
static void water_vertex(const DM1ModernCreatureVertex *v, unsigned index,
                         int attack, float *out, float *nx, float *ny, float *nz)
{
    const float unit = 0.9f/82;
    const int left = index >= 1939 && index < 1981;
    const int right = index >= 1855 && index < 1897;
    if (!attack) {
        /* The two ends of the G651 wash curl up from the floor. */
        float edge = fmaxf(0, fabsf(out[0])-0.24f);
        out[1] += edge*edge;
        *nx -= 2*copysignf(edge, out[0])*(*ny);
    }
    if (attack && index < 299) {
        /* G652. The five rising jets emerge from a low pool. Taper
         * the shared Bob body_pool above its wash and draw the front
         * back behind the curving streams. Keep the floor fixed. */
        const float h = fmaxf(0, out[1]/unit-8);
        const float x = 1-0.18f*(h/54), z = 1-0.55f*(h/54);
        if (h > 0) {
            *nx /= x;
            *nz /= z;
            *ny = (*ny + (0.18f*out[0]*(*nx)+0.55f*out[2]*(*nz))/(54*unit))/0.69f;
            out[0] *= x;
            out[2] *= z;
            out[1] = (8+0.69f*h)*unit;
        }
    }
    if (attack && index >= 1513 && index < 1813) {
        /* G652. The five jets share a root and separate toward
         * uneven tips. The tallest is left of centre, followed by
         * the broader pair in columns 18..28 and 48..52. */
        static const float shift[] = {-2, -4, 0, -4, -2};
        float h = fmaxf(0, out[1]/unit - 35);
        if (h > 0) {
            float bend = shift[(index-1513)/60]/40;
            out[0] += h*bend*unit;
            *ny -= bend*(*nx);
        }
    }
    const int splash = attack && (left || right);
    if (splash) {
        float slope = left ? -0.56f : 0.25f;
        out[1] -= (left ? 19 : 17)*unit;
        out[0] += (left ? -1 : 3)*unit + slope*(out[1] - 17*unit);
        out[2] += 30*unit;
        *ny -= slope*(*nx);
    }
    if (splash || v->material == 3) {
        out[3] = 0.875f + 0.10f*v->ny;
        out[4] = splash ? 0.75f : 0.25f;
    } else {
        /* The two shared currents span several periods. Leave a
         * texel margin instead of clamping them to the first wave. */
        out[3] = (v->material + (v->u + 6)/13)/4;
        /* Separate the two F31 current ramps. G652 has a broader
         * cobalt crest than the low G651 fan. Keep the spray slot
         * independent of this split. */
        out[4] = (attack ? 0.0f : 0.5f) + 0.5f*(v->v + 5)/13;
    }
}

/* G618 opens the left fork out to columns 2..20 above the coals.
 * combine_black_flame in import_dm1_tripo_glb.py appends the nine
 * sheets and hooks from details/11-black-flame.pipe. Lift the two
 * left branches through the gap. Keep each root anchored and transform
 * normals by the inverse transpose of the local stretch and shear. */
static void flame_fork(unsigned index, float *out, float nx, float *ny)
{
    float rise, lean, root;
    if (index >= 1574 && index < 1706) {
        root = 20;
        rise = index < 1640 ? 18.0f/53 : 3.0f/43;
        lean = index < 1640 ? 0 : -8.0f/43;
    } else if (index >= 2372 && index < 2444) {
        root = 35;
        rise = index < 2408 ? 18.0f/37 : 6.0f/27;
        lean = index < 2408 ? -6.0f/37 : -6.0f/27;
    } else return;
    float h = out[1] - root*(0.99f/92);
    if (h > 0) {
        out[0] += lean*h;
        out[1] += rise*h;
        *ny = (*ny - lean*nx)/(1 + rise);
    }
}

/* ReDMCSB DUNVIEW.C G0219:1639, F0115:5321-5360. In G619 the
 * skull sits to the right of centre and the blade reaches the left
 * edge. Align the guard to the odd 61-column frame and widen the
 * blade about its sloping spine to match the three-column edge. */
static void skeleton_guard(const DM1ModernCreatureVertex *v, float *out)
{
    out[0] = 0.5f*v->x + 0.5f*(0.9f/80);
    out[1] = 0.5f*v->y;
    out[2] = 0.5f*v->z;
    out[5] = v->nx;
    out[6] = v->ny;
    out[7] = v->nz;
    if (v->material == 1 && v->x < 0) {
        out[0] += 0.5f*0.25f*(v->x + 0.39f + 0.5f*(v->y - 1.07f));
        out[5] /= 1.25f;
        out[6] -= 0.125f*out[5];
        /* G619's blade approaches column zero above the guard. */
        out[0] -= 0.006375f + 0.0614f*(out[1] - 0.54f);
        out[6] += 0.0614f*out[5];
        float length = sqrtf(out[5]*out[5] + out[6]*out[6] + out[7]*out[7]);
        for (int k = 5; k < 8; ++k) out[k] /= length;
    }
}

/* ReDMCSB DUNVIEW.C G0219:1639, F0115:5330,5354-5360. In G621
 * the blade rises on the right and the shield turns edge-on at the
 * left border. Turn the rear sample through 180 degrees, narrow the
 * stance below the pelvis and keep the rim inside the 56 columns. */
static void skeleton_rear(const DM1ModernCreatureVertex *v, float *out)
{
    float width = 0.5f - 0.2f*fminf(0.3f, fmaxf(0, 0.8f - v->y));
    float nx = -0.5f*v->nx/width, ny = v->ny, nz = -v->nz;
    out[0] = -width*v->x;
    out[1] = 0.5f*v->y;
    out[2] = -0.5f*v->z;
    if (v->y > 0.5f && v->y < 0.8f) ny += 0.4f*v->x*nx;
    if (v->x > 0.55f) {
        out[0] += 0.21f*(v->x - 0.55f);
        nx *= 0.5f/0.29f;
    }
    if (v->material == 1 && v->x < 0) {
        /* Raise the tip seven degrees about the guard. */
        const float c = 0.9925462f, s = 0.1218693f;
        float dx = out[0] - 0.17f, dy = out[1] - 0.48f;
        out[0] = 0.17f + c*dx - s*dy;
        out[1] = 0.48f + s*dx + c*dy;
        float right = c*nx - s*ny;
        ny = s*nx + c*ny;
        nx = right;
        /* G621's exposed blade rises toward the right edge, from
         * column 44 at the guard to 55 at the tip. Fit the shared
         * blade's lean in the rear view without moving the skull. */
        out[0] += 0.0066f + 0.0952f*(out[1] - 0.54f);
        ny -= 0.0952f*nx;
    }
    float length = sqrtf(nx*nx + ny*ny + nz*nz);
    out[5] = nx/length;
    out[6] = ny/length;
    out[7] = nz/length;
}

/* G619/G621 place the shield outside the body. The updated shared Bob
 * stance narrows that edge. Fit the outer region continuously, leaving
 * the central skull and spine unchanged. Transform normals by the
 * inverse transpose of the local position map. */
static void skeleton_shield_edge(float *out, int rear)
{
    const float sign = rear ? -1.0f : 1.0f;
    const float weight = sign*out[0] - 0.15f;
    if (weight <= 0) return;
    const float spread = rear ? -0.0114f : 0.18f;
    const float rise = rear ? 0.8393f : 0.5635f;
    float nx = out[5], ny = out[6], nz = out[7];
    float cross = rise*sign*(out[1] - 0.53f);
    out[0] += sign*spread*weight;
    out[1] += rise*weight*(out[1] - 0.53f);
    ny /= 1 + rise*weight;
    nx = (nx - cross*ny)/(1 + spread);
    if (!rear && out[0] > 0.30f) {
        /* G619 is 61 columns wide. Compress only the outer rim so
         * the fitted shield stays inside the source frame. */
        float edge = out[0] - 0.30f;
        float divisor = 1 + 8*edge;
        out[0] = 0.30f + edge/divisor;
        nx *= divisor*divisor;
    }
    float length = sqrtf(nx*nx + ny*ny + nz*nz);
    out[5] = nx/length;
    out[6] = ny/length;
    out[7] = nz/length;
}

/* ReDMCSB DUNVIEW.C G0219:1639, F0115:5331-5352. G622 lowers the
 * skull four rows and brings the shield across the chest. Its broad
 * blade rises to the left of the skull. Work in the 12-skeleton.pipe
 * strike frame, where the guard is at Y=1.27, Z=0.33. */
static void skeleton_strike(const DM1ModernCreatureVertex *v, float *out)
{
    float x = v->x, y = v->y, z = v->z;
    float nx = v->nx, ny = v->ny, nz = v->nz;
    /* The blade is the only steel left of the rim or above its left
     * edge. Broaden it about the spine and tip it back 20 degrees.
     * Apply the inverse transpose to the normals before rotating. */
    if (v->material == 1 && x < 0 && (x < -0.15f || y > 1.47f)) {
        const float c = 0.9396926f, s = 0.3420201f;
        float dy = y - 1.27f, dz = z - 0.33f;
        x += 0.4f*(x + 0.288f - 0.46f*(y - 1.25f));
        y = 1.27f + c*dy + s*dz;
        z = 0.33f - s*dy + c*dz;
        nx /= 1.4f;
        ny += (0.4f*0.46f)*nx;
        float upright = c*ny + s*nz;
        nz = -s*ny + c*nz;
        ny = upright;
    }
    /* Keep the stance inside a quarter square, with a two-column
     * shift towards the sword and three rows of clearance in depth. */
    const float unit = 0.9f/80, scale = 0.5f*76/80;
    out[0] = 0.55f*x - 2*unit;
    out[1] = scale*y;
    out[2] = scale*z - 3*unit;
    nx *= scale/0.55f;
    float length = sqrtf(nx*nx + ny*ny + nz*nz);
    out[5] = nx/length;
    out[6] = ny/length;
    out[7] = nz/length;
}

/* ReDMCSB DUNVIEW.C G0219:1639, F0115:5321-5324,5529. The shared
 * 12-skeleton.pipe profile strides towards +Z with the shield at -X.
 * Mirror the entire right-facing G620 pose for delta 1 so the shield
 * stays on the visible arm. The CSB 80-row Skeleton stands 0.9 high. */
int csb_v22_shared_skeleton_build(int delta, int attack, float *vertices,
                                  size_t capacity, int *vertex_count)
{
    static const unsigned atlas[4] = {0, 3, 1, 2};
    const float sign = delta == 1 ? -1.0f : 1.0f;
    DM1ModernCreatureMesh *mesh;
    if (!vertices || !vertex_count || delta < 0 || delta > 3 ||
        (attack && (attack != 1 || delta != 2))) return 0;
    mesh = malloc(sizeof(*mesh));
    if (!mesh) return 0;
    int form = delta == 0 ? DM1_SKELETON_REAR : DM1_SKELETON_PROFILE;
    int built = delta == 2 ? dm1_modern_creature_mesh_build_pose(12, 0, attack, mesh)
                           : dm1_modern_skeleton_mesh(form, 0, mesh);
    if (!built || !mesh->indexCount || mesh->indexCount % 3 ||
        mesh->indexCount > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        capacity < (size_t)mesh->indexCount * 8) goto fail;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        unsigned corner = delta == 1 ? i - i%3 + (2 - i%3) : i;
        unsigned index = mesh->indices[corner];
        float *out = vertices + i*8;
        if (index >= mesh->vertexCount) goto fail;
        const DM1ModernCreatureVertex *v = &mesh->vertices[index];
        if (v->material >= 4 || !isfinite(v->u) || !isfinite(v->v)) goto fail;
        /* Separate the hilt from the wooden shield in the shared light slot. */
        int hilt = v->material == 3 && ((delta & 1) ? v->x > 0 : v->x < -0.15f);
        unsigned slot = hilt ? 3 : atlas[v->material];
        out[3] = (slot*36 + 1.5f + 33*fminf(1, fmaxf(0, v->u)))/144;
        out[4] = (1.5f + 93*fminf(1, fmaxf(0, v->v)))/96;
        if (attack) {
            skeleton_strike(v, out);
        } else if (delta == 2) {
            skeleton_guard(v, out);
            skeleton_shield_edge(out, 0);
        } else if (delta == 0) {
            skeleton_rear(v, out);
            skeleton_shield_edge(out, 1);
        } else {
            out[0] = sign*0.5f*v->z;
            out[1] = 0.5f*v->y;
            out[2] = -0.5f*v->x;
            out[5] = sign*v->nz;
            out[6] = v->ny;
            out[7] = -v->nx;
        }
    }
    *vertex_count = (int)mesh->indexCount;
    free(mesh);
    return 1;
fail:
    free(mesh);
    return 0;
}

/* ReDMCSB DUNVIEW.C G0219:1648, F0115:5321-5324,5529. G654 lifts
 * the far foot and separates the two tall knee arches. Work on the
 * local 21-oitu.pipe rest mesh before expanding the indexed corners.
 * Keep its shell UVs and carry the normals through each joint. */
static int oitu_profile(DM1ModernCreatureMesh *mesh)
{
    const float rows = 77.0f/1.8f, dx = 0.98f/94, dy = 0.9f/82;
    /* In the rest frame the two feet span depth rows -47.47..52.24.
     * Center their stride with one hundredth of a square to spare. */
    const float dz = 0.98f/100;
    unsigned start = 0;
    if (mesh->vertexCount != OITU_PROFILE_VERTICES) return 0;
    for (size_t j = 0; j < sizeof(oitu_spans)/sizeof(oitu_spans[0]); ++j) {
        const float *g = oitu_guides[oitu_spans[j].joint];
        for (; start < oitu_spans[j].end; ++start) {
            DM1ModernCreatureVertex *v = &mesh->vertices[start];
            float x = 47 + v->z*rows, y = v->y*rows, z = -v->x*rows;
            float t = fminf(1, y/73);
            float slope = g[1] + (t < 1 ? 4*g[5]*(1-2*t)/73 : 0);
            float nx = v->nz/g[0];
            float nz = -v->nx/dz;
            v->x = (g[0]*x + g[1]*y + g[2] + 4*g[5]*t*(1-t) - 47)*dx;
            v->y = (g[3]*y + g[4])*dy;
            v->z = (z - 2.4f)*dz;
            v->nx = nx/dx;
            v->ny = (v->ny - slope*nx)/(dy*g[3]);
            v->nz = nz;
        }
    }
    return start == mesh->vertexCount;
}

/* G0219:1648 and F0115:5330-5346. G653, G655 and G656 share a
 * 77-row height. Use the strike's 53-column half-width as the joint
 * origin and fit each pose to C21's full square. Keep the original
 * depth and carry normals through each joint. */
static int oitu_stance(DM1ModernCreatureMesh *mesh, int rear, int attack)
{
    const float (*guides)[7] = rear ? oitu_back_guides :
                               attack ? oitu_strike_guides : oitu_front_guides;
    const float width = rear ? 105 : attack ? 106 : 103;
    const float rows = 77.0f/1.8f, dx = 0.98f/width, dy = 0.9f/82;
    unsigned start = 0;
    if (mesh->vertexCount != OITU_STANCE_VERTICES) return 0;
    for (size_t j = 0; j < sizeof(oitu_stance_spans)/sizeof(oitu_stance_spans[0]); ++j) {
        const float *g = guides[oitu_stance_spans[j].joint];
        for (; start < oitu_stance_spans[j].end; ++start) {
            DM1ModernCreatureVertex *v = &mesh->vertices[start];
            float x = v->x*rows, y = v->y*rows;
            float t = (y-8)/49, u = (fabsf(x)-10)/33;
            float lean = g[1] + 4*g[5]*(1-2*t)/49;
            float rise = 4*g[6]*(1-2*u)*copysignf(1, x)/33;
            float det = g[0]*g[3] - lean*rise;
            if (!(det > 0)) return 0;
            float nx = (g[3]*v->nx - rise*v->ny)/det;
            float ny = (g[0]*v->ny - lean*v->nx)/det;
            v->x = (g[0]*(x+53) + g[1]*y + g[2] + 4*g[5]*t*(1-t) - 53)*dx;
            v->y = (g[3]*y + g[4] + 4*g[6]*u*(1-u))*dy;
            v->z *= rows*dy;
            v->nx = nx/dx;
            v->ny = ny/dy;
            v->nz /= dy;
        }
    }
    return start == mesh->vertexCount;
}

/* ReDMCSB DUNVIEW.C G0219:1641, F0115:5313-5331. G627 has two
 * slanted red eyes on rows 9 and 10. Follow the mirrored light_eyes
 * and dark_iris lofts in 14-vexirk.pipe and keep the lids in contact
 * with the face. The two red wedges straddle column 15. */
static int vexirk_eyes(DM1ModernCreatureMesh *mesh)
{
    const float unit = 1.8f/49;
    if (mesh->vertexCount != 4055 || mesh->indexCount != 23994) return 0;
    for (unsigned i = 0; i < 3597; ++i) {
        if (i >= 84 && i < 3545) continue;
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        float side = v->x < 0 ? -1 : 1;
        float x = side*v->x - 2.5f*unit;
        float y = v->y - 39*unit;
        float sx = i >= 3545 ? 0.76f : 1;
        float sy = 1.70f*sx;
        v->x = 0.35f*unit + side*(2.5f*unit + sx*x);
        v->y = (39-0.16f)*unit + sy*y + 0.20f*x;
        v->z += 0.36f*unit;
        /* Inverse transpose of the stretch and outward tilt. */
        v->ny /= sy;
        v->nx = (v->nx - side*0.20f*v->ny)/sx;
    }
    return 1;
}

/* ReDMCSB DUNVIEW.C G0219:1641 and F0115:5321-5324,5529.
 * G628 is a single 29x49 profile. Its raised cuffs enclose both
 * hands and the hood hides the face.
 * Fit the shared 14-vexirk.pipe copy along its forward axis before
 * the quarter turn. X here is measured from the profile center. */
static int vexirk_profile(DM1ModernCreatureMesh *mesh)
{
    const float unit = 1.8f/49;
    if (mesh->vertexCount != 4055 || mesh->indexCount != 23994) return 0;
    /* Recover the import scale from the two fixed robe caps. Their
     * source heights are 369 and 10895 in Bob's 1/8192 units. This also
     * handles the different height normalization when the arms cast. */
    const float import_scale = (mesh->vertices[2294].y - mesh->vertices[1693].y) *
                               (8192.0f / 10526.0f);
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        /* The shared robe shifts its waist and rear train for the DM1
         * profile. Undo those offsets in the F31 side frame before fitting
         * its original 29-column silhouette. The first 12 rings have 50
         * samples each, followed by the cap and five eight-point sash rings. */
        if (i >= 1694 && i < 2295) {
            static const float z[] = {0.06f,0.088f,0.137f,0.221f,0.355f,0.51f,
                0.651f,0.775f,0.877f,1.003f,1.12f,1.219f};
            unsigned ring = (i-1694)/50, sample = (i-1694)%50;
            if (ring < 12) {
                float waist = -0.052f*fmaxf(0, 1-fabsf(z[ring]-0.60f)/0.48f);
                float train = 0;
                if (ring == 2) {
                    float rear = fmaxf(0, sinf(6.28318530718f*sample/50));
                    train = 0.025f*rear*rear*rear;
                }
                v->z += import_scale*(waist+train);
            }
        } else if (i >= 2295 && i < 2335) {
            static const float z[] = {0.105f,0.345f,0.65f,0.971f,1.261f};
            float waist = -0.052f*fmaxf(0, 1-fabsf(z[(i-2295)/8]-0.60f)/0.48f);
            v->z += import_scale*waist;
        }
        float x = v->z/unit, row = 49 - v->y/unit;
        float depth, y = row;
        if (i < 1693 || (i >= 3545 && i < 3723)) {
            /* Narrow the hood at the neck. Keep its turned edge and
             * tuck the head, eyes and irises under the brow. */
            float crown = fminf(1, fmaxf(0, (11-row)/8));
            depth = 0.731f*x - 0.008f*(row-10) + 1.017f;
            depth += crown*(0.14f*x - 0.15f);
            y = row*1.002f - 0.42f*crown*fminf(row, 1);
            if (i < 1176 || (i >= 3545 && i < 3597))
                depth -= 0.092f*x + 0.084f*(row-10) + 2.315f;
        } else if (i < 2335 || i >= 3863) {
            /* Robe, overlap and dormant sparks. The trailing hem
             * lifts behind the planted center at the bottom row. */
            float hem = fmaxf(0, (row-39)/10);
            depth = x*(0.931f - 0.02432f*hem) + 0.02f*(row-29) + 0.308f;
            depth -= 1.35f*hem*hem + 0.489f*hem*fmaxf(0, -x/12);
            float back = fmaxf(0, -6-depth)*0.145f;
            float flare = back*fmaxf(0, (row-37)/10);
            depth -= 1.03f*flare;
            y -= 2.65f*back*flare;
        } else {
            /* Tilt each sleeve forward with its cuff, lining and
             * welt. Draw the curled hand into the same opening. */
            depth = 1.045f*x + 0.2f*(row-18) + 0.525f;
            y = 18 + 0.958f*(row-18) - 0.049f*x;
            if (i >= 2575) depth += 0.155f*(x-6);
            if (i >= 3465 && i < 3545) {
                /* Gather the lining inside the rounded cuff. */
                depth -= 0.14f*(row-26);
                y -= 0.07f*(x-6);
            }
            if (i >= 2779 && i < 3465) depth -= 0.425f*(x-9) + 3.357f;
        }
        v->z = depth*unit;
        v->y = (49-y)*unit;
    }
    return rebuild_part_normals(mesh, 0, mesh->vertexCount, 0, mesh->indexCount);
}

enum { WORM_POINTS = 2814, WORM_STEM = 32 };

static int worm_stem(unsigned i)
{
    return (i >= DM1_MODERN_WORM_HIDE_VERTICES &&
            i < DM1_MODERN_WORM_HIDE_VERTICES + WORM_STEM) || i >= WORM_POINTS;
}

/* G632 has three red points on rows 0, 2 and 6. Reuse the closed
 * four-ring accent_tail from 15-magenta-worm.pipe for each. */
static int worm_fork(DM1ModernCreatureMesh *mesh, unsigned copies)
{
    const unsigned start = DM1_MODERN_WORM_HIDE_VERTICES;
    if (mesh->vertexCount != WORM_POINTS ||
        WORM_POINTS + copies*WORM_STEM > DM1_MODERN_CREATURE_MAX_VERTICES) return 0;
    const unsigned original = mesh->indexCount;
    for (unsigned j = 0; j < copies; ++j) {
        const unsigned base = mesh->vertexCount;
        for (unsigned i = 0; i < WORM_STEM; ++i)
            mesh->vertices[mesh->vertexCount++] = mesh->vertices[start+i];
        for (unsigned i = 0; i < original; ++i) {
            unsigned k = mesh->indices[i];
            if (k < start || k >= start + WORM_STEM) continue;
            if (mesh->indexCount >= DM1_MODERN_DETAILED_MAX_INDICES) return 0;
            mesh->indices[mesh->indexCount++] = base + (k-start);
        }
        if (mesh->indexCount != original + (j+1)*180) return 0;
    }
    return 1;
}

/* DUNVIEW.C G0219:1642 and F0115:5321-5324,5529. G632 shows
 * the tooth ring even in profile. Lift the middle of the shared
 * 15-magenta-worm.pipe coil above the ground and turn its tail
 * back towards the left edge. Work in the 112 by 43 source frame
 * before the viewport fits the half-square footprint. */
static int worm_profile(DM1ModernCreatureMesh *mesh)
{
    /* Column, vertical scale and lift of each bend, in rows. */
    static const float arch[][3] = {
        {0,0.82f,3.4f}, {20,0.8f,3.4f}, {30,0.97f,6}, {46,0.87f,14},
        {57,1.10f,12}, {65,1.28f,8}, {75,1.45f,3}, {90,1.47f,1}, {112,1.54f,1}
    };
    float left = INFINITY, right = -INFINITY, floor = INFINITY;
    float fork_top = 0;
    if (!worm_fork(mesh, 2)) return 0;
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        left = fminf(left, mesh->vertices[i].z);
        right = fmaxf(right, mesh->vertices[i].z);
    }
    const float dx = (right-left)/112, dy = 1.8f/43;
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        float x = (v->z-left)/dx, y = v->y/dy;
        /* Carry normals through the inverse transpose of each shear. */
        if (worm_stem(i)) {
            /* Column, reach, height, rise, thickness and bend. The
             * diagonal Bob stem runs from (16.8,34.9) to (24.9,42.9)
             * in source units. Measure along and across that axis. */
            static const float points[][6] = {
                {16.3f,9.3f,36.3f,6,1.05f,4.7f},
                {12.3f,12.1f,36.4f,4.3f,1.1f,2.25f},
                {13,10,35.6f,1.1f,0.8f,-1.7f}
            };
            const float *p = points[i < WORM_POINTS ? 0 : 1 + (i-WORM_POINTS)/WORM_STEM];
            float t = (x+y-51.75f)/16.1f, n = (x-y+18.1f)*0.707107f;
            v->z = left + dx*(p[0] - p[1]*t);
            v->y = p[2] + p[3]*t + p[4]*n + p[5]*t*(1-t);
            fork_top = fmaxf(fork_top, v->y);
            float slope = (p[3] + p[5]*(1-2*t))/16.1f;
            float radius = p[4]*0.707107f;
            float ny = (v->nz*dx/dy - v->ny)/(2*radius);
            v->nz = ((slope-radius)*ny - v->ny)*dy/dx*(16.1f/p[1]);
            v->ny = ny;
            /* The root cap faces +Z. Give it additional weight at
             * the first ring where the bend would shade it inward. */
            if (t < 0.1f)
                v->nz += 0.5f*sqrtf(v->nx*v->nx + ny*ny + v->nz*v->nz);
            continue;
        }
        if (i < 24*DM1_MODERN_WORM_RING) {
            /* Bend towards the neck up to row 17, then turn the
             * tip back. The two cubics meet with a common tangent. */
            float a = fminf(1, fmaxf(0, (y-17)/9));
            float b = fmaxf(0, (y-26)/17);
            x += 9*a*a*(3-2*a) - 27*b*b*(2-b);
            float slope = 6*a*(1-a) - (27.0f/17)*b*(4-3*b);
            v->ny -= slope*dx/dy*v->nz;
            v->z = left + x*dx;
            if (y < 17) {
                y = 0.8f*y + 3.4f;
                v->ny /= 0.8f;
            }
        } else {
            unsigned k = 1;
            while (k+1 < sizeof(arch)/sizeof(arch[0]) && x > arch[k][0]) ++k;
            const float *a = arch[k-1], *b = arch[k];
            float t = (x-a[0])/(b[0]-a[0]);
            float sy = a[1] + (b[1]-a[1])*t;
            float slope = ((b[1]-a[1])*y + b[2]-a[2])/(b[0]-a[0]);
            y = sy*y + a[2] + (b[2]-a[2])*t;
            v->ny /= sy;
            v->nz -= slope*dy/dx*v->ny;
        }
        v->y = y;
        floor = fminf(floor, y);
    }
    /* Restore the shared builder's original height and ground contact. */
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        /* The body uses the original 43-row height. The upper
         * point touches the top row after the fork is posed. */
        float base = worm_stem(i) ? 0 : floor;
        float height = worm_stem(i) ? fork_top : 43;
        v->y = (v->y-base)*1.8f/(height-base);
        v->ny *= (height-base)/43;
    }
    return 1;
}

/* Pin the shared Bob fangs in the gum by ramping tip displacement
 * along each tooth's local inward axis from root to tip. */
typedef struct {
    unsigned begin, end;
    float u, v, bias, dx, dy, dz;
} WormFang;

static void worm_fangs(unsigned i, float *x, float *y, float *z,
                       const WormFang *teeth, unsigned count, float cx, float cy)
{
    for (unsigned j = 0; j < count; ++j) {
        if (i < teeth[j].begin) break;
        if (i >= teeth[j].end) continue;
        float t = teeth[j].bias + (*x-cx)*teeth[j].u + (*y-cy)*teeth[j].v;
        *x += t*teeth[j].dx;
        *y += t*teeth[j].dy;
        *z += t*teeth[j].dz;
        break;
    }
}

/* G631 shows the dark throat head-on between two splayed hooks. */
static void worm_front_jaw(unsigned i, float *x, float *y, float *z)
{
    static const WormFang teeth[] = {
        {1859, 1890, 0.10155f, 0.13687f, 1.87014f, -1.44740f, 1.43057f, -0.87725f},
        {1890, 1921, -0.12214f, 0.15885f, 2.08151f, 0.53525f, 0.58926f, 0.96221f},
        {1921, 1952, -0.15969f, -0.14000f, 2.00107f, -0.36752f, 0.97081f, -0.11086f},
        {1952, 1982, 0.11834f, -0.15822f, 2.09685f, -0.61995f, -1.53211f, 0.42457f},
        {1982, 2011, -0.03595f, 0.20627f, 2.19924f, -1.08655f, 0.42629f, -0.04885f},
        {2070, 2089, 0.27919f, -0.00061f, 3.39392f, 0.38575f, 0.14523f, -0.06402f},
        {2089, 2108, 0.09355f, 0.27973f, 2.98914f, -0.18317f, 1.18262f, 0.21116f},
        {2146, 2165, -0.35730f, 0.05519f, 3.26839f, 0.38947f, 1.29951f, -0.03701f},
        {2165, 2184, -0.10943f, -0.32661f, 3.28396f, 0.31900f, -0.14712f, 0.02168f},
        {2184, 2203, 0.29774f, 0.06330f, 3.56580f, -0.64512f, -0.89327f, 0.03127f},
        {2203, 2221, 0.24001f, 0.19207f, 3.40609f, -0.12395f, -0.76184f, -0.08240f},
        {2221, 2239, 0.11362f, -0.35171f, 3.54731f, -0.12028f, 0.08712f, -0.13718f},
        {2257, 2275, 0.30835f, -0.14591f, 3.82390f, 0.62432f, 0.61190f, -0.71146f},
        {2292, 2310, -0.22796f, -0.34700f, 3.84085f, 0.22872f, -0.28581f, 0.36337f},
        {2310, 2328, 0.33768f, -0.07021f, 4.10522f, -1.01366f, -0.16968f, 0.11599f},
    };
    float a, b, c;
    if (i >= 2638) {
        if (i < 2726) {
            a = *x-13; b = *y-52; c = *z-94;
            *x = 9.877f + 0.964f*a - 0.484f*b + 0.464f*c;
            *y = 53.57f + 0.075f*a + 1.241f*b - 0.081f*c;
            *z = 89.5f + 0.88f*c - 0.54f*(a-0.35f*b);
        } else {
            a = *x-41; b = *y-46; c = *z-95;
            *x = 40.229f + 2.232f*a - 1.191f*b + 1.386f*c;
            *y = 46.305f + 0.604f*a + 1.052f*b + 0.035f*c;
            *z = 88 + 0.88f*c - 0.54f*(a-0.35f*b);
        }
        return;
    }
    a = *x-30.5f; b = *y-44.95f; c = *z-96.34f;
    *x = 31.32462f + 1.12484f*a + 0.21339f*b - 0.06997f*c;
    *y = 45.57201f - 0.17551f*a + 0.83538f*b - 0.03418f*c;
    *z -= 0.48161f*a + 0.09093f*b;
    worm_fangs(i, x, y, z, teeth, sizeof(teeth)/sizeof(teeth[0]), 30.7f, 45.55f);
}

/* G634 opens the throat around column 35, row 42. Turn both
 * sickles away from the lower lip to meet the outer points. */
static void worm_strike_jaw(unsigned i, float *x, float *y, float *z)
{
    static const WormFang teeth[] = {
        {1859, 1890, 0.08683f, 0.09721f, 1.89964f, 0.44564f, 0.79588f, 0.06334f},
        {1890, 1921, -0.09190f, 0.12109f, 1.94870f, 1.24851f, 0.50911f, -0.07795f},
        {1952, 1982, 0.06610f, -0.15656f, 2.20875f, -0.11084f, 0.06430f, -0.83417f},
        {2011, 2030, -0.07639f, 0.21380f, 2.84059f, 0.81262f, -0.01555f, -0.13903f},
        {2030, 2050, 0.16407f, -0.20104f, 3.28138f, -0.08143f, -0.57956f, 0.33717f},
        {2050, 2070, -0.03899f, -0.22623f, 3.07576f, 0.76581f, -0.70056f, -0.74203f},
        {2070, 2089, 0.25500f, -0.01802f, 3.49123f, 0.22776f, -0.66001f, 0.00255f},
        {2089, 2108, 0.10674f, 0.19809f, 3.03346f, 1.68762f, -0.13447f, 0.30722f},
        {2108, 2127, -0.21197f, 0.15842f, 3.30228f, -0.18693f, -0.83850f, 0.42860f},
        {2127, 2146, -0.21346f, -0.09243f, 3.23318f, 0.57891f, -0.73008f, 0.01866f},
        {2203, 2221, 0.20422f, 0.14392f, 3.57876f, 1.22588f, -1.08943f, 0.39257f},
        {2221, 2239, 0.02884f, -0.28191f, 3.65263f, 0.56657f, 0.47696f, 0.34590f},
        {2239, 2257, 0.05869f, 0.25575f, 3.40025f, -0.14505f, 0.24149f, -0.50293f},
        {2257, 2275, 0.26166f, -0.17883f, 4.05210f, 0.93541f, 1.25489f, 0.27747f},
        {2275, 2292, -0.29778f, -0.05014f, 4.02402f, 0.69066f, -1.30915f, -0.20723f},
    };
    float a, b, c;
    if (i >= 2638) {
        b = *y-49; c = *z-97;
        if (i < 2726) {
            a = *x-20;
            *x = 16.813f + 1.196f*a - 0.456f*b + 0.077f*c;
            *y = 51.649f + 0.981f*a + 1.102f*b - 0.314f*c;
        } else {
            a = *x-43;
            *x = 48.693f + 1.688f*a - 1.092f*b + 0.132f*c;
            *y = 45.56f + 1.289f*a + 0.633f*b + 0.08f*c;
        }
        *z = 93 + 0.70f*c;
        return;
    }
    a = *x-32; b = *y-41.25f; c = *z-101.63f;
    *x = 34.64946f + 1.01209f*a + 0.28557f*b + 0.08505f*c;
    *y = 42.45801f - 0.21918f*a + 0.82329f*b - 0.07404f*c;
    *z += 0.0269f*a - 0.14647f*b;
    worm_fangs(i, x, y, z, teeth, sizeof(teeth)/sizeof(teeth[0]), 35.5f, 42.15f);
    if (i >= 1828) {
        /* Keep the tooth roots under the gum of the open jaw. */
        *x = 35.4f + 0.93f*(*x-35.4f);
        *y = 42 + 0.93f*(*y-42);
        *z += i >= 2346 ? -2.25f : 0.21f + 0.023f*(*y-42);
    }
}

/* ReDMCSB DUNVIEW.C G0219:1642 and F0115:5321-5346,5356-5359.
 * Delta zero shows G633 even during a strike. Its two raised shell
 * points sit above the far jaw, with the red fork on the near loop.
 * Delta two at rest shows G631 with the fork on the far loop.
 * Only delta two can strike. G634 adds two points to the hooks.
 * Reuse the 73 rings of 15-magenta-worm.pipe and copies of its
 * closed accent_tail for the other two tips, horns and claws. */
static int worm_coil(DM1ModernCreatureMesh *mesh, int rear, int attack)
{
    const float rows = rear ? 58 : attack ? 67 : 59;
    const float columns = rear ? 57 : attack ? 64 : 62;
    const int16_t (*sections)[9] = rear ? worm_rear_sections :
        attack ? worm_strike_sections : worm_front_sections;
    const float sign = rear ? -1 : 1;
    static const float circle[16] = {
        1, 0.92387953f, 0.70710678f, 0.38268343f, 0, -0.38268343f, -0.70710678f,
        -0.92387953f, -1, -0.92387953f, -0.70710678f, -0.38268343f, 0,
        0.38268343f, 0.70710678f, 0.92387953f
    };
    float left = INFINITY, right = -INFINITY, near_z = INFINITY, far_z = -INFINITY;
    float low = INFINITY, high = -INFINITY;
    if (mesh->indexCount != 16296 || !worm_fork(mesh, rear ? 4 : attack ? 6 : 2)) return 0;
    for (unsigned i = 0; i < WORM_POINTS; ++i) {
        const DM1ModernCreatureVertex *v = mesh->vertices + i;
        left = fminf(left, sign*v->x);
        right = fmaxf(right, sign*v->x);
        near_z = fminf(near_z, v->z);
        far_z = fmaxf(far_z, v->z);
    }
    if (!(right > left && far_z > near_z)) return 0;
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        float x, y, z;
        if (i < DM1_MODERN_WORM_HIDE_VERTICES || worm_stem(i)) {
            /* Centre and two radial axes, in 1/256 of a native pixel.
             * The hide uses 16 points per ring, the tips use eight. */
            unsigned k = i < WORM_POINTS ? i : 1200 + i-WORM_POINTS;
            unsigned ring = k < 1168 ? k/16 : 73 + (k-1168)/8;
            unsigned j = k < 1168 ? k%16 : 2*(k%8);
            const int16_t *r = sections[ring];
            float u = circle[j], w = circle[(j+12)%16];
            x = (r[0] + r[3]*u + r[6]*w)/256;
            y = (r[1] + r[4]*u + r[7]*w)/256;
            z = (r[2] + r[5]*u + r[8]*w)/256;
            /* Keep the lower fork points on the same brown material
             * as the hooks. Only the two shell points use the hide. */
            if (i >= WORM_POINTS + 2*WORM_STEM && i < WORM_POINTS + 4*WORM_STEM)
                v->material = 0;
        } else if (rear) {
            /* Turn the lip, teeth and gullet together into the last
             * ring. The right hook curls out beyond the shell. */
            float a = 57*(-v->x-left)/(right-left) - 28.8f;
            float b = 14 - v->y*(58/1.8f);
            float c = 112*(far_z-v->z)/(far_z-near_z) - 15;
            x = 26 + 0.91f*a + 0.45f*c;
            y = 18 + 0.72f*b;
            z = 14 - 0.52f*a + 0.82f*c;
            if (i >= 2638 && i < 2726) {
                a = x-36; b = y-20; c = z-19;
                x = 33.256f + 1.496f*a - 0.766f*b - 0.939f*c;
                y = 16.291f + 1.410f*a + 1.578f*b + 0.500f*c;
            }
        } else {
            x = columns*(v->x-left)/(right-left);
            y = rows-v->y*(rows/1.8f);
            z = 112*(v->z-near_z)/(far_z-near_z);
            if (attack) worm_strike_jaw(i, &x, &y, &z);
            else worm_front_jaw(i, &x, &y, &z);
        }
        v->x = sign*(x-columns*0.5f)*(1.8f/rows);
        v->y = rows-y;
        v->z = sign*(z-56)*(1.8f/rows);
        low = fminf(low, v->y);
        high = fmaxf(high, v->y);
    }
    if (!(high > low)) return 0;
    for (unsigned i = 0; i < mesh->vertexCount; ++i)
        mesh->vertices[i].y = (mesh->vertices[i].y-low)*1.8f/(high-low);
    return rebuild_part_normals(mesh, 0, mesh->vertexCount, 0, mesh->indexCount);
}

/* G665 has a low, turned head with one visible eye at columns 48..55
 * and a descending tooth row. Work on the fitted CSB copy in scene
 * units. The part ranges follow 24-red-dragon.pipe. */
static void dragon_rest(DM1ModernCreatureVertex *v, unsigned i)
{
    const float unit = 0.98f/120;
    if (i < 90 || (i >= 1210 && i < 2634)) {
        /* Rotate tongue, skull, jaw, eyes and teeth together about
         * (61,50,122) in the 118x94x144 fit. X/Y/Z angles in degrees
         * are -22, 40, -20. Place the jaw at the near depth limit. */
        static const float r[3][3] = {
            { 0.71984631f,  0.09084464f,  0.68816316f},
            {-0.26200263f,  0.95362370f,  0.14817710f},
            {-0.64278761f, -0.28696530f,  0.71026404f},
        };
        float x = v->x - 2*unit, y = v->y - 50*unit, z = v->z - 50*(0.98f/144);
        float nx = v->nx, ny = v->ny, nz = v->nz;
        v->x = r[0][0]*x + r[0][1]*y + r[0][2]*z - 4.0f*unit;
        v->y = r[1][0]*x + r[1][1]*y + r[1][2]*z + 30.0f*unit;
        v->z = r[2][0]*x + r[2][1]*y + r[2][2]*z + 45.6589f*(0.98f/144);
        v->nx = r[0][0]*nx + r[0][1]*ny + r[0][2]*nz;
        v->ny = r[1][0]*nx + r[1][1]*ny + r[1][2]*nz;
        v->nz = r[2][0]*nx + r[2][1]*ny + r[2][2]*nz;
        const float depth = 0.98f/144;
        if ((i >= 1991 && i < 2024) || (i >= 2057 && i < 2077)) {
            /* G665 has a diagonal yellow eye from (48,45) to (55,52).
             * Fit the near iris and its slit together, then centre the
             * slit on the exposed surface. Keep their rest-space UVs. */
            const float dx = v->x + 8*unit;
            const float dy = v->y - 46*unit;
            const float nx0 = v->nx, ny0 = v->ny;
            const float det = 1.1f*1.2f - 0.55f*0.65f;
            v->x = 1.1f*dx - 0.55f*dy - 7.9f*unit;
            v->y = 1.2f*dy - 0.65f*dx + 45.3f*unit;
            v->z += 0.25f*depth;
            v->nx = (1.2f*nx0 + 0.65f*ny0)/det;
            v->ny = (0.55f*nx0 + 1.1f*ny0)/det;
            if (i >= 2057) {
                v->x -= 1.15f*unit;
                v->y += 0.8f*unit;
                v->z += 1.25f*depth;
            }
        } else if ((i >= 2024 && i < 2057) || (i >= 2077 && i < 2097)) {
            /* Keep the far eye behind the snout in perspective too. */
            v->x -= 7*unit;
        }
        /* Seat the sockets under the new orbital folds. */
        if (i >= 1901 && i < 1943) {
            v->z -= (i < 1922 ? 3.0f : 8.0f)*depth;
            if (i >= 1922) v->x -= 4*unit;
        }
        /* The two dark_socket nostril pairs sit on opposite slopes of
         * the turned snout. G665 has eight dark samples at x=69..71,
         * rows 62..65. Seat both pairs in the skull, keeping only the
         * near one visible. Depth is measured across 144 columns. */
        if (i >= 1956 && i < 1980) {
            /* Flatten the outer arch and its inner oval along the
             * slope of the muzzle. Both roots cross the skull surface. */
            int rim = i < 1969;
            float sx = rim ? 0.40f : 0.90f;
            float sy = rim ? 0.47f : 0.70f;
            const float sz = 0.67f;
            float slope = (rim ? -0.18f : -0.80f)*depth/unit;
            float dx = v->x - 4.6f*unit;
            v->x = (rim ? 11.8f : 11.25f)*unit + sx*dx;
            v->y = (rim ? 30.4f : 30.2f)*unit + sy*(v->y - 36.65f*unit);
            v->z = (rim ? 53.6f : 55.15f)*depth + sz*(v->z - 60.9f*depth) + slope*dx;
            v->nz /= sz;
            v->nx = (v->nx - slope*v->nz)/sx;
            v->ny /= sy;
        } else if (i >= 1943 && i < 1991) {
            v->x = 13.6f*unit + 0.45f*(v->x - 14*unit);
            v->y = 28*unit + 0.45f*(v->y - 29.45f*unit);
            v->z = 43*depth + 0.45f*(v->z - 48.45f*depth);
        }
        /* G665 rows 58..78. Tilt the tongue, lower teeth and jaw
         * together. Lift the skull behind the brow without shifting
         * the slanted eye or the nostril samples on the muzzle. */
        if (i < 90 || i >= 2276) {
            if (i >= 2562) {
                v->z -= 2*depth;
                v->x += 2.2f*unit;
            }
            v->y += 1.1f*unit - 0.10f*v->x;
            v->nx += 0.10f*v->ny;
        } else if (i >= 1210 && i < 1528 && v->y > 47*unit) {
            float h = v->y - 47*unit;
            v->x += 0.57f*h;
            v->y += 0.55f*h;
            v->ny = (v->ny - 0.57f*v->nx)/1.55f;
        }
    } else if (i < 342) {
        /* G665 peaks on the spine near x=63 at row six. Slope
         * the upper rib cage away from that crest to both shoulders.
         * Transform the normal by the inverse transpose of the fit. */
        const float x = v->x/unit - 5;
        const float h = fmaxf(0, v->y/unit - 44);
        const float radius = sqrtf(x*x + 4);
        const float rise = 0.125f - 0.0075f*radius;
        v->y += h*rise*unit;
        if (h > 0) {
            v->ny /= 1 + rise;
            v->nx += 0.0075f*h*x/radius*v->ny;
        }
        v->x = 1.04f*v->x - 1.5f*unit;
        v->nx /= 1.04f;
        /* Pull the lower ribs back behind the forelegs. The dorsal
         * ridge runs diagonally from the high spine to the far shoulder
         * and leaves room above the near eye. */
        if (v->y < 72*unit) {
            float drop = 72 - v->y/unit;
            float taper = 1 - 0.003f*drop;
            float shift = 0.16f - 0.003f*v->x/unit;
            v->x += drop*shift*unit;
            v->nx /= taper;
            v->ny = (v->ny + shift*v->nx)/0.84f;
            v->y += 0.16f*drop*unit;
        }
        float d = v->x/unit + 0.55f*(v->y/unit - 55) - 5;
        float offset = sqrtf(d*d + 12);
        v->z = 0.77f*v->z - (7 + 0.61f*(offset - 10))*unit;
        v->nz /= 0.77f;
        v->nx += 0.61f*d/offset*v->nz;
        v->ny += 0.61f*0.55f*d/offset*v->nz;
        /* Hollow the rib flanks below the shoulder blades. */
        float h0 = v->y/unit - 57;
        float width = 1 + h0*h0/170;
        float notch = 1 + (offset-19)*(offset-19)/38;
        v->z -= 8*unit/(width*notch);
        float slope = 16*(offset-19)*d/(38*offset*width*notch*notch);
        v->nx -= slope*v->nz;
        v->ny -= (0.55f*slope + 16*h0/(170*width*width*notch))*v->nz;
    } else if (i >= 477 && i < 1057) {
        /* Draw in the hindquarters while keeping the rear claws
         * behind the splayed forepaws. */
        const float side = v->x < 0 ? -1.0f : 1.0f;
        v->x += side*(-2.15f*unit - 0.025f*v->y);
        v->ny += 0.025f*side*v->nx;
        v->y = 0.82f*v->y + 16*unit;
        v->ny /= 0.82f;
    } else if (i < 477) {
        /* Tuck the gorget beneath the shoulder line. */
        v->z -= 26*(0.98f/144);
        v->y = 0.85f*v->y + 3*unit;
        v->ny /= 0.85f;
    } else if (i >= 3762) {
        /* The loop emerges above the left shoulder at row 35. Keep
         * its crown at row zero and transform normals by inverse transpose. */
        v->x = 0.9f*v->x - 0.18f*(v->y-94*unit) - 9.9f*unit;
        v->y = 0.5f*(v->y + 94*unit);
        v->nx /= 0.9f;
        v->ny = (v->ny + 0.18f*v->nx)/0.5f;
    } else if (i >= 2634 && i < 3414) {
        /* Pull the left arm back with its foot. Bring the shoulder
         * shields forward above the wrists. */
        int left = v->x < 0;
        v->x = 0.91f*v->x - 3*unit;
        v->nx /= 0.91f;
        if (v->y > 25*unit) {
            float reach = left ? 0.24f : 0.16f;
            v->z += reach*(v->y-25*unit);
            v->ny -= reach*v->nz;
        }
        if (left) {
            v->z -= 12.0f*unit;
            v->y *= 1.07f;
            v->ny /= 1.07f;
        }
    }
}

/* DUNVIEW.C G0219:1651 and F0115:5321-5358. G665 and G668 each
 * show three splayed digits on either side. Use the existing forefoot
 * triangle budget for a palm and three copies of the Bob digit and claw.
 * Each foot occupies 170 of the shared 174 vertex slots, with no change
 * to the following tail or to the side and rear meshes. */
static int dragon_forefeet(DM1ModernCreatureMesh *mesh, int attack)
{
    const float unit = 0.98f/120, depth = 0.98f/144;
    if (mesh->indexCount != 22764) return 0;
    for (unsigned side = 0; side < 2; ++side) {
        unsigned base = 3414 + 170*side, start = 19248 + 936*side;
        unsigned next = start;
        float spread = (attack ? 24 : 23)/32.0f;
        float pad = side ? 36 : -36;
        float wrist = attack ? 95 : side ? 99 : 82;
        float lift = attack || side ? 0 : 4;
        for (int part = 0; part < 4; ++part) {
            unsigned offset = part ? 50*(part-1) : 0;
            float sine = part ? (part-2)*spread : 0;
            float cosine = sqrtf(1-sine*sine);
            for (unsigned i = part ? 20 : 0; i < (part ? 70u : 20u); ++i) {
                DM1ModernCreatureVertex *v = mesh->vertices + base + offset + i;
                float x = dragon_foot[i][0]*0.01f, y = dragon_foot[i][1]*0.01f;
                float z = dragon_foot[i][2]*0.01f;
                float across = cosine*x + sine*z;
                v->x = (pad + across)*unit;
                v->y = (lift + y + (sine ? z*0.125f : 0))*unit;
                v->z = (wrist + cosine*z - sine*x - 72)*depth;
                v->material = i >= 52;
                v->u = 0.5f + across/165;
                v->v = 0.15f + (y + z*0.4f)/155;
            }
            for (unsigned i = part ? 108 : 0; i < (part ? 384u : 108u); ++i)
                mesh->indices[next++] = base + offset + dragon_foot_indices[i];
        }
        if (!rebuild_part_normals(mesh, base, base+170, start, next)) return 0;
    }
    return 1;
}

/* Replace the twelve irregular upper teeth in the local pose copy.
 * The turned G665 gum follows the slant of the muzzle. In G668,
 * fit the same shapes to the roots of the raised attack jaw. */
static int dragon_fangs(DM1ModernCreatureMesh *mesh, int attack)
{
    const float unit = 0.98f/120;
    unsigned base = 2097, next = 11898;
    float nearest = -INFINITY;
    for (unsigned tooth = 0; tooth < 12; ++tooth) {
        unsigned n = tooth < 2 ? 17 : tooth < 7 ? 15 : 14;
        unsigned point = tooth < 2 ? 0 : tooth < 7 ? 17 : 32;
        unsigned first = tooth < 2 ? 0 : tooth < 7 ? 90 : 168;
        DM1ModernCreatureVertex *v = mesh->vertices + base;
        if (attack) {
            float top = -INFINITY, bottom = INFINITY, x = 0, z = 0;
            for (unsigned j = 0; j < n; ++j) {
                top = fmaxf(top, v[j].y);
                bottom = fminf(bottom, v[j].y);
                x += v[j].x;
                z += v[j].z;
            }
            float length = (top-bottom)*1.29f;
            float radius = unit*(tooth < 2 ? 1.52f : tooth < 7 ? 1.44f : 1.30f);
            for (unsigned j = 0; j < n; ++j) {
                const int16_t *p = dragon_enamel[point+j];
                v[j].x = x/n + radius*p[0]/100;
                v[j].y = top + length*p[1]/100;
                v[j].z = z/n + radius*(p[2]+26)/100;
                nearest = fmaxf(nearest, v[j].z);
            }
        } else {
            const float *g = dragon_gum[tooth];
            for (unsigned j = 0; j < n; ++j) {
                const int16_t *p = dragon_enamel[point+j];
                float t = -p[1]*0.01f;
                v[j].x = (g[0]+g[4]*p[0]*0.01f+g[5]*t*t)*unit;
                v[j].y = (g[1]-g[3]*t)*unit;
                v[j].z = (g[2]-72 + g[4]*p[2]*0.01f + 1.8f*t - 0.88f*(1-t))*(0.98f/144);
            }
        }
        for (unsigned j = 0; j < 6*(n-2); ++j)
            mesh->indices[next++] = base + dragon_enamel_indices[first+j] - point;
        base += n;
    }
    /* As in the original shared attack, the longest fangs define
     * the near plane. Keep the entire row together at depth 144. */
    if (attack)
        for (unsigned i = 2097; i < base; ++i)
            mesh->vertices[i].z += 0.49f - nearest;
    return rebuild_part_normals(mesh, 2097, 2276, 11898, 12828);
}

/* ReDMCSB DUNGEON.C G0243:731 gives C24 a single full square.
 * F31E/J G665/667/668 span 118/115/120 columns. Fit the widest
 * frontal pose between the walls and keep one vertical scale when
 * turning. The 144-column G666 spans the full depth of that square. */
static int dragon_pose(DM1ModernCreatureMesh *mesh, int delta, int attack)
{
    const float unit = 0.98f/120;
    const float width = delta == 0 ? 115 : attack ? 120 : 118;
    const float height = delta == 0 ? 93 : 94;
    float left = INFINITY, right = -INFINITY, back = INFINITY, front = -INFINITY;
    if (mesh->vertexCount != 4038) return 0;
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        const DM1ModernCreatureVertex *v = &mesh->vertices[i];
        left = fminf(left, v->x);
        right = fmaxf(right, v->x);
        back = fminf(back, v->z);
        front = fmaxf(front, v->z);
    }
    const float sx = unit*width/(right-left), sy = height/1.8f;
    const float sz = 144/(front-back), depth = 0.98f/144;
    for (unsigned i = 0; i < mesh->vertexCount; ++i) {
        DM1ModernCreatureVertex *v = &mesh->vertices[i];
        float y = v->y*sy, z = (v->z-back)*sz;
        float dy = 1, dz = 1, slope = 0;
        /* The shared Bob face now rests lower (-0.698 instead of
         * -0.630), and the narrower feet changed the fit to 118
         * columns. Recenter the head as a unit on the G665 and
         * G666 eyes and muzzle before pitching it. */
        const int head = i < 90 || (i >= 1210 && i < 2634);
        const int refit_head = head && !attack && delta != 0;
        if (refit_head) y += 2.17f;
        if (delta == 3) {
            /* 24-red-dragon.pipe part order. Raise the muzzle over
             * the far paw and draw the planted forefoot back below
             * the shoulder. Keep teeth, eyes and tongue with the jaw. */
            if (head) {
                dy = 0.68f;
                y = dy*y + 34;
            } else if (i < 477) { /* chest and gorget */
                dy = 0.95f;
                dz = 0.99f;
                slope = -0.16f;
                z = dz*z - 6 + slope*(y-30);
                y = dy*y + 2;
            } else if (i < 1057) { /* hindquarters and rear claws */
                dy = 1.13f;
                dz = 1.30f;
                slope = -0.25f;
                z = dz*z - 13 + slope*(y-62);
                y *= dy;
            } else if (i < 1210) {
                y += 4;
            } else if (i < 3762) {
                const int far = v->x > 0;
                slope = (far ? -7.0f : 27.0f)/65;
                z += slope*(y-65);
                if (far) {
                    dy = 0.78f;
                    y = dy*y + 15;
                }
            }
        }
        v->x = (v->x - (left+right)*0.5f)*sx;
        if (refit_head) {
            v->x = 0.991f*v->x - 0.56f*unit;
            v->nx /= 0.991f;
        }
        v->y = y*unit;
        v->z = (z-72)*depth;
        /* Inverse transpose of the fit and the foreleg shear. */
        v->nx /= sx;
        v->nz /= sz*dz;
        v->ny = (v->ny/sy - slope*v->nz)/(unit*dy);
        v->nz /= depth;
        if (delta == 3 && i >= 90 && i < 342) {
            /* The ridge rises behind the shoulder and slopes down
             * into the neck. Hold the underside above the elbow. */
            float h = fmaxf(0, y-44);
            float slope = 0.31f - 0.007f*(z-40);
            v->y += slope*h*unit;
            if (h > 0) {
                v->ny /= 1+slope;
                v->nz += 0.007f*h*unit/depth*v->ny;
            }
        }
        if (delta == 3 && head) {
            /* Pitch the entire muzzle up toward the right edge. */
            v->y += 0.32f*(z-116)*unit;
            v->nz -= 0.32f*unit/depth*v->ny;
            if ((i >= 1901 && i < 1943) || (i >= 1991 && i < 2097)) {
                /* Turn the two orbital assemblies out from the skull.
                 * Keep the original dark rim and the slit on each iris. */
                int near_eye = i < 1922 || (i >= 1991 && i < 2024) ||
                               (i >= 2057 && i < 2077);
                float sign = near_eye ? -1 : 1;
                float lateral = sign*v->x/unit - (near_eye ? 10.7f : 18.6f);
                float fwd = z - (near_eye ? 127.4f : 123.0f);
                v->x = sign*(18.5f + fwd)*unit;
                v->y -= (near_eye ? 13.9f : 8.9f)*unit;
                v->z = (32.5f + (i >= 1991 ? 1.0f : 0) - 0.95f*lateral)*depth;
                float nx = v->nx;
                v->nx = sign*v->nz*depth/unit;
                v->nz = -sign*nx*unit/(0.95f*depth);
            } else if (i >= 1210 && i < 1528) {
                /* Bring the cheek back under the rim of the orbit. */
                v->z -= 0.26f*(144-z)*depth;
                v->nz /= 1.26f;
            } else if (i >= 2276 && i < 2562) {
                v->y += 2.4f*unit;
            } else if (i >= 1528 && i < 1670) {
                /* Shift the swept brow and cheek over the side eye. */
                v->z -= (i < 1600 ? 19 : 10)*depth;
                v->y -= (i < 1600 ? 6.5f : 3)*unit;
            }
        }
        /* DUNVIEW.C G0219:1651, F0115:5321–5327. Both sides use
         * G666. Lift the upper snout toward F31E/J rows 11–14,
         * leaving the eye and lower jaw fixed. Use the fitted column. */
        if (delta == 3 && head) {
            const float *fit = dragon_profile_muzzle;
            float column = 72 + v->z/depth;
            float h = v->y/unit - fit[2];
            if (column > fit[0] && h > 0) {
                float span = fit[1] - fit[0];
                float gain = fit[3]*fminf(1, (column-fit[0])/span);
                v->y += gain*h*unit;
                v->ny /= 1 + gain;
                if (column < fit[1])
                    v->nz -= fit[3]*h*unit/(span*depth)*v->ny;
            }
        }
        if (delta == 2 && !attack && (i < 2097 || i >= 2276)) dragon_rest(v, i);
        if (delta == 2 && attack) {
            /* The G668 spine rises above the ears. Round off the shoulders
             * and pull the rear claws behind the forelegs. */
            if (i >= 90 && i < 342) {
                float x = v->x/unit, h = fmaxf(0, y-44);
                float r = sqrtf(x*x+4);
                float rise = 0.35f-0.012f*r;
                v->y += h*rise*unit;
                if (h > 0) {
                    v->ny /= 1+rise;
                    v->nx += 0.012f*h*x/r*v->ny;
                }
            } else if (i >= 477 && i < 1057) {
                float upper = fmaxf(0, y-28);
                v->x -= 0.17f*upper*unit;
                if (upper > 0) v->ny += 0.17f*v->nx;
                v->y = (0.80f*y + 21)*unit;
                v->ny /= 0.80f;
            } else if ((i >= 1901 && i < 1943) || (i >= 1991 && i < 2097)) {
                /* Keep the eyes, sockets and slits together. The
                 * nostrils at 1943..1990 stay fixed on the muzzle. */
                float d = v->x > 0 ? 1 : -1;
                v->y += (0.21f*(d*v->x/unit-16)-5.25f)*unit;
                v->nx -= 0.21f*d*v->ny;
                v->x += (1.8f+2.55f*d)*unit;
                v->z += 3.2f*depth;
            } else if (i >= 1528 && i < 1727) {
                v->y -= 3.8f*unit;
            } else if (i >= 2276 && i < 2634) {
                /* Close the two sides of the lower jaw towards its tip. */
                float k = 0.34f+0.013f*y;
                v->x *= k;
                v->nx /= k;
                v->ny -= 0.013f*v->x/(unit*k)*v->nx;
            }
        }
    }
    if (delta == 3 || delta == 0) {
        /* G666 winds the tail around the visible hock. Reuse the
         * 23 rings and corner order of the shared animated span.
         * G667 sweeps the tip beyond the left shoulder instead. */
        const int16_t (*tail)[3] = delta ? dragon_profile_tail : dragon_rear_tail;
        for (unsigned i = 0; i < 276; ++i) {
            DM1ModernCreatureVertex *v = mesh->vertices + 3762 + i;
            v->x = tail[i][0]*(unit/100);
            v->y = tail[i][1]*(unit/100);
            v->z = (tail[i][2]-7200)*(depth/100);
        }
        if (!rebuild_part_normals(mesh, 3762, 4038, 21120, 22764)) return 0;
        if (!delta) return 1;
        /* The long, narrow last ring overwhelms the horizontal cap in
         * area weighting. Blend the tip normals toward the cap normal. */
        for (unsigned i = 4026; i < 4038; ++i) mesh->vertices[i].ny += 0.8f;
        return 1;
    }
    if (delta == 2 && (!dragon_forefeet(mesh, attack) || !dragon_fangs(mesh, attack))) return 0;
    if (delta == 2 && !attack) {
        /* G665. The old neck was entirely buried in the chest. Sweep
         * a continuous crest from the high ribs into the turned skull. */
        for (unsigned i = 0; i < 153; ++i) {
            DM1ModernCreatureVertex *v = mesh->vertices + 1057 + i;
            v->x = dragon_neck[i][0]*(unit/100);
            v->y = dragon_neck[i][1]*(unit/100);
            v->z = (dragon_neck[i][2]-7200)*(depth/100);
            v->u = 0.55f + v->x/(185*unit);
            v->v = 0.17f + (i/17)*0.024f;
        }
        for (unsigned i = 0; i < 906; ++i)
            mesh->indices[i+5958] = 1057 + dragon_neck_indices[i];
        /* G665. Seat the folds around the slanted eye and the upper
         * gum over the tooth roots. Keep each body_brow component
         * inside the skull's existing weighted range. */
        for (unsigned i = 0; i < 199; ++i) {
            DM1ModernCreatureVertex *v = mesh->vertices + 1528 + i;
            v->x = dragon_brow[i][0]*(unit/100);
            v->y = dragon_brow[i][1]*(unit/100);
            v->z = (dragon_brow[i][2]-7200)*(depth/100);
            v->u = 0.64f + v->x/(185*unit);
            v->v = 0.49f - v->y/(205*unit);
        }
        for (unsigned i = 0; i < 1110; ++i)
            mesh->indices[i+8760] = 1528 + dragon_brow_indices[i];
        return rebuild_part_normals(mesh, 1528, 1727, 8760, 9870) &&
               rebuild_part_normals(mesh, 1057, 1210, 5958, 6864);
    }
    if (delta == 2 && attack) {
        /* DUNVIEW.C G0219:1651, F0115:5321-5358. G668 has a cleft
         * tongue tapering to the lower teeth. Replace only dark_tongue
         * in the CSB attack copy, preserving the jaw and tooth ranges. */
        if (mesh->indexCount != 22764) return 0;
        for (unsigned i = 0; i < 90; ++i) {
            DM1ModernCreatureVertex *v = mesh->vertices + i;
            v->x = (dragon_tongue[i][0]+150)*(unit/100);
            v->y = (2400 + 0.965f*(dragon_tongue[i][1]-2400))*(unit/100);
            v->z = dragon_tongue[i][2]*(depth/100);
        }
        for (unsigned i = 0; i < 528; ++i)
            mesh->indices[i] = dragon_tongue_indices[i];
        /* The shared tail crosses the forehead. G668 has a narrow
         * rising point on the right, with a gap above the shoulder. */
        for (unsigned i = 0; i < 276; ++i) {
            DM1ModernCreatureVertex *v = mesh->vertices + 3762 + i;
            v->x = dragon_tail[i][0]*(unit/100);
            v->y = dragon_tail[i][1]*(unit/100);
            v->z = (dragon_tail[i][2]-7200)*(depth/100);
        }
        return rebuild_part_normals(mesh, 0, 90, 0, 528) &&
               rebuild_part_normals(mesh, 3762, 4038, 21120, 22764);
    }
    return 1;
}

/* The Bob light_eye part contains two separate eyes, followed by dark
 * slit overlays. Project each eye in its own rest-space bounds before
 * posing so its iris stays attached through the G665..668 transforms. */
static int dragon_eye_uv(DM1ModernCreatureMesh *mesh)
{
    float left[2] = {INFINITY, INFINITY}, right[2] = {-INFINITY, -INFINITY};
    float bottom[2] = {INFINITY, INFINITY}, top[2] = {-INFINITY, -INFINITY};
    for (unsigned i = 1991; i < 2057; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        if (v->material != 3) return 0;
        int side = v->x > 0.1f;
        left[side] = fminf(left[side], v->x);
        right[side] = fmaxf(right[side], v->x);
        bottom[side] = fminf(bottom[side], v->y);
        top[side] = fmaxf(top[side], v->y);
    }
    for (int side = 0; side < 2; ++side)
        if (!(right[side] > left[side] && top[side] > bottom[side])) return 0;
    for (unsigned i = 1991; i < 2057; ++i) {
        DM1ModernCreatureVertex *v = mesh->vertices + i;
        int side = v->x > 0.1f;
        v->u = 0.04f+0.92f*(v->x-left[side])/(right[side]-left[side]);
        v->v = 0.04f+0.92f*(v->y-bottom[side])/(top[side]-bottom[side]);
    }
    return 1;
}

int csb_v22_shared_creature_build(int type, int delta, int attack,
                                  float *vertices, size_t capacity,
                                  int *vertex_count)
{
    static const float cosine[4] = {-1, 0, 1, 0};
    /* delta is party direction minus creature direction. With +Z forward
     * in the shared model, delta 3 points to the viewer's right (+X). */
    static const float sine[4] = {0, -1, 0, 1};
    DM1ModernCreatureMesh *mesh;
    float cs, sn;
    int asset = csb_v22_shared_creature_index(type);
    if (asset < 0 || !vertices || !vertex_count || delta < 0 || delta > 3 ||
        (attack != 0 && attack != 1)) return 0;
    if (type == 1 || type == 3 || type == 8) {
        const CSB_SlotMesh *model = type == 1 ? slime_devil :
                                    type == 3 ? flying_eye : rive;
        return slot_mesh_build(&model[attack], type, vertices, capacity, vertex_count);
    }
    if (type == 4 || type == 16 || type == 17 || type == 22) {
        int pose = delta & 1 ? 1 : delta == 0 ? 2 : attack ? 3 : 0;
        const CSB_SlotMesh *model = type == 4 ? hellhound :
                                    type == 16 ? ant_man :
                                    type == 17 ? muncher : viper_demon;
        return slot_mesh_build(&model[pose], type, vertices, capacity, vertex_count);
    }
    /* ReDMCSB DUNVIEW.C G0219:1640-1642 and F0115:5321-5346.
     * Side and rear take precedence over G626, G630 and G634. */
    if ((type == 13 || type == 14 || type == 15) && delta != 2) attack = 0;
    /* DUNGEON.C G0243:730 (0x0038) gives the same precedence to
     * G662 and G663. F0115:5465-5466 reflects the profile at delta 1
     * and honors the explicit flip on G664. */
    /* G0243:673 (0x623D) uses G585 and G586 before G587.
     * F0115:5465-5468 also allows front and attack flips. */
    /* G0243:731 (0x97BD) likewise selects G666/667 before G668. */
    if ((type == 0 || type == 23 || type == 24) && delta != 2) attack = 0;
    /* G0243:721 (0xA3BD) selects G654 and G655 before checking attack.
     * Both sides use one template, mirrored by the viewport at delta 1. */
    const int oitu_side = type == 21 && (delta & 1);
    if (type == 21 && delta != 2) attack = 0;
    /* G0243:680 (0x6198) selects only G590, G591 and G592.
     * G590 plants the right foot. G591 and G592 plant the left.
     * Use the two Bob stride endpoints of the shared import. */
    const DM1ModernCreatureImport *giggler = NULL;
    float phase = 0;
    if (type == 2) {
        giggler = dm1_modern_creature_import(type);
        if (!giggler || !giggler->rest || !giggler->corners || !giggler->surfaces) return 0;
        attack = 0;
        phase = delta == 2 ? 1.5707963f : -1.5707963f;
    }
    if ((type == 0 || type == 2 || type == 13 || type == 15 ||
         type == 23 || type == 24) && delta == 1) delta = 3;
    /* DUNVIEW.C G0219:1633, F0115:5321-5346 and DUNGEON.C G0243:685.
     * Screamer has no side or rear view, including during attacks. */
    if (type == 6) delta = 2;
    /* G0243:699,719 (0x0225) select only G617/618 or G651/652.
     * The viewport applies the separate reflection bit. */
    if (type == 11 || type == 20) delta = 2;
    /* G0243:733 gives C26 GraphicInfo 0. F0115:5321-5346
     * selects G670 in every direction, including on attack. */
    if (type == 26) { delta = 2; attack = 0; }
    cs = cosine[delta];
    sn = sine[delta];
    mesh = (DM1ModernCreatureMesh *)malloc(sizeof(*mesh));
    if (!mesh) return 0;
    int built = type == 13 && delta != 2
        ? dm1_modern_couatl_mesh(delta ? DM1_COUATL_PROFILE : DM1_COUATL_REAR, 0, mesh)
        : dm1_modern_creature_mesh_build_pose(type, phase, (float)attack, mesh);
    if (!built || (type == 26 && !grey_lord_trim(mesh)) || (type == 15 && delta == 3 && !worm_profile(mesh)) ||
        (type == 15 && !(delta & 1) && !worm_coil(mesh, !delta, attack)) ||
        (giggler && (giggler->rest->indexCount != mesh->indexCount ||
                     mesh->indexCount % 3)) ||
        mesh->indexCount > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        capacity < (size_t)mesh->indexCount * 8u) {
        free(mesh);
        return 0;
    }
    if (type == 0) {
        if (mesh->vertexCount != 2860) { free(mesh); return 0; }
        scorpion_pose(mesh, delta, attack);
    }
    if (type == 11 && mesh->vertexCount != 2804) { free(mesh); return 0; }
    if (type == 20 && mesh->vertexCount != 2809) { free(mesh); return 0; }
    if (type == 26 && mesh->vertexCount != 3931) { free(mesh); return 0; }
    if (type == 6) screamer_pose(mesh);
    if (type == 23 && delta == 2) {
        if (mesh->vertexCount != 2782) { free(mesh); return 0; }
        chaos_front(mesh, attack);
    }
    if (type == 14 && (((delta & 1) && !vexirk_profile(mesh)) ||
                       (delta == 2 && !attack && !vexirk_eyes(mesh)))) {
        free(mesh);
        return 0;
    }
    const int casting = type == 14 && attack;
    unsigned shared_count = mesh->indexCount;
    if (casting) {
        /* bake_dm1_bob_creatures.py vexirk_visibility stops at light_cast.
         * Replace the four trailing light parts in G630 only. */
        const unsigned body = sizeof(dm1_modern_vexirk_visibility[0]) /
                              sizeof(dm1_modern_vexirk_visibility[0][0]);
        while (shared_count && mesh->indices[shared_count-1] >= body) --shared_count;
        const size_t count = shared_count + 3u * (sizeof(vexirk_cast_faces) /
                                                  sizeof(vexirk_cast_faces[0]));
        if (!shared_count || shared_count % 3 || shared_count == mesh->indexCount ||
            count > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES || capacity < count*8u) {
            free(mesh);
            return 0;
        }
    }
    /* The nominal Mummy reference is 82 pixels for 0.9 scene units. */
    float scale = (0.9f * shared_creatures[asset].height / 82.0f) / 1.8f;
    if (type == 24 &&
        (!dragon_eye_uv(mesh) || !dragon_pose(mesh, delta, attack))) {
        free(mesh);
        return 0;
    }
    if (type == 0 || type == 24) scale = 1;
    if (type == 21) {
        if (!(oitu_side ? oitu_profile(mesh) : oitu_stance(mesh, delta == 0, attack))) {
            free(mesh);
            return 0;
        }
        /* G654 already faces right. G655 still needs the half turn. */
        if (oitu_side) {
            cs = 1;
            sn = 0;
        }
        scale = 1;
    }
    /* F31 M618+33/34 and +67/68 have distinct
     * front and attack heights. */
    /* ReDMCSB DUNVIEW.C G0219:1641, F0115:5319-5394. F31E/J
     * G627..629 are 49 px high. G630 reaches 56 with raised sparks.
     * The shared builder normalizes each pose independently. */
    float rise = type == 11 ? (attack ? 1.0f : 73.0f/92.0f) :
                       type == 14 && attack ? 56.0f/49.0f :
                       type == 20 ? (attack ? 1.0f : 26.0f/80.0f) : 1.0f;
    float stretch = 1, centre = 0, lift = 0;
    float couatl_left = 0, couatl_bottom = 0;
    if (giggler || type == 6 || type == 11 || type == 13 || type == 20 || type == 23) {
        /* F31E/J G603/604 keep their normal scale. Leave 0.01 at the
         * ceiling for taller actors. G623..626 leave 9/5/0/5 rows of
         * shadow below the body and G624 spans a full square.
         * DUNVIEW.C G0219:1650 and M618+77 select G661..664. Use the
         * decoded F31 dimensions, including the 97-row G661. */
        const float unit = 0.99f/shared_creatures[asset].height;
        float width, left = INFINITY, right = -INFINITY;
        if (type == 13 || type == 23) scale = 0.99f/1.8f;
        if (giggler) {
            /* G591 stretches the lifted heel to the opposite edge
             * from the claw. G590 and G592 share a tighter stance. */
            width = (delta == 3 ? 47 : 42)*(0.9f/82);
        } else if (type == 6) {
            width = (attack ? 60 : 61)*(0.9f/82);
        } else if (type == 11) {
            /* The last seven rows of G617 and G618 are clear. Keep
             * the coals on the ground and the tips below the ceiling. */
            scale = 0.99f/1.8f;
            width = (attack ? 64 : 53)*(0.99f/92);
        } else if (type == 20) {
            /* The shared builder normalizes each pose by height.
             * G651 spans 95 pixels, G652 spans 85. Constrain the
             * resting fan to one square, leaving room at both edges. */
            width = attack ? 85*(0.9f/82) : 0.98f;
        } else if (type == 13) {
            const int rows = attack ? 90 : delta == 3 ? 93 : 96;
            const int shadow = attack || delta == 3 ? 5 : delta == 2 ? 9 : 0;
            rise = (rows - shadow)/96.0f;
            lift = shadow * unit;
            width = delta == 3 ? 0.98f : 64 * unit;
        } else {
            rise = (attack ? 95 : delta == 3 ? 94 : delta == 0 ? 96 : 97)/97.0f;
            width = (attack ? 59 : delta == 2 ? 54 : 64)*unit;
        }
        for (unsigned i = 0; i < mesh->vertexCount; ++i) {
            const DM1ModernCreatureVertex *v = &mesh->vertices[i];
            float x = scale * (cs*v->x + sn*v->z);
            left = fminf(left, x);
            right = fmaxf(right, x);
        }
        if (!(right > left)) { free(mesh); return 0; }
        centre = 0.5f * (left + right);
        stretch = width / (right - left);
        if ((type == 13 && !couatl_pose(mesh, centre/scale, (right-left)/scale, delta, attack)) ||
            (type == 23 && delta == 2 && !attack &&
             !chaos_welt_pose(mesh, centre/scale, (right-left)/scale)) ||
            (type == 23 && delta == 0 && !chaos_rear(mesh, (right-left)/scale)) ||
            (type == 23 && delta == 3 && !chaos_profile(mesh, centre/scale, (right-left)/scale)) ||
            (type == 23 && attack && !chaos_strike(mesh, centre/scale, (right-left)/scale))) {
            free(mesh);
            return 0;
        }
        if (type == 13 && delta == 3) {
            /* The fitted G624 rings can extend beyond the source square
             * and its five-row shadow. Measure the posed extremities. */
            float bottom = INFINITY, left = INFINITY;
            for (unsigned i = 0; i < mesh->vertexCount; ++i) {
                const DM1ModernCreatureVertex *v = &mesh->vertices[i];
                float x = (scale*(cs*v->x + sn*v->z) - centre)*stretch;
                float y = scale*v->y*rise + lift;
                bottom = fminf(bottom, y);
                left = fminf(left, x);
            }
            couatl_left = fmaxf(0, -0.49f - left);
            couatl_bottom = fmaxf(0, 5*(0.99f/96) - bottom);
            if (left >= -0.4f || bottom >= 0.2f) { free(mesh); return 0; }
            /* Taper the correction to zero away from the lower and left
             * extremities, keeping the eye, fin and fork guides in place. */
            couatl_left /= (-0.4f - left)*(-0.4f - left);
            couatl_bottom /= (0.2f - bottom)*(0.2f - bottom);
        }
    }
    if (type == 15) {
        /* Both shared poses span 1.8 units. F31E/J G631..634 use
         * 59/43/58/67 rows, including a distinct rear height. */
        const float heights[] = {58, 43, 59, 43};
        rise = (attack ? 67.0f : heights[delta]) / shared_creatures[asset].height;
    }
    unsigned giggler_band = 0;
    const int reverse = giggler && (delta == 0 || delta == 3);
    for (unsigned i = 0; i < shared_count; ++i) {
        const unsigned index = mesh->indices[i];
        if (index >= mesh->vertexCount) { free(mesh); return 0; }
        const DM1ModernCreatureVertex *v = &mesh->vertices[index];
        /* G592 keeps the high elbow on the viewer's right as in
         * G590. Reflect the rear stance in X and the profile in Z. */
        unsigned corner = reverse ? i - i%3 + (2 - i%3) : i;
        float *out = vertices + (size_t)corner * 8u;
        if (v->material >= 4 || !isfinite(v->u) || !isfinite(v->v)) {
            free(mesh);
            return 0;
        }
        out[0] = (scale * (cs*v->x + sn*v->z) - centre) * stretch;
        out[1] = scale * v->y * rise + lift;
        out[2] = scale * (-sn*v->x + cs*v->z);
        float couatl_dx = 0, couatl_dy = 0;
        if (couatl_left || couatl_bottom) {
            couatl_dx = fmaxf(0, -0.4f - out[0]);
            couatl_dy = fmaxf(0, 0.2f - out[1]);
            out[0] += couatl_left*couatl_dx*couatl_dx;
            out[1] += couatl_bottom*couatl_dy*couatl_dy;
        }
        unsigned material = v->material;
        if (type == 14) {
            /* F31E/J G627 and G630 retain red eyes (8). Only the
             * sparks use yellow (11) in the shared light slot.
             * bake_dm1_bob_creatures.py vexirk_eye_light requires
             * light_eyes first, with 84 vertices. The accent hands
             * are black at rest and red during the cast. */
            if (material == 3 && index < 84) material = 1;
            else if (material == 1 && !attack) material = 2;
        }
        out[3] = (material*144.0f + 1.5f +
                  141.0f*fminf(1, fmaxf(0, v->u))) / 576.0f;
        out[4] = (1.5f + 381.0f*fminf(1, fmaxf(0, v->v))) / 384.0f;
        if (type == 15) {
            /* The Bob hide wraps V once per annulus. Preserve all 18
             * folds, with a dark underside and a separate red tail. */
            if (material == 0) {
                float ny = v->ny/sqrtf(v->nx*v->nx + v->ny*v->ny + v->nz*v->nz);
                if (!(delta & 1) &&
                    (index < DM1_MODERN_WORM_HIDE_VERTICES || index >= WORM_POINTS + 2*WORM_STEM)) {
                    /* The coil exposes the side of each annulus at
                     * close range. Give each fold the full height of the
                     * unused strip below the throat. Keep the two sides
                     * of a seam in separate triangles. */
                    unsigned ring = index/16;
                    unsigned start = mesh->indices[i-i%3]/16;
                    float t = index < DM1_MODERN_WORM_HIDE_VERTICES
                        ? (ring - (start/4)*4)*0.25f
                        : (1 + (index-WORM_POINTS)%32/8)*0.25f;
                    out[3] = (2.50f + 0.46f*ny)/4;
                    out[4] = (240.5f + 136*t)/384;
                } else {
                    out[3] = (0.50f + 0.46f*ny)/4;
                    out[4] = index < DM1_MODERN_WORM_HIDE_VERTICES
                        ? (2 + 20*v->v)/384 : 0.98f;
                }
            } else if (material == 1) {
                out[4] = worm_stem(index) && index < WORM_POINTS + 2*WORM_STEM ? 0.25f : 0.75f;
            }
        }
        if (type == 24 && material == 2) {
            /* The first 90 vertices of 24-red-dragon.pipe are the
             * tongue. G668 rows 45..70 show grey inside a black mouth. */
            out[4] = index < 90 ? 0.75f : 0.25f;
            if (attack && index < 90) {
                out[3] = (2.5f + dragon_tongue[index][0]/2100.0f)/4;
                out[4] = 0.52f + (dragon_tongue[index][1]-2400)/13000.0f;
            }
        }
        if (type == 0) {
            float ny = v->ny / sqrtf(v->nx*v->nx + v->ny*v->ny + v->nz*v->nz);
            if (dm1_modern_scorpion_shell(type, index)) {
                /* The Bob pincers and tail start at 1873. Fit the
                 * two rest UV ranges linearly down their strips so
                 * a triangle cannot fold across several pit rows.
                 * U still selects the gold ramp by surface angle. */
                int band = index >= 1873;
                out[3] = (band + 0.50f + 0.45f*ny)/4;
                out[4] = band ? 0.25f + 0.03f*v->u + 0.10f*v->v :
                                0.50f - 0.025f*v->u - 0.05f*v->v;
            } else if (material == 1) {
                out[3] = 0.16f; /* amber pupils */
            } else if (material == 3) {
                out[4] = 0.125f;
            } else if (attack && index >= 2813) {
                out[3] = 0.875f;
                out[4] = 0.625f + 0.30f*ny;
            }
        }
        if (type == 6) {
            /* G603/604 show yellow tips down to row 29. The dome occupies
             * rows 0..23. Use matching UVs on its core and outer fronds. */
            if (material == 3) {
                out[4] = fminf(0.999f, fmaxf(0.001f, (v->y - 0.84f)/0.42f));
            } else if (material) {
                const float unit = 0.9f/82;
                float u = (out[0]/unit + (attack ? 27 : 27.5f))/54;
                float vcap = (60 - out[1]/unit)/26;
                out[3] = (1 + attack + u)/4;
                out[4] = fmaxf(0.001f, vcap);
            }
        }
        if (type == 13 || type == 23) {
            /* The G664 mask moves to column 31. */
            if (type == 23 && attack && index >= 2396) out[0] += 2*(0.99f/97);
            unsigned first = mesh->indices[i - i%3];
            unsigned slot = type == 13 ? couatl_slot(mesh, i - i%3, delta, attack) :
                chaos_slot(&mesh->vertices[first], first, delta, attack);
            /* G625 adds dark greys 1 and 2 either side of the grey
             * C tile. Its centre stays at x=504 for every pose. */
            if (type == 23 && delta == 3 && !attack && first >= 442 && first < 644 && slot < 2) {
                /* Map the near panel continuously into the dedicated G662
                 * fold tile. Other poses retain their original atlas slots. */
                const float unit = 0.99f/97;
                float column = 32 + out[0]/unit;
                float row = 94 - out[1]/(0.99f/94);
                column = fminf(63.75f, fmaxf(0.25f, column));
                row = fminf(93.6f, fmaxf(0.4f, row));
                out[3] = ((slot == 1 ? 288 : 432) + 144*column/64)/576;
                out[4] = (256 + 128*row/94)/384;
            } else if (type == 13 && !delta && couatl_joint(first) == 2) {
                /* G625 adds dark greys 1 and 2 either side of the grey C
                 * tile. Its centre stays at x=504 for every pose. */
                /* Map the fin above the flat cyan swatch. */
                const float unit = 0.99f/96;
                out[3] = (504 + 6*(out[0]/unit - 5))/576;
                out[4] = (4 + 3*out[1]/unit)/384;
            } else if (type == 13 && delta == 2 && !attack && first >= 2722 && first < 2782) {
                /* G623 has a closed jaw with two brown marks at row 42. */
                const float unit = 0.99f/96;
                out[3] = (72 + 6*(out[0]/unit - 4.5f))/576;
                out[4] = (96 + 8*(53.5f - out[1]/unit))/384;
            } else if (type == 13 && slot >= 12) {
                out[3] = (slot == 12 ? 456.0f : 552.0f)/576;
                out[4] = 320.0f/384;
            } else {
                out[3] = (slot%4 + 0.5f) / 4;
                out[4] = (slot/4 + 0.5f) / 3;
            }
        }
        if (giggler) {
            const DM1ModernCreatureSurface *s = &giggler->surfaces[giggler->corners[i]];
            if (i%3 == 0) giggler_band = giggler_slot(giggler, i, delta);
            if (giggler_band == 6 && delta == 3) {
                /* G591 has one lower eye, on the near cheek. G590
                 * projects the face after moving the head. */
                float x = fminf(0, 48*v->z/1.8f - 12);
                float y = 48 - 48*v->y/1.8f - 1.5f;
                /* Lower the eye into rows 14..17 while keeping the
                 * tongue at its original height across UV seams. */
                float t = fmaxf(0, fminf(1, (20-y)/3));
                float eye = t*t*(3-2*t);
                x -= 0.25f*(x+4.1f)*eye;
                y -= 1.2f*eye;
                out[3] = (432 + 14*fminf(10,fmaxf(-10,x)))/576;
                out[4] = (288 + 9*fminf(10,fmaxf(-10,y - 17)))/384;
            } else {
                out[3] = (144*(giggler_band%4) + 1.5f + 141*s->u)/576;
                out[4] = (192*(giggler_band/4) + 1.5f + 189*s->v)/384;
            }
        }
        if (type == 14 && material == 0) {
            /* 14-vexirk.pipe body_robe and body_sash (Bob parts 437/438).
             * The shared cylindrical V is 1.5 times rest height. Undo
             * that repeat before clamping so the cast keeps its belt.
             * Other cloth, including the low cuffs, samples plain grey. */
            float height = index >= 1693 && index < 2335 ?
                           v->v / (1.5f * 1.8f) : 1.0f;
            out[4] = (1.5f + 381.0f*height) / 384.0f;
            /* A rear seam triangle must never interpolate across the
             * front knot. Both edges of the band are identical. */
            if (i % 3 == 2) {
                float *a = out - 16, *b = out - 8;
                if (fmaxf(a[3], fmaxf(b[3], out[3])) -
                    fminf(a[3], fminf(b[3], out[3])) > 0.125f)
                    a[3] = b[3] = out[3] = 1.5f / 576.0f;
            }
        }
        float nx = (cs*v->nx + sn*v->nz) / stretch;
        float ny = v->ny / rise;
        float nz = -sn*v->nx + cs*v->nz;
        /* Inverse transpose of the tapered position map's Jacobian. */
        if (couatl_dx) nx /= 1 - 2*couatl_left*couatl_dx;
        if (couatl_dy) ny /= 1 - 2*couatl_bottom*couatl_dy;
        if (reverse && delta == 0) {
            out[0] = -out[0];
            nx = -nx;
        }
        if (giggler) giggler_fit(delta, out, &nx, &ny);
        if (type == 11) {
            /* The shared shell, coals, tongues and smoke interpolate
             * across the heat ramp. Offset the bands along each curl. */
            static const float heat[] = {0.06f,0.96f,0.89f,0.45f};
            out[2] *= stretch;
            nz /= stretch;
            if (attack) flame_fork(index, out, nx, &ny);
            float bend = sinf(27*v->x + 12*v->z + 11*v->y);
            out[3] = heat[material] + 0.035f*bend;
            out[4] = (attack + 0.05f + 0.9f*v->y/1.8f + 0.04f*bend)*0.5f;
        }
        if (type == 20) {
            /* Preserve the shallow fan and round column in depth. */
            out[2] *= stretch;
            nz /= stretch;
            water_vertex(v, index, attack, out, &nx, &ny, &nz);
        }
        if (type == 26) grey_lord_vertex(index, out, &nx, &ny, nz);
        if (casting) {
            /* F31E/J G630 spans columns 10..55 and rows 8..21 in red.
             * The right hand reaches further. Move its cuff with it. */
            const float unit = 0.9f/82;
            if (v->material == 1) {
                /* Preserve the half-span of 23 pixels about column 33.
                 * The shared fingertips reach 18.375 from center. */
                const float sx = 1.68f, sy = 1.50f;
                out[0] = sx*out[0] + copysignf(1, out[0])*(23 - 18.375f*sx)*unit + unit;
                out[1] = (out[1] - 42*unit)*sy + 41.7f*unit;
                out[2] += unit;
                nx /= sx;
                ny /= sy;
            } else if (out[0] > 0 && ((index >= 2335 && index < 2779) ||
                       (index >= 3465 && index < 3545) || index >= 3723)) {
                /* 14-vexirk.pipe sleeves, cuff, lining and welt. */
                out[0] *= 1.12f;
                nx /= 1.12f;
            }
        }
        float length = sqrtf(nx*nx + ny*ny + nz*nz);
        if (!(length > 0) || !isfinite(length)) { free(mesh); return 0; }
        out[5] = nx / length;
        out[6] = ny / length;
        out[7] = nz / length;
    }
    if (giggler && !giggler_pose(mesh, vertices, delta)) {
        free(mesh);
        return 0;
    }
    if (casting) {
        const CSB_SlotMesh arcs = SLOT_MESH(vexirk_cast);
        int arc_count;
        if (!slot_mesh_build(&arcs, type, vertices + shared_count*8u,
                             capacity - shared_count*8u, &arc_count)) {
            free(mesh);
            return 0;
        }
        shared_count += arc_count;
    }
    *vertex_count = (int)shared_count;
    free(mesh);
    return 1;
}

void csb_v22_vexirk_fit_cast(float *vertices, int count)
{
    /* The hood occupies the inner 18 columns. Leave those undistorted
     * and bend the extended arms and sparks progressively inward,
     * mapping each outer tip to 0.01 short of the quarter-cell edge. */
    const float unit = 0.9f/82, hood = 9*unit;
    const float k = 1/(0.24f - hood) - 1/(32*unit - hood);
    for (int i = 0; i < count; ++i) {
        float *v = vertices + i*8;
        float offset = fabsf(v[0]) - hood;
        if (offset <= 0) continue;
        float divisor = 1 + k*offset;
        v[0] = copysignf(hood + offset/divisor, v[0]);
        /* The local horizontal scale is the reciprocal square. */
        v[5] *= divisor*divisor;
        float len = sqrtf(v[5]*v[5] + v[6]*v[6] + v[7]*v[7]);
        v[5] /= len;
        v[6] /= len;
        v[7] /= len;
    }
}

static float slime_noise(int x, int y, int period)
{
    unsigned h = (unsigned)(x % period) * 73856093u ^
                 (unsigned)(y % period) * 19349663u;
    h ^= h >> 13;
    h *= 1274126177u;
    return (float)(h & 65535u) / 65535.0f;
}

static float slime_field(float u, float v, int period)
{
    float x = u * period, y = v * period;
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float a = x - floorf(x), b = y - floorf(y);
    a = a*a*(3.0f-2.0f*a);
    b = b*b*(3.0f-2.0f*b);
    float top = slime_noise(ix, iy, period)*(1-a) +
                slime_noise(ix+1, iy, period)*a;
    float bottom = slime_noise(ix, iy+1, period)*(1-a) +
                   slime_noise(ix+1, iy+1, period)*a;
    return top*(1-b) + bottom*b;
}

/* G617 has red only at its foot. G618 adds red inside the upper
 * forks and two dark brown pixels at the red to brown transition.
 * Sample the two poses in separate halves of the heat ramp. */
static uint8_t flame_ink(float heat, float v)
{
    int attack = v >= 0.5f;
    float y = (2*v - attack - 0.05f)/0.9f;
    if (y < 0.16f) return heat > 0.77f ? 8 : 0;
    if (y > 0.90f && !attack) return 0;
    if (heat < (attack ? 0.24f : 0.28f)) return 0;
    if (attack && y > 0.58f && heat > 0.59f && heat < 0.60f) return 3;
    if (attack && y > 0.42f && heat > 0.60f) return 8;
    if (heat > (attack ? 0.39f : 0.76f)) return 5;
    return 12;
}

/* Use the two currents of dm1_modern_scene.c water_detail for both
 * the F31 color bands and the slopes of the wet surface. */
static float water_wave(float u, float v, float *slope)
{
    float a = 6.2831853f*(13*u - 6), b = 6.2831853f*(13*v - 5);
    float h = a + 0.65f*sinf(b), k = b + 0.45f*sinf(2*a-b);
    if (slope) {
        float ch = cosf(h), ck = cosf(k), bend = 0.45f*cosf(2*a-b);
        slope[0] = 0.19f*ch + 0.26f*bend*ck;
        slope[1] = 0.13f*(1-bend)*ck + 0.1235f*cosf(b)*ch;
    }
    return 0.60f*sinf(h) + 0.40f*sinf(k);
}

/* The three water bands share their wave coordinates. Use the
 * shared model's 0.9 relief and narrow the highlight on each crest.
 * F31 supplies the colors. The surface roughness is an approximation. */
int csb_v22_water_elemental_detail(uint8_t *detail, size_t capacity)
{
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 144; ++x) {
        float slope[2];
        float wave = water_wave(x/143.0f, (y%192)/191.0f, slope);
        float crest = fmaxf(0, wave - 0.60f);
        float rough = 0.32f - 0.25f*(0.30f*wave + 1.35f*crest*crest);
        float nx = -0.9f*slope[0], ny = -0.9f*slope[1];
        float inv = 127.5f/sqrtf(1 + nx*nx + ny*ny);
        uint8_t *p = detail + (y*576 + x)*4;
        for (int m = 0; m < 3; ++m, p += 144*4) {
            p[0] = (uint8_t)(128 + inv*nx);
            p[1] = (uint8_t)(128 + inv*ny);
            p[2] = (uint8_t)(128 + inv);
            p[3] = (uint8_t)(255*rough + 0.5f);
        }
        /* The spray and thrown drops use their own curved normals.
         * Their UVs select an ink by height, with no wave coordinates. */
        p[0] = p[1] = 128;
        p[2] = 255;
        p[3] = y < 192 ? 72 : 54;
    }
    return 1;
}

/* G0219:1647 packs replacement ordinals 5 and 6 for inks 9 and 10.
 * Sample the shared water_detail waves in the active CSB palette. */
static uint8_t water_ink(int material, float u, float v)
{
    if (material == 3) {
        if (v > 0.5f) return u < 0.52f ? 0 : 12;
        return u < 0.50f ? 14 : 15;
    }
    const int surge = v < 0.5f;
    v = 2*v - (surge ? 0.0f : 1.0f);
    float wave = water_wave(u, v, NULL);
    if (wave > 0.98f) return 15;
    /* The exposed G652 crests have darker channels between the
     * bright streams. Use map ink 9 there without changing G651. */
    if (material == 1) return wave < (surge ? -0.20f : -0.5f) ? 9 : 14;
    if (wave > (surge ? 0.55f : 0.76f)) return 14;
    return wave > (material == 2 ? 0.22f : -0.11f) ? 9 : 10;
}

/* G0219:1653 uses palette index 4 for transparency. Preserve the
 * folds of the shared robe and keep gold separate from white trim. */
static uint8_t grey_lord_ink(int band, float u, float v)
{
    float row = (v*2 - band/4 - 0.04f)*(90/0.92f);
    switch (band) {
    case 0:
        u += (slime_field(u,v,41)-0.5f)*0.15f;
        return u < 0.38f ? 1 : u < 0.77f ? 2 : 13;
    case 1: {
        float x = fabsf((u-0.5f)*12/0.47f);
        if (row > 15 && x < 5.8f) {
            float strand = x*(1 + 0.07f*(row-16)) + 0.14f*sinf(row);
            return cosf(4.2f*strand) < -0.75f ? 13 : 15;
        }
        float arc = row + 0.088f*x*x;
        return fabsf(arc-4.1f) < 0.48f || x > 8.6f ? 13 : 15;
    }
    case 2: return u < 0.41f ? 1 : u < 0.77f ? 3 : 5;
    case 3: return 14;
    case 4: return 10;
    case 5:
        /* A red stitch on the lapel below the belt and
         * a second mark where the binding reaches the hem. */
        if ((row >= 50 && row < 51) || row > 85) return 8;
        return u < 0.32f ? 1 : 11;
    case 6: return u < 0.61f ? 3 : u < 0.85f ? 5 : 9;
    default: return u < 0.30f ? 0 : u < 0.65f ? 13 : 15;
    }
}

/* G0219:1629 and M618+6 give G590..592. The clear index is B.
 * Use the shared contrast atlas for the cyan/blue arms, brown hide
 * and green legs. Keep the paired pupils clear of the skin grain. */
static uint8_t giggler_ink(int x, int y)
{
    if (x >= 288 && y >= 192) {
        float u = (x - 432)/14.0f, v = 17 + (y - 288)/9.0f;
        float dx = fabsf(u) - 4.1f, dy = v - 14.3f;
        float eye = dx*dx + dy*dy;
        if (eye < 1.35f) return 0;
        if (eye < 4.0f) return dy < -0.65f ? 15 : 13;
        /* G590 rows 17..23. The two lip folds part around the
         * tongue, which narrows and curls to the viewer's left. */
        float lip = fabsf(u + 0.5f);
        if (lip < 4.6f && fabsf(v - 18.6f + 0.025f*lip*lip) < 0.63f) return 0;
        if (v >= 18.5f && v < 19.8f && fabsf(lip-2.5f) < 1.0f) return 0;
        float t = v - 19.5f;
        if (t >= 0.4f && t < 4.5f && fabsf(u + 0.2f + 0.14f*t*t) < 1.55f-0.26f*t)
            return 8;
        /* Recess the eye sockets and carry the darker brow down
         * the cheeks. Leave the eye highlights clear of the hide. */
        if (dy < -1 && eye < 9.0f) return 3;
        return fabsf(u) + 0.5f*fabsf(v-16) < 7 ? 5 : 3;
    }
    static const uint8_t tones[] = {14,4,3,5,6,7};
    unsigned slot = 4*(y/192) + x/144;
    const int size = DM1_MODERN_CREATURE_ATLAS_SIZE;
    int sample = ((y%192)*size/192)*size + (x%144)*size/144;
    int contrast = dm1_modern_giggler_detail[sample];
    return tones[(slot & ~1u) + (contrast > (slot & 1 ? 114 : 142))];
}

/* G584..587 show yellow ridges over a gold and brown shell. Cyan
 * and blue highlights run across the claws and the tail plates.
 * G587 adds short grey marks on the sting and beside the fangs. */
static uint8_t scorpion_ink(int band, float u, float v)
{
    if (band == 2) return 0;
    if (band == 3) return v < 0.25f ? 15 : v < 0.5f ? 12 : v < 0.75f ? 1 : 2;
    float grain = slime_field(u,v*0.65f,10);
    float ridge = u + (grain-0.5f)*0.17f +
                  (slime_field(u,v*3,45)-0.5f)*0.06f;
    if (band == 1 && grain > 0.79f && u > 0.45f)
        return grain > 0.85f ? 4 : 14;
    if (ridge < 0.08f) return 0;
    return ridge < 0.31f ? 3 : ridge < 0.50f ? 5 : ridge < 0.74f ? 9 : 11;
}

/* ReDMCSB DUNVIEW.C G0219:1627, F0115:5313-5331 select the four
 * gold and brown G584..587 views. Adapt dm1_modern_scene.c's
 * chitin_detail to CSB's 144 by 384 shell strips. U follows the
 * underside-to-ridge ink ramp, V follows the Bob rest surface.
 * Roughen recessed pits and keep the exposed ridges polished. */
int csb_v22_scorpion_detail(uint8_t *detail, size_t capacity)
{
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        float nx = 0, ny = 0, rough = x < 432 ? 0.26f : 0.34f;
        if (x < 288) {
            float u = (x%144)/143.0f, v = y/383.0f;
            float a = 23*u + 31*v, b = 16*u - 43*v;
            float ridge = 3*a + 1.3f*sinf(b);
            float dx = 0.54f*b + 0.19f*sinf(a), dy = 0.70f*a + 0.29f*cosf(b);
            dx -= floorf(dx + 0.5f);
            dy -= floorf(dy + 0.5f);
            float pit = fmaxf(0, 1 - 24*(dx*dx + dy*dy));
            float slope = (x < 144 ? 0.22f : 0.26f)*cosf(ridge);
            /* Fine grain follows the same field as the ink edges. */
            float grain = slime_field(u,v*3,45);
            nx = slope + 3.2f*pit*(dx + dy);
            ny = 0.77f*slope + 3.2f*pit*(dy - dx);
            nx += 0.50f*(grain - slime_field(u+1.0f/143,v*3,45));
            ny += 0.50f*(grain - slime_field(u,(v+1.0f/383)*3,45));
            rough = 0.52f - 0.09f*u - 0.055f*sinf(ridge) + 0.050f*pit*pit;
        }
        float inv = 1.0f/sqrtf(nx*nx + ny*ny + 1);
        size_t i = ((size_t)y * 576 + x)*4;
        detail[i] = (uint8_t)(128 + 127*nx*inv);
        detail[i+1] = (uint8_t)(128 + 127*ny*inv);
        detail[i+2] = (uint8_t)(128 + 127*inv);
        detail[i+3] = (uint8_t)(255*rough + 0.5f);
    }
    return 1;
}

/* G603 has thirteen small black gaps in its green surface. In G604
 * they widen and a fourteenth opens on the left. Measure their centres
 * in native columns and rows, relative to the 60-row frame. */
static const float screamer_pores[][2] = {
    {25,1}, {35,1}, {16.5f,5.5f}, {42.5f,5.5f}, {30,6.5f},
    {19.5f,11}, {38,12}, {12.5f,13.5f}, {47,13.5f}, {25.5f,15.5f},
    {18.5f,19.5f}, {33.5f,19.5f}, {41,19}, {8.5f,8.5f}
};

static uint8_t screamer_ink(int band, float u, float v)
{
    if (band == 0) {
        /* Rest-space cylindrical UVs keep the bark on the moving roots. */
        float grain = slime_field(u + 0.008f*sinf(20*v), v*0.44f, 49);
        return grain < 0.12f ? 12 : grain > 0.55f ? 5 : 3;
    }
    if (band == 3) return v > 0.38f ? 11 : 3;
    const int attack = band == 2;
    const float x = u*54 + 2.5f, y = v*26 - 0.5f;
    for (int i = 0; i < 13 + attack; ++i) {
        float dx = x-screamer_pores[i][0], dy = y-screamer_pores[i][1];
        if (dx*dx + dy*dy < (attack ? 2.45f : 0.70f)) return 0;
    }
    float grain = slime_field(u, v*0.48f, 60);
    return grain > 0.84f ? 4 : grain > 0.53f ? 7 : 6;
}

/* G603/604 show dark pores across a green dome above a fibrous trunk.
 * The F31 image has no normal or roughness data. These inferred slopes
 * follow the same rest-space pore centers as the color field. */
static float screamer_canopy_height(float u, float v, int attack)
{
    float x = u*54 + 2.5f, y = v*26 - 0.5f;
    float height = 0.52f*slime_field(u, v*0.48f, 60) +
                   0.30f*slime_field(u + 0.007f, v*0.48f, 105) +
                   0.18f*sinf(119*u + 3*sinf(37*v))*sinf(83*v + 5*u);
    for (int i = 0; i < 13 + attack; ++i) {
        float dx = x-screamer_pores[i][0], dy = y-screamer_pores[i][1];
        float radius = attack ? 2.45f : 0.70f;
        float t = fmaxf(0, 1-(dx*dx + dy*dy)/radius);
        height -= 0.45f*t*t;
    }
    return height;
}

static float screamer_bark_height(float u, float v)
{
    float bend = 0.008f*sinf(20*v);
    return 0.72f*slime_field(u + bend, v*0.44f, 49) +
           0.28f*sinf(201.06193f*(u + bend) + 2*sinf(31*v));
}

int csb_v22_screamer_detail(uint8_t *detail, size_t capacity)
{
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 144; ++x) {
        float u = x/143.0f, v = y/383.0f;
        for (int band = 0; band < 4; ++band) {
            float nx = 0, ny = 0, rough = 0.60f;
            if (band == 0) {
                float h = screamer_bark_height(u, v);
                nx = 0.95f*(h - screamer_bark_height(u+0.003f, v));
                ny = 0.95f*(h - screamer_bark_height(u, v+0.003f));
                rough = 0.81f + 0.06f*(h-0.5f);
            } else if (band < 3) {
                int attack = band == 2;
                float h = screamer_canopy_height(u, v, attack);
                nx = 1.10f*(h - screamer_canopy_height(u+0.003f, v, attack));
                ny = 1.10f*(h - screamer_canopy_height(u, v+0.003f, attack));
                rough = 0.56f + 0.18f*(0.5f-h);
            }
            float inv = 127.5f/sqrtf(1 + nx*nx + ny*ny);
            uint8_t *p = detail + 4*((size_t)y*576 + band*144 + x);
            p[0] = (uint8_t)(127.5f + inv*nx + 0.5f);
            p[1] = (uint8_t)(127.5f + inv*ny + 0.5f);
            p[2] = (uint8_t)(127.5f + inv + 0.5f);
            p[3] = (uint8_t)(255*rough + 0.5f);
        }
    }
    return 1;
}

/* Rest-space streaks follow the shell UVs authored for the shared Oitu.
 * The field is periodic so filtering across the texture edge stays smooth. */
static float oitu_shell(float u, float v)
{
    const float tau = 6.28318530718f;
    float warp = sinf(tau*(2.0f*u - 3.0f*v));
    float streak = sinf(tau*(5.0f*u + 3.0f*v) + 0.75f*warp);
    float grain = sinf(tau*(23.0f*u + 11.0f*v) + warp);
    return 0.5f + 0.32f*streak + 0.12f*warp + 0.06f*grain;
}

int csb_v22_oitu_detail(uint8_t *detail, size_t capacity)
{
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < CSB_V22_SHARED_TEXTURE_HEIGHT; ++y) {
        for (int x = 0; x < CSB_V22_SHARED_TEXTURE_WIDTH; ++x) {
            int band = x / 144;
            float u = (float)(x % 144) / 143.0f, v = (float)y / 383.0f;
            float nx = 0, ny = 0, roughness;
            if (band == 0) {
                const float du = 1.0f/143.0f, dv = 1.0f/383.0f;
                nx = -2.0f * (oitu_shell(u+du, v) - oitu_shell(u-du, v));
                ny = -2.0f * (383.0f/143.0f) *
                    (oitu_shell(u, v+dv) - oitu_shell(u, v-dv));
                roughness = 0.30f + 0.16f*oitu_shell(u, v);
            } else {
                static const float rough[] = {0.36f, 0.51f, 0.21f, 0.19f};
                roughness = rough[band];
            }
            float length = sqrtf(nx*nx + ny*ny + 1.0f);
            size_t i = ((size_t)y * CSB_V22_SHARED_TEXTURE_WIDTH + x) * 4u;
            detail[i] = (uint8_t)(127.5f + 127.5f*nx/length + 0.5f);
            detail[i+1] = (uint8_t)(127.5f + 127.5f*ny/length + 0.5f);
            detail[i+2] = (uint8_t)(127.5f + 127.5f/length + 0.5f);
            detail[i+3] = (uint8_t)(roughness*255.0f + 0.5f);
        }
    }
    return 1;
}

/* ReDMCSB DUNVIEW.C G0219:1641, F0115:5319-5394. F31E/J G627
 * rows 29/30 are yellow over tan, with the right-hand knot and ends
 * spanning rows 28..35. G628/629 continue the band alone. G630 adds
 * seven rows above it. Measure from the hem in both poses. */
static int vexirk_tie(float u, float v)
{
    float row = 49.0f * (1.8f - 1.8f*v) / (1.8f - 0.035f);
    /* Waist radius ~8 source pixels, circumference ~50. */
    float arc = (u - 0.5f) * 50.0f;
    if (row >= 28 && row < 32 && fabsf(arc - 3.5f) < 1.4f) return 11;
    if (row >= 31 && row < 36 && fabsf(arc - 3.5f) < 0.55f) return 11;
    if (row >= 31 && row < 35 && fabsf(arc - 5.2f - 0.22f*(row-31)) < 0.55f)
        return row < 32 ? 10 : 11;
    if (row >= 29 && row < 31) return row < 30 ? 11 : 10;
    return 1;
}

/* F31 G627-630 show a grey robe and a yellow woven sash. The
 * source colors define their borders. The weave is a Modern material
 * interpretation in the robe's rest-space UVs. */
int csb_v22_vexirk_detail(uint8_t *detail, size_t capacity)
{
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int slot = x / 144;
        float nx = 0, ny = 0;
        float rough = slot == 1 ? 0.34f : slot == 2 ? 0.70f : 0.28f;
        if (slot == 0) {
            float u = (x - 1.0f) / 141.0f, v = (y - 1.0f) / 381.0f;
            int sash = vexirk_tie(u, v) != 1;
            float warp = 6.2831853f * 32.0f * u;
            float weft = 6.2831853f * 96.0f * v;
            float crossing = cosf(warp * 0.5f) * cosf(weft * 0.5f);
            nx = (sash ? 0.09f : 0.14f) * sinf(warp) * (0.75f + 0.25f*crossing);
            ny = (sash ? 0.09f : 0.14f) * sinf(weft) * (0.75f - 0.25f*crossing);
            rough = (sash ? 0.48f : 0.82f) + 0.025f*crossing;
        }
        float inv = 1.0f / sqrtf(1 + nx*nx + ny*ny);
        size_t i = ((size_t)y * 576 + x)*4;
        detail[i] = (uint8_t)(128 + 127*nx*inv);
        detail[i+1] = (uint8_t)(128 + 127*ny*inv);
        detail[i+2] = (uint8_t)(128 + 127*inv);
        detail[i+3] = (uint8_t)(255*rough + 0.5f);
    }
    return 1;
}

/* Infer a damp, uneven membrane from the mottled green in G588-589.
 * The edged horns and the inside of the mouth scatter more light. */
int csb_v22_slime_devil_detail(uint8_t *detail, size_t capacity)
{
    static const float roughness[] = {
        0.27f, 0.33f, 0.29f, 0.78f, 0.47f, 0.57f, 0.61f, 0.53f
    };
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int slot = (y/192)*4 + x/144;
        float nx = 0, ny = 0, rough = roughness[slot];
        if (slot < 3) {
            float u = (x%144)/143.0f, v = (y%192)/191.0f;
            float h = slime_field(u,v,36);
            nx = 0.78f*(h - slime_field(u + 0.01f,v,36));
            ny = 0.78f*(h - slime_field(u,v + 0.01f,36));
            rough += 0.14f*(slime_field(u,v,8) - 0.5f);
        }
        float inv = 1.0f/sqrtf(nx*nx + ny*ny + 1);
        size_t i = ((size_t)y * 576 + x)*4;
        detail[i] = (uint8_t)(128 + 127*nx*inv);
        detail[i+1] = (uint8_t)(128 + 127*ny*inv);
        detail[i+2] = (uint8_t)(128 + 127*inv);
        detail[i+3] = (uint8_t)(255*rough + 0.5f);
    }
    return 1;
}

/* Infer a reflective cornea and shallow ridges in the red and
 * brown membranes. G594/595 supply only the indexed colors. */
int csb_v22_flying_eye_detail(uint8_t *detail, size_t capacity)
{
    static const float roughness[] = {
        0.41f, 0.59f, 0.54f, 0.46f, 0.30f, 0.18f,
        0.31f, 0.19f, 0.23f, 0.20f, 0.58f, 0.66f
    };
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int slot = (y/128)*4 + x/144;
        float nx = 0, ny = 0, rough = roughness[slot];
        if (slot == 3 || slot == 10) {
            float u = (x%144)/143.0f, v = (y%128)/127.0f;
            float fold = sinf(148*u + 7*cosf(13*v + 5*u));
            nx = 0.13f*fold;
            ny = 0.08f*fold*sinf(13*v + 5*u);
            rough += 0.05f*fold;
        }
        float inv = 1.0f/sqrtf(nx*nx + ny*ny + 1);
        size_t i = ((size_t)y * 576 + x)*4;
        detail[i] = (uint8_t)(128 + 127*nx*inv);
        detail[i+1] = (uint8_t)(128 + 127*ny*inv);
        detail[i+2] = (uint8_t)(128 + 127*inv);
        detail[i+3] = (uint8_t)(255*rough + 0.5f);
    }
    return 1;
}

/* F31 has indexed colors only. Approximate coarse fur with sweeping
 * grooves along the coat and mane. Keep the eyes and fangs smooth. */
int csb_v22_hellhound_detail(uint8_t *detail, size_t capacity)
{
    static const float roughness[] = {
        0.76f, 0.63f, 0.18f, 0.32f, 0.55f, 0.29f, 0.83f, 0.40f
    };
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int slot = (y/192)*4 + x/144;
        float nx = 0, ny = 0, rough = roughness[slot];
        /* C04 eyes and fire share red and yellow. All four poses
         * keep the eyes above row 85. Soften reflections over the
         * lower G599 jet without changing the glints or palette. */
        if ((slot == 2 || slot == 3) && y > 96)
            rough += (0.90f - rough)*fminf(1, (y - 96)/16.0f);
        if (slot == 0 || slot == 1 || slot == 4) {
            float u = (x%144)/143.0f, v = (y%192)/191.0f;
            float grain = sinf(300*u + 140*v + 6*sinf(16*v + 9*u));
            nx = 0.16f*grain;
            ny = 0.045f*grain + 0.07f*cosf(130*v + 27*u);
            rough += 0.08f*grain;
        }
        float inv = 1.0f/sqrtf(nx*nx + ny*ny + 1);
        size_t i = ((size_t)y * 576 + x)*4;
        detail[i] = (uint8_t)(128 + 127*nx*inv);
        detail[i+1] = (uint8_t)(128 + 127*ny*inv);
        detail[i+2] = (uint8_t)(128 + 127*inv);
        detail[i+3] = (uint8_t)(255*rough + 0.5f);
    }
    return 1;
}

/* G635-638 provide indexed color only. Estimate a glossy eye, satin
 * carapace, matte joints and open wood grain. Use a subtle local
 * normal variation on the shell and a stronger grain on the club. */
int csb_v22_ant_man_detail(uint8_t *detail, size_t capacity)
{
    static const float roughness[] = {
        0.39f, 0.56f, 0.71f, 0.35f, 0.19f, 0.31f,
        0.79f, 0.66f, 0.83f, 0.40f, 0.71f, 0.71f
    };
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int slot = (y/128)*4 + x/144;
        float u = (x%144)/143.0f, v = (y%128)/127.0f;
        float nx = 0, ny = 0, rough = roughness[slot];
        if (slot == 6 || slot == 7 || slot == 8) {
            float grain = sinf(162*u + 3*sinf(9*v + 16*u));
            nx = 0.18f*grain;
            ny = 0.03f*cosf(73*v + 16*u);
            rough += 0.05f*grain;
        } else if (slot == 0 || slot == 1 || slot == 3) {
            float crease = sinf(116*v + 2.7f*cosf(22*u));
            nx = 0.035f*cosf(89*u + 18*v);
            ny = 0.074f*crease;
            rough += 0.035f*crease;
        }
        float inv = 1.0f/sqrtf(nx*nx + ny*ny + 1);
        size_t i = ((size_t)y * 576 + x)*4;
        detail[i] = (uint8_t)(128 + 127*nx*inv);
        detail[i+1] = (uint8_t)(128 + 127*ny*inv);
        detail[i+2] = (uint8_t)(128 + 127*inv);
        detail[i+3] = (uint8_t)(255*rough + 0.5f);
    }
    return 1;
}

static float rockpile_field(float u, float v, int nx, int ny);
static float rockpile_noise(int x, int y, int nx, int ny);
static float rockpile_height(int material, float u, float v);

static const uint8_t *viper_front_texel(int x, int y)
{
    int u = x%288-48, v = y-61;
    u = (u < 0 ? 0 : u > 191 ? 191 : u) + (x/288)*192;
    v = v < 0 ? 0 : v > 260 ? 260 : v;
    return viper_map[v*384 + u];
}

int csb_v22_viper_front_ink(int x, int y)
{
    if (x < 0 || y < 0 || x >= 576 || y >= 384) return -1;
    return viper_front_texel(x, y)[0];
}

/* Each projected sample has two live F31 inks, a normal difference and
 * the sculpt's roughness. Filter the material masks along with the inks
 * so scales fade at the metal rim, horns, eyes and claws. */
enum { VIPER_NX = 3, VIPER_NY, VIPER_ROUGH, VIPER_HIDE, VIPER_BELLY };

static void viper_sample(const uint8_t *t, const uint8_t palette[16][3], float out[8])
{
    float w = t[2]/255.0f;
    for (int c = 0; c < 3; ++c)
        out[c] = ((1-w)*palette[t[0]][c] + w*palette[t[1]][c])*(255.0f/63.0f);
    out[VIPER_NX] = (t[3]-128)/127.0f;
    out[VIPER_NY] = (t[4]-128)/127.0f;
    out[VIPER_ROUGH] = t[5];
    out[VIPER_HIDE] = out[VIPER_BELLY] = 0;
    for (int j = 0; j < 2; ++j) {
        float amount = j ? w : 1-w;
        if (t[j] == 3 || t[j] == 5) out[VIPER_HIDE] += amount;
        if (t[j] >= 8 && t[j] <= 10) out[VIPER_BELLY] += amount;
    }
}

/* G657's yellow eyes sit under a dark brow. Restore their narrow
 * downward slopes, slit pupils and the two red insets on the pendant
 * after filtering. Positions are in the 64 by 87 source projection. */
static void viper_accents(float col, float row, const uint8_t palette[16][3], float s[8])
{
    float span = fabsf(col-37);
    if (row < 13 && span < 8) {
        float a = (span-4.9f)/2.28f;
        float b = (row-9.45f + 0.73f*a)/1.13f;
        float d = a*a + b*b;
        if (d >= 2.5f) return;
        float iris = fminf(1, fmaxf(0, 3.8f - 3.2f*d));
        float slit = (span-4.55f)/0.44f;
        float pupil = fminf(1, fmaxf(0, 1.8f - 1.5f*(slit*slit +
                                                  (b+0.46f)*(b+0.46f))));
        float blend = fminf(1, 2.5f-d);
        for (int c = 0; c < 3; ++c) {
            float yellow = (1-pupil)*palette[11][c]*(1-0.22f*d) + pupil*palette[0][c];
            float lid = palette[10][c];
            s[c] += blend*((lid + iris*(yellow-lid))*(255.0f/63.0f) - s[c]);
        }
        s[VIPER_NX] += iris*0.28f*a*(col > 37 ? 1 : -1);
        s[VIPER_NY] += iris*0.33f*b;
        s[VIPER_ROUGH] += iris*(80-s[VIPER_ROUGH]);
        s[VIPER_HIDE] *= 1-blend;
    }
    if (row > 13 && row < 19 && span < 4) {
        /* White fangs flank the red tongue (rows 15 through 17). */
        float t = row-17.0f;
        float a = (span-1.55f+0.12f*t)/fmaxf(0.08f, 0.36f-0.18f*t);
        float fang = fminf(1, fmaxf(0, 1.8f - a*a - 0.63f*t*t));
        for (int c = 0; c < 3; ++c)
            s[c] += fang*(palette[15][c]*(255.0f/63.0f) - s[c]);
        s[VIPER_NX] += fang*0.36f*a*(col > 37 ? 1 : -1);
        s[VIPER_NY] += fang*0.25f*t;
        s[VIPER_HIDE] *= 1-fang;
    }
    /* Unlike the snout, the collar is centred on column 34. */
    span = fabsf(col-34);
    if (row > 23 && row < 30 && span < 4) {
        float a = (span-2.0f)/0.88f, b = (row-26.5f)/0.69f;
        float gem = fminf(1, fmaxf(0, 1.58f - a*a - b*b));
        for (int c = 0; c < 3; ++c)
            s[c] += gem*(palette[8][c]*(255.0f/63.0f)*(0.80f+0.2f*gem)-s[c]);
        s[VIPER_NX] += gem*0.35f*a*(col > 34 ? 1 : -1);
        s[VIPER_NY] += gem*0.35f*b;
    }
}

static void viper_relief(int x, int y, const float s[8], uint8_t *color, uint8_t *detail)
{
    float nx = s[VIPER_NX], ny = s[VIPER_NY], rough = s[VIPER_ROUGH];
    float u = x/576.0f, v = y/768.0f;
    float grain = rockpile_field(u, v, 251, 293)-0.5f;
    float shade = 0.99f + 0.045f*grain;
    nx += 0.032f*grain;
    ny += 0.03f*(rockpile_field(v, u, 313, 277)-0.5f);
    rough += 8*grain;

    if (s[VIPER_HIDE] > 0) {
        /* Overlapping rounded scales. Curve the rows around the
         * muscles and tail with the sculpt's tangent normals. */
        float a = x*0.095f + nx*0.72f + 0.24f*sinf(y*0.049f);
        float b = y*0.143f + ny*0.64f + 0.36f*sinf(x*0.043f);
        float row = floorf(b);
        a += 0.5f*row;
        float dx = a-floorf(a)-0.5f;
        float dy = b-row+1.65f*dx*dx;
        if (dy > 1) {
            dx += dx > 0 ? -0.5f : 0.5f;
            dy = b-row-1+1.65f*dx*dx;
        }
        float lip = fmaxf(0, 5*dy-4);
        nx += s[VIPER_HIDE]*dx*(0.39f + 0.29f*lip);
        ny += s[VIPER_HIDE]*(0.17f*(dy-0.45f)+0.18f*lip);
        shade += s[VIPER_HIDE]*(0.076f - 0.21f*dx*dx - 0.16f*lip);
        rough += s[VIPER_HIDE]*(23*lip - 10);
    }
    if (s[VIPER_BELLY] > 0) {
        /* The red belly has wide smooth scutes with fine longitudinal
         * striae following the sweep of the coil. */
        float rib = sinf(1.09f*x + 0.31f*y + 0.9f*sinf(y*0.085f));
        nx += s[VIPER_BELLY]*0.054f*rib;
        shade += s[VIPER_BELLY]*(0.037f*rib - 0.23f*fabsf(ny) - 0.17f*fabsf(nx));
    }
    for (int c = 0; c < 3; ++c)
        color[c] = (uint8_t)fminf(255, s[c]*shade+0.5f);
    color[3] = 255;
    float nz = sqrtf(fmaxf(0.01f, 1-nx*nx-ny*ny));
    float inv = 127/sqrtf(nx*nx+ny*ny+nz*nz);
    detail[0] = (uint8_t)(128.5f+nx*inv);
    detail[1] = (uint8_t)(128.5f+ny*inv);
    detail[2] = (uint8_t)(128.5f+nz*inv);
    detail[3] = (uint8_t)fmaxf(70, fminf(206, rough+0.5f));
}

/* The mirrored kernels sample either side of the baked texel centre
 * at +/-1/4. Both sum to one, preserving flat palette colours. */
static void viper_filter(int phase, const float a[8], const float b[8],
                         const float c[8], float out[8])
{
    float w = phase ? 0.13f : 0.38f;
    for (int k = 0; k < 8; ++k)
        out[k] = w*a[k] + 0.49f*b[k] + (0.51f-w)*c[k];
}

int csb_v22_viper_front_material(const uint8_t palette[16][3],
                                uint8_t *rgba, uint8_t *detail, size_t capacity)
{
    if (!palette || !rgba || !detail || rgba == detail ||
        capacity < CSB_V22_VIPER_FRONT_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    /* Filter each 192x261 projection separately, streaming three rows
     * with one extra sample at each end. Clamp the outer padding before
     * GL builds mips to limit colour bleed between the two views. */
    const int width = CSB_V22_VIPER_FRONT_WIDTH;
    float rows[3][194][8];
    for (int side = 0; side < 2; ++side) {
        for (int y = -1; y <= 261; ++y) {
            float (*next)[8] = rows[(y+1)%3];
            for (int x = 0; x < 194; ++x)
                viper_sample(viper_front_texel(side*288 + 47+x, 61+y), palette, next[x]);
            if (y < 1) continue;
            for (int j = 0; j < 2; ++j) {
                float (*top)[8] = rows[(y-1)%3], (*mid)[8] = rows[y%3];
                float line[3][8];
                int row = 2*(y-1)+j;
                size_t start = 4*((size_t)(row+122)*width + side*576);
                for (int x = 0; x < 194; ++x) {
                    viper_filter(j, top[x], mid[x], next[x], line[x%3]);
                    if (x < 2) continue;
                    for (int i = 0; i < 2; ++i) {
                        int col = 2*(x-2)+i;
                        size_t dst = start + 4*(96+col);
                        float s[8];
                        viper_filter(i, line[(x-2)%3], line[(x-1)%3], line[x%3], s);
                        if (side == 0 && row < 180)
                            viper_accents((col+0.5f)/6, (row+0.5f)/6, palette, s);
                        viper_relief(col+96, row+122, s, rgba+dst, detail+dst);
                    }
                }
                for (int x = 0; x < 96; ++x) {
                    memcpy(rgba+start+4*x, rgba+start+4*96, 4);
                    memcpy(detail+start+4*x, detail+start+4*96, 4);
                    memcpy(rgba+start+4*(480+x), rgba+start+4*479, 4);
                    memcpy(detail+start+4*(480+x), detail+start+4*479, 4);
                }
            }
        }
    }
    for (int y = 0; y < CSB_V22_VIPER_FRONT_HEIGHT; ++y) {
        if (y >= 122 && y < 644) continue;
        size_t src = 4*width*(y < 122 ? 122 : 643);
        memcpy(rgba+4*y*width, rgba+src, 4*width);
        memcpy(detail+4*y*width, detail+src, 4*width);
    }
    return 1;
}

int csb_v22_viper_demon_detail(uint8_t *detail, size_t capacity)
{
    static const float roughness[] = {
        0.49f, 0.53f, 0.32f, 0.58f, 0.43f, 0.46f,
        0.40f, 0.18f, 0.27f, 0.30f, 0.38f, 0.32f
    };
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int slot = (y/128)*4 + x/144;
        float nx = 0, ny = 0, rough = roughness[slot];
        if (slot < 2 || (slot >= 4 && slot <= 6)) {
            /* Offset adjacent rows of scales by half a pitch. */
            float u = (x%144)/143.0f, v = (y%128)/127.0f;
            float a = 38*u + 42*v, b = 38*u - 42*v;
            nx = 0.08f*(sinf(a) + sinf(b));
            ny = 0.09f*(sinf(a) - sinf(b));
            rough += 0.039f*(cosf(a) + cosf(b));
        }
        float inv = 1.0f/sqrtf(nx*nx + ny*ny + 1);
        size_t i = ((size_t)y * 576 + x)*4;
        detail[i] = (uint8_t)(128 + 127*nx*inv);
        detail[i+1] = (uint8_t)(128 + 127*ny*inv);
        detail[i+2] = (uint8_t)(128 + 127*inv);
        detail[i+3] = (uint8_t)(255*rough + 0.5f);
    }
    return 1;
}

/* G631..634 use the active registers 9/10 for the hide, brown
 * edges, white teeth, and a red tip. F0093 map ownership changes
 * both hide colours on map 4 (DUNVIEW.C:1747,2805-2815). */
static int worm_ink(int material, int x, int y, int base)
{
    if (material == 1 && y < 192) return 8;
    if (material) return base;
    if (x < 19) return 3;
    if (y > 364) return x > 115 ? 5 : 10;
    int row = (y+18)%20, band = (y+18)/20;
    if (row < 2 || row > 18 || x > 129) return 5;
    if (y > 310 && x > 117 && row > 7 && row < 12) return 11;
    int mark = (x + 7*band + (row-8)*(row-8)/3)%31;
    if (row < 11 && mark < 15) return 9;
    return mark < 4 && x > 80 ? 5 : 10;
}

/* G665..668 use red body registers 9 and 10. Reuse the periodic Bob
 * dragon shell tile, sampling it bilinearly in the CSB body UVs. */
static float dragon_scale_height(float u, float v)
{
    const int size = DM1_MODERN_DRAGON_SCALE_SIZE;
    float x = u*3*size, y = v*6*size;
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float a = x-floorf(x), b = y-floorf(y);
    int x0 = (ix%size+size)%size, x1 = (x0+1)%size;
    int y0 = (iy%size+size)%size, y1 = (y0+1)%size;
    float top = dm1_modern_dragon_scales[y0*size+x0]*(1-a) +
                dm1_modern_dragon_scales[y0*size+x1]*a;
    float bottom = dm1_modern_dragon_scales[y1*size+x0]*(1-a) +
                   dm1_modern_dragon_scales[y1*size+x1]*a;
    return fminf(1, fmaxf(0, (top*(1-b)+bottom*b-105.0f)/50.0f));
}

int csb_v22_red_dragon_detail(uint8_t *detail, size_t capacity)
{
    static const float roughness[4] = {0.59f, 0.39f, 0.55f, 0.22f};
    const float du = 1.0f/143, dv = 1.0f/383;
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int material = x/144;
        float u = (x%144)/143.0f, v = y/383.0f;
        float nx = 0, ny = 0, rough = roughness[material];
        if (material == 0) {
            nx = -0.55f*(dragon_scale_height(u+du,v)-dragon_scale_height(u-du,v));
            ny = -0.55f*(383.0f/143)*
                (dragon_scale_height(u,v+dv)-dragon_scale_height(u,v-dv));
            rough += 0.10f*(0.5f-dragon_scale_height(u,v));
        } else if (material == 1) {
            /* Fine growth lines in the pale claws and teeth. */
            float phase = 6.2831853f*(u*21 + 0.24f*sinf(v*6.2831853f));
            nx = 0.15f*cosf(phase);
            ny = 0.025f*cosf(phase);
            rough += 0.025f*sinf(phase);
        } else if (material == 3) {
            float a = 2*u-1, b = 2*v-1, r = sqrtf(a*a+b*b);
            float rim = fminf(1, fmaxf(0, (r-0.70f)/0.28f));
            rim = rim*rim*(3-2*rim);
            nx = 0.045f*rim*a;
            ny = 0.045f*rim*b;
            rough += 0.17f*rim;
        }
        float length = sqrtf(1+nx*nx+ny*ny);
        size_t i = 4u*((size_t)y*576+x);
        detail[i] = (uint8_t)(127.5f+127.5f*nx/length+0.5f);
        detail[i+1] = (uint8_t)(127.5f+127.5f*ny/length+0.5f);
        detail[i+2] = (uint8_t)(127.5f+127.5f/length+0.5f);
        detail[i+3] = (uint8_t)(255*rough+0.5f);
    }
    return 1;
}

int csb_v22_shared_creature_texture(int type, const uint8_t palette[16][3],
                                    uint8_t *rgba, size_t capacity)
{
    int asset = csb_v22_shared_creature_index(type);
    if (asset < 0 || !palette || !rgba ||
        capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int material = x / 144;
        float u = (float)(x % 144) / 143.0f, v = (float)y / 383.0f;
        float shade;
        if (type == 24 && material == 0) {
            float height = dragon_scale_height(u,v);
            float blend = 0.12f+0.88f*height;
            size_t dst = 4u*((size_t)y*576+x);
            for (int c = 0; c < 3; ++c) {
                float color = palette[10][c]*(1-blend)+palette[9][c]*blend;
                rgba[dst+c] = (uint8_t)(color*(255.0f/63.0f)+0.5f);
            }
            rgba[dst+3] = 255;
            continue;
        }
        if (type == 24 && material == 3) {
            /* G665 has a yellow eye bordered by dark socket pixels.
             * The separate dark slit remains geometry over this iris. */
            float a = 2*u-1, b = 2*v-1, r = sqrtf(a*a+b*b);
            float rim = fminf(1, fmaxf(0, (r-0.70f)/0.28f));
            rim = rim*rim*(3-2*rim);
            float angle = atan2f(b,a);
            float fibers = 0.94f + 0.035f*cosf(27*angle+5*r) +
                           0.025f*cosf(43*angle-9*r);
            size_t dst = 4u*((size_t)y*576+x);
            for (int c = 0; c < 3; ++c) {
                float color = palette[11][c]*fibers*(1-rim) +
                              palette[10][c]*0.55f*rim;
                rgba[dst+c] = (uint8_t)(color*(255.0f/63.0f)+0.5f);
            }
            rgba[dst+3] = 255;
            continue;
        }
        if (type == 0 || type == 1 || type == 2 || type == 3 || type == 4 || type == 6 || type == 8 ||
            type == 11 || type == 13 || type == 15 || type == 16 || type == 17 || type == 20 || type == 22 || type == 23 || type == 26 ||
            (type == 14 && material == 0)) {
            /* C03, C13, C16, C22 and C23 need two extra rows.
             * C01, C04, C08 and C17 use one extra row each. */
            static const uint8_t eye_lower[] = {11, 15, 7, 6, 13, 12, 5, 3};
            static const uint8_t slime_lower[] = {9, 5, 12, 3};
            static const uint8_t hound_lower[] = {1, 15, 3, 15};
            static const uint8_t viper_lower[] = {9, 10, 8, 11, 15, 13, 1, 2};
            static const uint8_t couatl_lower[] = {15, 3, 8, 11, 7, 10, 5, 12};
            static const uint8_t chaos_lower[] = {8, 11, 13, 10, 2, 3, 0, 0};
            static const uint8_t ant_lower[] = {8, 15, 3, 5, 12, 13, 0, 0};
            static const uint8_t rive_lower[] = {11, 12, 0, 8};
            static const uint8_t muncher_lower[] = {15, 11, 12, 13};
            int row = y / (type == 3 || type == 13 || type == 16 || type == 22 || type == 23 ? 128 : 192);
            int color = type == 0 ? scorpion_ink(material, u, v)
                      : type == 2 ? giggler_ink(x, y)
                      : type == 6 ? screamer_ink(material, u, v)
                      : type == 11 ? flame_ink(x/575.0f, v)
                      : type == 15 ? worm_ink(material, x, y, shared_creatures[asset].colors[material])
                      : type == 20 ? water_ink(material, u, v)
                      : type == 26 ? grey_lord_ink(row*4 + material, u, v)
                      : type == 14 ? vexirk_tie((x - 1.0f) / 141.0f,
                                                (y - 1.0f) / 381.0f)
                      : !row ? shared_creatures[asset].colors[material]
                      : type == 1 ? slime_lower[material]
                      : type == 3 ? eye_lower[(row - 1)*4 + material]
                      : type == 4 ? hound_lower[material]
                      : type == 22 ? viper_lower[(row - 1)*4 + material]
                      : type == 23 ? chaos_lower[(row - 1)*4 + material]
                      : type == 13 ? couatl_lower[(row - 1)*4 + material]
                      : type == 16 ? ant_lower[(row - 1)*4 + material]
                      : type == 8 ? rive_lower[material] : muncher_lower[material];
            if (type == 13 && row == 2 && material == 3)
                color = x < 480 ? 1 : x >= 528 ? 2 : 12;
            size_t dst = ((size_t)y * 576u + x) * 4u;
            if (type == 23 && x >= 288 && y >= 256) {
                int tile = x >= 432 ? 432 : 288;
                chaos_profile_ink((x + 0.5f-tile)*64/144,
                                  (y + 0.5f-256)*94/128, tile == 288, palette, rgba+dst);
            } else if (type == 13 && material == 3 && y < 58) {
                couatl_fin_ink((x + 0.5f - 504)/6, (y + 0.5f - 4)/3, palette, rgba+dst);
            } else if (type == 13 && !material && y >= 76 && y < 120) {
                /* The lip follows the green snout except at columns 33 and 44. */
                float dx = fminf(fabsf(x + 0.5f - 54), fabsf(x + 0.5f - 120))/6;
                float dy = (y + 0.5f - 96)/5;
                float mark = fminf(1, fmaxf(0, 1.65f - 2*(dx*dx + dy*dy)));
                for (int c = 0; c < 3; ++c)
                    rgba[dst+c] = (uint8_t)((palette[6][c]*(1-mark) +
                                             palette[3][c]*mark)*(255.0f/63.0f));
            } else if (type == 15 && material == 2 && y >= 232) {
                /* G633 has brown edges (3/5) and two map inks (9/A)
                 * across the plates. Meet at the same brown seam. */
                float t = fminf(1, fmaxf(0, (y-240)/136.0f));
                float grain = slime_field(u, t, 19);
                float band = fminf(1, 7*fminf(t, 1-t));
                float ridge = 0.5f + 0.5f*cosf(6.2831853f*(2.5f*u - 0.28f*t +
                                    0.23f*t*t + 0.10f*grain));
                float bright = (0.08f + 0.72f*ridge)*(1.0f - 0.72f*t);
                float lit = fminf(1, fmaxf(0, (u-0.09f)*5));
                band *= band*(3 - 2*band)*lit;
                for (int c = 0; c < 3; ++c) {
                    float edge = palette[3][c]*(1-lit) + palette[5][c]*lit;
                    float shell = palette[10][c]*(1-bright) + palette[9][c]*bright;
                    rgba[dst+c] = (uint8_t)((edge*(1-band)+shell*band)*(255.0f/63.0f));
                }
            } else if (type == 14 && material == 0 && y >= 98 && y <= 178) {
                /* Reconstruct the narrow sash edges at subpixel scale.
                 * The source row and arc coordinates remain unchanged. */
                float u0 = (x - 1.0f)/141.0f, v0 = (y - 1.0f)/381.0f;
                int inks[16], samples = 0;
                for (int sy = 0; sy < 4; ++sy) for (int sx = 0; sx < 4; ++sx) {
                    float du = ((sx + 0.5f)/4 - 0.5f) * 0.7f / 50.0f;
                    float dv = ((sy + 0.5f)/4 - 0.5f) * 0.7f * 1.765f / (49*1.8f);
                    inks[samples++] = vexirk_tie(u0 + du, v0 + dv);
                }
                for (int c = 0; c < 3; ++c) {
                    int sum = 0;
                    for (int k = 0; k < samples; ++k) sum += palette[inks[k]][c];
                    rgba[dst+c] = (uint8_t)((sum/(float)samples)*(255.0f/63.0f));
                }
            } else if (type == 1 && row == 0 && material < 2) {
                /* Blend green 6/7 and the mottled patches of A from the
                 * active DAC. Keep B transparent in the source mask. */
                v = y/191.0f;
                float field = 0.18f*slime_field(u,v,8) +
                              0.42f*slime_field(u,v,23) +
                              0.40f*slime_field(u,v,47);
                float fleck = fminf(1, fmaxf(0, (field - 0.43f)*2.85f));
                for (int c = 0; c < 3; ++c) {
                    float base = palette[color][c]*(0.67f + 0.33f*field);
                    rgba[dst+c] = (uint8_t)((base*(1-fleck) +
                        palette[10][c]*fleck)*(255.0f/63.0f));
                }
            } else {
                for (int c = 0; c < 3; ++c)
                    rgba[dst+c] = (uint8_t)(palette[color][c] * (255.0f/63.0f));
            }
            rgba[dst+3] = 255;
            continue;
        }
        if (type == 7 && material < 2) {
            /* The F31 C07 body is loose stone and split timber. The generic
             * brick pattern creates visible courses on each boulder.
             * Match the color variation to the periodic relief field. */
            float height = rockpile_height(material, u, v);
            float grain = 0.55f*rockpile_field(u, v, 31, 63) +
                          0.45f*rockpile_field(u, v, 59, 127);
            shade = material == 0 ? 0.72f + 0.36f*height + 0.12f*grain
                                  : 0.72f + 0.40f*height + 0.08f*grain;
        } else if (type == 14 && material == 1) {
            shade = 1.0f;
        } else if (type == 21) {
            /* F31 G653/G656 show the striped shell in indices 9 and 10.
             * Keep the active CSB palette and the shared rest-space streaks. */
            shade = material == 0 ? 0.82f + 0.18f*oitu_shell(u, v) : 0.96f;
        } else {
            float row = floorf(v*34.0f);
            float a = fabsf(sinf(3.14159265f * (u*23.0f + fmodf(row, 2.0f)*0.5f)));
            float b = fabsf(sinf(3.14159265f * v*34.0f));
            float seam = fminf(a, b);
            shade = material < 2 ? 0.88f + 0.12f*fminf(1, seam*3.0f) : 1;
        }
        size_t dst = ((size_t)y * 576u + (size_t)x) * 4u;
        for (int c = 0; c < 3; ++c) {
            int ink = shared_creatures[asset].colors[material];
            if (type == 24 && material == 2 && y >= 192) ink = 1;
            float base = palette[ink][c] * (255.0f/63.0f) * shade;
            rgba[dst+c] = (uint8_t)base;
        }
        rgba[dst+3] = 255;
    }
    return 1;
}

/* Continuous counterpart of dragon_scales() in the Bob baker. The
 * periodic 6x6 centres and heights use its seed 24. Evaluating the
 * distances directly avoids magnifying the 64x64 baked tile at 4K. */
static float dragon_shell_field(float u, float v, float *gx, float *gy)
{
    static const float centres[36][3] = {
    {-0.0700740f, -0.1254313f, 2.3056252f},
    {0.0047294f, 0.0552312f, 0.4796036f},
    {0.0514989f, 0.0474530f, -4.6343767f},
    {-0.3056279f, 0.2764721f, -2.8758443f},
    {0.2367514f, 0.1791892f, -0.0308956f},
    {-0.0665650f, 0.1567863f, -2.6863841f},
    {-0.3466286f, 0.3273428f, 1.8519854f},
    {0.0754139f, 0.2238726f, 2.3492040f},
    {-0.1238568f, -0.3391077f, 4.7238850f},
    {-0.2394025f, -0.0899565f, 3.9393869f},
    {-0.0449010f, 0.1053820f, 1.2293279f},
    {-0.0950080f, 0.1594798f, 1.6338849f},
    {0.1594022f, -0.3294605f, 2.0985535f},
    {-0.3087950f, 0.1722205f, -3.8648106f},
    {-0.0331027f, -0.0255233f, -4.1597489f},
    {0.0722303f, 0.3065933f, 3.8746132f},
    {0.2812876f, -0.1423001f, 3.3109672f},
    {0.1672885f, -0.1303192f, -0.5284638f},
    {-0.2105275f, -0.2301062f, -2.7392865f},
    {0.2370922f, -0.2618025f, -4.1065691f},
    {-0.1737487f, -0.2278275f, 2.6405701f},
    {0.2238143f, -0.2197750f, -1.8826244f},
    {-0.2155340f, 0.0014623f, 1.1361677f},
    {0.2329384f, 0.2997594f, -0.9746615f},
    {-0.1236320f, -0.1399546f, -0.6033213f},
    {-0.2984897f, -0.2938498f, -0.7108096f},
    {0.2418848f, 0.1612761f, -2.0513593f},
    {-0.1837654f, 0.1384932f, 1.1450829f},
    {-0.1897388f, 0.2583799f, 0.2472378f},
    {0.1197776f, -0.1803521f, -3.5623017f},
    {0.2139452f, -0.1874401f, 2.5231288f},
    {0.2586895f, -0.1292653f, 3.1919967f},
    {0.0665288f, 0.2610581f, 0.3533131f},
    {0.1061259f, 0.2781793f, 2.0538287f},
    {-0.1606730f, -0.1163238f, 1.8884092f},
    {-0.2647757f, 0.2074504f, 1.0080262f},
    };
    float x = u*36, y = v*72;
    int ix = (int)floorf(x), iy = (int)floorf(y), nearest = 0;
    float d1 = INFINITY, d2 = INFINITY;
    float ax = 0, ay = 0, bx = 0, by = 0;
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        int cx = ix+i, cy = iy+j;
        int cell = ((cy%6+6)%6)*6 + (cx%6+6)%6;
        float dx = x-(cx+0.5f+centres[cell][0]);
        float dy = y-(cy+0.5f+centres[cell][1]);
        float d = dx*dx+dy*dy;
        if (d < d1) {
            d2 = d1; bx = ax; by = ay;
            d1 = d; ax = dx; ay = dy; nearest = cell;
        } else if (d < d2) {
            d2 = d; bx = dx; by = dy;
        }
    }
    d1 = sqrtf(d1); d2 = sqrtf(d2);
    float t = fminf(1, fmaxf(0, (d2-d1)/0.38f));
    float height = 0.94f+0.012f*centres[nearest][2];
    float h = height*t*t*(3-2*t);
    float slope = height*6*t*(1-t)/0.38f;
    /* The Bob height plateaus on each crown. Add a shallow dome
     * only to the microrelief, tapering to zero at the joint. The
     * height used to blend F0093 inks 9 and 10 remains unchanged. */
    float dome = 0.32f;
    float scale = 1-dome*d1*d1;
    if (gx) *gx = 36*(scale*slope*(bx/fmaxf(d2,1e-6f)-ax/fmaxf(d1,1e-6f))
                       - 2*dome*h*ax);
    if (gy) *gy = 72*(scale*slope*(by/fmaxf(d2,1e-6f)-ay/fmaxf(d1,1e-6f))
                       - 2*dome*h*ay);
    return h;
}

/* Small, irregular spots in UV space. Keep the radius inside each cell
 * so a spot cannot become a long streak across adjacent cells. */
static float dragon_shell_fleck(float u, float v, float warp_x, float warp_y)
{
    const int nx = 100, ny = 267;
    float x = u*nx + warp_x, y = v*ny + warp_y;
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float density = 0.48f + 0.90f*(rockpile_field(u,v,7,13)-0.5f);
    if (rockpile_noise(ix+7,iy+11,nx,ny) > density) return 0;
    float cx = 0.29f + 0.42f*rockpile_noise(ix,iy,nx,ny);
    float cy = 0.29f + 0.42f*rockpile_noise(iy+17,ix+31,ny,nx);
    float radius = 0.12f + 0.115f*rockpile_noise(ix+23,iy+41,nx,ny);
    float dx = x-ix-cx, dy = y-iy-cy;
    float t = fminf(1, fmaxf(0, (radius-sqrtf(dx*dx+dy*dy))/0.065f));
    return t*t*(3-2*t)*(0.65f+0.35f*rockpile_noise(ix+47,iy+19,nx,ny));
}

int csb_v22_red_dragon_material(const uint8_t palette[16][3],
                                 uint8_t *rgba, uint8_t *detail, size_t capacity)
{
    const size_t base_size = CSB_V22_SHARED_TEXTURE_BYTES;
    uint8_t *base;
    float fleck_x_warp[CSB_V22_DRAGON_HEIGHT];
    float fleck_y_warp[CSB_V22_DRAGON_WIDTH/4];
    if (!palette || !rgba || !detail || rgba == detail ||
        capacity < CSB_V22_DRAGON_BYTES) return 0;
    base = malloc(2*base_size);
    if (!base) return 0;
    if (!csb_v22_shared_creature_texture(24, palette, base, base_size) ||
        !csb_v22_red_dragon_detail(base+base_size, base_size)) {
        free(base);
        return 0;
    }
    /* Each warp depends on only one coordinate. Evaluate it once per
     * row or column when the active palette changes. */
    for (int y=0;y<CSB_V22_DRAGON_HEIGHT;++y) {
        float v=fminf(383, fmaxf(0, (y+0.5f)*0.5f-0.5f))/383;
        fleck_x_warp[y]=0.8f*sinf(106.81415f*v)+0.4f*sinf(194.77874f*v);
    }
    for (int x=0;x<CSB_V22_DRAGON_WIDTH/4;++x) {
        float u=fminf(143, fmaxf(0, (x+0.5f)*0.5f-0.5f))/143;
        fleck_y_warp[x]=0.7f*sinf(81.68141f*u)+0.3f*sinf(182.21237f*u);
    }
    for (int y = 0; y < CSB_V22_DRAGON_HEIGHT; ++y)
        for (int x = 0; x < CSB_V22_DRAGON_WIDTH; ++x) {
            int band = x/288;
            float sx = fminf(143, fmaxf(0, ((x%288)+0.5f)*0.5f-0.5f));
            float sy = fminf(383, fmaxf(0, (y+0.5f)*0.5f-0.5f));
            int x0 = (int)sx, y0 = (int)sy;
            int x1 = x0 < 143 ? x0+1 : x0, y1 = y0 < 383 ? y0+1 : y0;
            float a = sx-x0, b = sy-y0;
            size_t pos[4] = {
                4u*((size_t)y0*576+band*144+x0),
                4u*((size_t)y0*576+band*144+x1),
                4u*((size_t)y1*576+band*144+x0),
                4u*((size_t)y1*576+band*144+x1)
            };
            size_t dst = 4u*((size_t)y*CSB_V22_DRAGON_WIDTH+x);
            for (int c = 0; c < 4; ++c) {
                float weights[4] = {(1-a)*(1-b), a*(1-b), (1-a)*b, a*b};
                float color = 0, normal = 0;
                for (int k = 0; k < 4; ++k) {
                    color += weights[k]*base[pos[k]+c];
                    normal += weights[k]*base[base_size+pos[k]+c];
                }
                rgba[dst+c] = (uint8_t)(color+0.5f);
                detail[dst+c] = (uint8_t)(normal+0.5f);
            }
            if (band == 0) {
                /* The shared tile supplies scale shape. Fine grain adds
                 * surface variation between its edges at close range. */
                float u = sx/143, v = sy/383;
                float gx, gy;
                float h = dragon_shell_field(u,v,&gx,&gy);
                float grain = rockpile_field(u,v,113,227)-0.5f;
                /* G665..668 use ink 8 on 5.6–14.3% of the red hide
                 * samples. Keep its bright flecks distinct from the
                 * two F0093-replaced shell inks, including in dim light. */
                float fleck = dragon_shell_fleck(u,v,fleck_x_warp[y],fleck_y_warp[x]);
                float nx = -0.18f*gx/143;
                float ny = -0.18f*gy/383;
                float length = sqrtf(1+nx*nx+ny*ny);
                float blend = (0.40f+0.48f*h)*(0.97f+0.06f*grain);
                for (int c = 0; c < 3; ++c) {
                    float shell = palette[10][c]*(1-blend)+palette[9][c]*blend;
                    rgba[dst+c] = (uint8_t)(((1-fleck)*shell+
                        fleck*palette[8][c])*(255.0f/63.0f)+0.5f);
                }
                detail[dst] = (uint8_t)(128+127*nx/length);
                detail[dst+1] = (uint8_t)(128+127*ny/length);
                detail[dst+2] = (uint8_t)(128+127/length);
                detail[dst+3] = (uint8_t)(255*(0.708f+0.108f*(0.5f-h)+
                                                0.026f*grain)+0.5f);
            } else if (band == 1) {
                /* Keratin growth lines on the pale talons and teeth.
                 * The source colour remains the basis of the material. */
                float u = sx/143, v = sy/383;
                float phase = 6.2831853f*(21*u+0.24f*sinf(6.2831853f*v));
                float fine = 6.2831853f*(47*u+0.32f*sinf(12.566371f*v));
                float ridge = 0.65f*cosf(phase)+0.35f*cosf(fine);
                float nx = 0.16f*ridge, ny = 0.025f*sinf(phase);
                float length = sqrtf(1+nx*nx+ny*ny);
                for (int c = 0; c < 3; ++c) {
                    float warm = palette[11][c]*(255.0f/63.0f);
                    float color = 0.94f*rgba[dst+c]+0.06f*warm;
                    rgba[dst+c] = (uint8_t)(color*(0.89f+0.055f*ridge)+0.5f);
                }
                detail[dst] = (uint8_t)(128+127*nx/length);
                detail[dst+1] = (uint8_t)(128+127*ny/length);
                detail[dst+2] = (uint8_t)(128+127/length);
                detail[dst+3] = (uint8_t)(255*(0.40f+0.035f*ridge)+0.5f);
            } else if (band == 2 && sy >= 194 && sy <= 282) {
                /* G668 rows 44..68 use 12 in the cleft and 1,2 on
                 * the twin grey lobes. Their highlights meet at the tip. */
                float offset = fabsf(sx/143-0.5f)*21;
                float high = fminf(1, fmaxf(0, (sy/383-0.52f)*4.8f));
                float crest = offset - 5.4f*high;
                float light = fmaxf(0, 1-0.19f*crest*crest);
                float groove = fminf(1, offset*0.55f + 1-high*1.3f);
                groove = fmaxf(0, groove);
                for (int c = 0; c < 3; ++c) {
                    float lobe = palette[1][c]*(1-light)+palette[2][c]*light;
                    float grey = groove*lobe+(1-groove)*palette[12][c];
                    /* Modern mouth shadow under frontal lighting. Keep
                     * the G668 ink ratios through the cleft and tip. */
                    rgba[dst+c] = (uint8_t)(0.75f*grey*(255.0f/63.0f)+0.5f);
                }
                detail[dst+3] = 174;
            } else if (band == 3) {
                /* A yellow iris with a dark rim, as in G665. Evaluate
                 * the radial fibers at atlas resolution instead of
                 * enlarging the shared low-resolution sample. */
                float a = 2*sx/143-1, b = 2*sy/383-1;
                float r = sqrtf(a*a+b*b), angle = atan2f(b,a);
                float rim = fminf(1, fmaxf(0, (r-0.70f)/0.28f));
                rim = rim*rim*(3-2*rim);
                float twist = angle+0.055f*sinf(7*angle+11*r)+
                                    0.025f*sinf(13*angle-7*r);
                float radial = fminf(1, r/0.32f);
                float fiber = 0.80f+radial*(0.075f*cosf(27*twist+5*r)+
                              0.045f*cosf(43*twist-9*r));
                for (int c = 0; c < 3; ++c) {
                    float color = palette[11][c]*fiber*(1-rim)+
                                  palette[10][c]*0.55f*rim;
                    rgba[dst+c] = (uint8_t)(color*(255.0f/63.0f)+0.5f);
                }
                float nx = 0.045f*rim*a, ny = 0.045f*rim*b;
                float length = sqrtf(1+nx*nx+ny*ny);
                detail[dst] = (uint8_t)(128+127*nx/length);
                detail[dst+1] = (uint8_t)(128+127*ny/length);
                detail[dst+2] = (uint8_t)(128+127/length);
                detail[dst+3] = (uint8_t)(255*(0.28f+0.17f*rim)+0.5f);
            }
        }
    free(base);
    return 1;
}

int csb_v22_rockpile_attack_texture(const uint8_t palette[16][3],
                                     uint8_t *rgba, size_t capacity)
{
    if (!csb_v22_shared_creature_texture(7, palette, rgba, capacity)) return 0;
    /* F31 GRAPHICS.DAT item 606 contains red index 8 on the arcs and
     * white index 15 in the central eye. The shared mesh assigns these
     * to slots 3 and 2 respectively. Preserve stone and timber slots. */
    for (int y = 0; y < CSB_V22_SHARED_TEXTURE_HEIGHT; ++y)
        for (int x = CSB_V22_SHARED_TEXTURE_WIDTH/2;
             x < CSB_V22_SHARED_TEXTURE_WIDTH; ++x) {
            int color = x < 3*CSB_V22_SHARED_TEXTURE_WIDTH/4 ? 15 : 8;
            size_t i = ((size_t)y * CSB_V22_SHARED_TEXTURE_WIDTH + x)*4u;
            for (int c = 0; c < 3; ++c)
                rgba[i+c] = (uint8_t)(palette[color][c] * (255.0f/63.0f));
        }
    return 1;
}

/* Periodic value noise keeps the material tiles continuous at UV seams. */
static float rockpile_noise(int x, int y, int nx, int ny)
{
    unsigned h;
    x = (x % nx + nx) % nx;
    y = (y % ny + ny) % ny;
    h = (unsigned)x * 73856093u ^ (unsigned)y * 19349663u;
    h ^= h >> 13;
    h *= 1274126177u;
    return (float)(h & 65535u) / 65535.0f;
}

static float rockpile_field(float u, float v, int nx, int ny)
{
    float x = u * nx, y = v * ny;
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float a = x - floorf(x), b = y - floorf(y);
    a = a*a*(3.0f-2.0f*a);
    b = b*b*(3.0f-2.0f*b);
    float top = rockpile_noise(ix, iy, nx, ny)*(1-a) +
                rockpile_noise(ix+1, iy, nx, ny)*a;
    float bottom = rockpile_noise(ix, iy+1, nx, ny)*(1-a) +
                   rockpile_noise(ix+1, iy+1, nx, ny)*a;
    return top*(1-b) + bottom*b;
}

static float rockpile_height(int material, float u, float v)
{
    if (material == 0) {
        float coarse = rockpile_field(u, v, 5, 9);
        float fracture = fabsf(coarse - 0.5f);
        return 0.44f*coarse + 0.26f*fracture +
               0.14f*rockpile_field(u, v, 13, 27) +
               0.06f*rockpile_field(u, v, 31, 63) +
               0.06f*rockpile_field(u, v, 59, 127);
    }
    if (material == 1) {
        const float tau = 6.28318530718f;
        float warp = sinf(tau * (3.0f*v + u));
        return 0.5f + 0.20f*sinf(tau*16.0f*u + 1.8f*warp) +
               0.08f*rockpile_field(u, v, 13, 27);
    }
    return 0;
}

int csb_v22_rockpile_detail(uint8_t *detail, size_t capacity)
{
    static const float roughness[4] = {0.72f, 0.66f, 0.28f, 0.18f};
    const float du = 1.0f/143.0f, dv = 1.0f/383.0f;
    if (!detail || capacity < CSB_V22_SHARED_TEXTURE_BYTES) return 0;
    for (int y = 0; y < CSB_V22_SHARED_TEXTURE_HEIGHT; ++y)
        for (int x = 0; x < CSB_V22_SHARED_TEXTURE_WIDTH; ++x) {
            int material = x / 144;
            float u = (float)(x % 144) / 143.0f, v = (float)y / 383.0f;
            float nx = 0, ny = 0, rough = roughness[material];
            if (material < 2) {
                nx = -3.2f * (rockpile_height(material, u+du, v) -
                               rockpile_height(material, u-du, v));
                ny = -3.2f * (383.0f/143.0f) *
                    (rockpile_height(material, u, v+dv) -
                     rockpile_height(material, u, v-dv));
                rough += 0.12f * (rockpile_field(u, v, 9, 17) - 0.5f);
            }
            float length = sqrtf(nx*nx + ny*ny + 1.0f);
            size_t i = ((size_t)y * CSB_V22_SHARED_TEXTURE_WIDTH + x)*4u;
            detail[i] = (uint8_t)(127.5f + 127.5f*nx/length + 0.5f);
            detail[i+1] = (uint8_t)(127.5f + 127.5f*ny/length + 0.5f);
            detail[i+2] = (uint8_t)(127.5f + 127.5f/length + 0.5f);
            detail[i+3] = (uint8_t)(255.0f*rough + 0.5f);
        }
    return 1;
}
