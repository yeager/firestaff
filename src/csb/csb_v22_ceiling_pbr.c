#include "csb_v22_ceiling_pbr.h"

#include <math.h>
#include <stdlib.h>

static uint32_t hash(int x, int y)
{
    uint32_t h = (uint32_t)x * UINT32_C(0x9e3779b1) ^
                 (uint32_t)y * UINT32_C(0x85ebca77) ^ UINT32_C(0x31c5b7a9);
    h ^= h >> 16; h *= UINT32_C(0x7feb352d);
    h ^= h >> 15; h *= UINT32_C(0x846ca68b);
    return h ^ (h >> 16);
}

static float sample(int x, int y, int mask)
{
    return (float)(hash(x & mask, y & mask) & 0xffffu) / 65535.0f;
}

static float noise(float x, float y, int period)
{
    int ix = (int)floorf(x), iy = (int)floorf(y), mask = period - 1;
    float u = x - ix, v = y - iy;
    u = u*u*u*(u*(u*6.0f-15.0f)+10.0f);
    v = v*v*v*(v*(v*6.0f-15.0f)+10.0f);
    float a = sample(ix,iy,mask), b = sample(ix+1,iy,mask);
    float c = sample(ix,iy+1,mask), d = sample(ix+1,iy+1,mask);
    return (a+(b-a)*u)*(1.0f-v) + (c+(d-c)*u)*v;
}

static uint8_t byte(float v)
{
    return (uint8_t)(fminf(1.0f, fmaxf(0.0f, v))*255.0f + 0.5f);
}

int csb_v22_ceiling_pbr_build(int size, uint8_t *color, uint8_t *normal,
                              uint8_t *orm, size_t channel_bytes)
{
    float *height;
    size_t pixels;
    if (size < 64 || size > 2048 || (size & (size-1)) ||
        !color || !normal || !orm || color == normal || color == orm ||
        normal == orm) return 0;
    pixels = (size_t)size * size;
    if (channel_bytes < pixels*4u || !(height = malloc(pixels*sizeof(*height))))
        return 0;
    for (int y=0; y<size; ++y) for (int x=0; x<size; ++x) {
        float u = (float)x / size, v = (float)y / size;
        /* Periodic domain warping breaks the grid into irregular rock grain.
         * All octave frequencies are integral so opposite edges join. */
        float wx = (noise(u*4.0f, v*4.0f, 4)-0.5f)*0.065f;
        float wy = (noise(u*4.0f+1.7f, v*4.0f+2.3f, 4)-0.5f)*0.065f;
        float a = u+wx, b = v+wy;
        float broad = noise(a*8.0f,b*8.0f,8);
        float medium = noise(a*32.0f,b*32.0f,32);
        float grain = noise(a*128.0f,b*128.0f,128);
        float fine = noise(u*256.0f,v*256.0f,256);
        /* The 2K map can resolve smaller grains. Rotate the extra octave
         * off the mortar axes. Integer periods keep both seams continuous. */
        if (size == 2048) {
            float grit = noise((u+v)*512.0f,(1.0f+u-v)*512.0f,512);
            fine += 0.30f*(grit-fine);
        }
        float ridge = fabsf(noise(a*16.0f,b*16.0f,16)-0.5f)*2.0f;
        float crack = fmaxf(0.0f, 1.0f-ridge/0.055f) *
                      fminf(1.0f, fmaxf(0.0f, (medium-0.48f)*5.0f));
        height[(size_t)y*size+x] = broad*0.30f + medium*0.21f +
            ridge*0.13f + grain*0.21f + fine*0.15f - crack*0.12f;
    }
    for (int y=0; y<size; ++y) for (int x=0; x<size; ++x) {
        int mask=size-1;
        size_t i=(size_t)y*size+x, p=i*4u;
        float h=height[i];
        float l=height[(size_t)y*size+((x-1)&mask)];
        float r=height[(size_t)y*size+((x+1)&mask)];
        float t=height[(size_t)((y-1)&mask)*size+x];
        float b=height[(size_t)((y+1)&mask)*size+x];
        /* Scale derivatives in UV space to preserve relief across sizes. */
        float nx=(l-r)*size*0.012f, ny=(t-b)*size*0.012f;
        float inv=1.0f/sqrtf(nx*nx+ny*ny+1.0f);
        float shade=0.28f + h*0.46f;
        float cavity=fmaxf(0.0f, (l+r+t+b)*0.25f-h);
        color[p]=byte(shade*1.03f); color[p+1]=byte(shade);
        color[p+2]=byte(shade*0.94f); color[p+3]=255;
        normal[p]=byte(nx*inv*0.5f+0.5f);
        normal[p+1]=byte(ny*inv*0.5f+0.5f);
        normal[p+2]=byte(inv*0.5f+0.5f); normal[p+3]=255;
        orm[p]=byte(fmaxf(0.65f,0.95f-cavity*4.0f));
        orm[p+1]=byte(0.75f+(1.0f-h)*0.19f);
        orm[p+2]=0; orm[p+3]=255;
    }
    free(height);
    return 1;
}
