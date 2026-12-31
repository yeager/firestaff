#include "csb_v22_scene_mesh.h"
#include "csb_v22_scene_mesh_internal.h"
#include "csb_v22_source_projection.h"

#include <math.h>
#include <string.h>

static void add_quad(CSB_V22_SceneMesh *mesh, int square,
                     CSB_V22_MeshSurface surface,
                     const float normal[3], const float corners[4][3])
{
    static const float uv[4][2] = {
        {0.0f, 0.0f}, {1.0f, 0.0f},
        {1.0f, 1.0f}, {0.0f, 1.0f}
    };
    CSB_V22_MeshQuad *quad = &mesh->quads[mesh->quad_count++];
    int vertex;
    quad->source_square = square;
    quad->surface = surface;
    memcpy(quad->normal, normal, sizeof(quad->normal));
    for (vertex = 0; vertex < 4; ++vertex) {
        quad->vertices[vertex].x = corners[vertex][0];
        quad->vertices[vertex].y = corners[vertex][1];
        quad->vertices[vertex].z = corners[vertex][2];
        quad->vertices[vertex].u = uv[vertex][0];
        quad->vertices[vertex].v = uv[vertex][1];
    }
}

/* Horizontal pieces of a tile share the intact floor's coordinates. */
static void map_last_floor_piece(CSB_V22_SceneMesh *mesh, float left,
                                 float near_z)
{
    for (int vertex = 0; vertex < 4; ++vertex) {
        CSB_V22_MeshVertex *v =
            &mesh->quads[mesh->quad_count - 1].vertices[vertex];
        v->u = v->x - left;
        v->v = near_z - v->z;
    }
}

/* A riser occupies one quarter of a wall tile's height. Atlas rows are
 * uploaded bottom first, so vertical UV increases with world height. */
static void map_last_stair_riser(CSB_V22_SceneMesh *mesh, float sign)
{
    int vertex;
    for (vertex = 0; vertex < 4; ++vertex) {
        CSB_V22_MeshVertex *v =
            &mesh->quads[mesh->quad_count - 1].vertices[vertex];
        v->v = sign > 0.0f ? v->y : 1.0f + v->y;
    }
}

/* ReDMCSB DUNVIEW.C F0127:8252-8253 mirrors G114 in C811/C812.
 * F31E/J covers x=[0,30), [194,224), y=[58,102). Invert native
 * projection at each depth to keep the middle 164 pixels clear. */
static void add_up_landing(CSB_V22_SceneMesh *mesh, int square)
{
    const float floor[4][3] = {
        {-0.5f,0,0.5f}, {0.5f,0,0.5f}, {0.5f,0,-0.5f}, {-0.5f,0,-0.5f}
    };
    const float up[3] = {0, 1, 0}, front[3] = {0, 0, 1};
    float p[16];
    csb_v22_source_projection(224, 136, p);
    /* F31E/J G114 outer spans, bottom to top. Alternate riser and
     * tread endpoints at native y ~= 102, 88, 80, 76, 75, 59, 58.
     * Keep the one-column tip at tile center so it fits inside D0C. */
    const float width[7] = {9, 30, 30, 30, 9, 1, 1};
    const float depth[4] = {0.25f, 0.07f, 0.04f, 0.0f};
    const float row[4] = {102, 88, 76, 58};
    const int anchor[4] = {0, 0, 1, 3};
    float x[7], y[4];
    for (int i = 0; i < 7; ++i) {
        float z = depth[i / 2];
        float w = p[15] + z*p[11];
        x[i] = (112.0f - width[i]) * w / (112.0f * p[0]);
    }
    for (int i = 0; i < 4; ++i) {
        /* Anchor the first two treads at the front and the last at the back. */
        float z = depth[anchor[i]];
        y[i] = ((1.0f - row[i] / 68.0f) * (p[15] + z*p[11])
                - p[13] - z*p[9]) / p[5];
    }
    add_quad(mesh, square, CSB_V22_MESH_FLOOR, up, floor);
    for (int step = 0; step < 3; ++step) {
        float z0 = depth[step], z1 = depth[step + 1];
        float base = x[2*step], x0 = x[2*step + 1], x1 = x[2*step + 2];
        float y0 = y[step], y1 = y[step + 1];
        for (int right = 0; right < 2; ++right) {
            float l = right ? x0 : -0.5f, r = right ? 0.5f : -x0;
            const float tread[4][3] = {
                {l, y1, z0}, {r, y1, z0},
                {right ? 0.5f : -x1, y1, z1}, {right ? x1 : -0.5f, y1, z1}
            };
            const float riser[4][3] = {
                {right ? base : -0.5f, y0, z0}, {right ? 0.5f : -base, y0, z0},
                {r, y1, z0}, {l, y1, z0}
            };
            add_quad(mesh, square, CSB_V22_MESH_STAIR_TREAD, up, tread);
            map_last_floor_piece(mesh, -0.5f, 0.5f);
            add_quad(mesh, square, CSB_V22_MESH_STAIR_RISER, front, riser);
            map_last_stair_riser(mesh, 1.0f);
            for (int i = 0; i < 4; ++i) {
                CSB_V22_MeshVertex *v = &mesh->quads[mesh->quad_count - 1].vertices[i];
                v->u = v->x + 0.5f;
            }
        }
    }
}

/* Raised timber is Modern-only geometry. The source G120 stair painting
 * includes brown rails, while the existing F31 timber atlas supplies a
 * reusable wood material. Rail faces do not undergo door extrusion
 * or cast the door-panel shadow. */
static void add_stair_solid_face(CSB_V22_SceneMesh *mesh, int square,
                                 const float corners[4][3],
                                 const float inside[3],
                                 CSB_V22_MeshSurface surface)
{
    float a[3], b[3], n[3], length, facing = 0;
    float reversed[4][3];
    for (int i = 0; i < 3; ++i) {
        a[i] = corners[1][i] - corners[0][i];
        b[i] = corners[2][i] - corners[0][i];
    }
    n[0] = a[1]*b[2] - a[2]*b[1];
    n[1] = a[2]*b[0] - a[0]*b[2];
    n[2] = a[0]*b[1] - a[1]*b[0];
    length = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
    if (length == 0.0f) return;
    for (int i = 0; i < 3; ++i) facing += n[i]*(corners[0][i] - inside[i]);
    if (facing < 0.0f) {
        for (int v = 0; v < 4; ++v)
            memcpy(reversed[v], corners[3-v], sizeof(reversed[v]));
        corners = (const float (*)[3])reversed;
        length = -length;
    }
    for (int i = 0; i < 3; ++i) n[i] /= length;
    add_quad(mesh, square, surface, n, corners);
    if (surface == CSB_V22_MESH_STAIR_TIMBER)
        mesh->quads[mesh->quad_count - 1].door_shadow_skip = 2;
}

/* A beam between two rectangular cross sections. For the posts the sections
 * lie in XY, for the cap they lie in YZ. */
