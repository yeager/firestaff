#include "nexus_v1_scene_vram_pool.h"
#define BASE UINT32_C(0x25c00000)
#define SIZE UINT32_C(0x80000)
static uint16_t r16(const uint8_t *p) { return (uint16_t)((p[0]<<8)|p[1]); }
static uint32_t r32(const uint8_t *p) { return ((uint32_t)r16(p)<<16)|r16(p+2); }
static void w16(uint8_t *p, uint16_t x) { p[0]=(uint8_t)(x>>8); p[1]=(uint8_t)x; }
static void w32(uint8_t *p, uint32_t x) { w16(p,(uint16_t)(x>>16)); w16(p+2,(uint16_t)x); }

/* Check the sorted, disjoint free list before changing it. */
static int valid(const uint8_t *v, uint32_t head)
{
    uint32_t end=0;
    while (head) {
        uint32_t off, bytes;
        uint16_t blocks;
        if (head < BASE || head-BASE > SIZE-32u || ((head-BASE)&31u)) return 0;
        off=head-BASE; blocks=r16(v+off+4); bytes=(uint32_t)blocks*32u;
        if (!blocks || off < end || bytes > SIZE-off) return 0;
        end=off+bytes;
        head=r32(v+off);
    }
    return 1;
}

int nexus_v1_scene_vram_range_outside_free_list(const uint8_t *v, size_t size,
    uint32_t head, uint32_t offset, uint32_t bytes)
{
    if (!v || size != SIZE || !bytes || offset > SIZE || bytes > SIZE - offset ||
        !valid(v, head)) return 0;
    while (head) {
        uint32_t start = head - BASE, length = (uint32_t)r16(v + start + 4) * 32u;
        if (offset < start + length && start < offset + bytes) return 0;
        head = r32(v + start);
    }
    return 1;
}

int nexus_v1_scene_vram_allocate(uint8_t *v, size_t size,
    uint32_t *head, uint16_t blocks, uint32_t *offset)
{
    uint32_t node, prev=0, best=0, best_prev=0, off;
    uint16_t best_blocks=UINT16_MAX;
    if (!v || size!=SIZE || !head || !offset || !blocks || !valid(v,*head)) return 0;
    for (node=*head;node;node=r32(v+(node-BASE))) {
        uint16_t n=r16(v+(node-BASE)+4);
        if (n>=blocks && n<best_blocks) { best=node; best_prev=prev; best_blocks=n; }
        prev=node;
    }
    if (!best) return 0;
    off=best-BASE;
    *offset=off+(uint32_t)(best_blocks-blocks)*32u;
    if (best_blocks==blocks) {
        uint32_t next=r32(v+off);
        if (best_prev) w32(v+(best_prev-BASE),next); else *head=next;
    } else w16(v+off+4,(uint16_t)(best_blocks-blocks));
    return 1;
}

int nexus_v1_scene_vram_release(uint8_t *v, size_t size,
    uint32_t *head, uint32_t offset, uint16_t blocks)
{
    uint32_t node, prev=0, end, next, prev_off=0;
    uint16_t prev_blocks=0, next_blocks=0;
    if (!v || size!=SIZE || !head || !blocks || (offset&31u) ||
        offset>SIZE || (uint32_t)blocks*32u>SIZE-offset || !valid(v,*head)) return 0;
    end=offset+(uint32_t)blocks*32u;
    node=*head;
    while (node && node-BASE < offset) {
        prev=node; prev_off=node-BASE; prev_blocks=r16(v+prev_off+4);
        node=r32(v+prev_off);
    }
    if ((prev && prev_off+(uint32_t)prev_blocks*32u>offset) ||
        (node && node-BASE<end)) return 0;
    next=node;
    if (node) next_blocks=r16(v+(node-BASE)+4);
    if (node && end==node-BASE) {
        next=r32(v+(node-BASE));
        if ((uint32_t)blocks+next_blocks>UINT16_MAX) return 0;
        blocks=(uint16_t)(blocks+next_blocks);
    }
    if (prev && prev_off+(uint32_t)prev_blocks*32u==offset) {
        if ((uint32_t)prev_blocks+blocks>UINT16_MAX) return 0;
        w32(v+prev_off,next);
        w16(v+prev_off+4,(uint16_t)(prev_blocks+blocks));
    } else {
        w32(v+offset,next); w16(v+offset+4,blocks);
        if (prev) w32(v+prev_off,BASE+offset); else *head=BASE+offset;
    }
    return 1;
}
