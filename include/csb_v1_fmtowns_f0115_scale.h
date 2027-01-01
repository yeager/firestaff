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

/* BLTSHRNK.C F0129:1266-1555, MEDIA752_A31E_A31M_A35E_A35M. The Amiga 3.x
 * 68000 code divides at 10 fractional bits, shifts to 16 and starts at half
 * a step plus 0x7FFF, like the Atari ST: about half a pixel further in than
 * F31, so a scaled bitmap keeps other rows and columns. */
static inline int csb_v1_amiga_f0129_sample(int source_size,
                                            int destination_size,
                                            int destination_index)
{
    const unsigned long long step =
        (((unsigned long long)source_size << 10) /
         (unsigned int)destination_size) << 6;
    const int at = (int)((step / 2u + 0x7fffu +
                          (unsigned int)destination_index * step) >> 16);
    return at < source_size ? at : source_size - 1;
}

/* The F0129 of the MEDIA720 edition that runs. */
static inline int csb_v1_media720_f0129_sample(int amiga, int source_size,
                                               int destination_size,
                                               int destination_index)
{
    return amiga
        ? csb_v1_amiga_f0129_sample(source_size, destination_size,
                                    destination_index)
        : csb_v1_fmtowns_f0115_sample(source_size, destination_size,
                                      destination_index);
}

/* F0115:5018-5035, MEDIA671_F31. A negative index selects the
 * native bitmap without an object palette change. */
static inline int csb_v1_fmtowns_f0115_object_scale_index(int depth, int cell)
{
    if (depth <= 0 || (depth == 1 && cell >= 2)) return -1;
    return (depth == 1 || (depth == 2 && cell >= 2)) ? 1 : 3;
}

#endif
