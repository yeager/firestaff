#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_bob_creature.h"
#include "csb_v22_actor_packet.h"
#include "csb_v22_creature_motion.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *read_media(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    unsigned char *data = NULL;
    long n;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) > 0 &&
        n <= 16 * 1024 * 1024 && fseek(f, 0, SEEK_SET) == 0 &&
        (data = malloc((size_t)n))) {
        if (fread(data, 1, (size_t)n, f) != (size_t)n) {
            free(data); data = NULL;
        } else *size = (size_t)n;
    }
    fclose(f);
    return data;
}

/* Test the projected triangles, independently of texture alpha. */
static int covers(const CSB_V22_MummyMesh *mesh, float u, float v)
{
    for (int q = 0; q < mesh->quad_count; ++q) {
        const CSB_V22_MummyMeshVertex *p = mesh->quads[q].vertices;
        for (int k = 1; k <= 2; ++k) {
            const CSB_V22_MummyMeshVertex *t[] = {p, p+k, p+k+1};
            int pos = 0, neg = 0;
            for (int e = 0; e < 3; ++e) {
                const CSB_V22_MummyMeshVertex *a = t[e], *b = t[(e+1)%3];
                float s = (b->u-a->u)*(v-a->v) - (b->v-a->v)*(u-a->u);
                pos += s > 0; neg += s < 0;
            }
            if (pos == 3 || neg == 3) return 1;
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    size_t gs = 0, es = 0;
    unsigned char *g, *e, palette[256][3];
    unsigned char source[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    unsigned char atlas[CSB_V22_BOB_TEXTURE_BYTES];
    CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
    CSB_V22_ActorPacket *packet = malloc(sizeof(*packet));
    float *motion = NULL;
    int ok = 0;
    if (argc != 3 || !mesh || !packet) return 1;
    g = read_media(argv[1], &gs); e = read_media(argv[2], &es);
    if (!g || !e) { free(g); free(e); free(mesh); free(packet); return 77; }
    if (!csb_v22_fmtowns_base_palette_rgb6(e, es, 0, palette)) goto done;
    for (int aspect = 0; aspect < 4; ++aspect) {
        int w, h, visible = 0, covered = 0;
        if (!csb_v22_fmtowns_zytaz_aspect_build(g, gs, palette, aspect,
                source, sizeof(source), &w, &h)) goto done;
        /* G649 is an empty source placeholder, never a rear model. */
        if (aspect == 2) {
            for (int i = 0; i < w*h; ++i) visible += source[4*i+3] != 0;
            if (visible) goto done;
            continue;
        }
        if (w != (aspect == 1 ? 61 : 64) || h != 83) goto done;
        for (int mirror = 0; mirror <= 1; ++mirror) {
            int dir = aspect == 1 ? (mirror ? 3 : 1) : 2;
            if (!csb_v22_bob_creature_build(19, dir, aspect == 3, palette,
                    atlas, sizeof(atlas), source, w, h, mirror, mesh)) goto done;
            if (!mirror) {
                visible = covered = 0;
                for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
                    const unsigned char *s = source + (y*w+x)*4;
                    const unsigned char *a = atlas + ((y+6)*144 + 72-w+2*x)*4;
                    if ((s[3] && memcmp(s, a, 4)) || (!s[3] && a[3]) || memcmp(a, a+4, 4)) goto done;
                    if (!s[3]) continue;
                    ++visible;
                    covered += covers(mesh, (72-w+2*x+1)/144.0f,
                                      (6+y+0.5f)/96.0f);
                }
                printf("C19 G%d source pixels covered %d/%d\n", 647+aspect, covered, visible);
                /* The side hood must cover all 16 left-edge reference samples. */
                if (aspect == 1) {
                    static const int edge[][2] = {{13,11},{12,13},{11,15},{10,17},
                        {10,19},{9,20},{9,22},{8,23},{7,26},{6,27},{6,28},
                        {5,29},{4,30},{3,32},{2,33},{1,36}};
                    for (size_t i = 0; i < sizeof(edge)/sizeof(edge[0]); ++i) {
                        int x = edge[i][0], y = edge[i][1];
                        if (!source[(y*w+x)*4+3] ||
                            !covers(mesh, (72-w+2*x+1)/144.0f, (6+y+0.5f)/96.0f))
                            goto done;
                    }
                }
            }
            if (!csb_v22_actor_packet_from_mummy(mesh, 0, 0, packet)) goto done;
            size_t n = packet->vertex_count;
            const float *bind = csb_v22_actor_packet_vertices(packet);
            free(motion); motion = malloc(n*8*sizeof(float));
            if (!motion) goto done;
            const float origin[3] = {0,0,0};
            for (int state = 0; state < 3; ++state) {
                float displacement = 0;
                if (csb_v22_creature_motion_copy(motion, bind, n,
                        origin, 19, dir, state, 1, 3) != 1) goto done;
                for (size_t i = 0; i < n; ++i) {
                    const float *p = motion + i*8;
                    float norm = p[5]*p[5]+p[6]*p[6]+p[7]*p[7];
                    for (int c = 0; c < 3; ++c)
                        displacement += fabsf(p[c] - bind[i*8+c]);
                    if (!isfinite(norm) || fabsf(norm-1) > 0.002f ||
                        p[3] != bind[i*8+3] ||
                        p[4] != bind[i*8+4]) goto done;
                }
                if (!isfinite(displacement) || displacement < 0.001f) goto done;
            }
        }
    }
    ok = 1;
done:
    free(motion); free(packet); free(mesh); free(g); free(e);
    return ok ? 0 : 1;
}