static void add_stair_timber(CSB_V22_SceneMesh *mesh, int square,
                             const float start[3], const float end[3],
                             float half_a, float half_b, int across)
{
    float ends[2][4][3];
    float inside[3];
    static const float signs[4][2] = {{-1,-1},{1,-1},{1,1},{-1,1}};
    for (int e = 0; e < 2; ++e) {
        for (int v = 0; v < 4; ++v) {
            const float *center = e ? end : start;
            memcpy(ends[e][v], center, sizeof(ends[e][v]));
            ends[e][v][across ? 2 : 0] += signs[v][0]*half_a;
            ends[e][v][1] += signs[v][1]*half_b;
        }
    }
    for (int i = 0; i < 3; ++i) inside[i] = (start[i] + end[i])*0.5f;
    for (int v = 0; v < 4; ++v) {
        int j = (v + 1) % 4;
        const float face[4][3] = {
            {ends[0][v][0],ends[0][v][1],ends[0][v][2]},
            {ends[0][j][0],ends[0][j][1],ends[0][j][2]},
            {ends[1][j][0],ends[1][j][1],ends[1][j][2]},
            {ends[1][v][0],ends[1][v][1],ends[1][v][2]}
        };
        add_stair_solid_face(mesh, square, face, inside, CSB_V22_MESH_STAIR_TIMBER);
    }
    for (int e = 0; e < 2; ++e) {
        float face[4][3];
        for (int v = 0; v < 4; ++v)
            memcpy(face[v], ends[e][e ? v : 3-v], sizeof(face[v]));
        add_stair_solid_face(mesh, square, face, inside, CSB_V22_MESH_STAIR_TIMBER);
    }
}

/* A vertical post has XZ end sections, unlike the sloping rail beams. */
static void add_stair_post(CSB_V22_SceneMesh *mesh, int square, float x)
{
    float bottom = x < 0 ? -0.51f : 0.51f;
    const float inside[3] = {(x+bottom)*0.5f,0.165f,0.01f};
    const float ends[2][4][3] = {
        {{bottom-0.005f,-0.08f,0.012f},{bottom+0.005f,-0.08f,0.012f},
         {bottom+0.005f,-0.08f,0.028f},{bottom-0.005f,-0.08f,0.028f}},
        {{x-0.027f,0.41f,-0.035f},{x+0.027f,0.41f,-0.035f},
         {x+0.027f,0.41f,0.035f},{x-0.027f,0.41f,0.035f}}
    };
    for (int i = 0; i < 4; ++i) {
        int j = (i+1)%4;
        float face[4][3];
        memcpy(face[0], ends[0][i], sizeof(face[0]));
        memcpy(face[1], ends[0][j], sizeof(face[1]));
        memcpy(face[2], ends[1][j], sizeof(face[2]));
        memcpy(face[3], ends[1][i], sizeof(face[3]));
        add_stair_solid_face(mesh, square, (const float (*)[3])face, inside,
                             CSB_V22_MESH_STAIR_TIMBER);
    }
    for (int e = 0; e < 2; ++e)
        add_stair_solid_face(mesh, square, ends[e], inside, CSB_V22_MESH_STAIR_TIMBER);
}

/* DUNVIEW.C F0127:8265-8270 mirrors C824/C825 for the occupied
 * front-down stair. F31 G121 shows the near posts and rails at the edges
 * of the intact visible floor, rather than steps below the camera. */
static void add_down_landing(CSB_V22_SceneMesh *mesh, int square)
{
    const float floor[4][3] = {
        {-0.5f,0,0.5f},{0.5f,0,0.5f},{0.5f,0,-0.5f},{-0.5f,0,-0.5f}
    };
    const float up[3] = {0,1,0};
    add_quad(mesh, square, CSB_V22_MESH_FLOOR, up, floor);
    for (int side = -1; side <= 1; side += 2) {
        const float start[3] = {side*0.473f,0.41f,0};
        const float end[3] = {side*0.486f,0.436f,-0.32f};
        add_stair_post(mesh, square, start[0]);
        add_stair_timber(mesh, square, start, end, 0.027f, 0.035f, 0);
    }
}

/* The rails of the carved dungeon, as in DM1 Modern (stoneRails in
 * dm1_modern_stone_shade_gl.inc). One is level where the flight ends. Behind
 * the knee it climbs or drops, and the two beams share their end section. */
static void add_carved_landing(CSB_V22_SceneMesh *mesh, int square, int up)
{
    const float floor[4][3] = {
        {-0.5f,0,0.5f},{0.5f,0,0.5f},{0.5f,0,-0.5f},{-0.5f,0,-0.5f}
    };
    const float above[3] = {0,1,0};
    add_quad(mesh, square, CSB_V22_MESH_FLOOR, above, floor);
    for (int side = -1; side <= 1; side += 2) {
        const float x = side*0.473f;
        const float front[3] = {x,0.40f,-0.32f}, knee[3] = {x,0.40f,0.05f};
        const float back[3] = {x,0.40f + (up ? 0.95f : -0.95f)*0.90f,0.95f};
        add_stair_timber(mesh, square, knee, front, 0.023f, 0.048f, 0);
        add_stair_timber(mesh, square, back, knee, 0.023f, 0.048f, 0);
    }
}

/* DUNVIEW.C F0124:7753-7762 selects C809 for the F31 D1C up stair.
 * Its G113 bitmap matches the controlled F31E view at (32,9). Fit the
 * six visible risers and the two sloping wall rails to that projection.
 * The top continues beyond the visible ceiling into the upper level. */
static void add_up_front_d1(CSB_V22_SceneMesh *mesh, int square, int rails)
{
    static const float z[7] = {-0.80f,-0.94f,-1.06f,-1.18f,-1.30f,-1.40f,-1.49f};
    static const float row[6] = {95,76,61,48,39,24};
    const float up[3] = {0,1,0}, front[3] = {0,0,1};
    const float threshold[4][3] = {
        {-0.5f,0,-0.5f},{0.5f,0,-0.5f},{0.5f,0,-0.8f},{-0.5f,0,-0.8f}
    };
    float p[16], height = 0;
    csb_v22_source_projection(224, 136, p);
    add_quad(mesh, square, CSB_V22_MESH_STAIR_TREAD, up, threshold);
    map_last_floor_piece(mesh, -0.5f, -0.5f);
    for (int step = 0; step < 6; ++step) {
        float w = p[15] + z[step]*p[11];
        float h = ((1.0f - row[step]/68.0f)*w - p[13] - z[step]*p[9])/p[5];
        const float riser[4][3] = {
            {-0.5f,height,z[step]},{0.5f,height,z[step]},
            {0.5f,h,z[step]},{-0.5f,h,z[step]}
        };
        const float tread[4][3] = {
            {-0.5f,h,z[step]},{0.5f,h,z[step]},
            {0.5f,h,z[step+1]},{-0.5f,h,z[step+1]}
        };
        add_quad(mesh, square, CSB_V22_MESH_STAIR_RISER, front, riser);
        map_last_stair_riser(mesh, 1.0f);
        add_quad(mesh, square, CSB_V22_MESH_STAIR_TREAD, up, tread);
        map_last_floor_piece(mesh, -0.5f, -0.5f);
        height = h;
    }
    /* Close the visible last riser at the upper stair opening. */
    {
        const float top[4][3] = {
            {-0.4f,height,-1.49f},{0.4f,height,-1.49f},
            {0.4f,1.1374f,-1.49f},{-0.4f,1.1374f,-1.49f}
        };
        add_quad(mesh, square, CSB_V22_MESH_STAIR_RISER, front, top);
        /* The upper landing is in the next level's coordinates. */
        for (int v = 0; v < 4; ++v)
            mesh->quads[mesh->quad_count - 1].vertices[v].v =
                mesh->quads[mesh->quad_count - 1].vertices[v].y - 0.1374f;
    }
    if (rails) for (int side = -1; side <= 1; side += 2) {
        const float start[3] = {side*0.45f,0.4174f,-0.55f};
        const float end[3] = {side*0.35f,1.1374f,-1.49f};
        add_stair_timber(mesh, square, start, end, 0.026f, 0.025f, 0);
    }
}

