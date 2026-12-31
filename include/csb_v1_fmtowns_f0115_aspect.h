#ifndef CSB_V1_FMTOWNS_F0115_ASPECT_H
#define CSB_V1_FMTOWNS_F0115_ASPECT_H

/* ReDMCSB DUNVIEW.C F0115:5319-5394,5466. */
typedef struct {
    int bitmap_offset;
    int mirror;
} CSB_V1_FmtownsF0115AspectPlan;

static inline CSB_V1_FmtownsF0115AspectPlan
csb_v1_fmtowns_f0115_aspect_plan(int graphic_info, int party_dir,
                                 int creature_dir, int aspect)
{
    CSB_V1_FmtownsF0115AspectPlan plan = {0, 0};
    int delta = (party_dir - creature_dir) & 3;
    if ((graphic_info & 8) && (delta & 1)) {
        plan.bitmap_offset = 1;
        plan.mirror = delta == 1;
    } else if ((graphic_info & 16) && delta == 0) {
        plan.bitmap_offset = 1 + ((graphic_info & 8) != 0);
    } else if ((aspect & 0x80) && (graphic_info & 32)) {
        plan.bitmap_offset = 1 + ((graphic_info & 8) != 0) +
            ((graphic_info & 16) != 0);
        plan.mirror = (aspect & 0x40) != 0;
    } else {
        plan.mirror = (graphic_info & 4) && (aspect & 0x40);
    }
    return plan;
}

/* F0114 uses M614 + min(aspect, C2_POISON) for MEDIA720.
 * DEFS.H:2331,2389 places M614 at 486 there; 348 (DEFS.H:2270,2318) is the
 * number of the ST and older Amiga media. Smoke shares the poison bitmap. */
static inline int csb_v1_fmtowns_f0115_explosion_graphic(int aspect)
{
    if (aspect < 0 || aspect > 3) return -1;
    return 486 + (aspect < 2 ? aspect : 2);
}

#endif
