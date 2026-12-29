/* PC34 ReDMCSB DUNGEON.C G0237 and DUNVIEW.C G0209.
 * Shared by the viewport compatibility unit and the standalone asset
 * probe. Both include the floor-item declarations and Thing types. */
static const unsigned char kObjectInfoAspect[180] = {
    1,0,67,67,67,67,67,67,2,2,2,2,2,2,2,2,2,2,68,68,
    68,68,80,38,38,35,37,11,12,12,39,17,12,12,12,12,12,12,12,42,
    12,13,13,21,21,33,43,44,14,45,16,46,11,47,48,49,50,11,31,31,
    11,11,11,51,32,30,65,45,82,23,23,23,55,8,24,24,24,24,69,24,
    24,69,7,7,57,23,23,29,69,69,24,24,53,53,9,9,9,54,54,10,
    54,19,19,19,19,9,19,52,20,22,56,10,52,20,22,56,10,52,20,22,
    56,10,52,19,22,81,84,34,6,15,15,40,41,4,83,4,18,18,18,18,
    18,18,18,18,62,62,62,62,62,62,62,62,76,3,60,61,27,28,25,26,
    71,70,5,66,15,15,58,59,59,79,63,64,72,73,74,75,77,78,74,41
};

/* ReDMCSB DUNVIEW.C:1423-1508 (MEDIA720), F0115:4854-4857.
 * G0209 column one selects native graphics. Column two reserves extra
 * derived cache slots for flipped images. G499 is the alcove chest. */
static const unsigned char kObjectAspectFirstNative[85] = {
     0,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16,
    17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,
    33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
    49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64,
    65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80,
    81, 82, 83, 84, 85
};

int dm1_item_aspect_index(int thingType, int subtype) {
    int objectInfoIndex;
    /* ReDMCSB F7019 indexes G0237 with the decoded Thing subtype. An
     * invalid subtype is not object 0: accepting it as subtype 0 can make
     * malformed/stale HoC Things render as an unrelated junk icon. */
    if (subtype < 0) return -1;
    switch (thingType) {
        case THING_TYPE_WEAPON:
            if (subtype > 45) return -1;
            objectInfoIndex = 23 + subtype;
            break;
        case THING_TYPE_ARMOUR:
            if (subtype > 57) return -1;
            objectInfoIndex = 69 + subtype;
            break;
        case THING_TYPE_SCROLL:
            if (subtype != 0) return -1;
            objectInfoIndex = 0;
            break;
        case THING_TYPE_POTION:
            if (subtype > 20) return -1;
            objectInfoIndex = 2 + subtype;
            break;
        case THING_TYPE_CONTAINER:
            if (subtype > 0) return -1;
            objectInfoIndex = 1 + subtype;
            break;
        case THING_TYPE_JUNK:
            if (subtype > 52) return -1;
            objectInfoIndex = 127 + subtype;
            break;
        default:
            return -1;
    }
    if (objectInfoIndex < 0 || objectInfoIndex >= 180) return -1;
    return (int)kObjectInfoAspect[objectInfoIndex];
}

unsigned int dm1_object_aspect_graphic_index(int aspectIndex) {
    if (aspectIndex < 0 || aspectIndex >= 85) return 0u;
    return DM1_GRAPHIC_FIRST_OBJECT +
           (unsigned int)kObjectAspectFirstNative[aspectIndex];
}

unsigned int dm1_item_sprite_index(int thingType, int subtype) {
    int aspectIndex = dm1_item_aspect_index(thingType, subtype);
    return dm1_object_aspect_graphic_index(aspectIndex);
}