/* F0122/F0123 use G112 at C808/C810. G112 is exactly the
 * central 32 columns of G113, with no central timber. Fit that slice
 * into the outer view while retaining the continuing floor. */
static void add_up_front_edge(CSB_V22_SceneMesh *mesh, int square, int lateral)
{
    float p[16];
    int first = mesh->quad_count;
    csb_v22_source_projection(224, 136, p);
    add_up_front_d1(mesh, square, 0);
    for (int q = first; q < mesh->quad_count; ++q) {
        for (int v = 0; v < 4; ++v) {
            CSB_V22_MeshVertex *vertex = &mesh->quads[q].vertices[v];
            float w = p[15] + vertex->z*p[11];
            float t = vertex->x + 0.5f;
            float left = lateral < 0 ? -1.5f : w;
            float right = lateral < 0 ? -w : 1.5f;
            vertex->x = left + t*(right-left);
        }
    }
}

/* F31 C03/C01 select the D2C/D3C up-stair paintings G111/G109.
 * Their projected bands are narrower and darker than G113. Keep the
 * fitted steps inside the corresponding cell and retain its ceiling. */
static void add_up_front_distant(CSB_V22_SceneMesh *mesh, int square, int distance)
{
    static const float z[2][7] = {
        {-1.87f,-1.97f,-2.07f,-2.17f,-2.27f,-2.38f,-2.49f},
        {-3.10f,-3.18f,-3.26f,-3.34f,-3.41f,-3.46f,-3.49f}
    };
    static const float row[2][6] = {
        {72,62,53,46,37,29}, {65,60,55,49,43,35}
    };
    const float up[3] = {0,1,0}, front[3] = {0,0,1};
    int view = distance - 2;
    float near_z = 0.5f - (float)distance, p[16], height = 0;
    const float threshold[4][3] = {
        {-0.5f,0,near_z},{0.5f,0,near_z},
        {0.5f,0,z[view][0]},{-0.5f,0,z[view][0]}
    };
    csb_v22_source_projection(224, 136, p);
    add_quad(mesh, square, CSB_V22_MESH_STAIR_TREAD, up, threshold);
    map_last_floor_piece(mesh, -0.5f, near_z);
    for (int step = 0; step < 6; ++step) {
        float z0 = z[view][step], z1 = z[view][step+1];
        float w = p[15] + z0*p[11];
        float h = ((1.0f - row[view][step]/68.0f)*w - p[13] - z0*p[9])/p[5];
        const float riser[4][3] = {
            {-0.5f,height,z0},{0.5f,height,z0},{0.5f,h,z0},{-0.5f,h,z0}
        };
        const float tread[4][3] = {
            {-0.5f,h,z0},{0.5f,h,z0},{0.5f,h,z1},{-0.5f,h,z1}
        };
        add_quad(mesh, square, CSB_V22_MESH_STAIR_RISER, front, riser);
        map_last_stair_riser(mesh, 1.0f);
        add_quad(mesh, square, CSB_V22_MESH_STAIR_TREAD, up, tread);
        map_last_floor_piece(mesh, -0.5f, near_z);
        height = h;
    }
    for (int side = -1; side <= 1; side += 2) {
        const float start[3] = {
            side*(view ? 0.396f : 0.44f) - (view ? 0.018f : 0.0f),
            view ? 0.32f : 0.30f,
            view ? -2.55f : -1.55f
        };
        const float end[3] = {
            side*(view ? 0.393f : 0.377f) - (view ? 0.024f : 0.0f),
            view ? 0.909f : 1.069f,
            z[view][6]
        };
        float scale = view ? 0.65f : 0.72f;
        add_stair_timber(mesh, square, start, end,
                         0.026f*scale, 0.025f*scale, 0);
    }
}

/* DUNVIEW.C F0124:7753-7780, F0121:7260-7285 and F0118:6668-6693
 * select C822/G120, C819/G118 and C816/G116 for front D1C/D2C/D3C
 * down stairs. The F31 paintings include
 * two raised rails and six stone bands. Fit the bands to the native
 * projection, as for the D0C up landing. This is a local perspective fit,
 * not a reconstruction of the unobserved lower level. */
