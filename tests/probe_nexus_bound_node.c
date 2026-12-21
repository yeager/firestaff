#include "nexus_v1_scene_project_bound_node.h"
#include "nexus_v1_scene_projection_workspace.h"
#include "nexus_v1_title_scene_live_binding.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v;
}

static void put32(uint8_t *p, uint32_t v)
{
    put16(p, (uint16_t)(v >> 16)); put16(p + 2, (uint16_t)v);
}

static uint32_t get32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static int check_pair_workspace(const Nexus_V1_SceneTransform *node, const uint8_t *source,
    size_t size, const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], Nexus_V1_SceneNodeProjectionBuffers *b,
    const Nexus_V1_DgnStructure3MeshEntryReceipt *mesh)
{
    const uint32_t base = 0x06000000u;
    size_t nv = (size_t)mesh->vertex_count, nf = (size_t)mesh->face_count;
    size_t camera = 0x10000, screen = camera + nv * 12, flags = screen + nv * 4;
    uint32_t face_address;
    uint8_t *ram, *snapshot;
    Nexus_V1_DgnStructure3MeshEntryReceipt result;
    int ok = 0;
    if (size != 0x100000 || flags + nf * 4 >= 0x50000 || node->mesh_address < base ||
        node->mesh_address - base > size - 24 || !(ram = malloc(size))) return 0;
    snapshot = malloc(size);
    if (!snapshot) { free(ram); return 0; }
    memcpy(ram, source, size);
    memset(ram + camera, 0, flags + nf * 4 - camera);
    memset(ram + 0x100, 0, 0x90);
    face_address = get32(source + (node->mesh_address - base) + 16);
    put32(ram + 0x100, (uint32_t)(nf / 2));
    put32(ram + 0x104, face_address);
    put32(ram + 0x108, base + (uint32_t)flags);
    put32(ram + 0x140, (uint32_t)(nf - nf / 2));
    put32(ram + 0x144, face_address + (uint32_t)(nf / 2 * 12));
    put32(ram + 0x148, base + (uint32_t)(flags + nf / 2 * 4));
    put32(ram + 0x96880 + 40, base + (uint32_t)camera);
    put32(ram + 0x96880 + 44, base + (uint32_t)screen);
    if (!nexus_v1_scene_project_bound_pair_workspace(node, ram, size, 1, base + 0x100, base + 0x140,
            0x060d0564u, level, dgn, dgn_size, direction, -0x140000, -0x1999,
            -0x3e800, -0x3e800, 256, 256, b, &result) || result.entry_index != mesh->entry_index)
        goto done;
    for (size_t i = 0; i < nv; ++i) {
        const uint8_t *p = ram + camera + i * 12;
        if (get32(p) != (uint32_t)b->camera[i].x || get32(p + 4) != (uint32_t)b->camera[i].y ||
            get32(p + 8) != (uint32_t)b->camera[i].z ||
            ram[screen + i * 4] != (uint8_t)(b->screen[i][0] >> 8) ||
            ram[screen + i * 4 + 1] != (uint8_t)b->screen[i][0] ||
            ram[screen + i * 4 + 2] != (uint8_t)(b->screen[i][1] >> 8) ||
            ram[screen + i * 4 + 3] != (uint8_t)b->screen[i][1]) goto done;
    }
    for (size_t i = 0; i < nf; ++i)
        if (get32(ram + flags + i * 4) != b->flags[i]) goto done;
    put32(ram + 0x144, face_address + 2);
    memcpy(snapshot, ram, size);
    if (nexus_v1_scene_project_bound_pair_workspace(node, ram, size, 1, base + 0x100, base + 0x140,
            0x060d0564u, level, dgn, dgn_size, direction, -0x140000, -0x1999,
            -0x3e800, -0x3e800, 256, 256, b, &result) || memcmp(snapshot, ram, size)) goto done;
    ok = 1;
done:
    free(snapshot); free(ram);
    return ok;
}

