#ifndef CSB_V1_FMTOWNS_F0115_SCALE_H
#define CSB_V1_FMTOWNS_F0115_SCALE_H

/* ReDMCSB DUNVIEW.C F0675:3361-3363 uses M078 on the native
 * pixel width and height for F31. DEFS.H:2515 adds scale >> 1. */
static inline int csb_v1_fmtowns_f0115_scaled_dimension(int dimension, int scale)
{
    return (dimension * scale + (scale >> 1)) >> 5;
}

/* ReDMCSB BLTSHRNK.C F0129:1136-1144 and F0721: F31 uses
 * 6-bit fixed-point ratios, starting at half the truncated ratio. */
static inline int csb_v1_fmtowns_f0115_sample(int source_size,
                                               int destination_size,
                                               int destination_index)
{
    int ratio = (source_size << 6) / destination_size;
    return ((ratio >> 1) + destination_index * ratio) >> 6;
}

/* F0115:5018-5035, MEDIA671_F31. A negative index selects the
 * native bitmap without an object palette change. */
static inline int csb_v1_fmtowns_f0115_object_scale_index(int depth, int cell)
{
    if (depth <= 0 || (depth == 1 && cell >= 2)) return -1;
    return (depth == 1 || (depth == 2 && cell >= 2)) ? 1 : 3;
}

#endif