static void add_down_front(CSB_V22_SceneMesh *mesh, int square, int distance, int rails)
{
    const float up[3] = {0, 1, 0}, front[3] = {0, 0, 1};
    static const float rows[3][6] = {
        {97,84,68,54,36,18}, {80,75,68,48,37,24}, {70,64,56,48,37,28}
    };
    static const float depths[3][7] = {
        {-0.72f,-0.85f,-0.98f,-1.11f,-1.24f,-1.37f,-1.49f},
        {-1.72f,-1.82f,-1.94f,-2.06f,-2.18f,-2.34f,-2.49f},
        {-2.72f,-2.82f,-2.94f,-3.06f,-3.18f,-3.34f,-3.49f}
    };
    static const float widths[3][7] = {
        {48,50,52,54,56,58,59}, {28,30,32,34,36,37,38},
        {24,25,26,27,28,29,30}
    };
    int view = distance - 1;
    float near_z = 0.5f - (float)distance;
    const float *depth = depths[view];
    float p[16], height = 0, half_width[7];
    csb_v22_source_projection(224, 136, p);
    for (int i = 0; i < 7; ++i)
        half_width[i] = fminf(0.495f, widths[view][i]*(p[15] + depth[i]*p[11])/(112.0f*p[0]));
    /* Close the gap between the near floor and the fitted stair. The
     * narrow flanks continue to the adjacent walls beside the rails. */
    {
        const float threshold[4][3] = {
            {-0.5f,0,near_z},{0.5f,0,near_z},
            {0.5f,0,depth[0]},{-0.5f,0,depth[0]}
        };
        add_quad(mesh, square, CSB_V22_MESH_STAIR_TREAD, up, threshold);
        map_last_floor_piece(mesh, -0.5f, near_z);
        const float slope[3] = {0, 0.618f, 0.786f};
        if (rails) for (int side = -1; side <= 1; side += 2) {
            float flank[4][3] = {
                {side*0.5f,0,depth[0]}, {side*half_width[0],0,depth[0]},
                {side*half_width[6],0.98f,depth[6]}, {side*0.5f,0.98f,depth[6]}
            };
            if (side > 0) {
                float swap[3];
                memcpy(swap, flank[1], sizeof(swap));
                memcpy(flank[1], flank[3], sizeof(swap));
                memcpy(flank[3], swap, sizeof(swap));
            }
            add_quad(mesh, square, CSB_V22_MESH_WALL, slope, flank);
            for (int v = 0; v < 4; ++v) {
                CSB_V22_MeshVertex *vertex = &mesh->quads[mesh->quad_count - 1].vertices[v];
                vertex->u = side < 0 ? (v == 1 || v == 2 ? 1.0f : 0.0f) :
                                       (v >= 2 ? 1.0f : 0.0f);
                vertex->v = vertex->y;
            }
        }
    }
    for (int step = 0; step < 6; ++step) {
        float z0 = depth[step], z1 = depth[step + 1];
        float w = p[15] + z1*p[11];
        float next_height = fminf(0.98f, ((1.0f - rows[view][step]/68.0f)*w -
                             p[13] - z1*p[9])/p[5]);
        const float tread[4][3] = {
            {-half_width[step],height,z0},{half_width[step],height,z0},
            {half_width[step+1],height,z1},{-half_width[step+1],height,z1}
        };
        const float riser[4][3] = {
            {-half_width[step+1],height,z1},{half_width[step+1],height,z1},
            {half_width[step+1],next_height,z1},{-half_width[step+1],next_height,z1}
        };
        add_quad(mesh, square, CSB_V22_MESH_STAIR_TREAD, up, tread);
        map_last_floor_piece(mesh, -0.5f, near_z);
        add_quad(mesh, square, CSB_V22_MESH_STAIR_RISER, front, riser);
        map_last_stair_riser(mesh, 1.0f);
        height = next_height;
    }
    if (rails) for (int side = -1; side <= 1; side += 2) {
        float post_base[3] = {side*(view ? 0.32f : 0.36f), 0.015f,
                              depth[0] - 0.01f};
        float post_top[3] = {side*(view ? 0.43f : 0.465f),
                             view ? 0.40f : 0.31f,
                             view == 2 ? -2.94f : view == 1 ? -1.91f : -0.85f};
        float cap_outer[3] = {side*0.48f, view ? 0.41f : 0.425f,
                              near_z - 0.04f};
        float scale = view == 2 ? 0.50f : view ? 0.72f : 1.0f;
        add_stair_timber(mesh, square, post_base, post_top,
                         0.026f*scale, 0.024f*scale, 0);
        add_stair_timber(mesh, square, post_top, cap_outer,
                         0.026f*scale, 0.031f*scale, 1);
    }
}

/* F0122/F0123 draw the outer 32 columns of G119 at C821/C823.
 * This slice shows the stone return without the central G120 timber.
 * Keep the floor behind the return. */
static void add_down_front_edge(CSB_V22_SceneMesh *mesh, int square, int lateral)
{
    int first = mesh->quad_count;
    add_down_front(mesh, square, 1, 0);
    /* G119's outer slice contains stone without the center's timber. */
    for (int q = first; q < mesh->quad_count; ++q)
        for (int v = 0; v < 4; ++v)
            mesh->quads[q].vertices[v].x += (float)lateral;
}

/* DUNVIEW.C F0122/F0123 select C826/C827 for D1 side down stairs.
 * F0119/F0120 use C826/C827 for the shared D2 side image. F31 G124
 * and G122 expose a short rail above the continuing corridor floor.
 * Fit it in depth so it remains solid during lateral camera movement. */
static void add_side_stair_rail(CSB_V22_SceneMesh *mesh, int square,
                                int lateral, int distance, int up_stair)
{
    const float up[3] = {0, 1, 0};
    float left = (float)lateral - 0.5f, right = left + 1.0f;
    float near_z = 0.5f - (float)distance;
    const float floor[4][3] = {
        {left,0,near_z},{right,0,near_z},
        {right,0,near_z-1.0f},{left,0,near_z-1.0f}
    };
    float edge = lateral > 0 ? left + 0.02f : right - 0.02f;
    float start[3] = {edge, distance == 1 ? 0.425f : 0.452f,
                      distance == 1 ? -0.615f : -1.535f};
    float end[3] = {edge, distance == 1 ? 0.372f : 0.399f,
                    distance == 1 ? -1.09f : -2.036f};
    /* G123's D1 side-up rail sits just above G124's side-down rail. */
    if (distance == 1 && up_stair) {
        start[1] += 0.02f;
        end[1] += 0.02f;
        if (lateral > 0) { start[1] += 0.01f; end[1] += 0.01f; }
    }
    if (distance == 2 && lateral < 0) {
        start[1] += 0.01f;
        end[1] += 0.01f;
    }
    add_quad(mesh, square, CSB_V22_MESH_FLOOR, up, floor);
    map_last_floor_piece(mesh, left, near_z);
    add_stair_timber(mesh, square, start, end, 0.015f,
                     distance == 1 ? 0.030f : 0.027f, 0);
    if (distance == 1 && up_stair) {
        /* G123 also exposes the stone side below the rail. Invert the
         * native floor projection at (32,100) and (43,93), then fit its
         * upper edge to rows 82 and 81. The right view mirrors G123. */
        float s = lateral > 0 ? 1.0f : -1.0f;
        float p[2][4][3] = {
            {{s*0.66332f,0,-1.06318f},{s*0.645f,0,-1.35265f},
             {s*0.645f,0.14811f,-1.35265f},{s*0.66332f,0.21513f,-1.06318f}},
            {{s*0.70332f,0,-1.06318f},{s*0.685f,0,-1.35265f},
             {s*0.685f,0.14811f,-1.35265f},{s*0.70332f,0.21513f,-1.06318f}}
        };
        float inside[3] = {s*0.67416f,0.09f,-1.20792f};
        for (int face = 0; face < 6; ++face) {
            float corners[4][3];
            for (int v = 0; v < 4; ++v) {
                int layer, point;
                if (face < 2) {
                    layer = face; point = v;
                } else {
                    layer = v >= 2; point = (face - 2 + (v == 1 || v == 2)) % 4;
                }
                memcpy(corners[v], p[layer][point], sizeof(corners[v]));
            }
            add_stair_solid_face(mesh, square, corners, inside,
                                 CSB_V22_MESH_STAIR_RISER);
        }
    }
}

/* A destroyed door's cutout must occupy the same world positions on both
 * faces. The back quad reverses vertex order, so reverse its image U too. */
static void align_last_destroyed_door_back(CSB_V22_SceneMesh *mesh)
{
    CSB_V22_MeshQuad *back = &mesh->quads[mesh->quad_count - 1];
    back->vertices[0].u = back->vertices[3].u = 1.0f;
    back->vertices[1].u = back->vertices[2].u = 0.0f;
}

