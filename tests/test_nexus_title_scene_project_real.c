#include "nexus_v1_title_scene_project.h"
#include "nexus_v1_scene_project_bound_node.h"
#include "nexus_v1_fixed_projection.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CAP = 8192 };
typedef struct {
    Nexus_V1_DgnStructure3Vector vertices[CAP], normals[CAP], camera[CAP];
    Nexus_V1_DgnStructure3Face faces[CAP];
    uint16_t screen[CAP][2];
    unsigned masks[CAP];
    uint32_t flags[CAP];
} Workspace;

static void bind_workspace(Workspace *w, Nexus_V1_SceneNodeProjectionBuffers *b)
{
    b->vertices = w->vertices; b->normals = w->normals; b->faces = w->faces;
    b->camera = w->camera; b->screen = w->screen; b->masks = w->masks; b->flags = w->flags;
    b->vertex_capacity = b->normal_capacity = b->face_capacity = CAP;
    b->projected_vertex_capacity = b->projected_face_capacity = CAP;
}

static uint8_t *load(const char *path, int *size)
{
    FILE *f = fopen(path, "rb");
    long length;
    uint8_t *data;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        length > 2147483647L || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
    data = malloc((size_t)length);
    if (!data || fread(data, 1, (size_t)length, f) != (size_t)length) {
        free(data); fclose(f); return NULL;
    }
    fclose(f); *size = (int)length;
    return data;
}

static uint32_t longword(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

int main(int argc, char **argv)
{
    static Workspace a, b;
    static Nexus_V1_Level level;
    Nexus_V1_SceneNodeProjectionBuffers ba, bb;
    Nexus_V1_TitleSceneNode nodes[128];
    Nexus_V1_TitleSceneTransform transformed[128];
    Nexus_V1_SceneCamera camera;
    Nexus_V1_SceneTransform captured[62];
    int32_t view[12], reference_view[12];
    Nexus_V1_DgnStructure3MeshEntryReceipt ra, rb;
    const int32_t parent[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const int32_t direction[3] = {0,0,0};
    uint8_t *ram, *dgn, *dm;
    int ram_size, dgn_size, dm_size;
    size_t count, i, projected = 0;
    if (argc != 4) return 2;
    ram = load(argv[1], &ram_size); dgn = load(argv[2], &dgn_size);
    dm = load(argv[3], &dm_size);
    if (!ram || !dgn || !dm || ram_size != 1048576 ||
        nexus_v1_level_load(&level, dgn, dgn_size, 0) ||
        !nexus_v1_title_scene_graph(dgn, (size_t)dgn_size, 32, 31, 5,
                                    nodes, 128, &count) || count != 61) return 3;
    if (!nexus_v1_scene_camera_decode(ram + 0x9707c, (size_t)ram_size - 0x9707c, &camera) ||
        !nexus_v1_scene_camera_transform(&camera, dm, (size_t)dm_size, parent, view) ||
        !nexus_v1_title_scene_transforms(dgn, (size_t)dgn_size, 32, 31, 5,
            &camera, dm, (size_t)dm_size, parent, parent, transformed, 128, &count))
        return 10;
    if (!nexus_v1_scene_node_transforms(ram, (size_t)ram_size, 0x06000000, 0x06049b10,
            dm, (size_t)dm_size, parent, captured, 62, &count) || count != 62) return 13;
    count = 61;
    bind_workspace(&a, &ba); bind_workspace(&b, &bb);
    if (nexus_v1_title_scene_project_node(&nodes[0], parent, dm, (size_t)dm_size,
            &level, dgn, dgn_size, direction, -0x140000, -0x1999,
            -0x3e800, -0x3e800, 256, 256, &ba, &ra)) return 4;
    for (i = 1; i + 1 < count; ++i) {
        Nexus_V1_SceneTransform reference = {0};
        size_t nv, nf;
        reference.address = 0x06067634u + (uint32_t)i * 52u;
        if (reference.address - 0x06000000u > (uint32_t)ram_size - 36u) return 5;
        reference.mesh_address = longword(ram + reference.address - 0x06000000u + 24);
        if (!nexus_v1_scene_placement_transform(&nodes[i].placement, dm, (size_t)dm_size,
                                                  parent, reference.matrix)) return 6;
        memset(a.camera, 0, sizeof(a.camera)); memset(a.screen, 0, sizeof(a.screen));
        memset(b.camera, 0, sizeof(b.camera)); memset(b.screen, 0, sizeof(b.screen));
        if (!nexus_v1_title_scene_project_node(&nodes[i], parent, dm, (size_t)dm_size,
                &level, dgn, dgn_size, direction, -0x140000, -0x1999,
                -0x3e800, -0x3e800, 256, 256, &ba, &ra) ||
            !nexus_v1_scene_project_bound_node(&reference, ram, (size_t)ram_size,
                0x06000000, 0x060d0564, &level, dgn, dgn_size, direction,
                -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, &bb, &rb) ||
            ra.entry_index != rb.entry_index || ra.vertex_count != rb.vertex_count ||
            ra.face_count != rb.face_count) return 7;
        nv = (size_t)ra.vertex_count; nf = (size_t)ra.face_count;
        if (nv > CAP || nf > CAP ||
            memcmp(a.camera, b.camera, nv * sizeof(*a.camera)) ||
            memcmp(a.screen, b.screen, nv * sizeof(*a.screen)) ||
            memcmp(a.masks, b.masks, nv * sizeof(*a.masks)) ||
            memcmp(a.flags, b.flags, nf * sizeof(*a.flags))) return 8;
        if (!nexus_v1_fixed_compose(view, captured[i + 1].matrix, reference_view)) return 11;
        memset(a.camera, 0, sizeof(a.camera)); memset(a.screen, 0, sizeof(a.screen));
        memset(b.camera, 0, sizeof(b.camera)); memset(b.screen, 0, sizeof(b.screen));
        if (!nexus_v1_title_scene_project_transformed(&transformed[i], &level, dgn, dgn_size,
                direction, -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, &ba, &ra) ||
            !nexus_v1_scene_project_entry((int)nodes[i].mesh_index, reference_view, &level,
                dgn, dgn_size, direction, -0x140000, -0x1999, -0x3e800, -0x3e800,
                256, 256, &bb, &rb) || ra.vertex_count != rb.vertex_count ||
            ra.face_count != rb.face_count ||
            memcmp(a.camera, b.camera, nv * sizeof(*a.camera)) ||
            memcmp(a.screen, b.screen, nv * sizeof(*a.screen)) ||
            memcmp(a.masks, b.masks, nv * sizeof(*a.masks)) ||
            memcmp(a.flags, b.flags, nf * sizeof(*a.flags))) return 12;
        ++projected;
    }
    free(ram); free(dgn); free(dm);
    printf("PASS: %zu source graph nodes reproduce captured-bound projections\n", projected);
    return projected == 59 ? 0 : 9;
}
