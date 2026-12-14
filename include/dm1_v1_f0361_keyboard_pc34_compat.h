#ifndef DM1_V1_F0361_KEYBOARD_PC34_COMPAT_H
#define DM1_V1_F0361_KEYBOARD_PC34_COMPAT_H
/* COMMAND.C F0361:1709-1813 uses the CURRENT list pair, primary first.
 * These are literal I34E G0458/G0459/G0460/G0461/G2046 rows, not host
 * menu labels or another edition's aliases. NULL secondary means NULL. */
enum DM1F0361KeyboardOwnerPc34 {
    DM1_F0361_NULL_PC34 = 0,
    DM1_F0361_INTERFACE_PC34,
    DM1_F0361_INVENTORY_PC34,
    DM1_F0361_REST_PC34,
    DM1_F0361_FROZEN_PC34,
    DM1_F0361_RENAME_PC34
};
static inline int DM1F0361_CommandPc34(enum DM1F0361KeyboardOwnerPc34 owner, unsigned word)
{
    static const unsigned char letters[26] = {
        30,48,46,32,18,33,34,35,23,36,37,38,50,49,24,25,16,19,31,20,22,47,17,45,21,44
    };
    if (owner == DM1_F0361_NULL_PC34) return 0;
    if (owner == DM1_F0361_FROZEN_PC34) return word == 1u ? 148 : 0;
    if (owner == DM1_F0361_REST_PC34)
        return word == 0x1cu ? 146 : (word == 1u ? 147 : 0);
    if (owner == DM1_F0361_RENAME_PC34) {
        /* COMMAND.C G2046:885-944: both bare and Shift alphabet rows. */
        if (word == 14u) return 165;
        if (word == 28u) return 167;
        for (unsigned i=0;i<26;i++)
            if (word == letters[i] || word == (0x200u | letters[i])) return 168+(int)i;
        if (word == 51u) return 194;
        if (word == 52u) return 195;
        if (word == 39u) return 196;
        if (word == 0x227u) return 197;
        return word == 57u ? 198 : 0;
    }
    /* COMMAND.C G0458:602-610, exact Alt-S081F (not Ctrl-S041F). */
    if (word >= 2u && word <= 5u) return 7+(int)word-2;
    if (word == 0x81fu) return 140;
    if (word == 1u) return 147;
    if (owner != DM1_F0361_INTERFACE_PC34) return 0;
    /* PANEL.C:2446 disables these rows while inventory is open. */
    switch (word) {
        case 0x4b: return 1; case 0x4c: return 3; case 0x4d: return 2;
        case 0x4f: return 6; case 0x50: return 5; case 0x51: return 4;
        default: return 0;
    }
}
#endif