static void add_split_panel(CSB_V22_SceneMesh *mesh, int square,
                            int side_facing, float center_plane,
                            float first, float second, float u0, float u1)
{
    float a[4][3], b[4][3];
    float n_a[3] = {0, 0, 1};
    float n_b[3] = {0, 0, -1};
    int face;
    if (side_facing) {
        /* Along z, first is farther from the camera than second. */
        const float side_a[4][3] = {
            {center_plane, 0, first}, {center_plane, 0, second},
            {center_plane, 1, second}, {center_plane, 1, first}
        };
        const float side_b[4][3] = {
            {center_plane, 0, second}, {center_plane, 0, first},
            {center_plane, 1, first}, {center_plane, 1, second}
        };
        memcpy(a, side_a, sizeof(a));
        memcpy(b, side_b, sizeof(b));
        n_a[0] = -1; n_a[2] = 0;
        n_b[0] = 1; n_b[2] = 0;
    } else {
        const float front[4][3] = {
            {first, 0, center_plane}, {second, 0, center_plane},
            {second, 1, center_plane}, {first, 1, center_plane}
        };
        const float back[4][3] = {
            {second, 0, center_plane}, {first, 0, center_plane},
            {first, 1, center_plane}, {second, 1, center_plane}
        };
        memcpy(a, front, sizeof(a));
        memcpy(b, back, sizeof(b));
    }
    for (face = 0; face < 2; ++face) {
        CSB_V22_MeshQuad *quad;
        add_quad(mesh, square, CSB_V22_MESH_DOOR,
                 face ? n_b : n_a, face ? b : a);
        quad = &mesh->quads[mesh->quad_count - 1];
        /* The back is viewed in the opposite direction. Preserve the
         * corresponding half of the source door as seen from that side. */
        quad->vertices[0].u = quad->vertices[3].u = face ? 1.0f - u1 : u0;
        quad->vertices[1].u = quad->vertices[2].u = face ? 1.0f - u0 : u1;
    }
}

/* Original door zones provide the panel silhouette and UVs. V2.2 adds
 * a shallow solid section around each zone for oblique 3D views. The
 * original masked plane remains the sole shadow caster. */
static int give_door_panels_depth(CSB_V22_SceneMesh *mesh)
{
    const float half_depth = 0.02f;
    const int original_count = mesh->quad_count;
    const int opposite[4] = {1, 0, 3, 2};
    int q;
    for (q = 0; q < original_count; ++q) {
        CSB_V22_MeshQuad *front = &mesh->quads[q];
        CSB_V22_MeshQuad *back;
        int i, axis;
        if (front->door_shadow_skip ||
            (front->surface != CSB_V22_MESH_DOOR &&
             front->surface != CSB_V22_MESH_DOOR_DESTROYED)) continue;
        if (q + 1 >= original_count) return 0;
        back = &mesh->quads[++q];
        if (back->surface != front->surface ||
            back->source_square != front->source_square ||
            mesh->quad_count + 4 > CSB_V22_SCENE_MESH_MAX_QUADS) return 0;
        back->door_shadow_skip = 1;
        for (i = 0; i < 4; ++i) {
            CSB_V22_MeshVertex *a = &front->vertices[i];
            CSB_V22_MeshVertex *b = &back->vertices[i];
            a->x += front->normal[0] * half_depth;
            a->y += front->normal[1] * half_depth;
            a->z += front->normal[2] * half_depth;
            b->x += back->normal[0] * half_depth;
            b->y += back->normal[1] * half_depth;
            b->z += back->normal[2] * half_depth;
        }
        for (i = 0; i < 4; ++i) {
            int j = (i + 1) % 4;
            CSB_V22_MeshQuad *edge = &mesh->quads[mesh->quad_count++];
            float ab[3], ac[3], cross[3], magnitude;
            edge->source_square = front->source_square;
            edge->surface = front->surface;
            edge->door_shadow_skip = 2;
            edge->vertices[0] = front->vertices[j];
            edge->vertices[1] = front->vertices[i];
            edge->vertices[2] = back->vertices[opposite[i]];
            edge->vertices[3] = back->vertices[opposite[j]];
            edge->vertices[2].u = edge->vertices[1].u;
            edge->vertices[2].v = edge->vertices[1].v;
            edge->vertices[3].u = edge->vertices[0].u;
            edge->vertices[3].v = edge->vertices[0].v;
            for (axis = 0; axis < 3; ++axis) {
                const CSB_V22_MeshVertex *a = &edge->vertices[0];
                const CSB_V22_MeshVertex *b = &edge->vertices[1];
                const CSB_V22_MeshVertex *c = &edge->vertices[2];
                float av[3] = {a->x, a->y, a->z};
                float bv[3] = {b->x, b->y, b->z};
                float cv[3] = {c->x, c->y, c->z};
                ab[axis] = bv[axis] - av[axis];
                ac[axis] = cv[axis] - av[axis];
            }
            cross[0] = ab[1]*ac[2] - ab[2]*ac[1];
            cross[1] = ab[2]*ac[0] - ab[0]*ac[2];
            cross[2] = ab[0]*ac[1] - ab[1]*ac[0];
            /* Panel edges are axis-aligned. */
            magnitude = (cross[0] < 0 ? -cross[0] : cross[0]) +
                        (cross[1] < 0 ? -cross[1] : cross[1]) +
                        (cross[2] < 0 ? -cross[2] : cross[2]);
            if (magnitude == 0) return 0;
            for (axis = 0; axis < 3; ++axis)
                edge->normal[axis] = cross[axis] / magnitude;
        }
    }
    return 1;
}

int csb_v22_scene_mesh_source_quad_count(const CSB_V22_SceneMesh *mesh)
{
    int count = 0;
    if (!mesh || mesh->quad_count < 0 ||
        mesh->quad_count > CSB_V22_SCENE_MESH_MAX_QUADS) return 0;
    for (int q = 0; q < mesh->quad_count; ++q)
        if (mesh->quads[q].door_shadow_skip != 2) ++count;
    return count;
}

/* Shared geometry rules for one cell. The caller owns capacity and source
 * identity. Door edge extrusion is applied after all cells are emitted. */
