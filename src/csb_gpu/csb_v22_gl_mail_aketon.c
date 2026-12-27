#include "csb_v22_mail_aketon.h"

#include <math.h>

typedef struct { float x, y, z; } MailPoint;

/* Bob coordinates are exported in native pixels with Y up. */
#include "csb_v22_mail_aketon_mesh.inc"

int csb_v22_mail_aketon_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(mail_aketon_faces)/sizeof(mail_aketon_faces[0]);
    const float unit = 0.9f/82.0f;
    if (!vertices || !vertex_count || capacity < faces*24u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        const MailPoint p[] = {
            mail_aketon_points[mail_aketon_faces[i].a],
            mail_aketon_points[mail_aketon_faces[i].b],
            mail_aketon_points[mail_aketon_faces[i].c]
        };
        float a[3] = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        float b[3] = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float n[3] = {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],
                      a[0]*b[1]-a[1]*b[0]};
        float length = sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if (!(length > 0) || !isfinite(length)) return 0;
        for (int c = 0; c < 3; ++c) {
            float *v = vertices + i*24u + c*8u;
            float ax = fabsf(n[0]), ay = fabsf(n[1]), az = fabsf(n[2]);
            float u = ax > ay && ax > az ? p[c].z : p[c].x;
            float t = ay >= ax && ay >= az ? p[c].z : p[c].y - 1;
            v[0] = p[c].x*unit; v[1] = p[c].y*unit; v[2] = p[c].z*unit;
            v[3] = 0.02f + 0.96f*fminf(1,fmaxf(0,(u+30)/60));
            v[4] = 0.02f + 0.96f*fminf(1,fmaxf(0,(t+12)/24));
            v[5] = n[0]/length; v[6] = n[1]/length; v[7] = n[2]/length;
        }
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:182-187 and DUNVIEW.C G0209:1423-1508
 * select the common G518 aspect for the mail family. F0115:4854-4860
 * selects its native floor image. The ring relief interprets that aspect. */
static float mail_link_height(float x, float y)
{
    float best = 0;
    int row = (int)floorf(y / 6.0f);
    for (int j = row-1; j <= row+1; ++j) {
        float cy = (j+0.5f)*6.0f;
        float offset = (j & 1) ? 4.0f : 0.0f;
        float dx = x-offset;
        dx -= 8.0f*floorf(dx/8.0f+0.5f);
        float dy = y-cy;
        float radius = sqrtf(dx*dx/13.7f + dy*dy/6.8f);
        float distance = (radius-1.0f)*2.6f;
        float height = expf(-2.8f*distance*distance);
        best = fmaxf(best, height);
    }
    return best;
}

int csb_v22_mail_aketon_textures(const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity)
{
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        float h = mail_link_height(x, y);
        float nx = (mail_link_height(x-0.5f,y)-mail_link_height(x+0.5f,y))*0.85f;
        float ny = (mail_link_height(x,y-0.5f)-mail_link_height(x,y+0.5f))*0.85f;
        float length = sqrtf(nx*nx+ny*ny+1.0f);
        for (int c = 0; c < 3; ++c) {
            float value = 0.70f*palette[13][c] + 0.30f*palette[15][c];
            color[i+c] = (uint8_t)(value*(0.62f+0.38f*h)*255.0f/63.0f+0.5f);
        }
        color[i+3] = 255;
        detail[i] = (uint8_t)((nx/length*0.5f+0.5f)*255+0.5f);
        detail[i+1] = (uint8_t)((ny/length*0.5f+0.5f)*255+0.5f);
        detail[i+2] = (uint8_t)((1.0f/length*0.5f+0.5f)*255+0.5f);
        detail[i+3] = (uint8_t)(155.0f-60.0f*h);
    }
    return 1;
}
