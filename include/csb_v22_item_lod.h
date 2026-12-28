#ifndef CSB_V22_ITEM_LOD_H
#define CSB_V22_ITEM_LOD_H

/* ReDMCSB DUNVIEW.C F0115:5001-5026, MEDIA671. Keep full detail at
 * native size and C21. Use the reduced cut only at C14 or beyond. */
static inline int csb_v22_item_is_distant(int depth, int view_cell)
{
    return view_cell >= 0 && view_cell < 4 &&
           (depth >= 3 || (depth == 2 && view_cell < 2));
}
#endif
