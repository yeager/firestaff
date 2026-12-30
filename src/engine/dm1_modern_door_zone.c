#include "dm1_modern_door_bitmap.h"

/* Authenticated PC34 English GRAPHICS.DAT SHA256
 * 2c3aa836925c64c09402bafb03c645932bd03c4f003ad9a86542383b078ecf8e,
 * C696 zones 3730..3739, 3760..3769, 3790..3799. ReDMCSB DUNVIEW.C
 * F0111:4307-4332 supplies split half width; COORD.C F0635:2052-2412
 * clips the type-1/2/4 child to its type-9 parent and C003 viewport. */
typedef struct DoorZoneFacts {
    int parentX, parentY, parentW, parentH;
    int closedY, verticalY[3], firstX[3], secondX[3];
    int bitmapW;
} DoorZoneFacts;

static const DoorZoneFacts s_doorZoneFacts[3] = {
    {64,15,96,87,1,{22,44,66},{12,24,36},{84,72,60},96},
    {80,24,64,59,0,{16,31,46},{8,16,24},{56,48,40},64},
    {90,29,44,40,1,{10,20,30},{6,12,18},{42,36,30},44}
};

static int door_zone_clip(const DoorZoneFacts *facts, int type,
    int childX, int childY, int sourceShiftX,
    int sourceWidth, int bitmapWidth, int bitmapHeight,
    Dm1ModernDoorZoneBlit *out)
{
    int left = facts->parentX + childX;
    int top = facts->parentY + childY;
    int right, bottom;
    if (type == 2) left -= sourceWidth - 1;
    if (type == 4) top -= bitmapHeight - 1;
    right = left + sourceWidth;
    bottom = top + bitmapHeight;
    if (left < facts->parentX) left = facts->parentX;
    if (top < facts->parentY) top = facts->parentY;
    if (right > facts->parentX + facts->parentW)
        right = facts->parentX + facts->parentW;
    if (bottom > facts->parentY + facts->parentH)
        bottom = facts->parentY + facts->parentH;
    if (right > 224) right = 224;
    if (bottom > 136) bottom = 136;
    if (right <= left || bottom <= top) return 0;
    out->dstX = left; out->dstY = top;
    out->width = right - left; out->height = bottom - top;
    out->srcX = left - (facts->parentX + childX -
        (type == 2 ? sourceWidth - 1 : 0)) + sourceShiftX;
    out->srcY = top - (facts->parentY + childY -
        (type == 4 ? bitmapHeight - 1 : 0));
    return out->srcX >= 0 && out->srcY >= 0 &&
        out->srcX + out->width <= bitmapWidth &&
        out->srcY + out->height <= bitmapHeight;
}

int dm1_modern_door_pc34_zone_blits(int depthIndex, int doorState,
    int vertical, int bitmapWidth, int bitmapHeight,
    Dm1ModernDoorZoneBlit out[2])
{
    const DoorZoneFacts *facts;
    int half;
    if (!out || depthIndex < 0 || depthIndex > 2 || doorState < 0 ||
        doorState > 5 || bitmapHeight <= 0) return -1;
    facts = &s_doorZoneFacts[depthIndex];
    if (bitmapWidth != facts->bitmapW) return -1;
    if (doorState == 0) return 0;
    if (doorState >= 4)
        return door_zone_clip(facts, 1, 0, facts->closedY, 0,
            bitmapWidth, bitmapWidth, bitmapHeight, &out[0]) ? 1 : -1;
    if (vertical)
        return door_zone_clip(facts, 4, 0, facts->verticalY[doorState-1], 0,
            bitmapWidth, bitmapWidth, bitmapHeight, &out[0]) ? 1 : -1;
    half = bitmapWidth / 2;
    if ((bitmapWidth & 1) ||
        /* F0111:4320-4325 adds the half width to the source of zone +6,
         * the right half. Zone +3 shows the end of the left half. */
        !door_zone_clip(facts, 2, facts->firstX[doorState-1], 0, 0,
            half, bitmapWidth, bitmapHeight, &out[0]) ||
        !door_zone_clip(facts, 1, facts->secondX[doorState-1], 0, half,
            half, bitmapWidth, bitmapHeight, &out[1])) return -1;
    return 2;
}
