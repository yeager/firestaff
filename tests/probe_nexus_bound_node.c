#include "nexus_v1_scene_project_bound_node.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *read_file(const char *name, int *size)
{
    FILE *f = fopen(name, "rb");
    long length;
    unsigned char *data;
    if (!f || fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        length > 2147483647L || fseek(f, 0, SEEK_SET)) return NULL;
    data = malloc((size_t)length);
    if (!data || fread(data, 1, (size_t)length, f) != (size_t)length) return NULL;
    fclose(f);
    *size = (int)length;
    return data;
}

int main(int argc, char **argv)
{
    static Nexus_V1_Level level;
    int32_t direction[3] = {0,0,0};
    unsigned char *ram, *dgn;
    int ram_size, dgn_size, total = 0, accepted = 0, faces = 0;
    Nexus_V1_SceneNodeProjectionBuffers b = {0};
    Nexus_V1_SceneTransform node;
    Nexus_V1_DgnStructure3MeshEntryReceipt receipt;
    FILE *nodes;
    int level_index;
    if (argc != 4) return 2;
    level_index = atoi(argv[3]);
    if (level_index < 0 || level_index > 15) return 2;
    ram = read_file(argv[1], &ram_size);
    dgn = read_file(argv[2], &dgn_size);
    nodes = stdin;
    if (!ram || !dgn || !nodes || nexus_v1_level_load(&level, dgn, dgn_size, level_index)) return 3;
    b.vertex_capacity = b.face_capacity = b.normal_capacity = 65536;
    b.projected_vertex_capacity = b.projected_face_capacity = 65536;
    b.vertices = calloc(65536, sizeof(*b.vertices));
    b.normals = calloc(65536, sizeof(*b.normals));
    b.faces = calloc(65536, sizeof(*b.faces));
    b.camera = calloc(65536, sizeof(*b.camera));
    b.screen = calloc(65536, sizeof(*b.screen));
    b.masks = calloc(65536, sizeof(*b.masks));
    b.flags = calloc(65536, sizeof(*b.flags));
    if (!b.vertices || !b.normals || !b.faces || !b.camera || !b.screen || !b.masks || !b.flags) return 4;
    while (fscanf(nodes, "%u %u", &node.address, &node.mesh_address) == 2) {
        int i;
        for (i = 0; i < 12; ++i) if (fscanf(nodes, "%d", &node.matrix[i]) != 1) return 5;
        ++total;
        memset(b.camera, 0, 65536 * sizeof(*b.camera));
        memset(b.screen, 0, 65536 * sizeof(*b.screen));
        if (nexus_v1_scene_project_bound_node(&node, ram, (size_t)ram_size, 0x06000000,
                0x060d0564, &level, dgn, dgn_size, direction, -0x140000, -0x1999,
                -0x3e800, -0x3e800, 256, 256, &b, &receipt)) {
            /* The source-entry path must reproduce the bound-node projection
             * without consulting captured mesh memory. */
            size_t nv = (size_t)receipt.vertex_count, nf = (size_t)receipt.face_count;
            size_t camera_bytes = nv * sizeof(*b.camera);
            size_t screen_bytes = nv * sizeof(*b.screen);
            size_t mask_bytes = nv * sizeof(*b.masks);
            size_t flag_bytes = nf * sizeof(*b.flags);
            unsigned char *camera_copy = malloc(camera_bytes);
            unsigned char *screen_copy = malloc(screen_bytes);
            unsigned char *mask_copy = malloc(mask_bytes);
            unsigned char *flag_copy = malloc(flag_bytes);
            Nexus_V1_DgnStructure3MeshEntryReceipt direct;
            if (!camera_copy || !screen_copy || !mask_copy || !flag_copy) return 8;
            memcpy(camera_copy, b.camera, camera_bytes);
            memcpy(screen_copy, b.screen, screen_bytes);
            memcpy(mask_copy, b.masks, mask_bytes);
            memcpy(flag_copy, b.flags, flag_bytes);
            memset(b.camera, 0, camera_bytes);
            memset(b.screen, 0, screen_bytes);
            if (!nexus_v1_scene_project_entry(receipt.entry_index, node.matrix,
                    &level, dgn, dgn_size, direction, -0x140000, -0x1999,
                    -0x3e800, -0x3e800, 256, 256, &b, &direct) ||
                direct.entry_index != receipt.entry_index ||
                direct.vertex_count != receipt.vertex_count ||
                direct.face_count != receipt.face_count ||
                memcmp(camera_copy, b.camera, camera_bytes) ||
                memcmp(screen_copy, b.screen, screen_bytes) ||
                memcmp(mask_copy, b.masks, mask_bytes) ||
                memcmp(flag_copy, b.flags, flag_bytes)) return 9;
            free(camera_copy); free(screen_copy); free(mask_copy); free(flag_copy);
            ++accepted; faces += receipt.face_count;

        }
    }
    printf("Nodes %d, bound and projected %d, faces %d\n", total, accepted, faces);
    free(b.vertices); free(b.normals); free(b.faces); free(b.camera);
    free(b.screen); free(b.masks); free(b.flags); free(ram); free(dgn);
    return accepted ? 0 : 6;
}