static int emit_cell(CSB_V22_SceneMesh *next, const CSB_V22_SnapshotCell *cell,
                     int party_direction, int square)
{
    int geometry_type = cell->square_type;
    float left = (float)cell->local.lateral - 0.5f;
    float right = left + 1.0f;
    float near_z = -(float)cell->local.depth + 0.5f;
    float far_z = near_z - 1.0f;
    if (cell->raw_square < 0 || cell->raw_square > 255 ||
        cell->square_type != (cell->raw_square >> 5)) return 0;
        /* CLIKMENU.C F0366:287 permits entering a closed imaginary fake
         * wall. F0172 still presents it as a wall to other squares, but its
         * near face must not enclose the camera when the party occupies it.
         * Preserve the raw square for all other source-aspect decisions. */
        if (cell->local.depth == 0 && cell->local.lateral == 0 &&
            (cell->raw_square & 0xe5) == 0xc1)
            geometry_type = 1;
        /* ReDMCSB DUNGEON.C F0172:2651-2670 resolves a fake wall to a
         * wall until MASK0x0004_FAKEWALL_OPEN is set, then a corridor. */
        if (geometry_type == 6) {
            geometry_type = (cell->raw_square & 4) ? 1 : 0;
        }
        /* ReDMCSB DUNGEON.C F0172:2683-2692 presents closed or invisible
         * F31 teleporters as ordinary corridors. */
        if (geometry_type == 5 && (cell->raw_square & 12) != 12)
            geometry_type = 1;
        if (geometry_type == 0) {
            const float front[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 1, near_z}, {left, 1, near_z}};
            const float back[4][3] = {{right, 0, far_z}, {left, 0, far_z},
                                      {left, 1, far_z}, {right, 1, far_z}};
            const float side_left[4][3] = {{left, 0, far_z}, {left, 0, near_z},
                                           {left, 1, near_z}, {left, 1, far_z}};
            const float side_right[4][3] = {{right, 0, near_z}, {right, 0, far_z},
                                            {right, 1, far_z}, {right, 1, near_z}};
            const float n_front[3] = {0, 0, 1};
            const float n_back[3] = {0, 0, -1};
            const float n_left[3] = {-1, 0, 0};
            const float n_right[3] = {1, 0, 0};
            add_quad(next, square, CSB_V22_MESH_WALL, n_front, front);
            add_quad(next, square, CSB_V22_MESH_WALL, n_back, back);
            add_quad(next, square, CSB_V22_MESH_WALL, n_left, side_left);
            add_quad(next, square, CSB_V22_MESH_WALL, n_right, side_right);
        } else if (geometry_type == 2 && !(cell->raw_square & 8)) {
            /* ReDMCSB DUNGEON.C F0172:2628-2646 presents a closed pit as
             * a corridor. Its raw square still remains type 2. */
            const float floor[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 0, far_z}, {left, 0, far_z}};
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float up[3] = {0, 1, 0};
            const float down[3] = {0, -1, 0};
            add_quad(next, square, CSB_V22_MESH_FLOOR, up, floor);
            add_quad(next, square, CSB_V22_MESH_CEILING, down, ceiling);
        } else if (geometry_type == 2 && (cell->raw_square & 8) &&
                   (cell->raw_square & 4)) {
            /* ReDMCSB DUNGEON.C F0172:2628-2634 keeps the pit open but
             * flags it invisible; DUNVIEW.C:7005-7013 selects its distinct
             * floor bitmap. The separate surface preserves that material
             * identity until the original image is admitted. */
            const float floor[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 0, far_z}, {left, 0, far_z}};
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float up[3] = {0, 1, 0};
            const float down[3] = {0, -1, 0};
            add_quad(next, square, CSB_V22_MESH_PIT_INVISIBLE_FLOOR,
                     up, floor);
            add_quad(next, square, CSB_V22_MESH_CEILING, down, ceiling);
        } else if (geometry_type == 2 && (cell->raw_square & 8) &&
                   !(cell->raw_square & 4)) {
            /* ReDMCSB DUNGEON.C F0172:2628-2634 keeps open visible pits;
             * DUNVIEW.C:7005-7013 draws their floor-hole bitmap. The
             * narrow rim and unit-depth shaft are V2.2 geometry. The rim is as
             * wide as that of the floor-hole bitmap (C850 to C858). */
            const float inset = CSB_V22_PIT_INSET;
            float il = left + inset, ir = right - inset;
            float izn = near_z - inset, izf = far_z + inset;
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float rim[4][4][3] = {
                {{left, 0, near_z}, {right, 0, near_z},
                 {right, 0, izn}, {left, 0, izn}},
                {{left, 0, izf}, {right, 0, izf},
                 {right, 0, far_z}, {left, 0, far_z}},
                {{left, 0, izn}, {il, 0, izn},
                 {il, 0, izf}, {left, 0, izf}},
                {{ir, 0, izn}, {right, 0, izn},
                 {right, 0, izf}, {ir, 0, izf}}
            };
            const float shaft[4][4][3] = {
                {{il, 0, izn}, {ir, 0, izn},
                 {ir, -1, izn}, {il, -1, izn}},
                {{ir, 0, izf}, {il, 0, izf},
                 {il, -1, izf}, {ir, -1, izf}},
                {{il, 0, izf}, {il, 0, izn},
                 {il, -1, izn}, {il, -1, izf}},
                {{ir, 0, izn}, {ir, 0, izf},
                 {ir, -1, izf}, {ir, -1, izn}}
            };
            const float n_shaft[4][3] = {
                {0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}
            };
            const float up[3] = {0, 1, 0};
            const float down[3] = {0, -1, 0};
            int side;
            add_quad(next, square, CSB_V22_MESH_CEILING, down, ceiling);
            for (side = 0; side < 4; ++side) {
                add_quad(next, square, CSB_V22_MESH_PIT_RIM, up,
                         rim[side]);
                map_last_floor_piece(next, left, near_z);
                add_quad(next, square, CSB_V22_MESH_PIT_SHAFT,
                         n_shaft[side], shaft[side]);
                /* The shaft is inset on both sides. Sample the
                 * corresponding span of the wall tile without squeezing
                 * its entire width into the opening. */
                {
                    CSB_V22_MeshQuad *wall = &next->quads[next->quad_count - 1];
                    wall->vertices[0].u = wall->vertices[3].u = inset;
                    wall->vertices[1].u = wall->vertices[2].u = 1.0f - inset;
                }
            }
        } else if (geometry_type == 1 || geometry_type == 5 ||
                   (geometry_type == 4 &&
                    (cell->door_state == 0 || cell->door_state == 4 ||
                     cell->door_state == 5 ||
                     (cell->door_state >= 1 && cell->door_state <= 3 &&
                      (cell->door_vertical == 0 ||
                       cell->door_vertical == 1))))) {
            const float floor[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 0, far_z}, {left, 0, far_z}};
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float n_floor[3] = {0, 1, 0};
            const float n_ceiling[3] = {0, -1, 0};
            add_quad(next, square, CSB_V22_MESH_FLOOR, n_floor, floor);
            add_quad(next, square, CSB_V22_MESH_CEILING, n_ceiling, ceiling);
            if (geometry_type == 5) {
                /* ReDMCSB DUNVIEW.C F0113:4455-4461 selects the field
                 * image. A centered double-sided plane is V2.2 geometry. */
                float center = (near_z + far_z) * 0.5f;
                const float front[4][3] = {
                    {left, 0, center}, {right, 0, center},
                    {right, 1, center}, {left, 1, center}
                };
                const float back[4][3] = {
                    {right, 0, center}, {left, 0, center},
                    {left, 1, center}, {right, 1, center}
                };
                const float n_front[3] = {0, 0, 1};
                const float n_back[3] = {0, 0, -1};
                add_quad(next, square, CSB_V22_MESH_TELEPORTER_FIELD,
                         n_front, front);
                add_quad(next, square, CSB_V22_MESH_TELEPORTER_FIELD,
                         n_back, back);
            }
            /* ReDMCSB DUNVIEW.C F0111:4247-4249 skips state 0 entirely;
             * DUNGEON.C F0172:2698-2715 still classifies its square as a
             * door, with traversable floor and ceiling in the 3D view. */
            if (geometry_type == 4 && cell->door_state > 0) {
                int side_facing = ((cell->raw_square >> 3) & 1) ==
                    (party_direction & 1);
                if (cell->door_state < 4 && cell->door_vertical == 0) {
                    /* ReDMCSB DUNVIEW.C F0111:4307-4336 uses two lateral
                     * zones for split doors. Each half slides by a quarter
                     * of its span per state in this V2.2 interpretation. */
                    float shift = (float)(4 - cell->door_state) * 0.125f;
                    if (side_facing) {
                        float center_x = (left + right) * 0.5f;
                        float center_z = (near_z + far_z) * 0.5f;
                        add_split_panel(next, square, 1, center_x,
                                        far_z - shift, center_z - shift,
                                        0.0f, 0.5f);
                        add_split_panel(next, square, 1, center_x,
                                        center_z + shift, near_z + shift,
                                        0.5f, 1.0f);
                    } else {
                        float center_x = (left + right) * 0.5f;
                        float center_z = (near_z + far_z) * 0.5f;
                        add_split_panel(next, square, 0, center_z,
                                        left - shift, center_x - shift,
                                        0.0f, 0.5f);
                        add_split_panel(next, square, 0, center_z,
                                        center_x + shift, right + shift,
                                        0.5f, 1.0f);
                    }
                } else {
                /* F31 F0111:4307-4336 shifts the vertical door zone by
                 * state. Quarter-height motion is a V2.2 interpretation;
                 * retain the lower bitmap portion when clipping at y=1. */
                float bottom = cell->door_state >= 4 ? 0.0f :
                    (float)(4 - cell->door_state) * 0.25f;
                float top_uv = 1.0f - bottom;
                /* ReDMCSB DUNVIEW.C F0111 draws state 4 as the closed
                 * panel. F0172 classifies the door as side-facing when
                 * the square's orientation bit equals direction parity. */
                if (side_facing) {
                    float center = (left + right) * 0.5f;
                    const float side_a[4][3] = {
                        {center, bottom, far_z}, {center, bottom, near_z},
                        {center, 1, near_z}, {center, 1, far_z}
                    };
                    const float side_b[4][3] = {
                        {center, bottom, near_z}, {center, bottom, far_z},
                        {center, 1, far_z}, {center, 1, near_z}
                    };
                    const float n_a[3] = {-1, 0, 0};
                    const float n_b[3] = {1, 0, 0};
                    add_quad(next, square, CSB_V22_MESH_DOOR, n_a, side_a);
                    if (cell->door_state == 5)
                        next->quads[next->quad_count - 1].surface =
                            CSB_V22_MESH_DOOR_DESTROYED;
                    next->quads[next->quad_count - 1].vertices[2].v = top_uv;
                    next->quads[next->quad_count - 1].vertices[3].v = top_uv;
                    add_quad(next, square, CSB_V22_MESH_DOOR, n_b, side_b);
                    if (cell->door_state == 5)
                        next->quads[next->quad_count - 1].surface =
                            CSB_V22_MESH_DOOR_DESTROYED;
                    next->quads[next->quad_count - 1].vertices[2].v = top_uv;
                    next->quads[next->quad_count - 1].vertices[3].v = top_uv;
                    if (cell->door_state == 5)
                        align_last_destroyed_door_back(next);
                } else {
                    float center = (near_z + far_z) * 0.5f;
                    const float front[4][3] = {
                        {left, bottom, center}, {right, bottom, center},
                        {right, 1, center}, {left, 1, center}
                    };
                    const float back[4][3] = {
                        {right, bottom, center}, {left, bottom, center},
                        {left, 1, center}, {right, 1, center}
                    };
                    const float n_front[3] = {0, 0, 1};
                    const float n_back[3] = {0, 0, -1};
                    add_quad(next, square, CSB_V22_MESH_DOOR, n_front, front);
                    if (cell->door_state == 5)
                        next->quads[next->quad_count - 1].surface =
                            CSB_V22_MESH_DOOR_DESTROYED;
                    next->quads[next->quad_count - 1].vertices[2].v = top_uv;
                    next->quads[next->quad_count - 1].vertices[3].v = top_uv;
                    add_quad(next, square, CSB_V22_MESH_DOOR, n_back, back);
                    if (cell->door_state == 5)
                        next->quads[next->quad_count - 1].surface =
                            CSB_V22_MESH_DOOR_DESTROYED;
                    next->quads[next->quad_count - 1].vertices[2].v = top_uv;
                    next->quads[next->quad_count - 1].vertices[3].v = top_uv;
                    if (cell->door_state == 5)
                        align_last_destroyed_door_back(next);
                }
                }
            }
        } else if (geometry_type == 3) {
            /* ReDMCSB DUNGEON.C F0172:2693-2696 chooses side or front
             * stairs from the orientation bit and reads the up bit (0x04).
             * The four treads and their slope are V2.2 geometry. */
            int step;
            int side = ((cell->raw_square >> 3) & 1) ==
                (party_direction & 1);
            float previous = 0.0f;
            float sign = (cell->raw_square & 4) ? 1.0f : -1.0f;
            if (!side && sign > 0 && cell->local.depth == 1 &&
                (cell->local.lateral == -1 || cell->local.lateral == 1)) {
                add_up_front_edge(next, square, cell->local.lateral);
            } else if (!side && sign < 0 && cell->local.depth == 1 &&
                (cell->local.lateral == -1 || cell->local.lateral == 1)) {
                add_down_front_edge(next, square, cell->local.lateral);
            } else if (side && cell->local.depth == 0 &&
                (cell->local.lateral == -1 || cell->local.lateral == 1)) {
                /* DUNVIEW.C F0125/F0126 select G125 in C832/C833.
                 * Its 16x13 timber end lies at the inner edge of D0L/R.
                 * Fit a solid beam to native x=208..223, y=73..85. */
                const float floor[4][3] = {
                    {left,0,near_z},{right,0,near_z},
                    {right,0,far_z},{left,0,far_z}
                };
                const float up[3] = {0,1,0};
                float x = cell->local.lateral > 0 ? left : right;
                const float start[3] = {x,0.4336f,-0.20f};
                const float end[3] = {x,0.466f,-0.05f};
                add_quad(next, square, CSB_V22_MESH_FLOOR, up, floor);
                map_last_floor_piece(next, left, near_z);
                add_stair_timber(next, square, start, end, 0.012f, 0.045f, 0);
            } else if (side && cell->local.depth == 0 &&
                cell->local.lateral == 0) {
                /* DUNVIEW.C F0127 has no side-stair bitmap case in D0C.
                 * The occupied square retains the floor drawn by F0098. */
                const float floor[4][3] = {
                    {left,0,near_z},{right,0,near_z},
                    {right,0,far_z},{left,0,far_z}
                };
                const float up[3] = {0,1,0};
                add_quad(next, square, CSB_V22_MESH_FLOOR, up, floor);
                map_last_floor_piece(next, left, near_z);
            } else if (!side && cell->local.depth == 0 &&
                       cell->local.lateral == 0 &&
                       (cell->raw_square & 3) == CSB_V22_CARVED_STAIR) {
                add_carved_landing(next, square, sign > 0);
            } else if (!side && sign > 0 && cell->local.depth == 0 &&
                cell->local.lateral == 0) {
                add_up_landing(next, square);
            } else if (!side && sign < 0 && cell->local.depth == 0 &&
                       cell->local.lateral == 0) {
                add_down_landing(next, square);
            } else if (!side && sign > 0 && cell->local.depth == 1 &&
                       cell->local.lateral == 0) {
                add_up_front_d1(next, square, 1);
            } else if (!side && sign > 0 &&
                       (cell->local.depth == 2 || cell->local.depth == 3) &&
                       cell->local.lateral == 0) {
                add_up_front_distant(next, square, cell->local.depth);
            } else if (side &&
                       (cell->local.depth == 1 || cell->local.depth == 2) &&
                       (cell->local.lateral == -1 || cell->local.lateral == 1)) {
                add_side_stair_rail(next, square, cell->local.lateral,
                                    cell->local.depth, sign > 0);
            } else if (!side && sign < 0 &&
                       (cell->local.depth >= 1 && cell->local.depth <= 3) &&
                       cell->local.lateral == 0) {
                add_down_front(next, square, cell->local.depth, 1);
            } else for (step = 0; step < 4; ++step) {
                float z0 = near_z - (float)step * 0.25f;
                float z1 = z0 - 0.25f;
                float height = sign * (float)(step + 1) * 0.25f;
                if (side) {
                    float x0 = left + (float)step * 0.25f;
                    float x1 = x0 + 0.25f;
                    const float tread[4][3] = {
                        {x0, height, near_z}, {x1, height, near_z},
                        {x1, height, far_z}, {x0, height, far_z}
                    };
                    const float n_tread[3] = {0, 1, 0};
                    add_quad(next, square, CSB_V22_MESH_STAIR_TREAD,
                             n_tread, tread);
                    map_last_floor_piece(next, left, near_z);
                    if (sign > 0) {
                        const float riser[4][3] = {
                            {x0, previous, far_z}, {x0, previous, near_z},
                            {x0, height, near_z}, {x0, height, far_z}
                        };
                        const float n_riser[3] = {-1, 0, 0};
                        add_quad(next, square, CSB_V22_MESH_STAIR_RISER,
                                 n_riser, riser);
                        map_last_stair_riser(next, sign);
                    } else {
                        const float riser[4][3] = {
                            {x0, height, near_z}, {x0, height, far_z},
                            {x0, previous, far_z}, {x0, previous, near_z}
                        };
                        const float n_riser[3] = {1, 0, 0};
                        add_quad(next, square, CSB_V22_MESH_STAIR_RISER,
                                 n_riser, riser);
                        map_last_stair_riser(next, sign);
                    }
                    previous = height;
                    continue;
                }
                const float tread[4][3] = {
                    {left, height, z0}, {right, height, z0},
                    {right, height, z1}, {left, height, z1}
                };
                const float n_tread[3] = {0, 1, 0};
                add_quad(next, square, CSB_V22_MESH_STAIR_TREAD,
                         n_tread, tread);
                map_last_floor_piece(next, left, near_z);
                if (sign > 0) {
                    const float riser[4][3] = {
                        {left, previous, z0}, {right, previous, z0},
                        {right, height, z0}, {left, height, z0}
                    };
                    const float n_riser[3] = {0, 0, 1};
                    add_quad(next, square, CSB_V22_MESH_STAIR_RISER,
                             n_riser, riser);
                    map_last_stair_riser(next, sign);
                } else {
                    const float riser[4][3] = {
                        {right, height, z0}, {left, height, z0},
                        {left, previous, z0}, {right, previous, z0}
                    };
                    const float n_riser[3] = {0, 0, -1};
                    add_quad(next, square, CSB_V22_MESH_STAIR_RISER,
                             n_riser, riser);
                    map_last_stair_riser(next, sign);
                }
                previous = height;
            }
            /* ReDMCSB DUNVIEW.C F0098:2962-3017 draws the ceiling
             * before stair bitmaps. Keep a downward-facing ceiling in
             * stair cells as well as the interpreted stepped geometry. */
            {
                const float ceiling[4][3] = {
                    {left, 1, far_z}, {right, 1, far_z},
                    {right, 1, near_z}, {left, 1, near_z}
                };
                const float down[3] = {0, -1, 0};
                if (!side && sign > 0 && cell->local.depth == 1 &&
                    cell->local.lateral == 0) {
                    /* The F31 D1C stair painting covers the ceiling at the
                     * stair opening. Keep the two narrow side returns. */
                    for (int edge = 0; edge < 2; ++edge) {
                        float l = edge ? 0.4f : -0.5f;
                        float r = edge ? 0.5f : -0.4f;
                        const float strip[4][3] = {
                            {l,1,far_z},{r,1,far_z},{r,1,near_z},{l,1,near_z}
                        };
                        add_quad(next, square, CSB_V22_MESH_CEILING, down, strip);
                        map_last_floor_piece(next, -0.5f, near_z);
                        /* Returns above the opening hide the void beside
                         * the upper riser when seen from below. */
                        float x = edge ? 0.4f : -0.4f;
                        const float normal[3] = {edge ? -1.0f : 1.0f,0,0};
                        float wall[4][3] = {
                            {x,1,near_z},{x,1,far_z},
                            {x,1.1374f,far_z},{x,1.1374f,near_z}
                        };
                        if (edge) {
                            for (int axis = 0; axis < 3; ++axis) {
                                float swap = wall[1][axis];
                                wall[1][axis] = wall[3][axis];
                                wall[3][axis] = swap;
                            }
                        }
                        add_quad(next, square, CSB_V22_MESH_WALL, normal,
                                 (const float (*)[3])wall);
                        for (int v = 0; v < 4; ++v) {
                            CSB_V22_MeshVertex *vertex =
                                &next->quads[next->quad_count - 1].vertices[v];
                            vertex->u = near_z - vertex->z;
                            vertex->v = vertex->y - 1.0f;
                        }
                    }
                } else add_quad(next, square, CSB_V22_MESH_CEILING, down, ceiling);
            }
        } else {
            return 0;
        }
    return 1;
}

