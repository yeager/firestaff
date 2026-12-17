#include "theron_v1_scene_square_dispatch.h"
#include "theron_v1_scene_tile_setup.h"

#define DISPATCH_TAG UINT32_C(0x53514431)

bool theron_v1_scene_square_dispatch_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneSquareDispatchSource *out)
{
    TheronV1SceneTileSetupSource source;
    if (!out || !theron_v1_scene_tile_setup_read(track,size,md5,&source))
        return false;
    *out=(TheronV1SceneSquareDispatchSource){source.jp,DISPATCH_TAG};
    return true;
}

bool theron_v1_scene_square_dispatch(const TheronV1SceneSquareDispatchSource *s,
    const TheronV1SceneSquareScanResult *scan,uint8_t *ram,size_t size,
    bool decimal,uint16_t *next)
{
    if (!s || s->tag!=DISPATCH_TAG || !scan || !ram || size<8192u ||
        !next || decimal) return false;
    unsigned family=scan->x&0xe0u, low=scan->x&0x1fu, dir=ram[0x3f];
    uint16_t shift=s->jp ? 0u : 2u;
    if (scan->next_pc!=(uint16_t)((family ? 0x5629u : 0x555au)+shift) ||
        ram[0x47]!=family || ram[0x48]!=low ||
        ram[0xb9]!=(((scan->x>>3)^dir)&1u)) return false;
    uint16_t pc;
    if (!family) {
        /* $555A..$55B1 selects three unshifted directional bits. */
        static const uint8_t bits[4][3]={{1,2,4},{8,1,2},{4,8,1},{2,4,8}};
        unsigned d=dir<3u ? dir : 3u;
        ram[0xb6]=low&bits[d][0];
        ram[0xb7]=low&bits[d][1];
        ram[0xb8]=low&bits[d][2];
        ram[0x7ab]=0; ram[0xbb]=0;
        pc=0x55b1;
    } else {
        /* $5629..$5705 dispatches by the upper three tile bits. */
        switch (family) {
        case 0x40:
            if (low&8u) ram[0xba]=low&1u;
            else { ram[0x47]=0x20; ram[0xba]=1; }
            pc=0x568d; break;
        case 0xc0:
            if (!(low&4u)) {
                ram[0x47]=0;
                ram[0xb6]=ram[0xb7]=ram[0xb8]=low&8u;
                ram[0xbb]=1; pc=0x55b1;
            } else {
                ram[0x47]=0x20;
                if (low&8u) pc=0x5678;
                else { ram[0xba]=1; pc=0x568d; }
            }
            break;
        case 0x20:
            if (low&8u) pc=0x5678;
            else { ram[0xba]=1; pc=0x568d; }
            break;
        case 0xa0: pc=0x568d; break;
        case 0x60:
            ram[0x47]=ram[0xb9] ? 0xf3 : 0xf2;
            ram[0xba]=0; pc=0x56ed; break;
        case 0x80:
            if (ram[0xb9]) pc=0x56d1;
            else { ram[0x47]=0xf0; ram[0xba]=1; pc=0x56ed; }
            break;
        default: pc=0x5705; break;
        }
    }
    *next=(uint16_t)(pc+shift); return true;
}
