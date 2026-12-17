#ifndef CSB_V1_FMTOWNS_F0115_SIDE_MIRROR_H
#define CSB_V1_FMTOWNS_F0115_SIDE_MIRROR_H

/* ReDMCSB DUNVIEW.C F0115:5319,5466. The side bitmap is flipped
 * when party direction minus creature direction is one. Call only
 * after selecting the side bitmap. */
static inline int csb_v1_fmtowns_f0115_side_mirror(int creature_dir,
                                                    int party_dir)
{
    return ((party_dir - creature_dir) & 3) == 1;
}

#endif
