/* Emit projected cold-boot terrain quads for comparison with the Ymir trace.
 * The Python test authenticates all inputs before invoking this helper. */
#include "nexus_v1_title_scene_transforms.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_scene_screen.h"

#include <stdio.h>
#include <stdlib.h>

static uint8_t *load_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    long length;
    uint8_t *bytes;
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET)) { fclose(file); return NULL; }
    bytes = malloc((size_t)length);
    if (!bytes || fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes); fclose(file); return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

int main(int argc, char **argv)
{
    size_t nr = 0, nd = 0, nm = 0, count = 0;
    uint8_t *ram = NULL, *dgn = NULL, *dm = NULL;
    Nexus_V1_SceneCamera camera;
    Nexus_V1_TitleSceneTransform nodes[128];
    Nexus_V1_GridVertex vertices[484];
    Nexus_V1_GridFace faces[121];
    Nexus_V1_SceneScreenVertex screen[484];
    int32_t parent[12];
    int result = 1;
    if (argc != 4) return 2;
    ram = load_file(argv[1], &nr);
    dgn = load_file(argv[2], &nd);
    dm = load_file(argv[3], &nm);
    if (!ram || !dgn || !dm || nr < 0x970a0U) goto done;
    nexus_v1_scene_initial_parent(parent);
    if (!nexus_v1_scene_camera_decode(ram + 0x9707c, nr - 0x9707c, &camera) ||
        !nexus_v1_title_scene_transforms(dgn, nd, 29, 47, 5, &camera, dm, nm,
                                         parent, parent, nodes, 128, &count) ||
        !count || !nexus_v1_grid_geometry(dgn, nd, 24, 42, 11, 11,
                                          vertices, 484, faces, 121)) goto done;
    for (size_t i = 0; i < 484; ++i) {
        int32_t point[3] = {vertices[i].x, vertices[i].y, vertices[i].z};
        if (!nexus_v1_scene_screen_vertex(nodes[0].view, point,
                -0x140000, -0x1999, -0x3e800, -0x3e800, 256, 256, &screen[i]))
            goto done;
    }
    for (size_t i = 0; i < 121; ++i) {
        printf("%zu", i);
        for (unsigned j = 0; j < 4; ++j) {
            const Nexus_V1_SceneScreenVertex *p = &screen[faces[i].vertex[j]];
            printf(",%d,%d", p->screen_written == 3 ? (int16_t)p->screen[0] : 9999,
                   p->screen_written == 3 ? (int16_t)p->screen[1] : 9999);
        }
        printf("\n");
    }
    result = ferror(stdout) ? 1 : 0;
done:
    free(dm); free(dgn); free(ram);
    return result;
}
