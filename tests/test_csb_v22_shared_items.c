#include "csb_v22_shared_chest.h"
#include "csb_v22_shared_gem.h"
#include "csb_v22_shared_food.h"
#include "csb_v22_shared_potion.h"
#include "csb_v22_shared_scroll.h"
#include "csb_v22_coin.h"
#include "csb_v22_key.h"
#include "csb_v22_sword.h"
#include "csb_v22_waterskin.h"
#include "csb_v22_amulet.h"
#include "csb_v22_wooden_shield.h"
#include "csb_v22_iron_helmet.h"
#include "csb_v22_closed_helmet.h"
#include "csb_v22_jeweled_crown.h"
#include "csb_v22_golden_halter.h"
#include "csb_v22_boulder.h"
#include "csb_v22_compass.h"
#include "csb_v22_firestaff.h"
#include "csb_v22_torch.h"
#include "csb_v22_leather_sandals.h"
#include "csb_v22_upright_boots.h"
#include "csb_v22_boots.h"
#include "csb_v22_mail_aketon.h"
#include "csb_v22_plate_cuirass.h"
#include "csb_v22_plate_gauntlets.h"
#include "csb_v22_plate_greaves.h"
#include "csb_v22_leather_jerkin.h"
#include "csb_v22_woven_robe.h"
#include "csb_v22_actor_packet.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* G566 and G567. Exclude the blank top row of G566 and both black
 * cast shadows. Keep the dark patch inside the foot. */
static void check_round_bottle(const float *vertices, int count, int sides)
{
    static const int spans[16][2] = {
        {3,8},{2,9},{3,8},{4,7},{4,7},{4,7},{3,8},{2,9},
        {1,10},{0,11},{0,11},{0,11},{0,11},{0,11},{1,10},{1,8}
    };
    float top = 0, radius = 0;
    unsigned rows[16] = {0}, bands = 0;
    int centre[16] = {0};
    float depth[16] = {0};
    for (int i = 0; i < count; i += 3) {
        const float *p = vertices + i*8;
        float a = p[8]-p[0], b = p[9]-p[1], c = p[10]-p[2];
        float d = p[16]-p[0], e = p[17]-p[1], f = p[18]-p[2];
        float nx = b*f-c*e, ny = c*d-a*f, nz = a*e-b*d;
        for (int j = 0; j < 3; ++j) {
            const float *v = p+j*8;
            for (int k = 0; k < 8; ++k) assert(isfinite(v[k]));
            assert(nx*v[5]+ny*v[6]+nz*v[7] > 0);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            /* Three independent closed lofts in round_potion.pipe. A
             * generated cap centre must never shift the OBJ indices of
             * the next loft into the previous one. */
            float h = v[1]*82/0.9f;
            if (i < 19*sides*6) assert(h >= 0 && h < 13.281f);
            else if (i < (19+7)*sides*6) assert(h > 12.919f && h < 14.821f);
            else assert(h > 14.609f && h < 16.001f);
            top = fmaxf(top, v[1]);
            radius = fmaxf(radius, hypotf(v[0], v[2]));
            assert(v[3] > 0 && v[3] < 1);
            bands |= 1u << (unsigned)(8*v[3]);
        }
        if (nz <= 0) continue;
        for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x) {
            float dx = (x-5.5f)*0.9f/82-p[0], dy = (15.5f-y)*0.9f/82-p[1];
            float u = dx*e-dy*d, v = a*dy-b*dx;
            if (u < 0 || v < 0 || u+v > nz) continue;
            rows[y] |= 1u << x;
            float z = p[2]+(u*c+v*f)/nz;
            if (x == 5 && z > depth[y]) {
                depth[y] = z;
                centre[y] = (int)(8*p[3]);
            }
        }
    }
    assert(bands == 255);
    assert(fabsf(top - 0.9f*16/82) < 0.00001f);
    assert(fabsf(radius - 0.9f*6/82) < 0.00001f);
    assert(centre[0] == 4 && centre[1] == 5 && centre[2] == 6);
    assert(centre[4] == 1 && centre[6] == 1 && centre[10] == 0);
    for (int y = 0; y < 16; ++y)
        assert(rows[y] == (1u << (spans[y][1]+1)) - (1u << spans[y][0]));
}

/* G502, G559 and G560 share a cut and the same reflected ridge. */
static void check_gem_cut(const float *vertices, int count)
{
    static const int span[8][2] = {{2,4},{1,6},{0,8},{0,10},{0,10},{1,9},{1,7},{2,5}};
    static const int centre[8] = {-1,0,1,1,1,0,2,3};
    unsigned bands = 0, rows[8] = {0};
    int ridge[8] = {-1,-1,-1,-1,-1,-1,-1,-1};
    for (int i = 0; i < count; i += 3) {
        const float *p = vertices + i*8;
        float a = p[8]-p[0], b = p[9]-p[1], c = p[10]-p[2];
        float d = p[16]-p[0], e = p[17]-p[1], f = p[18]-p[2];
        float nx = b*f-c*e, ny = c*d-a*f, nz = a*e-b*d;
        assert(nx*p[5]+ny*p[6]+nz*p[7] > 0);
        assert(fabsf(p[5]*p[5]+p[6]*p[6]+p[7]*p[7]-1) < 0.0001f);
        assert(p[3] > 0 && p[3] < 1 && p[3] == p[11] && p[3] == p[19]);
        int band = (int)(4*p[3]);
        bands |= 1u << band;
        if (nz <= 0) continue;
        for (int y = 0; y < 8; ++y) for (int x = 0; x < 11; ++x) {
            float dx = (x-5)*0.9f/82-p[0], dy = (7.5f-y)*0.9f/82-p[1];
            float u = dx*e-dy*d, v = a*dy-b*dx;
            if (u < 0 || v < 0 || u+v > nz) continue;
            rows[y] |= 1u << x;
            if (x == 5) ridge[y] = band;
        }
    }
    assert(bands == 15);
    for (int y = 0; y < 8; ++y) {
        assert(rows[y] == (1u << (span[y][1]+1)) - (1u << span[y][0]));
        assert(ridge[y] == centre[y]);
    }
}

/* G505 viewed from above. Keep the two strap loops and the dark
 * thread, excluding the black cast shadow under the pouch and cap. */
static void check_waterskin(const float *vertices, int count, int distant)
{
    static const int spans[13][6] = {
        {26,30,-1,-1,-1,-1}, {1,6,12,26,31,35}, {0,0,7,29,36,38},
        {0,0,7,31,39,39}, {1,1,6,34,39,39}, {2,38,-1,-1,-1,-1},
        {5,35,-1,-1,-1,-1}, {5,36,-1,-1,-1,-1}, {5,24,30,37,-1,-1},
        {6,21,32,37,-1,-1}, {7,19,33,37,-1,-1}, {8,17,34,37,-1,-1},
        {-1,-1,-1,-1,-1,-1}
    };
    uint64_t rows[13] = {0};
    int left_strap = 0, right_strap = 0, neck = 0, heel = 0, closure = 0;
    for (int i = 0; i < count; i += 3) {
        const float *p = vertices+i*8, *q = p+8, *r = q+8;
        float ax = q[0]-p[0], ay = q[1]-p[1], az = q[2]-p[2];
        float bx = r[0]-p[0], by = r[1]-p[1], bz = r[2]-p[2];
        for (int j = 0; j < 3; ++j) {
            const float *v = p+j*8;
            for (int k = 0; k < 8; ++k) assert(isfinite(v[k]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert((ay*bz-az*by)*v[5]+(az*bx-ax*bz)*v[6]+(ax*by-ay*bx)*v[7] > 0);
            float column = 19.5f+v[0]*82/0.9f, row = 6+v[2]*82/0.9f;
            assert(column >= -0.5f && column <= 39.5f && row >= -0.5f && row <= 12.5f);
            assert(v[1] >= 0);
            left_strap |= v[3] == 0.875f && column < 0.5f && row < 4;
            right_strap |= v[3] == 0.875f && column > 38.5f && row < 5;
            heel |= v[3] == 0.125f && column < 16 && row > 11;
            neck |= v[3] == 0.125f && column > 23 && row < 1;
            closure |= v[3] == 0.625f && column > 34 && row > 11;
        }
        float area = az*bx-ax*bz;
        if (area <= 0) continue;
        for (int y = 0; y < 13; ++y) for (int x = 0; x < 40; ++x) {
            float dx = (x-19.5f)*0.9f/82-p[0], dz = (y-6)*0.9f/82-p[2];
            float u = dz*bx-dx*bz, v = az*dx-ax*dz;
            if (u >= 0 && v >= 0 && u+v <= area) rows[y] |= UINT64_C(1)<<x;
        }
    }
    assert(left_strap && right_strap && neck && heel && closure);
    for (int y = 0; y < 13; ++y) {
        uint64_t expected = 0;
        for (int j = 0; j < 6 && spans[y][j] >= 0; j += 2)
            for (int x = spans[y][j]; x <= spans[y][j+1]; ++x)
                expected |= UINT64_C(1)<<x;
        /* The shared near ferrule ends one sample before the dark tip. */
        if (!distant && y == 11) expected &= ~(UINT64_C(1)<<37);
        assert(rows[y] == expected);
    }
}

static float item_surface(const float *vertices, int count, float x, float z, int bands, int *band)
{
    float top = -INFINITY;
    for (int i = 0; i < count; i += 3) {
        const float *p = vertices + i*8;
        float ax = p[8]-p[0], az = p[10]-p[2];
        float bx = p[16]-p[0], bz = p[18]-p[2];
        float area = az*bx-ax*bz;
        if (area <= 0) continue;
        float dx = x*0.9f/82-p[0], dz = z*0.9f/82-p[2];
        float u = dz*bx-dx*bz, v = az*dx-ax*dz;
        if (u < 0 || v < 0 || u+v > area) continue;
        float height = p[1]+(u*(p[9]-p[1])+v*(p[17]-p[1]))/area;
        if (height > top) {
            top = height;
            if (band) *band = (int)(bands*p[3]);
        }
    }
    return top*82/0.9f;
}

static float food_surface(const float *vertices, int count, float x, float z, int *band)
{
    float top = item_surface(vertices, count, x, z, 4, band);
    assert(isfinite(top));
    return top;
}

/* G540. Sample both rows of ribs between their open spaces. The skull
 * keeps a raised bridge above the dark sockets at both distances. */
static void check_bone_landmarks(const float *vertices, int count)
{
    static const int ribs[][2] = {{28,5},{35,5},{38,5},{41,5},
        {19,13},{22,13},{25,13},{31,13},{34,13},{37,13},{40,13}};
    static const int gaps[][2] = {{30,5},{34,5},{37,5},{40,5},
        {23,13},{26,13},{29,13},{32,13},{35,13},{38,13}};
    for (size_t i = 0; i < sizeof(ribs)/sizeof(ribs[0]); ++i)
        assert(isfinite(item_surface(vertices, count, ribs[i][0]-39.5f,
            ribs[i][1]-9.5f, 8, NULL)));
    for (size_t i = 0; i < sizeof(gaps)/sizeof(gaps[0]); ++i)
        assert(item_surface(vertices, count, gaps[i][0]-39.5f,
            gaps[i][1]-9.5f, 8, NULL) == -INFINITY);
    float bridge = item_surface(vertices, count, 25.5f, -0.5f, 8, NULL);
    for (int row = 5; row <= 13; row += 8) {
        int band = -1;
        float socket = item_surface(vertices, count, 25.5f, row-9.5f, 8, &band);
        assert(band == 4 && bridge > socket);
    }
}

/* G047 C168 shows leaves on both sides of the hooked stem. Check the
 * visible surface from above, since a leaf can hide inside the fruit. */
static void check_apple_crown(const float *vertices, int count)
{
    static const struct { float x, z; int band; } samples[] = {
        {-1.85f, 2.85f, 3}, {1.8f, 2.65f, 3}, {0.92f, 4.12f, 2}
    };
    for (size_t j = 0; j < sizeof(samples)/sizeof(samples[0]); ++j) {
        int band = -1;
        food_surface(vertices, count, samples[j].x, samples[j].z, &band);
        assert(band == samples[j].band);
    }
}

/* Follow the raised crown from the cut face to the heel. Each of the
 * three diagonal scores must be lower than its adjacent crust. */
static void check_bread_scores(const float *vertices, int count)
{
    static const float scores[] = {0.24f, 0.52f, 0.79f};
    for (int i = 0; i < 3; ++i) {
        float h[3];
        for (int j = 0; j < 3; ++j) {
            float t = scores[i]+(j-1)*0.06f+0.001f;
            h[j] = food_surface(vertices, count, 5.86f+14.79f*t-12,
                                5.8f-11.6f*t, NULL);
        }
        assert((h[0]+h[2])*0.5f-h[1] > 0.35f);
    }
}

/* F31 native sample centres without the cast shadows. G527 has split
 * spans in the husk. G525 is symmetric except for its lower right rim. */
static void check_food_contour(const float *vertices, int count, int subtype, int distant_vertices)
{
    /* Retain the black G526 stem and blossom end. Only the black
     * pixels trailing to the right of the fruit are its cast shadow. */
    static const int apple[13][4] = {
        {8,8,-1,-1},{4,7,9,11},{2,12,-1,-1},{1,13,-1,-1},{0,13,-1,-1},
        {0,14,-1,-1},{0,14,-1,-1},{0,14,-1,-1},{1,13,-1,-1},{1,13,-1,-1},
        {2,12,-1,-1},{3,11,-1,-1},{4,10,-1,-1}
    };
    static const int corn[10][4] = {
        {0,5,-1,-1},{1,9,19,19},{2,13,18,19},{3,20,-1,-1},{6,21,-1,-1},
        {10,22,-1,-1},{14,24,-1,-1},{15,25,-1,-1},{14,21,23,25},{14,15,-1,-1}
    };
    static const int bread[16][4] = {
        {16,18,-1,-1},{14,22,-1,-1},{11,23,-1,-1},{8,24,-1,-1},
        {6,24,-1,-1},{3,23,-1,-1},{1,23,-1,-1},{0,22,-1,-1},
        {0,22,-1,-1},{1,22,-1,-1},{1,21,-1,-1},{1,19,-1,-1},
        {1,17,-1,-1},{1,15,-1,-1},{2,13,-1,-1},{7,10,-1,-1}
    };
    static const int cheese[15][4] = {
        {9,15,-1,-1},{4,20,-1,-1},{2,22,-1,-1},{1,23,-1,-1},{0,24,-1,-1},
        {0,24,-1,-1},{0,24,-1,-1},{0,24,-1,-1},{0,24,-1,-1},{0,24,-1,-1},
        {0,24,-1,-1},{1,23,-1,-1},{2,22,-1,-1},{4,19,-1,-1},{9,15,-1,-1}
    };
    /* G570 keeps the dark depressions within the green cuticle.
     * Only the black pixels beyond its outer edge are cast shadow. */
    static const int slice[24][4] = {
        {-1,-1,-1,-1},{0,5,-1,-1},{0,9,-1,-1},{0,11,-1,-1},
        {0,13,-1,-1},{0,14,-1,-1},{0,15,-1,-1},{0,16,-1,-1},
        {0,17,-1,-1},{0,18,-1,-1},{0,18,-1,-1},{0,19,-1,-1},
        {0,20,-1,-1},{0,20,-1,-1},{0,20,-1,-1},{0,20,-1,-1},
        {0,19,-1,-1},{0,18,-1,-1},{2,18,-1,-1},{3,17,-1,-1},
        {5,16,-1,-1},{6,15,-1,-1},{8,13,-1,-1},{9,11,-1,-1}
    };
    static const int worm[23][4] = {
        {10,16,-1,-1},{6,20,-1,-1},{4,22,-1,-1},{3,23,-1,-1},
        {2,24,-1,-1},{2,25,-1,-1},{1,25,-1,-1},{1,25,-1,-1},
        {0,26,-1,-1},{0,26,-1,-1},{0,26,-1,-1},{0,26,-1,-1},
        {0,26,-1,-1},{0,26,-1,-1},{0,26,-1,-1},{0,26,-1,-1},
        {1,25,-1,-1},{1,25,-1,-1},{2,24,-1,-1},{3,23,-1,-1},
        {4,22,-1,-1},{6,20,-1,-1},{10,16,-1,-1}
    };
    /* G504 uses black on the shank itself. */
    static const int shank[11][4] = {
        {14,19,-1,-1},{12,20,-1,-1},{10,21,-1,-1},{9,22,-1,-1},
        {7,22,-1,-1},{6,22,-1,-1},{4,22,-1,-1},{3,22,-1,-1},
        {0,19,-1,-1},{0,18,-1,-1},{1,12,-1,-1}
    };
    /* G565 has a hooked tip and a trailing black cast shadow. */
    static const int steak[10][4] = {
        {8,10,-1,-1},{6,12,-1,-1},{5,15,-1,-1},{4,17,-1,-1},
        {2,19,-1,-1},{1,20,-1,-1},{0,22,-1,-1},{0,23,-1,-1},
        {1,17,22,23},{5,15,-1,-1}
    };
    static const struct {
        int width, height, centre, vertices;
        unsigned bands;
        const int (*spans)[4];
    } cases[] = {
        {19,13,7,8700,15,apple},
        {27,10,13,14460,15,corn},
        {27,16,12,7128,15,bread},
        {29,15,12,12552,7,cheese},
        {21,24,10,18816,63,slice},
        {30,23,13,17664,255,worm},
        {23,11,11,8904,31,shank},
        {25,10,12,9984,15,steak}
    };
    assert(subtype >= 29 && subtype <= 36);
    int index = subtype-29;
    int width = cases[index].width, height = cases[index].height;
    int centre = cases[index].centre;
    assert(count == (distant_vertices ? distant_vertices : cases[index].vertices));
    unsigned rows[24] = {0}, bands = 0;
    int band_count = subtype >= 33 ? 8 : 4;
    int centre_band[24] = {0};
    float depth[24];
    for (int y = 0; y < height; ++y) depth[y] = -INFINITY;
    for (int i = 0; i < count; i += 3) {
        const float *p = vertices+i*8;
        float a = p[8]-p[0], b = p[9]-p[1], c = p[10]-p[2];
        float d = p[16]-p[0], e = p[17]-p[1], f = p[18]-p[2];
        float nx = b*f-c*e, ny = c*d-a*f, nz = a*e-b*d;
        for (int j = 0; j < 3; ++j) {
            const float *v = p+j*8;
            assert(nx*v[5]+ny*v[6]+nz*v[7] > 0);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            if (distant_vertices && subtype == 30) {
                /* Separate cap centres for the ear and each folded leaf. */
                int husk = i >= 14*12*6;
                assert(((int)(4*v[3]) & 1) == husk);
                assert(v[4] == (husk ? 0.63f : 0.37f));
                if (husk) assert(v[0] > 0);
            }
            if (distant_vertices && subtype == 32) {
                /* Eleven wheel rings, then the separate seven-ring wax cap. */
                int wax = i >= 11*24*6;
                assert(((int)(4*v[3]) == 2) == wax);
                assert(v[4] == (wax ? 0.32f : 0.72f));
                if (wax) assert(v[1] > 5*0.9f/82 && v[2] > 0);
            }
            bands |= 1u << (unsigned)(band_count*v[3]);
        }
        if (nz <= 0) continue;
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            float dx = (x-centre)*0.9f/82-p[0], dy = (height-0.5f-y)*0.9f/82-p[1];
            float u = dx*e-dy*d, v = a*dy-b*dx;
            if (u < 0 || v < 0 || u+v > nz) continue;
            rows[y] |= 1u<<x;
            if (subtype >= 33 && x == centre) {
                float z = p[2]+(u*c+v*f)/nz;
                if (z > depth[y]) {
                    depth[y] = z;
                    centre_band[y] = (int)(band_count*p[3]);
                }
            }
        }
    }
    assert(bands == cases[index].bands);
    if (subtype == 29) check_apple_crown(vertices, count);
    if (subtype == 31) check_bread_scores(vertices, count);
    if (subtype == 33) {
        assert(centre_band[8] >= 2 && centre_band[8] <= 4);
        assert(centre_band[17] == 1);
    }
    if (subtype == 34) {
        /* C173 cut surface, pale border, recessed channel and red wall. */
        assert(centre_band[2] >= 3 && centre_band[2] <= 5);
        assert(centre_band[4] == 6 && centre_band[5] == 7);
        assert(depth[5] < depth[4] && centre_band[17] == 0);
    }
    if (subtype == 35) {
        assert(centre_band[5] == 0 && centre_band[7] == 1);
    }
    if (subtype == 36) {
        assert(centre_band[2] == 0 && centre_band[4] == 1);
        assert(depth[4] < depth[5] && centre_band[5] == 0);
        assert(centre_band[8] == 2);
    }
    int differences = 0;
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
        const int *s = cases[index].spans[y];
        int inside = (x >= s[0] && x <= s[1]) || (x >= s[2] && x <= s[3]);
        differences += ((rows[y] >> x) & 1u) != (unsigned)inside;
    }
    assert(differences <= (subtype == 32 && !distant_vertices ? 1 : 0));
}

