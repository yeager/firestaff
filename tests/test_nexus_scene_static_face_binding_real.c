#include "nexus_v1_scene_static_face_binding.h"
#include "nexus_v1_scene_material_binding.h"
#include "nexus_v1_dgn_texture_decode.h"
#include <stdio.h>
#include <string.h>

static uint16_t word(const uint8_t *p) { return (uint16_t)((p[0] << 8) | p[1]); }
static uint32_t lng(const uint8_t *p) { return ((uint32_t)word(p) << 16) | word(p+2); }
static int load(const char *path, uint8_t *p, size_t size)
{
    FILE *f = fopen(path, "rb"); int ok;
    if (!f) return 0;
    ok = fread(p, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f); return ok;
}
int main(int argc, char **argv)
{
    static uint8_t ram[1048576], dgn[147456], pixels[504*255*2];
    uint16_t palette[16];
    uint32_t todo[128] = {0x06049b10}, visited[128];
    size_t pending=1, count=0, faces=0, nodes=0;
    uint32_t directory=0x060d0564, base=0x06000000, section;
    if (argc != 3) return 77;
    if (!load(argv[1],ram,sizeof(ram)) || !load(argv[2],dgn,sizeof(dgn))) return 1;
    section = (uint32_t)word(dgn+28)*2048u;
    if (section >= sizeof(dgn) || directory < base ||
        directory-base > sizeof(ram)-4) return 1;
    while (pending) {
        uint32_t a=todo[--pending], n, m, idx, entry, sf, rf, nv, nf, sv, rv;
        uint16_t material_base;
        size_t k;
        if (!a) continue;
        for (k=0;k<count;++k) if (visited[k]==a) return 1;
        if (count>=128 || a<base || a-base>sizeof(ram)-44) return 1;
        visited[count++]=a; n=a-base;
        if (pending+2>128) return 1;
        todo[pending++]=lng(ram+n+28); todo[pending++]=lng(ram+n+32);
        m=lng(ram+n+24);
        for (idx=0;idx<lng(ram+directory-base);++idx)
            if (lng(ram+directory-base+4+idx*4)==m) break;
        if (idx==lng(ram+directory-base)) continue;
        if (m<base || m-base>sizeof(ram)-24 || idx>=lng(dgn+section)) return 1;
        entry=section+lng(dgn+section+4+idx*4);
        if (entry>sizeof(dgn)-24) return 1;
        nv=word(ram+m-base+4); nf=word(ram+m-base+6);
        if (nv!=word(dgn+entry+4) || nf!=word(dgn+entry+6)) return 1;
        rv=lng(ram+m-base+8)-base; rf=lng(ram+m-base+16)-base;
        sv=section+lng(dgn+entry+8); sf=section+lng(dgn+entry+16);
        if (rv>sizeof(ram) || nv>(sizeof(ram)-rv)/12 ||
            rf>sizeof(ram) || nf>(sizeof(ram)-rf)/12 ||
            sv>sizeof(dgn) || nv>(sizeof(dgn)-sv)/12 ||
            sf>sizeof(dgn) || nf>(sizeof(dgn)-sf)/12 ||
            memcmp(ram+rv,dgn+sv,nv*12) ||
            !nexus_v1_scene_material_binding(dgn+sf,nf*12,ram+rf,nf*12,nf,&material_base) ||
            material_base!=0x014c) return 1;
        ++nodes;
        for (k=0;k<nf;++k) {
            const uint8_t *s=dgn+sf+k*12, *r=ram+rf+k*12;
            Nexus_V1_SceneStaticFaceBinding binding;
            Nexus_V1_DgnTextureDecodeReceipt texture;
            if ((word(s+8)&0xc000)!=0x4000 || (word(s+10)&0x0800)) continue;
            if (!nexus_v1_scene_static_face_binding(s,r,material_base,&binding) ||
                nexus_v1_dgn_texture_decode(dgn,sizeof(dgn),binding.source_selector,
                    pixels,sizeof(pixels),palette,16,&texture)!=NEXUS_V1_DGN_TEXTURE_DECODE_OK ||
                binding.runtime_selector!=(uint16_t)(binding.source_selector+material_base))
                return 1;
            if (faces == 0) {
                uint8_t changed[12];
                Nexus_V1_SceneStaticFaceBinding previous = binding;
                memcpy(changed, r, sizeof(changed));
                changed[11] ^= 1;
                if (nexus_v1_scene_static_face_binding(s, changed, material_base, &binding) ||
                    memcmp(&binding, &previous, sizeof(binding))) return 1;
            }
            ++faces;
        }
    }
    printf("PASS: %zu source-bound nodes, %zu static textured faces\n",nodes,faces);
    return nodes==59 && faces==498 ? 0 : 1;
}