/* Relocate the renderer workspace independently of the captured source image. */
static int check_workspace(const Nexus_V1_SceneTransform *node, const uint8_t *source,
    size_t size, const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], Nexus_V1_SceneNodeProjectionBuffers *b,
    const Nexus_V1_DgnStructure3MeshEntryReceipt *mesh)
{
    const uint32_t base = 0x06000000u;
    size_t nv = (size_t)mesh->vertex_count, nf = (size_t)mesh->face_count;
    size_t camera = 0x1000, screen = camera + nv * 12, flags = screen + nv * 4;
    size_t faces = flags + nf * 4;
    Nexus_V1_DgnStructure3MeshEntryReceipt result;
    uint8_t *ram, *snapshot = NULL;
    int ok = 0;
    if (faces + nf * 12 >= 0x96880 || !(ram = calloc(1, 0x100000))) return 0;
    put32(ram + 0x100, (uint32_t)nf);
    put32(ram + 0x104, base + (uint32_t)faces);
    put32(ram + 0x108, base + (uint32_t)flags);
    put32(ram + 0x96880 + 40, base + (uint32_t)camera);
    put32(ram + 0x96880 + 44, base + (uint32_t)screen);
    for (size_t i = 0; i < nf; ++i)
        for (unsigned j = 0; j < 4; ++j)
            put16(ram + faces + i * 12 + j * 2, b->faces[i].vertex_indexes[j]);
    if (!nexus_v1_scene_project_bound_workspace(node, source, size, 0x060d0564u,
            level, dgn, dgn_size, ram, 0x100000, 1, base + 0x100, nv, nf,
            direction, -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, b, &result) ||
        result.entry_index != mesh->entry_index) goto done;
    for (size_t i = 0; i < nv; ++i) {
        const uint8_t *p = ram + camera + i * 12;
        if (get32(p) != (uint32_t)b->camera[i].x || get32(p + 4) != (uint32_t)b->camera[i].y ||
            get32(p + 8) != (uint32_t)b->camera[i].z ||
            ram[screen + i * 4] != (uint8_t)(b->screen[i][0] >> 8) ||
            ram[screen + i * 4 + 1] != (uint8_t)b->screen[i][0] ||
            ram[screen + i * 4 + 2] != (uint8_t)(b->screen[i][1] >> 8) ||
            ram[screen + i * 4 + 3] != (uint8_t)b->screen[i][1]) goto done;
    }
    for (size_t i = 0; i < nf; ++i)
        if (get32(ram + flags + i * 4) != b->flags[i]) goto done;
    snapshot = malloc(0x100000);
    if (!snapshot) goto done;
    /* A different face index must reject the entire write-back. */
    ram[faces] ^= 1u;
    memcpy(snapshot, ram, 0x100000);
    if (nexus_v1_scene_project_bound_workspace(node, source, size, 0x060d0564u,
            level, dgn, dgn_size, ram, 0x100000, 1, base + 0x100, nv, nf,
            direction, -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, b, &result) ||
        memcmp(snapshot, ram, 0x100000)) goto done;
    ok = 1;
done:
    free(snapshot);
    free(ram);
    return ok;
}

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
    {
        Nexus_V1_TitleSceneNode graph[256];
        uint32_t addresses[256];
        size_t count;
        if (!nexus_v1_title_scene_graph(dgn, (size_t)dgn_size, 32, 31, 5, graph, 256, &count) ||
            !nexus_v1_title_scene_bind_live_nodes(graph, count, ram, (size_t)ram_size, 1,
                0x06049b10u, 0x060d0564u, &level, dgn, dgn_size, addresses, 256)) return 12;
        graph[1].placement.position[0] ^= 1;
        memset(addresses, 0x5a, sizeof(addresses));
        if (nexus_v1_title_scene_bind_live_nodes(graph, count, ram, (size_t)ram_size, 1,
                0x06049b10u, 0x060d0564u, &level, dgn, dgn_size, addresses, 256)) return 13;
        for (size_t j = 0; j < 256; ++j) if (addresses[j] != 0x5a5a5a5au) return 14;
    }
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
            if (!check_pair_workspace(&node, ram, (size_t)ram_size, &level, dgn, dgn_size,
                    direction, &b, &receipt) ||
                memcmp(camera_copy, b.camera, camera_bytes) ||
                memcmp(screen_copy, b.screen, screen_bytes) ||
                memcmp(mask_copy, b.masks, mask_bytes) || memcmp(flag_copy, b.flags, flag_bytes)) return 11;
            if (!check_workspace(&node, ram, (size_t)ram_size, &level, dgn, dgn_size,
                    direction, &b, &receipt) ||
                memcmp(camera_copy, b.camera, camera_bytes) ||
                memcmp(screen_copy, b.screen, screen_bytes) ||
                memcmp(mask_copy, b.masks, mask_bytes) || memcmp(flag_copy, b.flags, flag_bytes)) return 10;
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