/* F31E/J G501 and G579. Measure outer widths across the transparent
 * neck and omit the black shadow. Row 15 is asymmetric by one pixel. */
static void check_flask_contour(const float *vertices, int count)
{
    static const int widths[18] = {
        4,6,6,4,4,4,4,4,4,6,8,10,12,12,12,11,10,6
    };
    float radius[18] = {0};
    unsigned bands = 0;
    for (int i = 0; i < count; ++i) {
        const float *v = vertices+i*8;
        const float *w = vertices+(i-i%3+(i+1)%3)*8;
        for (int j = 0; j < 8; ++j) assert(isfinite(v[j]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1);
        bands |= 1u << (unsigned)(4*v[3]);
        for (int row = 0; row < 18; ++row) {
            float y = (17.5f-row)*0.9f/82;
            if (v[1] >= y || w[1] < y) continue;
            float t = (y-v[1])/(w[1]-v[1]);
            radius[row] = fmaxf(radius[row], (v[0]+t*(w[0]-v[0]))*82/0.9f);
        }
    }
    assert(bands == 15);
    for (int row = 0; row < 18; ++row)
        assert(abs(2*(int)lroundf(radius[row])-widths[row]) <= 1);
}

/* Sample the F31 coin at the flight tilt, excluding the cast shadow
 * and transparent padding. G503 and G582 both span eight metal columns. */
static void check_coin_contour(const float *vertices, int count)
{
    static const unsigned expected[4] = {0x3c, 0xff, 0xff, 0x7e};
    unsigned rows[4] = {0};
    for (int i = 0; i < count; i += 3) {
        float x[3], y[3];
        for (int k = 0; k < 3; ++k) {
            const float *v = vertices+(i+k)*8;
            x[k] = 3.5f+v[0]*82/0.9f;
            y[k] = 1.85f+(v[2]*0.4226183f-v[1]*0.9063078f)*82/0.9f;
        }
        float a = x[1]-x[0], b = y[1]-y[0], c = x[2]-x[0], d = y[2]-y[0];
        float area = a*d-b*c;
        if (area <= 0.000001f) continue;
        for (int r = 0; r < 4; ++r) for (int j = 0; j < 8; ++j) {
            float u = (j-x[0])*d-(r-y[0])*c, v = (r-y[0])*a-(j-x[0])*b;
            if (u >= 0 && v >= 0 && u+v <= area) rows[r] |= 1u<<j;
        }
    }
    for (int r = 0; r < 4; ++r) assert(rows[r] == expected[r]);
}

int main(void)
{
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *front = malloc(capacity * sizeof(float));
    float *mirror = malloc(capacity * sizeof(float));
    uint8_t *color = malloc(CSB_V22_CHEST_TEXTURE_BYTES);
    uint8_t *detail = malloc(CSB_V22_CHEST_TEXTURE_BYTES);
    uint8_t palette[16][3] = {{0}};
    int n = 0, m = 0;
    assert(front && mirror && color && detail);
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(int, float *, size_t, int *) =
            distant ? csb_v22_distant_chest_build : csb_v22_shared_chest_build;
        assert(!build(0, front, 1, &n));
        assert(!build(2, front, capacity, &n));
        assert(build(0, front, capacity, &n));
        assert(build(1, mirror, capacity, &m));
        assert(n == (distant ? 2016 : 9000) && m == n);
        float top = 0;
        for (int i = 0; i < n; ++i) {
            int j = i % 3 == 0 ? i : i % 3 == 1 ? i+1 : i-1;
            const float *a = front + j*8, *b = mirror + i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(b[c]));
            assert(fabsf(a[0]+b[0]) < 0.00001f);
            assert(fabsf(a[5]+b[5]) < 0.00001f);
            for (int c = 1; c < 8; ++c)
                if (c != 5) assert(fabsf(a[c]-b[c]) < 0.00001f);
            assert(b[3] > 0 && b[3] < 1 && b[4] > 0 && b[4] < 1);
            top = fmaxf(top, b[1]);
        }
        assert(fabsf(top - 0.9f*27.0f/82.0f) < 0.001f);
    }
    palette[11][0] = palette[11][1] = 63;
    palette[15][0] = palette[15][1] = palette[15][2] = 63;
    assert(!csb_v22_shared_chest_textures(palette, color, detail, 1));
    assert(csb_v22_shared_chest_textures(palette, color, detail,
                                         CSB_V22_CHEST_TEXTURE_BYTES));
    for (size_t i = 3; i < CSB_V22_CHEST_TEXTURE_BYTES; i += 4)
        assert(color[i] == 255);
    assert(detail[3] == 0 && detail[CSB_V22_CHEST_TEXTURE_BYTES-1] == 255);
    palette[0][0] = 64;
    assert(!csb_v22_shared_chest_textures(palette, color, detail,
                                          CSB_V22_CHEST_TEXTURE_BYTES));
    palette[0][0] = 0;
    palette[14][2] = 63;
    palette[9][0] = 63; palette[9][1] = 45;
    palette[7][1] = 54;
    uint8_t gem_palette[16][3] = {{0}};
    for (int i = 0; i < 16; ++i) gem_palette[i][0] = (uint8_t)(4*i);
    for (int subtype = 26; subtype <= 28; ++subtype) {
        static const int expected[3][4] = {{4,15,14,12},{8,11,5,12},{7,15,6,12}};
        assert(!csb_v22_shared_gem_build(subtype, front, 1, &n));
        assert(csb_v22_shared_gem_build(subtype, front, capacity, &n));
        assert(n == 1008);
        check_gem_cut(front, n);
        assert(!csb_v22_shared_gem_build(subtype, front, (size_t)n*8u-1, &n));
        assert(csb_v22_shared_gem_textures(subtype, gem_palette, color, detail,
                                           CSB_V22_CHEST_TEXTURE_BYTES));
        for (int k = 0; k < 4; ++k) {
            int i = (32*k+16)*4;
            int index = expected[subtype-26][k];
            assert(color[i] == (uint8_t)(gem_palette[index][0]*255.0f/63.0f + 0.5f));
            assert(color[i+3] == 255 && detail[i+2] == 255);
        }
        assert(detail[32*4+3] < detail[3]);
    }
    assert(!csb_v22_shared_gem_build(25, front, capacity, &n));
    const int food_heights[] = {13,10,16,15,23,23,11,10};
    for (int subtype = 29; subtype <= 36; ++subtype) {
        assert(!csb_v22_shared_food_build(subtype, front, 1, &n));
        assert(csb_v22_shared_food_build(subtype, front, capacity, &n));
        assert(n > CSB_V22_ACTOR_PACKET_MAX_VERTICES && n % 3 == 0);
        float height = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front + i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
            height = fmaxf(height, v[1]);
        }
        assert(fabsf(height - 0.9f*food_heights[subtype-29]/82.0f) < 0.00001f);
        check_food_contour(front, n, subtype, 0);
        assert(!csb_v22_shared_food_build(subtype, front, (size_t)n*8u-1, &n));
        assert(csb_v22_shared_food_textures(subtype, palette, color, detail,
                                             CSB_V22_CHEST_TEXTURE_BYTES));
    }
    /* F0115 switches to C14 for the farther half of D2 and all of D3. */
    static const struct { int subtype, vertices; } distant[] = {
        {29,2208}, {30,2112}, {31,2808}, {32,2592}, {33,1824}, {34,2304}, {35,2754}, {36,2640}
    };
    for (size_t j = 0; j < sizeof(distant)/sizeof(distant[0]); ++j) {
        int subtype = distant[j].subtype;
        for (int cell = 0; cell < 4; ++cell) {
            assert(!csb_v22_food_uses_distant_model(subtype, 0, cell));
            assert(!csb_v22_food_uses_distant_model(subtype, 1, cell));
            assert(csb_v22_food_uses_distant_model(subtype, 2, cell) == (cell < 2));
            assert(csb_v22_food_uses_distant_model(subtype, 3, cell));
            assert(csb_v22_food_uses_distant_model(subtype, 4, cell));
        }
        size_t limit = (size_t)distant[j].vertices*8u;
        assert(!csb_v22_distant_food_build(subtype, front, limit-1, &n));
        assert(csb_v22_distant_food_build(subtype, front, limit, &n));
        check_food_contour(front, n, subtype, distant[j].vertices);
    }
    assert(!csb_v22_food_uses_distant_model(28, 3, 0));
    assert(!csb_v22_distant_food_build(28, front, capacity, &n));
    assert(!csb_v22_shared_food_build(37, front, capacity, &n));
    assert(!csb_v22_f31_flask_build(front, 5832u*8u-1, &n));
    assert(csb_v22_f31_flask_build(front, capacity, &n) && n == 5832);
    check_flask_contour(front, n);
    assert(!csb_v22_shared_potion_build(front, 1, &n));
    assert(csb_v22_shared_potion_build(front, capacity, &n) && n == 4224);
    float potion_height = 0;
    for (int i = 0; i < n; ++i) {
        for (int c = 0; c < 8; ++c) assert(isfinite(front[i*8+c]));
        potion_height = fmaxf(potion_height, front[i*8+1]);
    }
    assert(fabsf(potion_height - 0.9f*18.0f/82.0f) < 0.002f);
    assert(csb_v22_shared_potion_textures(0, palette, color, detail,
                                           CSB_V22_CHEST_TEXTURE_BYTES));
    assert(color[0] == 0 && color[2] == 255);
    palette[8][0] = 63;
    assert(csb_v22_shared_potion_textures(1, palette, color, detail,
                                           CSB_V22_CHEST_TEXTURE_BYTES));
    assert(color[0] == 255 && color[2] == 0);
    palette[13][1] = 63;
    assert(csb_v22_shared_potion_textures(2, palette, color, detail,
                                           CSB_V22_CHEST_TEXTURE_BYTES));
    assert(color[0] == 0 && color[1] == 255);
    palette[6][1] = 63;
    assert(csb_v22_shared_potion_textures(3, palette, color, detail,
                                           CSB_V22_CHEST_TEXTURE_BYTES));
    assert(color[0] == 0 && color[1] == 255);
    assert(!csb_v22_shared_potion_textures(4, palette, color, detail,
                                            CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_shared_round_potion_build(front, 1, &n));
    assert(csb_v22_shared_round_potion_build(front, capacity, &n) && n == 6144);
    assert(!csb_v22_shared_round_potion_build(front, (size_t)n*8u-1, &n));
    check_round_bottle(front, n, 32);
    assert(csb_v22_distant_round_potion_build(front, capacity, &n) && n == 2304);
    assert(!csb_v22_distant_round_potion_build(front, (size_t)n*8u-1, &n));
    check_round_bottle(front, n, 12);
    assert(!csb_v22_shared_scroll_build(front, 1, &n));
    assert(csb_v22_shared_scroll_build(front, capacity, &n) && n == 6012);
    assert(!csb_v22_shared_scroll_build(front, (size_t)n*8u-1, &n));
    unsigned scroll_bands = 0, scroll_handles = 0;
    float scroll_width = 0, scroll_top = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
        unsigned band = (unsigned)(4*v[3]);
        scroll_bands |= 1u << band;
        if (band >= 2 && fabsf(v[0]) > 0.16f) {
            scroll_handles |= 1u << ((v[0] > 0) + 2*(v[2] > 0));
            if (fabsf(v[0]) > 0.20f) assert(v[0]*v[2] < 0);
        }
        scroll_width = fmaxf(scroll_width, fabsf(v[0]));
        scroll_top = fmaxf(scroll_top, v[1]);
    }
    assert(fabsf(scroll_width - 0.9f*19.5f/82.0f) < 0.00001f);
    assert(scroll_bands == 15 && scroll_handles == 15);
    assert(fabsf(scroll_top - 0.9f*3.41f/82.0f) < 0.00001f);
    assert(!csb_v22_shared_scroll_textures(palette, color, detail, 1));
    assert(csb_v22_shared_scroll_textures(palette, color, detail,
                                          CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_coin_build(front, 1, &n));
    assert(csb_v22_coin_build(front, capacity, &n) && n == 1344);
    float coin_radius = 0, coin_height = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        coin_radius = fmaxf(coin_radius, hypotf(v[0], v[2]));
        coin_height = fmaxf(coin_height, v[1]);
    }
    assert(fabsf(coin_radius - 0.9f*5.0f/82.0f) < 0.00001f);
    assert(fabsf(coin_height - 0.9f*0.95f/82.0f) < 0.00001f);
    for (int silver = 0; silver <= 1; ++silver) {
        uint8_t coin_palette[16][3] = {{0}};
        coin_palette[8][0] = 63;
        coin_palette[1][1] = 63;
        assert(csb_v22_coin_textures(silver, coin_palette, color, detail,
                                     CSB_V22_CHEST_TEXTURE_BYTES));
        assert(color[112*4+silver] == 255 && color[112*4+1-silver] == 0);
    }
    assert(!csb_v22_coin_textures(2, palette, color, detail,
                                    CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_f31_coin_build(5, front, capacity, &n));
    assert(!csb_v22_f31_coin_build(9, front, capacity, &n));
    for (int subtype = 6; subtype <= 8; ++subtype) {
        static const int stamps[] = {1704,612,192};
        int stamp = 0;
        assert(csb_v22_f31_coin_build(subtype, front, capacity, &n));
        assert(n == 2208+stamps[subtype-6]);
        assert(!csb_v22_f31_coin_build(subtype, front, (size_t)n*8u-1, &m));
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            if (v[3] == 0.875f) {
                ++stamp;
                assert(hypotf(v[0],v[2]) < 3.12f*0.8f*0.9f/82);
                assert(v[1] < 0.95f*0.8f*0.9f/82);
            }
        }
        assert(stamp == stamps[subtype-6]);
        check_coin_contour(front, n);
    }
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_sword_build : csb_v22_sword_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3168 : 6012));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned sword_bands = 0;
        int up_faces = 0, down_faces = 0;
        float sword_left = 0, sword_right = 0, sword_height = 0, sword_width = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front + i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[3] > 0 && v[3] < 1);
            unsigned strip = (unsigned)(8*v[3]);
            sword_bands |= 1u << strip;
            if (strip < 2) {
                up_faces += v[6] > 0.5f;
                down_faces += v[6] < -0.5f;
            }
            if (v[2] < -0.04f) assert(v[0] > -0.19f);
            if (v[2] > 0.04f) assert(v[0] < -0.235f);
            sword_left = fminf(sword_left, v[0]);
            sword_right = fmaxf(sword_right, v[0]);
            sword_height = fmaxf(sword_height, v[1]);
            sword_width = fmaxf(sword_width, fabsf(v[2]));
            assert(v[1] >= 0);
        }
        assert(fabsf(sword_left + 0.9f*35.5325f/82) < 0.00001f);
        assert(fabsf(sword_right - 0.9f*35.5533f/82) < 0.00001f);
        assert(fabsf(sword_width - 0.9f*4.0025f/82) < 0.00001f);
        assert(sword_height > 0.9f*1.9f/82);
        int mapped_triangles = 0;
        for (int i = 0; i < n; i += 3) {
            const float *a = front+i*8, *b = a+8, *c = b+8;
            assert(a[3] > 0 && a[3] < 1 && a[4] > 0 && a[4] < 1);
            assert((int)(a[3]*4) == (int)(b[3]*4) &&
                   (int)(a[3]*4) == (int)(c[3]*4));
            float determinant = (b[3]-a[3])*(c[4]-a[4]) -
                                (b[4]-a[4])*(c[3]-a[3]);
            mapped_triangles += fabsf(determinant) > 1e-9f;
        }
        assert(mapped_triangles > n/3*95/100);

        assert(sword_bands == 255 && up_faces > 0 && down_faces > 0);
        /* G511 non-shadow spans. The two guard tips extend past opposite
         * edges of the blade and must survive the C14 reduction. */
        static const int spans[8][4] = {
            {19,22,-1,-1}, {1,3,17,21}, {0,67,-1,-1}, {0,71,-1,-1},
            {0,65,-1,-1}, {1,2,13,15}, {11,14,-1,-1}, {10,12,-1,-1}
        };
        for (int row = 0; row < 8; ++row) {
            const int *r = spans[row];
            for (int x = 0; x < 72; ++x) {
                int solid = (x >= r[0] && x <= r[1]) || (x >= r[2] && x <= r[3]);
                assert(!!isfinite(item_surface(front, n, x-35.5f, row-3.5f, 8, NULL)) == solid);
            }
        }
    }
    int dagger_outline[9][26];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_dagger_build : csb_v22_dagger_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2880 : 4908));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned dagger_bands = 0;
        float dagger_left = 0, dagger_right = 0, dagger_min_z = 0, dagger_max_z = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[1] < 0.024f && v[3] > 0 && v[3] < 1);
            dagger_bands |= 1u << (unsigned)(4*v[3]);
            if (v[0] > 0.135f) assert(v[2] < -0.04f);
            if (v[0] < -0.135f) assert(v[2] > 0.01f);
            dagger_left = fminf(dagger_left, v[0]); dagger_right = fmaxf(dagger_right, v[0]);
            dagger_min_z = fminf(dagger_min_z, v[2]); dagger_max_z = fmaxf(dagger_max_z, v[2]);
        }
        assert(dagger_bands == 15);
        assert(dagger_right-dagger_left > 0.25f && dagger_right-dagger_left < 0.30f);
        assert(dagger_max_z-dagger_min_z > 0.08f && dagger_max_z-dagger_min_z < 0.13f);
        /* Preserve the diagonal G516 floor fit at each native sample. */
        for (int row = 0; row < 9; ++row) {
            for (int x = 0; x < 26; ++x) {
                int solid = !!isfinite(item_surface(front, n, x-12.5f, row-4, 4, NULL));
                if (distant) assert(solid == dagger_outline[row][x]);
                else dagger_outline[row][x] = solid;
            }
        }
    }
    int axe_outline[17][64];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_axe_build : csb_v22_axe_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3264 : 5964));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned axe_bands = 0, cheeks[2] = {0,0};
        float axe_far = 0, axe_near = 0;
        float axe_left = 0, axe_right = 0, axe_width = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            unsigned band = (unsigned)(8*v[3]);
            axe_bands |= 1u << band;
            if (band < 4) cheeks[v[2] > 0] |= 1u << band;
            if (band == 2 && v[2] < -0.085f) axe_far = fminf(axe_far, v[0]);
            if (band == 2 && v[2] > 0.085f) axe_near = fminf(axe_near, v[0]);
            if (v[0] > 0) assert(band >= 6);
            axe_left = fminf(axe_left, v[0]);
            axe_right = fmaxf(axe_right, v[0]);
            axe_width = fmaxf(axe_width, fabsf(v[2]));
        }
        assert(cheeks[0] == 15 && cheeks[1] == 15);
        assert(axe_bands == 255 && axe_far < -0.17f && axe_near < axe_far-0.07f);
        assert(fabsf(axe_left + 0.9f*32/82) < 0.00001f);
        assert(fabsf(axe_right - 0.9f*32/82) < 0.00001f);
        assert(fabsf(axe_width - 0.9f*8/82) < 0.00001f);
        /* Both edges and their inner gaps must agree across the G512 grid. */
        for (int row = 0; row < 17; ++row) {
            for (int x = 0; x < 64; ++x) {
                int solid = !!isfinite(item_surface(front, n, x-32, row-8, 8, NULL));
                if (distant) assert(solid == axe_outline[row][x]);
                else axe_outline[row][x] = solid;
            }
        }
    }
    assert(!csb_v22_axe_textures(palette, color, detail, 1));
    assert(csb_v22_axe_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int axe_indices[] = {0,1,15,13,1,12,5,3};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[axe_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[2*64+3] < detail[6*64+3]);
    int stone_near[19][63];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_stone_club_build : csb_v22_stone_club_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2880 : 5508));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned stone_bands = 0;
        /* The eight pale fracture patches run from head to grip. */
        static const float flakes[] = {-24, -16, -10, -3, 4, 11, 19, 25};
        int pale_vertices[8] = {0};
        float stone_head = 0, stone_grip = 0;
        float club_left = 0, club_right = 0, club_width = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            unsigned band = (unsigned)(4*v[3]);
            stone_bands |= 1u << band;
            if (band == 0) {
                int patch = 0;
                float x = v[0]*82/0.9f;
                while (patch < 7 && x > (flakes[patch]+flakes[patch+1])*0.5f)
                    ++patch;
                ++pale_vertices[patch];
            }
            if (v[0] < -0.22f) stone_head = fmaxf(stone_head, v[1]);
            if (v[0] > 0.26f) {
                assert(v[2] > 0.04f);
                stone_grip = fmaxf(stone_grip, v[1]);
            }
            club_left = fminf(club_left, v[0]);
            club_right = fmaxf(club_right, v[0]);
            club_width = fmaxf(club_width, fabsf(v[2]));
        }
        /* Neighbouring shoulders overlap slightly around the second patch. */
        for (int patch = 0; patch < 8; ++patch)
            assert(pale_vertices[patch] >= (distant ? 50 : 200));
        assert(stone_bands == 15 && stone_grip > 0 && stone_head > 2*stone_grip);
        assert(fabsf(club_left + 0.9f*31.18f/82) < 0.00001f);
        assert(fabsf(club_right - 0.9f*30.32f/82) < 0.00001f);
        assert(club_width > 0.07f && club_width < 0.12f);
        /* F31E/J G543 (10625dcf). The haft ends before the shadow
         * at column 62. Preserve the same facets across the C14 switch. */
        int samples = 0;
        for (int y = 0; y < 19; ++y) {
            for (int x = 0; x < 63; ++x) {
                int band = -1;
                item_surface(front, n, x-31, y-9, 4, &band);
                if (distant) assert(band == stone_near[y][x]);
                else stone_near[y][x] = band;
                if (band >= 0) ++samples;
                if (x == 62) assert(band == -1);
                if ((x == 6 && y == 0) || (x == 2 && y == 3) ||
                    (x == 27 && y == 14) || (x == 61 && y == 17)) assert(band == 1);
            }
        }
        assert(samples == 495);
    }
    assert(!csb_v22_stone_club_textures(palette, color, detail, 1));
    assert(csb_v22_stone_club_textures(palette, color, detail,
                                        CSB_V22_CHEST_TEXTURE_BYTES));
    assert(detail[3] >= 192);
    int wood_near[10][64];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_wood_club_build : csb_v22_wood_club_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3264 : 6108));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned wood_bands = 0;
        float wood_width = 0, wood_height = 0, wood_grip = 0, knot_floor = 11;
        float wood_left = 0, wood_right = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            unsigned band = (unsigned)(4*v[3]);
            wood_bands |= 1u << band;
            wood_left = fminf(wood_left, v[0]);
            wood_right = fmaxf(wood_right, v[0]);
            if (v[0] < -0.20f) wood_grip = fmaxf(wood_grip, v[1]);
            if (band == 3 && v[2] > 0) {
                /* The short split on the lower shoulder is separate
                 * from the recessed knot above the head. */
                assert(v[0] > 0.09f && v[0] < 0.11f);
            } else if (band == 3) {
                assert(v[0] > 0.13f && v[2] < 0);
                knot_floor = fminf(knot_floor, v[1]);
            }
            wood_width = fmaxf(wood_width, fabsf(v[2]));
            wood_height = fmaxf(wood_height, v[1]);
        }
        assert(wood_bands == 15 && wood_grip > 0 && 2*wood_grip < wood_height);
        assert(knot_floor > 0.06f && knot_floor < wood_height-0.02f);
        assert(fabsf(wood_left + 31.7f*0.9f/82) < 0.00001f);
        assert(fabsf(wood_right - 30.9f*0.9f/82) < 0.00001f);
        assert(wood_width > 0.054f && wood_width < 0.057f);
        assert(wood_height > 0.10f && wood_height < 0.12f);
        /* G542 (F31E/J 93c349ec). All four materials and both the
         * knot and the smaller split must survive the C14 switch. */
        int counts[4] = {0};
        for (int y = 0; y < 10; ++y) {
            for (int x = 0; x < 64; ++x) {
                int band = -1;
                item_surface(front, n, x-31.5f, y-4.5f, 4, &band);
                if (distant) assert(band == wood_near[y][x]);
                else wood_near[y][x] = band;
                if (band >= 0) ++counts[band];
                if ((x == 40 && y == 8) || (x == 50 && y == 2)) assert(band == 3);
            }
        }
        assert(counts[0] == 120 && counts[1] == 249 && counts[2] == 39 && counts[3] == 11);
        /* G542 shoulder tip and recessed knot in the broad head. */
        assert(isfinite(item_surface(front, n, -0.5f, -4.5f, 4, NULL)));
        assert(!isfinite(item_surface(front, n, -1.5f, -4.5f, 4, NULL)));
        assert(!isfinite(item_surface(front, n, 0.5f, -4.5f, 4, NULL)));
        float knot = item_surface(front, n, 18.5f, -2.5f, 4, NULL);
        assert(knot > 5 && knot + 1 < item_surface(front, n, 18.5f, -0.5f, 4, NULL));
    }
    assert(!csb_v22_wood_club_textures(palette, color, detail, 1));
    assert(csb_v22_wood_club_textures(palette, color, detail,
                                       CSB_V22_CHEST_TEXTURE_BYTES));
    assert(detail[3] > 140 && detail[3] < 170);
    int bow_outline[17][80];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_bow_build : csb_v22_bow_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3744 : 5832));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned bow_strips = 0, bow_nocks = 0, cord_ends = 0;
        float grip_top = 0, grip_bottom = 1;
        float bow_left = 0, bow_right = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[1] < 0.044f && fabsf(v[2]) < 0.094f);
            assert(v[3] > 0 && v[3] < 1);
            unsigned strip = (unsigned)(8*v[3]);
            bow_strips |= 1u << strip;
            if (strip == 4) {
                assert(fabsf(v[0]) < 0.051f && v[2] < -0.02f);
                grip_top = fmaxf(grip_top, v[1]);
                grip_bottom = fminf(grip_bottom, v[1]);
            }
            if (strip == 6 || strip == 3) {
                assert(fabsf(v[0]) > (strip == 6 ? 0.43f : 0.42f) && v[0]*v[2] < 0);
                if (strip == 6) cord_ends |= 1u << (v[0] > 0);
                else bow_nocks |= 1u << (v[0] > 0);
            }
            bow_left = fminf(bow_left, v[0]); bow_right = fmaxf(bow_right, v[0]);
        }
        assert(bow_strips == 0x7f && bow_nocks == 3 && cord_ends == 3);
        assert(grip_top > 0.041f && grip_bottom < 0.002f);
        assert(bow_left <= -0.9f*39/82 && bow_left > -0.9f*40/82);
        assert(bow_right >= 0.9f*39/82 && bow_right < 0.9f*40/82);
        /* G513 uses a single aspect on the floor and in flight. Preserve
         * every native sample, including the one-pixel string. */
        for (int row = 0; row < 17; ++row) {
            for (int x = 0; x < 80; ++x) {
                int solid = !!isfinite(item_surface(front, n, x-39.5f, row-8, 8, NULL));
                if (distant) assert(solid == bow_outline[row][x]);
                else bow_outline[row][x] = solid;
            }
        }
    }
    assert(!csb_v22_bow_textures(palette, color, detail, 1));
    assert(csb_v22_bow_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    for (int strip = 0; strip < 7; ++strip) {
        int index = (int[]){13,2,12,15,8,0,3}[strip];
        for (int c = 0; c < 3; ++c)
            assert(color[strip*64+c] == (uint8_t)(palette[index][c]*255.0f/63.0f+0.5f));
    }
    int crossbow_outline[25][73];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_crossbow_build : csb_v22_crossbow_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3420 : 5100));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned crossbow_strips = 0;
        float cord_near = 0, cord_far = 0;
        float crossbow_left = 0, crossbow_right = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[1] < 0.074f && fabsf(v[2]) < 0.136f);
            assert(v[3] > 0 && v[3] < 1);
            unsigned strip = (unsigned)(8*v[3]);
            crossbow_strips |= 1u << strip;
            if (strip == 6) {
                assert(v[1] > 0.06f);
                cord_near = fmaxf(cord_near, v[2]);
                cord_far = fminf(cord_far, v[2]);
            }
            crossbow_left = fminf(crossbow_left, v[0]);
            crossbow_right = fmaxf(crossbow_right, v[0]);
        }
        assert(crossbow_strips == 0x5f && cord_near > 0.115f && cord_far < -0.125f);
        assert(crossbow_left < -0.39f && crossbow_left > -0.40f);
        assert(fabsf(crossbow_right - 0.9f*35/82) < 0.0001f);
        /* Crossbow and Speedbow share the G544 floor and flight outline. */
        for (int row = 0; row < 25; ++row) {
            for (int x = 0; x < 73; ++x) {
                int solid = !!isfinite(item_surface(front, n, x-36, row-12, 8, NULL));
                if (distant) assert(solid == crossbow_outline[row][x]);
                else crossbow_outline[row][x] = solid;
            }
        }
    }
    assert(!csb_v22_crossbow_textures(palette, color, detail, 1));
    assert(csb_v22_crossbow_textures(palette, color, detail,
                                      CSB_V22_CHEST_TEXTURE_BYTES));
    assert(detail[32*4+3] == 85 && detail[96*4+3] == 211);
    for (int strip = 0; strip < 8; ++strip) {
        int index = (int[]){5,3,12,2,13,13,15,15}[strip];
        for (int c = 0; c < 3; ++c)
            assert(color[strip*64+c] == (uint8_t)(palette[index][c]*255.0f/63.0f+0.5f));
    }
    int slayer_outline[7][47];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_slayer_build : csb_v22_slayer_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2928 : 5664));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned slayer_bands = 0, barbs = 0;
        float head_span = 0, vane_span = 0;
        float slayer_left = 0, slayer_right = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            unsigned band = (unsigned)(8*v[3]);
            slayer_bands |= 1u << band;
            if (band == 2 || band == 3) {
                assert(v[0] < -0.18f);
                if (fabsf(v[2]) > 0.028f) assert(v[0] > -0.2f);
                head_span = fmaxf(head_span, fabsf(v[2]));
            } else if (band == 4 || band == 5) {
                assert(v[0] > 0.14f);
                vane_span = fmaxf(vane_span, fabsf(v[2]));
                if (band == 5 && i%3 == 0) {
                    /* The two diagonal barbs on each feather follow x-|z|. */
                    float x = (v[0]+v[8]+v[16])*82/2.7f;
                    float z = (v[2]+v[10]+v[18])*82/2.7f;
                    float offset = x-fabsf(z);
                    assert(fabsf(offset-14) < 0.451f || fabsf(offset-18) < 0.451f);
                    barbs |= 1u << ((offset > 16) + 2*(z > 0));
                }
            }
            slayer_left = fminf(slayer_left, v[0]); slayer_right = fmaxf(slayer_right, v[0]);
        }
        assert(fabsf(slayer_left + 0.9f*23/82) < 0.00001f);
        assert(barbs == 15);
        assert(slayer_bands == 0x7f && head_span > 0.032f && vane_span > 0.035f);
        assert(fabsf(slayer_right - 0.9f*22.91f/82) < 0.00001f);
        /* Preserve the swept head and paired vanes over the G545 grid. */
        for (int row = 0; row < 7; ++row) {
            for (int x = 0; x < 47; ++x) {
                int solid = !!isfinite(item_surface(front, n, x-23, row-3, 8, NULL));
                if (distant) assert(solid == slayer_outline[row][x]);
                else slayer_outline[row][x] = solid;
            }
        }
        for (int direction = 0; direction < 4; ++direction) {
            memcpy(mirror, front, (size_t)n*8u*sizeof(float));
            assert(csb_v22_slayer_flight_transform(mirror, n, direction, 0.3f, -0.7f));
            const float dx[4] = {0,1,0,-1}, dz[4] = {-1,0,1,0};
            for (int i = 0; i < n; ++i) {
                const float *a = front+i*8, *b = mirror+i*8;
                float forward = (b[0]-0.3f)*dx[direction]+(b[2]+0.7f)*dz[direction];
                assert(fabsf(forward+a[0]) < 0.00001f);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1) < 0.0001f);
            }
        }
        assert(!csb_v22_slayer_flight_transform(front, n, 4, 0, 0));
    }
    assert(!csb_v22_slayer_textures(palette, color, detail, 1));
    assert(csb_v22_slayer_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(detail[32*4+3] == 85 && detail[64*4+3] == 215);
    const int slayer_indices[] = {0,2,15,13,6,7,13};
    for (int i = 0; i < 7; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[slayer_indices[i]][c]*255.0f/63.0f+0.5f));
    int glove_outline[8][24];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_flamitt_build : csb_v22_flamitt_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3720 : 5688));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned glove_bands = 0;
        float fingers = 0, thumb = 0, cuff = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[1] < 0.04f && fabsf(v[2]) < 4*0.9f/82 && fabsf(v[0]) < 12*0.9f/82);
            assert(v[3] > 0 && v[3] < 1);
            unsigned band = (unsigned)(4*v[3]);
            glove_bands |= 1u << band;
            if (band == 1) {
                fingers = fminf(fingers, v[0]);
                thumb = fminf(thumb, v[2]);
            }
            if (band == 2) cuff = fmaxf(cuff, v[0]);
        }
        assert(glove_bands == 15 && thumb < -0.038f);
        assert(fingers < -0.12f && cuff > 0.12f);
        int sparks = 0, occupied = 0;
        for (int y = 0; y < 8; ++y) for (int x = 0; x < 24; ++x) {
            int band = -1;
            item_surface(front, n, x-11.5f, y-3.5f, 4, &band);
            sparks += band == 0;
            occupied += band >= 0;
            if (distant) assert(band == glove_outline[y][x]);
            else glove_outline[y][x] = band;
        }
        assert(sparks == 8 && occupied == 143);
    }
    assert(!csb_v22_flamitt_textures(palette, color, detail, 1));
    assert(csb_v22_flamitt_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(detail[3] < 110 && detail[131] > 180 && detail[259] > 150);
    for (int band = 0; band < 4; ++band) {
        int index = (int[]){8,0,12,1}[band];
        for (int c = 0; c < 3; ++c)
            assert(color[band*128+c] == (uint8_t)(palette[index][c]*255.0f/63.0f+0.5f));
    }
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_stick_build : csb_v22_stick_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2880 : 6024));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned stick_bands = 0;
        float stick_left = 0, stick_right = 0, spur = 0, hook = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[1] < 0.041f && fabsf(v[2]) < 0.061f);
            assert(v[3] > 0 && v[3] < 0.5f);
            stick_bands |= 1u << (unsigned)(4*v[3]);
            stick_left = fminf(stick_left, v[0]);
            stick_right = fmaxf(stick_right, v[0]);
            if (v[2] < -0.042f) {
                assert(v[0] > 0.12f && v[0] < 0.15f);
                spur = fminf(spur, v[2]);
            }
            if (v[0] > 0.21f) hook = fmaxf(hook, v[2]);
        }
        assert(stick_bands == 3 && spur < -0.055f && hook > 0.045f);
        assert(fabsf(stick_left + 29.5f*0.9f/82) < 0.00001f);
        assert(fabsf(stick_right - 27.75f*0.9f/82) < 0.00001f);
        /* F31E/J G549 spans, including the two dark pixels at the fork
         * but excluding the cast shadow below the wood. */
        static const int spans[11][4] = {
            {42,42,-1,-1}, {42,42,-1,-1}, {41,42,-1,-1}, {39,42,-1,-1},
            {38,41,-1,-1}, {35,44,-1,-1}, {28,49,-1,-1}, {13,57,-1,-1},
            {5,34,46,56}, {0,18,49,53}, {1,6,-1,-1}
        };
        for (int row = 0; row < 11; ++row) {
            const int *r = spans[row];
            for (int x = 0; x < 60; ++x) {
                int wood = (x >= r[0] && x <= r[1]) || (x >= r[2] && x <= r[3]);
                assert(!!isfinite(item_surface(front, n, x-29.5f, row-5, 4, NULL)) == wood);
            }
        }
    }
    /* The G546 projection uses the same four bands as the Stone Club. */
    const int rock_indices[] = {13, 12, 2, 1};
    assert(csb_v22_stone_club_textures(gem_palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    for (int i = 0; i < 4; ++i)
        assert(color[i*128] == (uint8_t)(gem_palette[rock_indices[i]][0]*255.0f/63.0f+0.5f));
    int rock_outline[7][13];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_rock_build : csb_v22_rock_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2184 : 4632));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned rock_bands = 0;
        int cap_faces = 0;
        float rock_left = 0, rock_right = 0, crown = 0, tip = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && fabsf(v[2]) < 3.6f*0.9f/82);
            assert(v[3] > 0 && v[3] < 1);
            /* The two fracture caps are perpendicular to the long axis.
             * A fan rooted on the irregular rim can turn back on itself. */
            if (i%3 == 0 && v[0] == v[8] && v[0] == v[16]) {
                assert(v[0]*v[5] > 0);
                ++cap_faces;
            }
            rock_bands |= 1u << (unsigned)(4*v[3]);
            rock_left = fminf(rock_left, v[0]);
            rock_right = fmaxf(rock_right, v[0]);
            crown = fmaxf(crown, v[1]);
            if (v[0] > 4.0f*0.9f/82) tip = fmaxf(tip, v[1]);
        }
        assert(rock_bands == 15 && tip > 0 && crown > 2*tip);
        assert(fabsf(rock_left + 6.3f*0.9f/82) < 0.00001f);
        assert(fabsf(rock_right - 4.4f*0.9f/82) < 0.00001f);
        assert(cap_faces == (distant ? 32 : 56));
        for (int y = 0; y < 7; ++y) for (int x = 0; x < 13; ++x) {
            int band = -1;
            item_surface(front, n, x-6, y-3, 4, &band);
            if (distant) assert(band == rock_outline[y][x]);
            else rock_outline[y][x] = band;
        }
    }
    int star_bands_near[13][14];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_throwing_star_build : csb_v22_throwing_star_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2880 : 6000));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned star_bands = 0, tips = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[3] > 0 && v[3] < 0.75f && v[1] > 0);
            star_bands |= 1u << (unsigned)(4*v[3]);
            float radius = hypotf(v[0], v[2]);
            assert(radius <= 9.1f*0.9f/82);
            if (radius > 8.86f*0.9f/82) {
                assert(fabsf(v[0]) > 0.04f && fabsf(v[2]) > 0.04f);
                tips |= 1u << ((v[0] > 0) + 2*(v[2] > 0));
            }
        }
        assert(star_bands == 7 && tips == 15);
        /* F31E/J G481 (e34346cf) has 24 bright and 30 black samples
         * along the bevels, 54 dark steel samples and 74 transparent. */
        int samples[4] = {0};
        for (int row = 0; row < 13; ++row) {
            for (int x = 0; x < 14; ++x) {
                int band = -1;
                item_surface(front, n, x-6.5f, row-6, 4, &band);
                assert(band >= -1 && band <= 2);
                ++samples[band+1];
                if (distant) assert(band == star_bands_near[row][x]);
                else star_bands_near[row][x] = band;
            }
        }
        assert(samples[0] == 74 && samples[1] == 24 && samples[2] == 54 && samples[3] == 30);
        for (int dir = 0; dir < 4; ++dir) {
            const float dx[4] = {0,1,0,-1}, dz[4] = {-1,0,1,0};
            memcpy(mirror, front, (size_t)n*8u*sizeof(float));
            assert(csb_v22_throwing_star_flight_transform(mirror, n, dir, 0.3f, -0.7f));
            for (int i = 0; i < n; ++i) {
                const float *a = front+i*8, *b = mirror+i*8;
                assert(b[3] == (a[3] < 0.25f ? a[3]+0.75f : a[3]));
                assert(fabsf((b[0]-0.3f)*dx[dir]+(b[2]+0.7f)*dz[dir]-a[0]) < 0.00001f);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1) < 0.0001f);
            }
            if (dir == 1 || dir == 3) {
                /* Rotate the camera plane into item_surface's X/Z plane.
                 * F0115 mirrors only the rightward broadside. */
                for (int i = 0; i < n; ++i) {
                    float *v = mirror+i*8;
                    float z = v[2];
                    v[0] -= 0.3f;
                    v[2] = 0.5f-v[1];
                    v[1] = z+0.7f;
                }
                for (int row = 0; row < 13; ++row) for (int x = 0; x < 14; ++x) {
                    int band = -1;
                    item_surface(mirror, n, x-6.5f, row-6, 4, &band);
                    int expected = star_bands_near[row][dir == 1 ? 13-x : x];
                    assert(band == (expected == 0 ? 3 : expected));
                }
            }
        }
        memcpy(mirror, front, (size_t)n*8u*sizeof(float));
        assert(!csb_v22_throwing_star_flight_transform(mirror, n, 4, 0, 0));
        assert(memcmp(mirror, front, (size_t)n*8u*sizeof(float)) == 0);
    }
    assert(!csb_v22_throwing_star_textures(palette, color, detail, 1));
    assert(csb_v22_throwing_star_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    for (int band = 0; band < 4; ++band) {
        int index = (int[]){15,1,0,13}[band];
        for (int c = 0; c < 3; ++c)
            assert(color[band*128+c] == (uint8_t)(palette[index][c]*255.0f/63.0f+0.5f));
    }
    assert(detail[3] == detail[387] && detail[3] < detail[131] && detail[131] < detail[259]);
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_dart_build : csb_v22_dart_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2928 : 5916));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned dart_strips = 0, collars = 0;
        float needle = 0, vane = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[1] < 0.018f && v[3] > 0 && v[3] < 1);
            unsigned strip = (unsigned)(8*v[3]);
            dart_strips |= 1u << strip;
            if (strip >= 6) {
                int ring = (int)roundf(v[0]*82/1.8f)+3;
                assert(ring >= 0 && ring < 4);
                collars |= 1u << ring;
            }
            if (strip == 2) needle = fminf(needle, v[0]);
            if (strip == 4) vane = fmaxf(vane, fabsf(v[2]));
        }
        assert(dart_strips == 0xf5 && collars == 15);
        assert(fabsf(needle+13*0.9f/82) < 0.00001f && vane > 0.025f);
        /* Exclude the G547 cast shadow. The model extends through
         * the first dark pixel under the vanes at column 23. */
        for (int row = 0; row < 5; ++row) {
            for (int x = 0; x < 27; ++x) {
                int solid = row == 2 ? x <= 23 :
                    row == 0 || row == 4 ? x >= 20 && x <= 24 :
                    (x >= 7 && x <= 14) || (x >= 19 && x <= 23);
                assert(!!isfinite(item_surface(front, n, x-13, row-2, 8, NULL)) == solid);
            }
        }
        const float dx[4] = {0,1,0,-1}, dz[4] = {-1,0,1,0};
        for (int dir = 0; dir < 4; ++dir) {
            memcpy(mirror, front, (size_t)n*8u*sizeof(float));
            assert(csb_v22_dart_flight_transform(mirror, n, dir, 0.3f, -0.7f));
            unsigned strips = 0;
            for (int i = 0; i < n; ++i) {
                const float *v = mirror+i*8;
                assert(v[3] > 0 && v[3] < 1);
                float forward = (v[0]-0.3f)*dx[dir] + (v[2]+0.7f)*dz[dir];
                assert(fabsf(forward + front[i*8]) < 0.00001f);
                if ((int)(front[i*8+3]*8) == 2) assert((int)(v[3]*8) == 3);
                strips |= 1u << (unsigned)(8*v[3]);
                assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            }
            assert(strips == 0xfa);
        }
        assert(!csb_v22_dart_flight_transform(front, n, 4, 0, 0));
    }
    assert(!csb_v22_dart_textures(palette, color, detail, 1));
    assert(csb_v22_dart_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(detail[32*4+3] == 85);
    for (int strip = 0; strip < 8; ++strip) {
        int index = (int[]){1,2,8,15,4,0,12,13}[strip];
        for (int c = 0; c < 3; ++c)
            assert(color[strip*64+c] == (uint8_t)(palette[index][c]*255.0f/63.0f+0.5f));
    }
    {
        for (int variant = 0; variant < 4; ++variant) {
            int club = variant & 1;
            int object = club ? 543 : 542, first = club ? 468 : 471;
            assert(variant == 3 ? csb_v22_distant_stone_club_build(front, capacity, &n)
                        : variant == 2 ? csb_v22_distant_wood_club_build(front, capacity, &n)
                        : club ? csb_v22_stone_club_build(front, capacity, &n)
                        : csb_v22_wood_club_build(front, capacity, &n));
            for (int graphic = first; graphic < first+3; ++graphic)
                for (int flags = 0; flags < 4; ++flags) {
                    memcpy(mirror, front, (size_t)n*8u*sizeof(float));
                    assert(csb_v22_club_flight_transform(
                        mirror, n, object, graphic, flags, 0.3f, -0.7f));
                    for (int i = 0; i < n; ++i) {
                        const float *v = mirror+i*8;
                        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
                        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
                    }
                }
            memcpy(mirror, front, (size_t)n*8u*sizeof(float));
            assert(!csb_v22_club_flight_transform(
                mirror, n, object, club ? 471 : 468, 0, 0, 0));
            assert(memcmp(mirror, front, (size_t)n*8u*sizeof(float)) == 0);
        }
    }
    {
        const int graphics[] = {511, 516, 512, 511, 512, 516};
        int (*const builds[])(float *, size_t, int *) = {
            csb_v22_sword_build, csb_v22_dagger_build, csb_v22_axe_build,
            csb_v22_distant_sword_build, csb_v22_distant_axe_build, csb_v22_distant_dagger_build
        };
        const float dx[] = {0, 1, 0, -1}, dz[] = {-1, 0, 1, 0};
        for (size_t model = 0; model < sizeof(graphics)/sizeof(graphics[0]); ++model) {
            assert(builds[model](front, capacity, &n));
            for (int dir = 0; dir < 4; ++dir) {
                memcpy(mirror, front, (size_t)n*8u*sizeof(float));
                assert(csb_v22_blade_flight_transform(
                    mirror, n, graphics[model], dir, 0.3f, -0.7f));
                float tip = 0, guard = 0;
                unsigned bindings = 0;
                for (int i = 0; i < n; ++i) {
                    int source = i - i%3 + (i%3 ? 3-i%3 : 0);
                    const float *a = front+source*8, *b = mirror+i*8;
                    float forward = (b[0]-0.3f)*dx[dir]+(b[2]+0.7f)*dz[dir];
                    if (graphics[model] == 516 && (int)(b[3]*4) == 1 && forward < -0.08f) {
                        /* The three G459 grip bindings sit 2.88 pixels apart. */
                        int ring = (int)roundf((forward*82/0.9f+13.51f)/2.88f);
                        assert(ring >= 0 && ring < 3);
                        bindings |= 1u << ring;
                    }
                    if (graphics[model] != 512) {
                        if (!(i%3)) {
                            /* After undoing the floor fit, the normal still
                             * follows the reflected triangle winding. */
                            float ux = b[8]-b[0], uy = b[9]-b[1], uz = b[10]-b[2];
                            float vx = b[16]-b[0], vy = b[17]-b[1], vz = b[18]-b[2];
                            float nx = uy*vz-uz*vy, ny = uz*vx-ux*vz, nz = ux*vy-uy*vx;
                            float length = sqrtf(nx*nx+ny*ny+nz*nz);
                            assert(nx*b[5]+ny*b[6]+nz*b[7] > 0.999f*length);
                        }
                        tip = fmaxf(tip, forward);
                        guard = fmaxf(guard, fabsf(b[1]-0.5f));
                        if (forward > (graphics[model] == 511 ? 0.455f : 0.169f)) assert(fabsf(b[1]-0.5f) < 0.001f);
                    } else assert(fabsf(forward-a[0]) < 0.00001f);
                    assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1) < 0.0001f);
                }
                if (graphics[model] == 511) {
                    assert(fabsf(tip-41.5f*0.9f/82) < 0.00001f);
                    assert(fabsf(guard-8.5f*0.9f/82) < 0.00001f);
                } else if (graphics[model] == 516) {
                    assert(bindings == 7);
                    assert(fabsf(tip-15.5f*0.9f/82) < 0.00001f);
                    assert(fabsf(guard-5.15f*0.9f/82) < 0.00001f);
                }
            }
        }
        memcpy(mirror, front, (size_t)n*8u*sizeof(float));
        assert(!csb_v22_blade_flight_transform(mirror, n, 511, 4, 0, 0));
        assert(!csb_v22_blade_flight_transform(mirror, n, 510, 0, 0, 0));
        assert(memcmp(mirror, front, (size_t)n*8u*sizeof(float)) == 0);
    }
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_arrow_build : csb_v22_arrow_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3228 : 5976));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned arrow_bands = 0, feather_stripes[2] = {0,0};
        float arrow_head_span = 0;
        float arrow_left = 0, arrow_right = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            unsigned band = (unsigned)(8*v[3]);
            arrow_bands |= 1u << band;
            if (band == 2 || band == 3) {
                assert(v[0] > 0.19f);
                arrow_head_span = fmaxf(arrow_head_span, fabsf(v[2]));
            } else if (band == 4 || band == 5) {
                assert(v[0] < -0.14f);
                float stripe = (v[0]+fabsf(v[2]))*82/0.9f+21;
                int k = (int)stripe;
                /* Sample stripe centres on the faces before the outer taper. */
                if (fabsf(v[2]) < 0.016f && fabsf(v[7]) < 0.999f &&
                    fabsf(stripe-k-0.5f) < 0.01f) {
                    assert(k >= 0 && k < 7 && band == 4u+(unsigned)(k%2));
                    feather_stripes[v[2] > 0] |= 1u << k;
                }
            }
            arrow_left = fminf(arrow_left, v[0]); arrow_right = fmaxf(arrow_right, v[0]);
        }
        assert(arrow_bands == 0x7f && arrow_head_span > 0.024f);
        assert(feather_stripes[0] == 0x7f && feather_stripes[1] == 0x7f);
        assert(!csb_v22_arrow_flight_transform(front, n, 4, 0, 0));
        assert(fabsf(arrow_left + 0.9f*22.5f/82) < 0.00001f);
        assert(fabsf(arrow_right - 0.9f*22.5f/82) < 0.00001f);
        /* G515 non-shadow spans, including the open back of the point. */
        static const int spans[5][4] = {
            {0,6,41,42}, {1,7,42,44}, {2,45,-1,-1}, {1,7,42,44}, {0,6,41,42}
        };
        for (int row = 0; row < 5; ++row) {
            const int *r = spans[row];
            for (int x = 0; x < 46; ++x) {
                int solid = (x >= r[0] && x <= r[1]) || (x >= r[2] && x <= r[3]);
                /* Outer samples lie on the exact tip and feather edges.
                 * Step inside by a ten-thousandth of a pixel for rounding. */
                float px = x == 0 ? -22.4999f : x == 45 ? 22.4999f : x-22.5f;
                assert(!!isfinite(item_surface(front, n, px, row-2, 8, NULL)) == solid);
            }
        }
        for (int direction = 0; direction < 4; ++direction) {
            memcpy(mirror, front, (size_t)n*8u*sizeof(float));
            assert(csb_v22_arrow_flight_transform(mirror, n, direction, 0.3f, -0.7f));
            const float dx[4] = {0,1,0,-1}, dz[4] = {-1,0,1,0};
            for (int i = 0; i < n; ++i) {
                const float *a = front+i*8, *b = mirror+i*8;
                float forward = (b[0]-0.3f)*dx[direction]+(b[2]+0.7f)*dz[direction];
                assert(fabsf(b[1]-0.5f-a[1]+0.85f*0.9f/82.0f) < 0.00001f);
                assert(fabsf(forward-a[0]) < 0.00001f);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1) < 0.0001f);
            }
        }
    }
    assert(!csb_v22_arrow_textures(palette, color, detail, 1));
    assert(csb_v22_arrow_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int arrow_indices[] = {5,3,15,13,8,11,13};
    for (int i = 0; i < 7; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[arrow_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[2*64+3] < detail[4*64+3]);
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_staff_build : csb_v22_staff_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2952 : 5880));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned staff_bands = 0;
        float ferrule_radius = 0, shaft_radius = 0;
        float staff_left = 0, staff_right = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            unsigned band = (unsigned)(8*v[3]);
            staff_bands |= 1u << band;
            if (band >= 2) {
                assert(v[0] < -0.27f);
                ferrule_radius = fmaxf(ferrule_radius, fabsf(v[2]));
            } else {
                if (v[0] > 0.315f) assert(band == 1);
                shaft_radius = fmaxf(shaft_radius, fabsf(v[2]));
            }
            staff_left = fminf(staff_left, v[0]); staff_right = fmaxf(staff_right, v[0]);
        }
        assert(fabsf(staff_left + 0.9f*31.5f/82) < 0.00001f);
        assert(fabsf(staff_right - 0.9f*30.74f/82) < 0.00001f);
        assert(staff_bands == 0x1f && ferrule_radius > shaft_radius && shaft_radius > 0.018f);
        /* G510 has a single ferrule and a dark wooden end. The last
         * column contains only a cast shadow. */
        for (int row = 0; row < 4; ++row) {
            for (int x = 0; x < 64; ++x) {
                int band = -1;
                int solid = !!isfinite(item_surface(front, n, x-31.5f, row-1.5f, 8, &band));
                int end_row = row == 0 || row == 3;
                assert(solid == (x >= end_row && x <= 62-end_row));
                if (!solid) continue;
                int expected = x < (end_row ? 7 : 6)
                    ? (row == 3 ? 4 : row == 1 && x > 0 ? 3 : 2)
                    : (row == 1 && x < 60 ? 0 : 1);
                assert(band == expected);
            }
        }
    }
    assert(!csb_v22_staff_textures(palette, color, detail, 1));
    assert(csb_v22_staff_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int staff_indices[] = {5,3,2,13,1};
    for (int i = 0; i < 5; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[staff_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[3*64+3] < detail[0*64+3]);
    /* F31E/J G541 (2015e39f). Black is shared by the blade, guard and
     * cast shadow. Check the source upper contour, then require the same
     * modeled lower edge and palette bands at both distances. */
    static const int vorpal_top[80] = {
        6,6,6,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,4,4,
        3,3,3,2,0,0,0,7,7,7,7,6,6,6,6,5,5,5,5,5,
        5,6,6,7,7,8,8,8,8,8,8,7,7,7,7,6,6,6,6,6,
        6,6,6,7,7,8,8,9,9,9,9,9,9,9,9,8,8,8,7,7
    };
    int vorpal_near[15][80];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_vorpal_blade_build : csb_v22_vorpal_blade_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 4236 : 5820));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned vorpal_bands = 0, ridge_turns = 0;
        float vorpal_left = 0, vorpal_right = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            unsigned band = (unsigned)(8*v[3]);
            vorpal_bands |= 1u << band;
            float column = 39.5f + v[0]*82/0.9f;
            float row = 7 + v[2]*82/0.9f;
            if (row < 0) assert(column > 23 && column < 27);
            if (row > 14) assert(column > 9 && column < 13);
            if (band == 3) {
                if (column > 23 && column < 30 && row > 8) ridge_turns |= 1u;
                if (column > 35 && column < 40 && row < 6.2f) ridge_turns |= 2u;
                if (column > 44 && column < 50 && row > 9) ridge_turns |= 4u;
                if (column > 56 && column < 61 && row < 6.3f) ridge_turns |= 8u;
                if (column > 66 && column < 73 && row > 9) ridge_turns |= 16u;
            }
            vorpal_left = fminf(vorpal_left, v[0]);
            vorpal_right = fmaxf(vorpal_right, v[0]);
        }
        assert(vorpal_bands == 255 && ridge_turns == 31);
        assert(fabsf(vorpal_left + 0.9f*39.5f/82) < 0.00001f);
        assert(fabsf(vorpal_right - 0.9f*39.52f/82) < 0.00001f);
        for (int x = 0; x < 80; ++x) {
            for (int row = 0; row < 15; ++row) {
                int band = -1;
                item_surface(front, n, x-39.5f, row-7, 8, &band);
                if (row < vorpal_top[x]) assert(band == -1);
                if (row == vorpal_top[x]) assert(band >= 0);
                if (distant) assert(band == vorpal_near[row][x]);
                else vorpal_near[row][x] = band;
                /* G541 silver grip wrap, both guard glints and the break
                 * in the ridge just before the point curves upward. */
                if (x == 10 && row == 7) assert(band == 6);
                if (x == 10 && row == 8) assert(band == 5);
                if (x == 13 && row == 5) assert(band == 7);
                if ((x == 10 && row == 13) || (x == 24 && row == 1)) assert(band == 3);
                if ((x == 69 || x == 70) && row == 9) assert(band == 2);
                if ((x == 68 || x == 71) && row == 9) assert(band == 3);
                /* Black on either side of the light ridge and at both guard tips. */
                if (x == 36 && (row == 5 || row == 7)) assert(band == 2);
                if ((x == 25 && row == 0) || (x == 11 && row == 14)) assert(band == 4);
            }
        }
    }
    assert(!csb_v22_vorpal_blade_textures(palette, color, detail, 1));
    assert(csb_v22_vorpal_blade_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int vorpal_indices[] = {5,3,0,12,0,1,13,2};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[vorpal_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[3*64+3] < detail[3]);
    /* F31 G550 excludes the black shadow under the raised coils. */
    static const int serpent_spans[14][4] = {
        {50,55,-1,-1},{48,59,-1,-1},{48,60,-1,-1},{47,60,-1,-1},
        {44,57,-1,-1},{28,33,38,51},{26,46,-1,-1},{23,46,-1,-1},
        {21,45,-1,-1},{15,29,38,43},{7,23,-1,-1},{3,20,-1,-1},
        {0,19,-1,-1},{0,6,-1,-1}
    };
    int serpent_near[14][62];
    float serpent_height[14][62];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_serpent_staff_build : csb_v22_serpent_staff_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3984 : 5604));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned serpent_bands = 0, coil_turns = 0;
        int serpent_samples[7] = {0};
        float serpent_left = 0, serpent_right = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            unsigned band = (unsigned)(8*v[3]);
            serpent_bands |= 1u << band;
            float column = 30.5f + v[0]*82/0.9f;
            float row = 6.5f + v[2]*82/0.9f;
            if (band == 6) {
                assert(column > 51 && column < 54 && row > 0 && row < 2);
                assert(v[1] > 0.065f);
            } else if (band < 2) {
                if (column < 10 && row < 10) coil_turns |= 1u;
                if (column > 12 && column < 20 && row > 12) coil_turns |= 2u;
                if (column > 27 && column < 34 && row < 5) coil_turns |= 4u;
                if (column > 37 && column < 45 && row > 9) coil_turns |= 8u;
            }
            serpent_left = fminf(serpent_left, v[0]);
            serpent_right = fmaxf(serpent_right, v[0]);
        }
        assert(serpent_bands == 0x5f && coil_turns == 15);
        assert(fabsf(serpent_left + 0.9f*30.5f/82) < 0.00001f);
        assert(fabsf(serpent_right - 0.9f*29.74f/82) < 0.00001f);
        for (int row = 0; row < 14; ++row) {
            const int *span = serpent_spans[row];
            for (int x = 0; x < 62; ++x) {
                int band = -1;
                float top = item_surface(front, n, x-30.5f, row-6.5f, 8, &band);
                int solid = !!isfinite(top);
                assert(solid == ((x >= span[0] && x <= span[1]) ||
                                 (x >= span[2] && x <= span[3])));
                if (solid) {
                    assert(band >= 0 && band < 7);
                    ++serpent_samples[band];
                }
                assert((band == 6) == (row == 1 && (x == 52 || x == 53)));
                if (band == 6) assert(top > 6.8f);
                if (distant) {
                    assert(band == serpent_near[row][x]);
                    if (solid) assert(fabsf(top-serpent_height[row][x]) < 0.0001f);
                } else {
                    serpent_near[row][x] = band;
                    serpent_height[row][x] = top;
                }
            }
        }
        assert(serpent_samples[0] == 72 && serpent_samples[1] == 32);
        assert(serpent_samples[2] == 27 && serpent_samples[3] == 34);
        assert(serpent_samples[4] == 65 && serpent_samples[6] == 2);
    }
    assert(!csb_v22_serpent_staff_textures(palette, color, detail, 1));
    assert(csb_v22_serpent_staff_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int serpent_indices[] = {7,6,13,1,2,2,8,8};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[serpent_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[6*64+3] < detail[3]);
    /* G529 silhouette without the black cast shadow. Check the arch,
       the two prongs around the stone and the red band on the stem. */
    static const int sceptre_spans[9][4] = {
        {55,57,-1,-1}, {53,55,63,66}, {39,53,61,69},
        {38,40,52,70}, {0,71,-1,-1}, {10,70,-1,-1},
        {55,69,-1,-1}, {53,55,62,65}, {51,53,-1,-1}
    };
    int sceptre_near[9][73];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) = distant ?
            csb_v22_distant_sceptre_build : csb_v22_sceptre_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3996 : 5688));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned sceptre_bands = 0, sceptre_parts = 0;
        int sceptre_samples[4] = {0};
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            unsigned band = (unsigned)(4*v[3]);
            sceptre_bands |= 1u << band;
            float column = 36 + v[0]*82/0.9f;
            float row = 4 + v[2]*82/0.9f;
            assert(column > -0.5f && column < 71.5f);
            if (band >= 2) {
                assert(column > 60 && row > 1 && row < 7);
                if (column > 71) sceptre_parts |= 1u;
            } else {
                if (column < 0) sceptre_parts |= 2u;
                if (column > 40 && column < 50 && row < 2) sceptre_parts |= 4u;
                if (column > 54 && column < 58 && row < 0) sceptre_parts |= 8u;
                if (column > 50 && column < 54 && row > 8) sceptre_parts |= 16u;
            }
        }
        assert(sceptre_bands == 15 && sceptre_parts == 31);
        for (int row = 0; row < 9; ++row) {
            const int *span = sceptre_spans[row];
            for (int x = 0; x < 73; ++x) {
                int band = -1;
                float top = item_surface(front, n, x-36, row-4, 4, &band);
                int solid = !!isfinite(top);
                assert(solid == ((x >= span[0] && x <= span[1]) ||
                                 (x >= span[2] && x <= span[3])));
                if (solid) {
                    assert(band >= 0 && band < 4);
                    ++sceptre_samples[band];
                }
                /* The gold clasp curls over the inset at (62,5) and (63,4). */
                if (row == 5 && x == 62) assert(band == 0 && top > 5.4f);
                if (row == 4 && x == 63) assert(band == 0 && top > 5.9f);
                if (row == 4 && (x == 61 || x == 62)) assert(band == 2);
                if (row == 4 && x >= 64 && x <= 68) assert(band == 3);
                if (distant) assert(band == sceptre_near[row][x]);
                else sceptre_near[row][x] = band;
            }
        }
        assert(sceptre_samples[0] == 124 && sceptre_samples[1] == 50);
        assert(sceptre_samples[2] == 25 && sceptre_samples[3] == 15);
    }
    assert(!csb_v22_sceptre_textures(palette, color, detail, 1));
    assert(csb_v22_sceptre_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int sceptre_indices[] = {11,11,8,8,14,14,4,4};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[sceptre_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[6*64+3] < detail[3]);
    /* G531. The red facet ends at column 46 in row 0 and 45 in row 1. */
    static const int spit_spans[4][2] = {{39,46}, {0,47}, {39,46}, {41,42}};
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) = distant ?
            csb_v22_distant_dragon_spit_build : csb_v22_dragon_spit_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2976 : 4884));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned spit_bands = 0, spit_parts = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            unsigned band = (unsigned)(4*v[3]);
            spit_bands |= 1u << band;
            float column = 24 + v[0]*82/0.9f;
            float row = 1.5f + v[2]*82/0.9f;
            assert(column > -0.5f && column < 47.5f);
            if (!band) {
                assert(row > 0 && row < 2 && column < 39);
                if (column < 0) spit_parts |= 1u;
            } else if (band == 1) {
                assert(column > 38 && column < 43);
                if (row > 3 && column > 41) spit_parts |= 2u;
                if (row < 0 && column > 41) spit_parts |= 4u;
            } else {
                assert(column > 40 && row < 2.5f);
                if (band == 2 && column > 45 && row < 0) spit_parts |= 8u;
                if (band == 3 && column > 47) spit_parts |= 16u;
            }
        }
        assert(spit_bands == 15 && spit_parts == 31);
        for (int row = 0; row < 4; ++row) {
            for (int x = 0; x < 49; ++x) {
                int band = -1;
                int solid = !!isfinite(item_surface(front, n, x-24, row-1.5f, 4, &band));
                assert(solid == (x >= spit_spans[row][0] && x <= spit_spans[row][1]));
                if (!solid) continue;
                if (x < 39) assert(band == 0);
                else if (row == 3 || x < (row == 1 ? 41 : 42)) assert(band == 1);
                else assert(band == (row == 2 || (row == 1 && x >= 46) ? 3 : 2));
            }
        }
        /* Follow both sides of the bevel between source sample centres. */
        for (int row = 0; row <= 1; ++row) {
            float shoulder = 21.56f + (1-row)*0.625f;
            int band = -1;
            assert(isfinite(item_surface(front, n, shoulder-0.05f, row-1.5f, 4, &band)));
            assert(band == 2);
            assert(isfinite(item_surface(front, n, shoulder+0.05f, row-1.5f, 4, &band)));
            assert(band == 3);
        }
    }
    assert(!csb_v22_dragon_spit_textures(palette, color, detail, 1));
    assert(csb_v22_dragon_spit_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int spit_indices[] = {12,12,12,12,8,8,5,5};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[spit_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[4*64+3] < detail[2*64+3] && detail[2*64+3] < detail[3]);
    /* G564 keeps the dark throat inside the bell. Only the trailing
       black runs beyond the horn are cast shadow. */
    static const int horn_spans[14][2] = {
        {8,20}, {4,25}, {2,27}, {1,26}, {0,18}, {0,15}, {0,13},
        {0,12}, {0,11}, {0,11}, {1,11}, {1,10}, {2,10}, {3,8}
    };
    int horn_near[14][32];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) = distant ?
            csb_v22_distant_horn_build : csb_v22_horn_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 4236 : 5820));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned horn_bands = 0, horn_parts = 0;
        int horn_samples[4] = {0};
        float throat = 0, lip = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            unsigned band = (unsigned)(4*v[3]);
            horn_bands |= 1u << band;
            float column = 15.5f + v[0]*82/0.9f;
            float row = 6.5f + v[2]*82/0.9f;
            assert(column > -0.5f && column < 27.5f);
            if (column > 27) {
                assert(row > 1 && row < 3 && band < 2);
                horn_parts |= 1u;
            }
            if (column < 1 && row > 7) horn_parts |= 2u;
            if (column > 10 && row < 0) horn_parts |= 4u;
            if (column > 5 && column < 7 && row > 7.5f && row < 9.5f)
                throat = fmaxf(throat, v[1]);
            if (row > 12 && band == 1) lip = fmaxf(lip, v[1]);
        }
        assert(horn_bands == 15 && horn_parts == 7);
        assert(throat > 0.03f && lip > throat + 0.025f);
        for (int row = 0; row < 14; ++row) {
            for (int x = 0; x < 32; ++x) {
                int band = -1;
                int solid = !!isfinite(item_surface(front, n, x-15.5f, row-6.5f, 4, &band));
                assert(solid == (x >= horn_spans[row][0] && x <= horn_spans[row][1]));
                if (solid) {
                    assert(band >= 0 && band < 4);
                    ++horn_samples[band];
                }
                if (row == 8 && x == 6) assert(band == 3);
                if (row == 8 && (x == 5 || x == 8)) assert(band == 2);
                if (row == 2 && x >= 19 && x <= 27) assert(band == (x & 1));
                if (distant) assert(band == horn_near[row][x]);
                else horn_near[row][x] = band;
            }
        }
        assert(horn_samples[0] == 59 && horn_samples[1] == 84);
        assert(horn_samples[2] == 25 && horn_samples[3] == 41);
    }
    assert(!csb_v22_horn_textures(palette, color, detail, 1));
    assert(csb_v22_horn_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int horn_indices[] = {3,3,5,5,3,3,0,0};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[horn_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[2*64+3] < detail[3] && detail[3] < detail[6*64+3]);
    assert(!csb_v22_wand_build(front, 1, &n));
    assert(csb_v22_wand_build(front, capacity, &n) && n == 5748);
    assert(!csb_v22_wand_build(front, (size_t)n*8u-1, &n));
    unsigned wand_parts = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front+i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        float column = 10.5f + v[0]*82/0.9f;
        float radius = fabsf(v[2])*82/0.9f;
        assert(column > -0.5f && column < 21.5f && radius < 0.8f);
        unsigned band = (unsigned)(4*v[3]);
        if (column < 0 && band == 0) wand_parts |= 1u;
        if (column > 21 && band == 0) wand_parts |= 2u;
        if (column > 7 && column < 10 && band == 1) wand_parts |= 4u;
        if (band == 2 && radius > 0.65f) {
            if (column > 5 && column < 7) wand_parts |= 8u;
            if (column > 10 && column < 14) wand_parts |= 16u;
        }
    }
    assert(wand_parts == 31);
    assert(!csb_v22_wand_textures(palette, color, detail, 1));
    assert(csb_v22_wand_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int wand_indices[] = {0,0,3,3,5,5,3,3};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[wand_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[3] < detail[4*64+3] && detail[4*64+3] < detail[2*64+3]);
    assert(!csb_v22_ring_build(front, 1, &n));
    assert(csb_v22_ring_build(front, capacity, &n) && n == 5160);
    assert(!csb_v22_ring_build(front, (size_t)n*8u-1, &n));
    unsigned ring_parts = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front+i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        float column = 2.5f + v[0]*82/0.9f;
        float row = 1 + v[2]*82/0.9f;
        assert(column > -0.7f && column < 5.5f && row > -0.5f && row < 2.5f);
        unsigned band = (unsigned)(4*v[3]);
        if (band == 0) {
            assert(hypotf(column-3.23f, (row-1)/0.63f) > 1.29f);
            if (column > 5) ring_parts |= 1u;
        } else if (band == 1) {
            assert(column < 2.5f);
            ring_parts |= 2u;
        } else {
            assert(band == 2 && column < 1.2f && row < 1.3f);
            if (v[1] > 0.019f) ring_parts |= 4u;
        }
    }
    assert(ring_parts == 7);
    assert(!csb_v22_ring_textures(palette, color, detail, 1));
    assert(csb_v22_ring_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int ring_indices[] = {11,11,11,11,0,0,0,0};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[ring_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[4*64+3] < detail[3] && detail[3] < detail[2*64+3]);
    assert(!csb_v22_complete_staff_build(front, 1, &n));
    assert(csb_v22_complete_staff_build(front, capacity, &n) && n == 4608);
    assert(!csb_v22_complete_staff_build(front, (size_t)n*8u-1, &n));
    unsigned complete_bands = 0, complete_parts = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front+i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(v[1] > 0 && v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        float column = 36 + v[0]*82/0.9f;
        float row = 6 + v[2]*82/0.9f;
        unsigned band = (unsigned)(8*v[3]);
        if (!band && v[4] > 0.5f) band = 8;
        complete_bands |= 1u << band;
        if (column < 0) complete_parts |= 1u;
        if (band == 8) assert(column > 37 && column < 44);
        if (band == 4 && row < 1 && column > 54 && column < 56) complete_parts |= 2u;
        if (band == 4 && row < 4 && column > 58 && column < 61) complete_parts |= 4u;
        if (band == 6 || band == 7) {
            assert(column > 65 && row > 4 && row < 12);
            if (column > 72) complete_parts |= 8u;
        }
    }
    assert(complete_parts == 15 && complete_bands == 0x1ff);
    assert(!csb_v22_complete_staff_textures(palette, color, detail, 1));
    assert(csb_v22_complete_staff_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int complete_indices[] = {7,6,12,0,8,11,4,15,14};
    for (int i = 0; i < 9; ++i) for (int c = 0; c < 3; ++c) {
        int offset = i == 8 ? 32*128*4 : i*64;
        assert(color[offset+c] == (uint8_t)(palette[complete_indices[i]][c]*255.0f/63.0f+0.5f));
    }
    assert(detail[7*64+3] < detail[3]);
    assert(!csb_v22_magnifier_build(front, 1, &n));
    assert(csb_v22_magnifier_build(front, capacity, &n) && n == 5808);
    assert(!csb_v22_magnifier_build(front, (size_t)n*8u-1, &n));
    unsigned magnifier_bands = 0, magnifier_parts = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front+i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        float column = 8 + v[0]*82/0.9f;
        float row = 4 + v[2]*82/0.9f;
        unsigned band = (unsigned)(8*v[3]);
        magnifier_bands |= 1u << band;
        if (band >= 4) {
            assert(column > 7 && column < 15 && row < 4.5f);
            if (v[1] > 0.028f) magnifier_parts |= 1u;
        } else {
            if (column < 0 && row > 7) magnifier_parts |= 2u;
            if (column > 15.8f) magnifier_parts |= 4u;
            if (row < 0 && column > 10) magnifier_parts |= 8u;
        }
    }
    assert(magnifier_bands == 0x3f && magnifier_parts == 15);
    assert(!csb_v22_magnifier_textures(palette, color, detail, 1));
    assert(csb_v22_magnifier_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int magnifier_indices[] = {2,13,15,1,14,4,14,14};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[magnifier_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[4*64+3] < detail[3]);
    const int picks_indices[] = {5,3,5,3,15,15,15,15};
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_lock_picks_build : csb_v22_lock_picks_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2208 : 3720));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned picks_bands = 0, picks_parts = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            float column = 7 + v[0]*82/0.9f;
            float row = 3.5f + v[2]*82/0.9f;
            unsigned band = (unsigned)(8*v[3]);
            picks_bands |= 1u << band;
            if (band == 4) {
                assert(column > 7 && column < 9 && row > 2 && row < 4);
                if (v[1] > 0.044f) picks_parts |= 1u;
            } else {
                if (column < 0 && row < 3) picks_parts |= 2u;
                if (column > 13 && row > 3) picks_parts |= 4u;
                if (row > 7 && column > 9) picks_parts |= 8u;
            }
        }
        assert(picks_bands == 0x1f && picks_parts == 15);
        /* F31E/J G576 (130eb0e3). Treat its ten black cast-shadow
         * samples as transparent index 10 before hashing the projection. */
        uint32_t picks_hash = UINT32_C(2166136261);
        for (int row = 0; row < 8; ++row) {
            for (int x = 0; x < 15; ++x) {
                int band = -1;
                item_surface(front, n, x-7, row-3.5f, 8, &band);
                assert(band >= -1 && band <= 4);
                assert((band == 4) == (x == 8 && row == 3));
                int index = band < 0 ? 10 : picks_indices[band];
                picks_hash = (picks_hash ^ (uint32_t)index) * UINT32_C(16777619);
            }
        }
        assert(picks_hash == UINT32_C(0x64604827));
    }
    assert(!csb_v22_lock_picks_textures(palette, color, detail, 1));
    assert(csb_v22_lock_picks_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[picks_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[4*64+3] < detail[3]);
    const int choker_indices[] = {0,0,14,4,15,15,15,15};
    float choker_floor[2] = {INFINITY, INFINITY};
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_choker_build : csb_v22_choker_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2928 : 4200));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned choker_bands = 0, choker_parts = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            float column = 7 + v[0]*82/0.9f;
            float row = 4 + v[2]*82/0.9f;
            unsigned band = (unsigned)(8*v[3]);
            choker_bands |= 1u << band;
            choker_floor[distant] = fminf(choker_floor[distant], v[1]);
            if (band == 4) {
                assert(row > 5 && row < 9);
                if (fabsf(column-3) < 0.6f) choker_parts |= 1u;
                if (fabsf(column-7) < 0.6f) choker_parts |= 2u;
            } else if (band >= 2) {
                assert(column > 3 && column < 7 && row > 5 && row < 9);
                if (v[1] > 0.039f) choker_parts |= 4u;
            } else if (column > 9 && column < 11) {
                assert(row < 3 || row > 4);
                choker_parts |= 8u;
            }
        }
        assert(choker_bands == 0x1f && choker_parts == 15);
        /* F31E/J G574. Index zero is the black band. Only index 10
         * is transparent, including the opening between the two runs. */
        uint32_t choker_hash = UINT32_C(2166136261);
        for (int row = 0; row < 9; ++row) {
            for (int x = 0; x < 15; ++x) {
                int band = -1;
                item_surface(front, n, x-7, row-4, 8, &band);
                assert(band >= -1 && band <= 4);
                assert((band == 3) == (x == 4 && row == 6));
                assert((band == 4) == ((x == 3 || x == 7) && row >= 6));
                int index = band < 0 ? 10 : choker_indices[band];
                choker_hash = (choker_hash ^ (uint32_t)index) * UINT32_C(16777619);
            }
        }
        assert(choker_hash == UINT32_C(0x5c99f9dd));
    }
    assert(fabsf(choker_floor[1] - choker_floor[0]) < 0.000001f);
    assert(!csb_v22_choker_textures(palette, color, detail, 1));
    assert(csb_v22_choker_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[choker_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[3*64+3] < detail[4*64+3] && detail[4*64+3] < detail[3]);
    assert(!csb_v22_rabbit_foot_build(front, 1, &n));
    assert(csb_v22_rabbit_foot_build(front, capacity, &n) && n == 5328);
    assert(!csb_v22_rabbit_foot_build(front, (size_t)n*8u-1, &n));
    unsigned foot_bands = 0, foot_parts = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front+i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        float column = 7.5f + v[0]*82/0.9f;
        float row = 3 + v[2]*82/0.9f;
        unsigned band = (unsigned)(8*v[3]);
        foot_bands |= 1u << band;
        if (band == 5) {
            assert(column > 9 && row < 2);
            if (column > 11) foot_parts |= 1u;
        } else if (band == 4) {
            assert(column > 6 && row < 4);
            if (row > 3) foot_parts |= 2u;
        } else {
            if (row > 6 && column < 4) foot_parts |= 4u;
            if (row < 2 && column > 5) foot_parts |= 8u;
        }
    }
    assert(foot_bands == 0x37 && foot_parts == 15);
    assert(!csb_v22_rabbit_foot_textures(palette, color, detail, 1));
    assert(csb_v22_rabbit_foot_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int foot_indices[] = {15,13,0,0,11,11,11,11};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[foot_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[5*64+3] < detail[4*64+3] && detail[4*64+3] < detail[3]);
    /* G571 sample spans, including the small gap by the raised end. */
    static const int rope_spans[15][6] = {
        {14,26,-1,-1,-1,-1},{10,28,-1,-1,-1,-1},{7,29,-1,-1,-1,-1},
        {5,30,-1,-1,-1,-1},{4,17,21,21,24,30},{2,15,21,30,-1,-1},
        {1,14,18,31,-1,-1},{0,11,16,31,-1,-1},{0,8,14,31,-1,-1},
        {0,28,30,31,-1,-1},{0,27,29,30,-1,-1},{1,25,28,30,-1,-1},
        {2,23,27,29,-1,-1},{4,18,25,28,-1,-1},{6,14,25,27,-1,-1}
    };
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_rope_build : csb_v22_rope_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3972 : 5964));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned rope_bands = 0, rope_parts = 0, rope_sides = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            float column = 15.5f + v[0]*82/0.9f;
            float row = 7 + v[2]*82/0.9f;
            unsigned band = (unsigned)(8*v[3]);
            rope_bands |= 1u << band;
            float side = (128*v[3]-16*band-1.5f)*(distant ? 8 : 12)/12;
            assert(side >= 0 && side <= (distant ? 8 : 12) && side == floorf(side));
            rope_sides |= 1u << (unsigned)side;
            if (column > 24 && row > 13 && v[1] < 0.04f) rope_parts |= 1u;
            if (column > 28 && row > 6 && v[1] > 0.09f) rope_parts |= 2u;
            if (row < 0) rope_parts |= 4u;
            if (column < 0) rope_parts |= 8u;
        }
        assert(rope_bands == 7 && rope_parts == 15);
        assert(rope_sides == (distant ? 0x1ffu : 0x1fffu));
        for (int row = 0; row < 15; ++row) {
            const int *span = rope_spans[row];
            for (int x = 0; x < 32; ++x) {
                int solid = !!isfinite(item_surface(front, n, x-15.5f, row-7, 8, NULL));
                assert(solid == ((x >= span[0] && x <= span[1]) ||
                                 (x >= span[2] && x <= span[3]) ||
                                 (x >= span[4] && x <= span[5])));
            }
        }
    }
    assert(!csb_v22_rope_textures(palette, color, detail, 1));
    assert(csb_v22_rope_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int rope_indices[] = {5,3,12,12,5,3,5,3};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[rope_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[4] == detail[20] && detail[4] > 128 && detail[12] < 128);
    assert(detail[3] < detail[2*64+3]);
    /* F31E/J G563 (331a87c7) has a two-pixel gap below the joint.
     * The pale face and diagonal glint come from icon 134 on G046. */
    static const int dawn_spans[13][4] = {
        {3,11,-1,-1},{1,14,-1,-1},{0,15,-1,-1},{0,16,-1,-1},
        {0,16,-1,-1},{1,18,-1,-1},{2,21,-1,-1},{5,12,15,23},
        {17,25,-1,-1},{19,26,-1,-1},{21,28,-1,-1},{24,29,-1,-1},
        {27,28,-1,-1}
    };
    int dawn_near[13][30];
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_dawn_mirror_build : csb_v22_dawn_mirror_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3300 : 5880));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned dawn_bands = 0, dawn_parts = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            float column = 14.5f + v[0]*82/0.9f;
            float row = 6 + v[2]*82/0.9f;
            unsigned band = (unsigned)(8*v[3]);
            dawn_bands |= 1u << band;
            if (band >= 4) {
                assert(column > 0 && column < 15 && row < 7 && v[1] > 0.02f);
                if (band == 5 && row < 2) dawn_parts |= 1u;
            }
            if (band == 0 && column < 0) dawn_parts |= 2u;
            if (band == 1 && column > 22 && row > 8) dawn_parts |= 4u;
            if (band == 3 && column > 29 && row > 11) dawn_parts |= 8u;
        }
        assert(dawn_bands == 0x3f && dawn_parts == 15);
        for (int row = 0; row < 13; ++row) {
            const int *span = dawn_spans[row];
            for (int x = 0; x < 30; ++x) {
                int band = -1;
                item_surface(front, n, x-14.5f, row-6, 8, &band);
                assert((band >= 0) == ((x >= span[0] && x <= span[1]) ||
                                       (x >= span[2] && x <= span[3])));
                if (distant) assert(band == dawn_near[row][x]);
                else dawn_near[row][x] = band;
                if ((row == 1 && x == 11) || (row == 6 && x == 7)) assert(band == 5);
            }
        }
    }
    assert(!csb_v22_dawn_mirror_textures(palette, color, detail, 1));
    assert(csb_v22_dawn_mirror_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int dawn_indices[] = {14,4,14,0,15,13,15,13};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[dawn_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[4*64+3] < detail[3] && detail[3] < detail[64+3]);
    const int moon_indices[] = {15,13,15,2,6,7,6,7};
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_moonstone_build : csb_v22_moonstone_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 2976 : 4428));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned moon_bands = 0, moon_parts = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            float column = 7.5f + v[0]*82/0.9f;
            float row = 3.5f + v[2]*82/0.9f;
            unsigned band = (unsigned)(8*v[3]);
            moon_bands |= 1u << band;
            if (band < 2) {
                if (column < 0 && row < 3) moon_parts |= 1u;
                if (column > 15 && row < 3) moon_parts |= 2u;
            } else if (band < 4) {
                if (column < 3 && row > 7) moon_parts |= 4u;
            } else {
                assert(column > 2 && column < 7 && row > 4 && row < 7);
                if (band == 5 && column < 4 && row < 5) moon_parts |= 8u;
            }
        }
        assert(moon_bands == 0x3f && moon_parts == 15);
        /* F31E/J G557. Include the open spaces on both sides of
         * the chain and the pale upper-left reflection on the stone. */
        uint32_t moon_hash = UINT32_C(2166136261);
        for (int row = 0; row < 8; ++row) {
            for (int x = 0; x < 16; ++x) {
                int band = -1;
                item_surface(front, n, x-7.5f, row-3.5f, 8, &band);
                assert(band >= -1 && band <= 5);
                assert((band >= 4) == (x >= 3 && x <= 6 && (row == 5 || row == 6)));
                int index = band < 0 ? 10 : moon_indices[band];
                moon_hash = (moon_hash ^ (uint32_t)index) * UINT32_C(16777619);
            }
        }
        assert(moon_hash == UINT32_C(0x3013463a));
    }
    assert(!csb_v22_moonstone_textures(palette, color, detail, 1));
    assert(csb_v22_moonstone_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[moon_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[5*64+3] < detail[4*64+3] && detail[4*64+3] < detail[2*64+3]);
    const int pendant_indices[] = {0,0,0,2,8,1,8,1};
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_pendant_build : csb_v22_pendant_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3816 : 5916));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned pendant_bands = 0, pendant_parts = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            float column = 7.5f + v[0]*82/0.9f;
            float row = 3 + v[2]*82/0.9f;
            unsigned band = (unsigned)(8*v[3]);
            pendant_bands |= 1u << band;
            if (band < 2) {
                if (column < 0 && row < 4) pendant_parts |= 1u;
                if (column > 15 && row > 4) pendant_parts |= 2u;
                if (row > 2 && row < 4 && v[1] > 0.017f) {
                    if (column > 5 && column < 6) pendant_parts |= 4u;
                    if (column > 9 && column < 10) pendant_parts |= 8u;
                }
            } else if (band >= 4) {
                assert(column > 10 && column < 14 && row < 1);
                if (band == 4 && v[1] > 0.022f) pendant_parts |= 16u;
            }
        }
        assert(pendant_bands == 0x3f && pendant_parts == 31);
        /* Both crossings rise above the lower cord. G558 has a black
         * mount and three red samples across the top of the stone. */
        assert(item_surface(front, n, -2.14f, 0.28f, 8, NULL) > 1.65f);
        assert(item_surface(front, n, 2.5f, 0, 8, NULL) > 1.65f);
        uint32_t pendant_hash = UINT32_C(2166136261);
        for (int row = 0; row < 7; ++row) {
            for (int x = 0; x < 16; ++x) {
                int band = -1;
                item_surface(front, n, x-7.5f, row-3, 8, &band);
                assert(band >= -1 && band <= 5);
                assert((band == 4) == (row == 0 && x >= 11 && x <= 13));
                int index = band < 0 ? 10 : pendant_indices[band];
                pendant_hash = (pendant_hash ^ (uint32_t)index) * UINT32_C(16777619);
            }
        }
        assert(pendant_hash == UINT32_C(0x5270e39d));
    }
    assert(!csb_v22_pendant_textures(palette, color, detail, 1));
    assert(csb_v22_pendant_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[pendant_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[4*64+3] < detail[2*64+3] && detail[2*64+3] < detail[3]);
    for (int blue = 0; blue <= 1; ++blue) {
        int (*build)(float *, size_t, int *) =
            blue ? csb_v22_blue_box_build : csb_v22_green_box_build;
        int (*textures)(const uint8_t [16][3], uint8_t *, uint8_t *, size_t) =
            blue ? csb_v22_blue_box_textures : csb_v22_green_box_textures;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (blue ? 3672 : 4200));
        assert(!build(front, (size_t)n*8u-1, &n));
        memcpy(mirror, front, (size_t)n*8u*sizeof(float));
        csb_v22_magical_box_mirror(mirror, n, 0.25f);
        unsigned bands = 0, parts = 0;
        for (int i = 0; i < n; ++i) {
            int j = i % 3 == 0 ? i : i % 3 == 1 ? i+1 : i-1;
            const float *v = front+i*8, *w = mirror+j*8;
            for (int c = 0; c < 8; ++c) {
                float expected = c == 0 ? 0.5f-v[c] : c == 5 ? -v[c] : v[c];
                assert(isfinite(v[c]) && fabsf(w[c]-expected) < 0.000001f);
            }
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            unsigned band = (unsigned)(8*v[3]);
            bands |= 1u << band;
            if (band == 3 && v[1] > 0.125f) parts |= 1u;
            if (band == 2 && v[1] > 0.08f) parts |= 2u;
            if (band >= 4 && v[2] > 0.06f) parts |= 4u;
        }
        assert(bands == (blue ? 0x4f : 0x3f) && parts == 7);
        assert(!textures(palette, color, detail, 1));
        assert(textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
        const int indices[][8] = {{7,6,12,8,11,15,15,15},{4,14,12,0,15,15,15,15}};
        for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
            assert(color[i*64+c] == (uint8_t)(palette[indices[blue][i]][c]*255.0f/63.0f+0.5f));
        assert(detail[(blue ? 6 : 4)*64+3] < detail[3] && detail[3] < detail[2*64+3]);
    }
    /* F31E/J G539 (36e2ff48). Retain the gaps between the ridges
     * and the scattered ash along the back and left edges. */
    static const int ash_spans[14][4] = {
        {15,20,33,39},{11,27,29,41},{6,38,-1,-1},{3,39,-1,-1},
        {0,41,-1,-1},{1,40,-1,-1},{2,44,-1,-1},{1,46,-1,-1},
        {0,47,-1,-1},{0,46,-1,-1},{2,44,-1,-1},{3,41,-1,-1},
        {7,18,24,39},{9,17,29,33}
    };
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_ashes_build : csb_v22_ashes_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 3156 : 4368));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned ash_bands = 0, ash_parts = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 0.5f && v[4] > 0 && v[4] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            float column = 23.5f + v[0]*82/0.9f;
            float row = 6.5f + v[2]*82/0.9f;
            unsigned band = (unsigned)(8*v[3]);
            ash_bands |= 1u << band;
            assert(fabsf(v[3] - (0.125f*band + 0.0625f + v[0]*0.2f)) < 0.000001f);
            assert(fabsf(v[4] - (0.5f + v[2]*5.5f)) < 0.000001f);
            if (column < 0 && row < 5) ash_parts |= 1u;
            if (column > 47 && row > 7) ash_parts |= 2u;
            if (column > 15 && column < 19 && v[1] > 0.062f) ash_parts |= 4u;
            if (column > 28 && column < 31 && v[1] > 0.052f) ash_parts |= 8u;
            if (column > 39 && row < 1) ash_parts |= 16u;
        }
        assert(ash_bands == 15 && ash_parts == 31);
        for (int row = 0; row < 14; ++row) {
            const int *span = ash_spans[row];
            for (int x = 0; x < 48; ++x) {
                int solid = !!isfinite(item_surface(front, n, x-23.5f, row-6.5f, 8, NULL));
                assert(solid == ((x >= span[0] && x <= span[1]) ||
                                 (x >= span[2] && x <= span[3])));
            }
        }
    }
    assert(!csb_v22_ashes_textures(palette, color, detail, 1));
    assert(csb_v22_ashes_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int ash_indices[] = {13,2,1,12};
    for (int i = 0; i < 4; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[ash_indices[i]][c]*255.0f/63.0f+0.5f));
    unsigned slopes = 0;
    for (int i = 0; i < CSB_V22_CHEST_TEXTURE_BYTES; i += 4) {
        assert(detail[i+2] >= 247 && detail[i+3] >= 220);
        slopes |= 1u << ((detail[i] > 128) + 2*(detail[i+1] > 128));
    }
    assert(slopes == 15);
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) =
            distant ? csb_v22_distant_bones_build : csb_v22_bones_build;
        assert(!build(front, 1, &n));
        assert(build(front, capacity, &n) && n == (distant ? 4164 : 6060));
        assert(!build(front, (size_t)n*8u-1, &n));
        unsigned bone_bands = 0, bone_parts = 0;
        for (int i = 0; i < n; ++i) {
            const float *v = front+i*8;
            for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
            assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
            assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
            float column = 39.5f + v[0]*82/0.9f;
            float row = 9.5f + v[2]*82/0.9f;
            unsigned band = (unsigned)(8*v[3]);
            bone_bands |= 1u << band;
            if (column < 2 && row > 16) bone_parts |= 1u;
            if (column > 70 && row > 17) bone_parts |= 2u;
            if (column > 30 && column < 42 && v[1] > 0.066f) bone_parts |= 4u;
            if (column > 70 && v[1] > 0.11f) bone_parts |= 8u;
            if (band == 4) {
                assert(column > 59 && column < 71);
                if (row < 6) bone_parts |= 16u;
                if (row > 11) bone_parts |= 32u;
            }
        }
        assert(bone_bands == 0x1f && bone_parts == 63);
        check_bone_landmarks(front, n);
    }
    assert(!csb_v22_bones_textures(palette, color, detail, 1));
    assert(csb_v22_bones_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int bone_indices[] = {15,13,2,1,0};
    for (int i = 0; i < 5; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[bone_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[3] < detail[2*64+3] && detail[2*64+3] < detail[4*64+3]);
    assert(!csb_v22_mace_build(front, 1, &n));
    assert(csb_v22_mace_build(front, capacity, &n) && n == 5904);
    assert(!csb_v22_mace_build(front, (size_t)n*8u-1, &n));
    unsigned mace_bands = 0;
    float mace_left = 0, mace_right = 0, top_corner = 0, bottom_corner = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front+i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(v[1] > 0 && v[3] > 0 && v[3] < 1);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        unsigned band = (unsigned)(8*v[3]);
        mace_bands |= 1u << band;
        if (band >= 2) assert(v[0] > 0.15f);
        if (v[0] < -0.3f) assert(v[2] > 0.01f);
        if (v[2] < -0.072f) top_corner = v[0];
        if (v[2] > 0.072f) bottom_corner = v[0];
        mace_left = fminf(mace_left, v[0]);
        mace_right = fmaxf(mace_right, v[0]);
    }
    assert(mace_bands == 0x3f && top_corner > 0.22f && bottom_corner > top_corner+0.04f);
    assert(fabsf(mace_left + 0.9f*31.5f/82) < 0.00001f);
    assert(fabsf(mace_right - 0.9f*30.78f/82) < 0.00001f);
    /* G520 broken wood highlights, silver bevels, recessed iron and spine. */
    const int mace_samples[][3] = {
        {2,10,0}, {10,9,1}, {11,9,0}, {18,8,1}, {28,7,0}, {35,7,0},
        {36,7,1}, {42,6,0}, {50,4,2}, {50,5,3}, {51,5,3}, {52,4,3},
        {53,4,3}, {54,4,2}, {60,6,4}, {62,7,5}
    };
    for (size_t i = 0; i < sizeof(mace_samples)/sizeof(mace_samples[0]); ++i) {
        int band = -1;
        assert(isfinite(item_surface(front, n, mace_samples[i][0]-31.5f,
                                     mace_samples[i][1]-6.5f, 8, &band)));
        assert(band == mace_samples[i][2]);
    }
    assert(!csb_v22_mace_textures(palette, color, detail, 1));
    assert(csb_v22_mace_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int mace_indices[] = {5,3,0,15,1,12};
    for (int i = 0; i < 6; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[mace_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[3*64+3] < detail[3]);
    assert(!csb_v22_morningstar_build(front, 1, &n));
    assert(csb_v22_morningstar_build(front, capacity, &n) && n == 2820);
    float morning_left = 0, morning_right = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front+i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        morning_left = fminf(morning_left, v[0]);
        morning_right = fmaxf(morning_right, v[0]);
        assert(v[1] >= 0);
    }
    assert(morning_left < -0.41f && morning_left > -0.43f);
    assert(morning_right > 0.39f && morning_right < 0.41f);
    assert(!csb_v22_morningstar_textures(palette, color, detail, 1));
    assert(csb_v22_morningstar_textures(palette, color, detail,
                                        CSB_V22_CHEST_TEXTURE_BYTES));
    assert(detail[32*4+3] >= 91 && detail[32*4+3] <= 119);
    assert(!csb_v22_sword_textures(palette, color, detail, 1));
    assert(csb_v22_sword_textures(palette, color, detail,
                                   CSB_V22_CHEST_TEXTURE_BYTES));
    const int sword_indices[] = {15,13,11,12,11,15,5,3};
    for (int i = 0; i < 8; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*64+c] == (uint8_t)(palette[sword_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(detail[3] < detail[6*64+3]);
    assert(csb_v22_dagger_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    const int dagger_indices[] = {15,13,11,5};
    for (int i = 0; i < 4; ++i) for (int c = 0; c < 3; ++c)
        assert(color[i*128+c] == (uint8_t)(palette[dagger_indices[i]][c]*255.0f/63.0f+0.5f));
    assert(!csb_v22_key_build(front, 1, &n));
    assert(csb_v22_key_build(front, capacity, &n) && n == 1260);
    float key_left = 0, key_right = 0, key_height = 0;
    unsigned shaft_contacts = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        key_left = fminf(key_left, v[0]); key_right = fmaxf(key_right, v[0]);
        key_height = fmaxf(key_height, v[1]);
        /* The shared DM1 tilt rests the shaft tip on both sides. */
        if (fabsf(v[0]-0.9f*6.7f/82.0f) < 0.00001f &&
            fabsf(v[1]-0.9f*0.2f/82.0f) < 0.00001f)
            shaft_contacts |= v[2] < 0 ? 1u : v[2] > 0 ? 2u : 0u;
    }
    assert(shaft_contacts == 3u);
    assert(fabsf(key_left + 0.9f*7.9f/82.0f) < 0.00001f);
    assert(fabsf(key_right - 0.9f*6.7f/82.0f) < 0.00001f);
    assert(fabsf(key_height - 0.9f/82.0f) < 0.00001f);
    assert(!csb_v22_key_fit_f31(front, n-1, 0));
    assert(!csb_v22_key_fit_f31(front, n, 2));
    for (int gold = 0; gold <= 1; ++gold) {
        memcpy(mirror, front, (size_t)n*8u*sizeof(float));
        assert(csb_v22_key_fit_f31(mirror, n, gold));
        float near_z = 0, far_z = 0;
        for (int i = 0; i < n; i += 3) {
            const float *p = mirror + i*8, *q = p+8, *r = q+8;
            float ax = q[0]-p[0], ay = q[1]-p[1], az = q[2]-p[2];
            float bx = r[0]-p[0], by = r[1]-p[1], bz = r[2]-p[2];
            for (int j = 0; j < 3; ++j) {
                const float *v = p+j*8;
                assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
                assert((ay*bz-az*by)*v[5]+(az*bx-ax*bz)*v[6]+(ax*by-ay*bx)*v[7] > 0);
                near_z = fminf(near_z, v[2]);
                far_z = fmaxf(far_z, v[2]);
            }
        }
        float depth = (far_z-near_z)*82/0.9f;
        assert(fabsf(depth-(gold ? 5 : 4)) < 0.3f);
        assert(csb_v22_key_textures(gold, palette, color, detail,
                                    CSB_V22_CHEST_TEXTURE_BYTES));
    }
    assert(!csb_v22_key_textures(2, palette, color, detail,
                                 CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_waterskin_build(front, 1, &n));
    assert(csb_v22_waterskin_build(front, capacity, &n) && n == 3576);
    float skin_left = 0, skin_right = 0, skin_top = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        skin_left = fminf(skin_left, v[0]); skin_right = fmaxf(skin_right, v[0]);
        skin_top = fmaxf(skin_top, v[1]);
    }
    assert(fabsf(skin_left + 0.9f*19.45f/82.0f) < 0.0001f);
    assert(fabsf(skin_right - 0.9f*19.45f/82.0f) < 0.0001f);
    assert(fabsf(skin_top - 0.9f*8.0f/82.0f) < 0.0001f);
    assert(csb_v22_waterskin_textures(palette, color, detail,
                                      CSB_V22_CHEST_TEXTURE_BYTES));
    /* The F31 derivative must fit the normal packet, including the
     * independent looped strap, stitches and closed angled cap. */
    for (int distant = 0; distant <= 1; ++distant) {
        int (*build)(float *, size_t, int *) = distant ?
            csb_v22_distant_waterskin_build : csb_v22_f31_waterskin_build;
        assert(build(front, CSB_V22_ACTOR_PACKET_MAX_VERTICES*8u, &n));
        assert(n == (distant ? 2904 : 6144));
        assert(!build(front, (size_t)n*8u-1, &m));
        check_waterskin(front, n, distant);
        /* The same 320-triangle strap terminates both packets. */
        const float *strap = front + (n-960)*8;
        if (!distant) memcpy(mirror, strap, 960*8*sizeof(float));
        else assert(!memcmp(mirror, strap, 960*8*sizeof(float)));
    }
    assert(!csb_v22_amulet_build(front, 1, &n));
    assert(csb_v22_amulet_build(front, capacity, &n) && n == 5520);
    assert(!csb_v22_amulet_build(front, (size_t)n*8u-1, &n));
    int gold_vertices = 0, gem_vertices = 0, bezel_vertices = 0;
    int left_loop = 0, right_loop = 0, inner_bend = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        float column = 15.5f+v[0]*82/0.9f, row = 4+v[2]*82/0.9f;
        if (v[3] == 0.375f) {
            ++gold_vertices;
            bezel_vertices += v[4] == 0.24f;
            left_loop |= column < 0.5f && row > 3 && row < 5;
            right_loop |= column > 30 && row > 3 && row < 5;
            inner_bend |= column > 16 && column < 18 && row > 2 && row < 3;
        } else {
            assert(v[3] == 0.875f);
            assert(column > 16 && column < 24 && row > 4 && row < 9);
            ++gem_vertices;
        }
        assert(v[1] >= 0);
    }
    assert(gold_vertices == 4608 && bezel_vertices == 384 && gem_vertices == 912);
    assert(left_loop && right_loop && inner_bend);
    assert(csb_v22_amulet_textures(palette, color, detail,
                                    CSB_V22_CHEST_TEXTURE_BYTES));
    for (int c = 0; c < 3; ++c) {
        assert(color[48*4+c] == (palette[11][c]*255+31)/63);
        assert(color[112*4+c] == (palette[8][c]*255+31)/63);
    }
    assert(!csb_v22_wooden_shield_build(front, 1, &n));
    assert(csb_v22_wooden_shield_build(front, capacity, &n) && n == 3132);
    float shield_x = 0, shield_z = 0;
    unsigned shield_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        shield_bands |= 1u << (unsigned)(v[3]*4);
        shield_x = fmaxf(shield_x, fabsf(v[0]));
        shield_z = fmaxf(shield_z, fabsf(v[2]));
    }
    assert(shield_bands == 7u);
    assert(shield_x > 0.35f && shield_z > 0.28f);
    assert(!csb_v22_round_shield_build(front, 5856u*8u-1u, &n));
    assert(csb_v22_round_shield_build(front, CSB_V22_ACTOR_PACKET_MAX_VERTICES*8u, &n));
    assert(n == 5856);
    float radius = 0, wood_radius = 0;
    unsigned grips = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[1] >= 0 && v[3] > 0 && v[3] < 0.75f && v[4] > 0 && v[4] < 1);
        float r = hypotf(v[0], v[2])*82.0f/0.9f;
        radius = fmaxf(radius,r);
        if (v[3] < 0.25f) wood_radius = fmaxf(wood_radius,r);
        if (v[1] > 0.05f) {
            assert(v[3] > 0.5f);
            grips |= v[0] < 0 ? 1u : 2u;
        }
    }
    assert(grips == 3u && fabsf(radius-28.5f) < 0.001f);
    assert(fabsf(radius-wood_radius-6.0f) < 0.001f);
    assert(!csb_v22_wooden_shield_textures(palette, color, detail, 1));
    assert(csb_v22_wooden_shield_textures(palette, color, detail,
                                         CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_iron_helmet_build(front, 1, &n));
    assert(csb_v22_iron_helmet_build(front, capacity, &n) && n == 2844);
    unsigned helmet_bands = 0;
    float helmet_height = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        helmet_bands |= 1u << (unsigned)(v[3]*4);
        helmet_height = fmaxf(helmet_height, v[1]);
    }
    assert(helmet_bands == 7u && helmet_height > 0.21f && helmet_height < 0.25f);
    assert(!csb_v22_iron_helmet_textures(palette, color, detail, 1));
    assert(csb_v22_iron_helmet_textures(palette, color, detail,
                                        CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_boots_build(front, 1, &n));
    assert(csb_v22_boots_build(front, capacity, &n) && n == 2592);
    unsigned boots_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[1] >= 0);
        boots_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(boots_bands == 7u);
    palette[12][0] = palette[12][1] = palette[12][2] = 18;
    palette[5][0] = 36; palette[5][1] = 18;
    palette[10][0] = 54; palette[10][1] = 36; palette[10][2] = 27;
    assert(!csb_v22_boots_textures(palette, -1, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(csb_v22_boots_textures(palette, 0, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    memcpy(mirror, color, CSB_V22_CHEST_TEXTURE_BYTES);
    assert(csb_v22_boots_textures(palette, 1, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(memcmp(mirror, color, CSB_V22_CHEST_TEXTURE_BYTES) != 0);
    assert(!csb_v22_mail_aketon_build(front, 1, &n));
    assert(csb_v22_mail_aketon_build(front, capacity, &n) && n == 1500);
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
    }
    assert(!csb_v22_mail_aketon_textures(palette, color, detail, 1));
    assert(csb_v22_mail_aketon_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    unsigned varied_normals = 0;
    for (int i = 0; i < CSB_V22_CHEST_TEXTURE_BYTES; i += 4)
        varied_normals += detail[i] != 128 || detail[i+1] != 128;
    assert(varied_normals > 1000);
    assert(!csb_v22_plate_cuirass_build(front, 1, &n));
    assert(csb_v22_plate_cuirass_build(front, capacity, &n) && n > 3000 && n <= 6144);
    unsigned plate_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        plate_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(plate_bands == 3u);
    assert(!csb_v22_plate_cuirass_textures(palette, color, detail, 1));
    assert(csb_v22_plate_cuirass_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_plate_gauntlets_build(front, 1, &n));
    assert(csb_v22_plate_gauntlets_build(front, capacity, &n) && n > 2000 && n <= 6144);
    unsigned gauntlet_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        gauntlet_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(gauntlet_bands == 3u);
    assert(!csb_v22_plate_gauntlets_textures(palette, color, detail, 1));
    assert(csb_v22_plate_gauntlets_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_plate_greaves_build(front, 1, &n));
    assert(csb_v22_plate_greaves_build(front, capacity, &n) && n > 2000 && n <= 6144);
    unsigned greave_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        greave_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(greave_bands == 3u);
    assert(!csb_v22_plate_greaves_textures(palette, color, detail, 1));
    assert(csb_v22_plate_greaves_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_leather_jerkin_build(front, 1, &n));
    assert(csb_v22_leather_jerkin_build(front, capacity, &n) && n > 2000 && n <= 6144);
    unsigned jerkin_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        jerkin_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(jerkin_bands == 3u);
    assert(!csb_v22_leather_jerkin_textures(palette, color, detail, 1));
    assert(csb_v22_leather_jerkin_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    memcpy(mirror, color, CSB_V22_CHEST_TEXTURE_BYTES);
    palette[6][0] = 0; palette[6][1] = 36; palette[6][2] = 0;
    palette[7][0] = 0; palette[7][1] = 54; palette[7][2] = 0;
    assert(!csb_v22_elven_doublet_textures(palette, color, detail, 1));
    assert(csb_v22_elven_doublet_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(memcmp(mirror, color, CSB_V22_CHEST_TEXTURE_BYTES) != 0);
    assert(color[1] > color[0] && color[1] > color[2]);
    assert(!csb_v22_woven_robe_build(front, 1, &n));
    assert(csb_v22_woven_robe_build(front, capacity, &n) && n > 1000 && n <= 6144);
    unsigned robe_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        robe_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(robe_bands == 3u);
    assert(!csb_v22_woven_robe_textures(palette, color, detail, 1));
    assert(csb_v22_woven_robe_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    memcpy(mirror, color, CSB_V22_CHEST_TEXTURE_BYTES);
    palette[14][0] = 0; palette[14][1] = 0; palette[14][2] = 63;
    palette[4][0] = 0; palette[4][1] = 54; palette[4][2] = 54;
    assert(!csb_v22_blue_robe_textures(palette, color, detail, 1));
    assert(csb_v22_blue_robe_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(memcmp(mirror, color, CSB_V22_CHEST_TEXTURE_BYTES) != 0);
    assert(color[2] > color[0] && color[2] > color[1]);
    assert(!csb_v22_closed_helmet_build(front, 1, &n));
    assert(csb_v22_closed_helmet_build(front, capacity, &n) && n > 2000 && n <= 6144);
    unsigned closed_helmet_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        closed_helmet_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(closed_helmet_bands == 7u);
    assert(!csb_v22_closed_helmet_textures(palette, color, detail, 1));
    assert(csb_v22_closed_helmet_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_jeweled_crown_build(front, 1, &n));
    assert(csb_v22_jeweled_crown_build(front, capacity, &n) && n > 2000 && n <= 6144);
    unsigned jeweled_crown_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        jeweled_crown_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(jeweled_crown_bands == 7u);
    assert(!csb_v22_jeweled_crown_textures(palette, color, detail, 1));
    assert(csb_v22_jeweled_crown_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    {
        float prior = csb_v22_torch_flicker(0, 0x1400u);
        int variations = 0, independent = 0;
        for (uint32_t tick = 1; tick < 1000; ++tick) {
            float value = csb_v22_torch_flicker(tick, 0x1400u);
            assert(value >= 0.86f && value <= 1.12f);
            assert(fabsf(value-prior) < 0.13f);
            assert(value == csb_v22_torch_flicker(tick, 0x1400u));
            variations += fabsf(value-prior) > 0.001f;
            independent += value != csb_v22_torch_flicker(tick, 0x1401u);
            prior = value;
        }
        assert(variations > 100 && independent > 900);
        assert(isfinite(csb_v22_torch_flicker(UINT32_MAX, UINT16_MAX)));
    }
    assert(!csb_v22_torch_build(front, 1, &n));
    assert(csb_v22_torch_build(front, capacity, &n) && n > 0);
    int unlit_count = n;
    for (int i = 0; i < n; ++i) assert(front[i*8+3] < 0.5f);
    assert(csb_v22_torch_lit_build(front, capacity, &n) && n > unlit_count);
    unsigned torch_bands = 0;
    for (int i = 0; i < n; ++i) torch_bands |= 1u << (unsigned)(front[i*8+3]*4);
    assert(torch_bands == 7u);
    memcpy(mirror, front, (size_t)n*8u*sizeof(float));
    assert(csb_v22_torch_animate(mirror, n, 37, 0x1400u));
    int flame_vertices_changed = 0;
    for (int i = 0; i < n; ++i) {
        const float *a = front+i*8, *b = mirror+i*8;
        if (a[3] < 0.5f) assert(memcmp(a, b, 8u*sizeof(float)) == 0);
        else {
            flame_vertices_changed += memcmp(a, b, 3u*sizeof(float)) != 0;
            assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1) < 0.0001f);
        }
    }
    assert(flame_vertices_changed > 0);
    assert(!csb_v22_torch_animate(front, unlit_count, 0, 0));
    float flame_center[3];
    csb_v22_torch_flame_center(flame_center);
    assert(flame_center[0] > 22.0f*0.9f/82.0f &&
           flame_center[0] < 32.1f*0.9f/82.0f);
    assert(fabsf(flame_center[1] - 2.4f*0.9f/82.0f) < 0.0001f);
    assert(fabsf(flame_center[2]) < 0.0001f);
    assert(!csb_v22_torch_textures(palette, color, detail, 1));
    assert(csb_v22_torch_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_firestaff_build(front, 1, &n));
    assert(csb_v22_firestaff_build(front, capacity, &n) && n == 3000);
    unsigned firestaff_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        assert(isfinite(v[0]) && isfinite(v[1]) && isfinite(v[2]));
        firestaff_bands |= 1u << (unsigned)(v[3]*4);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.001f);
    }
    assert(firestaff_bands == 7u);
    assert(!csb_v22_firestaff_textures(palette, color, detail, 1));
    assert(csb_v22_firestaff_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_compass_build(front, 1, &n));
    assert(csb_v22_compass_build(front, capacity, &n) && n == 3072);
    unsigned compass_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        assert(isfinite(v[0]) && isfinite(v[1]) && isfinite(v[2]));
        compass_bands |= 1u << (unsigned)(v[3]*4);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.001f);
    }
    assert(compass_bands == 7u);
    assert(!csb_v22_compass_textures(palette, color, detail, 1));
    assert(csb_v22_compass_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_boulder_build(front, 1, &n));
    assert(csb_v22_boulder_build(front, capacity, &n) && n == 480);
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        assert(isfinite(v[0]) && isfinite(v[1]) && isfinite(v[2]));
        assert(v[1] >= 0 && v[3] >= 0 && v[3] < 0.25f);
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.001f);
    }
    assert(!csb_v22_boulder_textures(palette, color, detail, 1));
    assert(csb_v22_boulder_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(detail[3] > 180 && detail[3] < 240);
    assert(!csb_v22_golden_halter_build(front, 1, &n));
    assert(csb_v22_golden_halter_build(front, capacity, &n) && n > 2000 && n <= 6144);
    unsigned golden_halter_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        golden_halter_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(golden_halter_bands == 7u);
    assert(!csb_v22_golden_halter_textures(palette, color, detail, 1));
    assert(csb_v22_golden_halter_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_leather_sandals_build(front, 1, &n));
    assert(csb_v22_leather_sandals_build(front, capacity, &n) && n > 1000 && n <= 6144);
    unsigned leather_sandals_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        leather_sandals_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(leather_sandals_bands == 7u);
    assert(!csb_v22_leather_sandals_textures(palette, color, detail, 1));
    assert(csb_v22_leather_sandals_textures(palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(!csb_v22_upright_boots_build(front, 1, &n));
    assert(csb_v22_upright_boots_build(front, capacity, &n) && n > 1000 && n <= 6144);
    unsigned upright_boots_bands = 0;
    for (int i = 0; i < n; ++i) {
        const float *v = front + i*8;
        for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
        assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 0.0001f);
        assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
        upright_boots_bands |= 1u << (unsigned)(v[3]*4);
    }
    assert(upright_boots_bands == 7u);
    assert(!csb_v22_upright_boots_textures(2, palette, color, detail, 1));
    assert(csb_v22_upright_boots_textures(0, palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    memcpy(mirror, color, CSB_V22_CHEST_TEXTURE_BYTES);
    assert(csb_v22_upright_boots_textures(1, palette, color, detail, CSB_V22_CHEST_TEXTURE_BYTES));
    assert(memcmp(mirror, color, CSB_V22_CHEST_TEXTURE_BYTES) != 0);
    free(front); free(mirror); free(color); free(detail);
    puts("CSB shared item geometry, mirror and palette passed");
    return 0;
}
