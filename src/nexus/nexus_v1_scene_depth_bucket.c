#include "nexus_v1_scene_depth_bucket.h"
/* SH-2 SHAR, including the shift helper's negative and >=32 cases. */
static uint32_t shar(uint32_t value, int32_t count)
{
    if (count < 0 || !count) return value;
    if (count >= 32) return (value & UINT32_C(0x80000000)) ? UINT32_MAX : 0;
    return (value >> count) |
        ((value & UINT32_C(0x80000000)) ? (UINT32_MAX << (32-count)) : 0);
}
static int64_t signed_word(uint32_t x)
{
    return (x & UINT32_C(0x80000000)) ? (int64_t)x - INT64_C(0x100000000) : x;
}
int nexus_v1_scene_depth_bucket(const int32_t depths[4], uint32_t visibility,
    int backfaces_enabled, uint16_t face_flags, uint32_t mode,
    int32_t near_depth, int32_t shift, uint32_t count, uint32_t *bucket)
{
    int32_t lo, hi;
    uint32_t sum=0, selected, delta, result, choice;
    unsigned i;
    if (!depths || !bucket || !count || count > 32768u) return 0;
    if ((visibility & UINT32_C(0x80000000)) && !backfaces_enabled) return 0;
    lo=hi=depths[0];
    for (i=0;i<4;++i) {
        if (depths[i]<lo) lo=depths[i];
        if (depths[i]>hi) hi=depths[i];
        sum+=(uint32_t)depths[i];
    }
    /* 0608f1d2 branches to the visible path only for negative max Z. */
    if (hi>=0) return 0;
    /* 0608f29c: batch modes 1/0x1001 override the face's 0x3000 bits.
     * With no override, 0 selects min, 0x1000 max, others mean. */
    if (mode) choice=mode==1 ? 1 : mode==0x1001u ? 2 : 3;
    else if ((face_flags & 0x3000u)==0) choice=1;
    else if ((face_flags & 0x3000u)==0x1000u) choice=2;
    else choice=3;
    selected=choice==1 ? (uint32_t)lo : choice==2 ? (uint32_t)hi : shar(sum,2);
    /* 0608f304..322 uses signed comparison and wrapping subtraction.
     * 06041e64 is an arithmetic shift dispatch, not integer division. */
    delta=signed_word(selected)>near_depth ? selected-(uint32_t)near_depth : 0;
    result=shar(delta,shift);
    if (result>=count) result=count-1;
    *bucket=result;
    return 1;
}
int nexus_v1_scene_face_depth_bucket(const Nexus_V1_DgnStructure3Face *face,
    const Nexus_V1_DgnStructure3Vector *camera, size_t vertex_count,
    uint32_t visibility, int backfaces_enabled, uint32_t mode,
    int32_t near_depth, int32_t shift, uint32_t count, uint32_t *bucket)
{
    int32_t depths[4];
    unsigned i;
    if (!face || !camera) return 0;
    for (i=0;i<4;++i) {
        size_t index=face->vertex_indexes[i];
        if (index>=vertex_count) return 0;
        depths[i]=camera[index].z;
    }
    return nexus_v1_scene_depth_bucket(depths,visibility,backfaces_enabled,
        (uint16_t)(((uint16_t)face->flags<<8)|face->raw_byte_9),mode,
        near_depth,shift,count,bucket);
}
int nexus_v1_scene_bucket_append(int16_t *heads, int16_t *tails,
    size_t buckets, int16_t *links, size_t commands, uint32_t bucket, uint32_t command)
{
    int16_t tail;
    if (!heads || !tails || !links || bucket>=buckets || command>=commands ||
        command>INT16_MAX) return 0;
    if (heads[bucket]==-1) heads[bucket]=(int16_t)command;
    else {
        tail=tails[bucket];
        if (tail<0 || (size_t)tail>=commands || tail>=(int32_t)command) return 0;
        links[tail]=(int16_t)command;
    }
    tails[bucket]=(int16_t)command;
    return 1;
}
