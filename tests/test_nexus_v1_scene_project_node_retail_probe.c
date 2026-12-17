#include "nexus_v1_scene_project_node.h"
#include "nexus_v1_face_visibility.h"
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
    int with_camera = argc == 8 && !strcmp(argv[4], "--camera");
    int vertices_only = with_camera || ((argc == 5 || argc == 8) && !strcmp(argv[4], "--vertices"));
    int with_flags = argc == 8 && vertices_only;
    if (argc != 4 && !vertices_only) return 2;
    if (with_flags) {
        for (int d = 0; d < 3; ++d) {
            char *end;
            long value = strtol(argv[5+d], &end, 0);
            if (*end || value < INT32_MIN || value > INT32_MAX) return 2;
            direction[d] = (int32_t)value;
        }
    }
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
        if (nexus_v1_scene_project_node(&node, ram, (size_t)ram_size, 0x06000000,
                &level, dgn, dgn_size, direction, -0x140000, -0x1999,
                -0x3e800, -0x3e800, 256, 256, &b, &receipt)) {
            ++accepted; faces += receipt.face_count;
            if (with_flags) {
                for (i = 0; i < receipt.face_count; ++i) {
                    int32_t src[3] = {b.normals[i].x, b.normals[i].y, b.normals[i].z}, n[3];
                    if (with_camera && !nexus_v1_face_transform_normal(node.matrix, src, n)) return 7;
                    printf("F %u %u %d %d %u\n", node.address, node.mesh_address,
                           receipt.entry_index, i, b.flags[i]);
                    if (with_camera) printf("N %u %u %d %d %d %d %d\n", node.address, node.mesh_address,
                           receipt.entry_index, i, n[0], n[1], n[2]);
                }
            }
            if (vertices_only) {
                for (i = 0; i < receipt.vertex_count; ++i) {
                    printf("V %u %u %d %d %u %u %u\n", node.address, node.mesh_address,
                           receipt.entry_index, i, b.masks[i], b.screen[i][0], b.screen[i][1]);
                    if (with_camera) printf("C %u %u %d %d %d %d %d\n",
                        node.address, node.mesh_address, receipt.entry_index, i,
                        b.camera[i].x, b.camera[i].y, b.camera[i].z);
                }
            }
        }
    }
    if (vertices_only)
        fprintf(stderr, "Nodes %d, uniquely bound and projected %d, faces %d\n", total, accepted, faces);
    else
        printf("Nodes %d, uniquely bound and projected %d, faces %d\n", total, accepted, faces);
    free(b.vertices); free(b.normals); free(b.faces); free(b.camera);
    free(b.screen); free(b.masks); free(b.flags); free(ram); free(dgn);
    return accepted ? 0 : 6;
}