/* Internal standalone adapter for modern cells without a source view ID.
 * A single-cell scratch mesh bounds door extrusion independently. */
int csb_v22_scene_mesh_build_cell(const CSB_V22_SnapshotCell *cell,
                                 int party_direction, CSB_V22_SceneMesh *output)
{
    CSB_V22_SceneMesh next;
    if (!cell || !output || party_direction < 0 || party_direction > 3 ||
        cell->local.depth < 0 || cell->local.depth > 4 ||
        cell->local.lateral < -16 || cell->local.lateral > 16) return 0;
    memset(&next, 0, sizeof(next));
    if (!emit_cell(&next, cell, party_direction, 0) ||
        !give_door_panels_depth(&next)) return 0;
    *output = next;
    return 1;
}

int csb_v22_scene_mesh_build(const CSB_V22_SceneSnapshot *snapshot,
                              CSB_V22_SceneMesh *output)
{
    CSB_V22_SceneMesh next;
    if (!snapshot || !output) return 0;
    memset(&next, 0, sizeof(next));
    for (int square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        const CSB_V22_SnapshotCell *cell = &snapshot->cells[square];
        CSB_V22_SceneCell expected;
        if (!csb_v22_scene_cell_from_pc34_view_square(square, &expected) ||
            cell->local.depth != expected.depth ||
            cell->local.lateral != expected.lateral ||
            !emit_cell(&next, cell, snapshot->party_direction, square)) return 0;
    }
    if (!give_door_panels_depth(&next)) return 0;
    *output = next;
    return 1;
}
