/* Generated from the FM Towns program itself (SKULL.EXP of the Japanese
 * edition; a data address X lies at file offset X + 0x200): brains at 0x36a4,
 * state machines at 0x35c4, flags at 0x1870.  40 of the 42 brains are, byte for
 * byte, those of skproject SKWIN/sk37fc.h.  Numbers of goals, conditions and
 * machines mean the same as in the PC DOS tables.  The commands of the state
 * machines are 7 lower in the program, because 0x38 to 0x3e came later; they
 * are written here with the PC DOS numbers.
 * Included by dm2_v1_runtime_creature_mind.inc only. */

static const DM2_MindGoal dm2_towns_goals_0[] = {
    {0, 0, 0, -1, 0x0000, 0, 0, 0, 0, 0, 0},
};
static const DM2_MindGoal dm2_towns_goals_1[] = {
    {1, 0, 0, -1, 0x0000, 10, 3, 0, 1, 6, 0},
};
static const DM2_MindGoal dm2_towns_goals_2[] = {
    {0, 0, 0, -1, 0x0000, 0, -1, 0, 0, 34, 0},
};
static const DM2_MindGoal dm2_towns_goals_3[] = {
    {13, 0, 0, -1, 0x0000, 4, 2, 1, 1, 5, 0},
};
static const DM2_MindGoal dm2_towns_goals_4[] = {
    {10, 0, 0, -1, 0x0fff, 0, 0, 1, 1, 4, 1},
    {5, 0, 0, 4, 0x0000, 8, 6, 1, 1, 18, 1},
    {7, 0, 0, -1, 0x0fff, 4, -1, 1, 1, 2, 0},
};
static const DM2_MindGoal dm2_towns_goals_5[] = {
    {2, 196, 0, 1, 0x000e, 4, 3, 1, 1, 24, 1},
    {7, 0, 0, -1, 0x0bff, 8, 3, 1, 1, 2, 1},
    {0, 0, 0, 1, 0x0002, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0002, 0, -1, 0, 0, 20, 0},
};
static const DM2_MindGoal dm2_towns_goals_6[] = {
    {8, 0, 0, 0, 0x0ff3, 0, -1, 1, 1, 2, 1},
    {7, 0, 0, -1, 0x0bff, 8, 3, 1, 1, 2, 1},
    {8, 0, 0, 0, 0x0ff3, 8, 3, 1, 1, 2, 0},
};
static const DM2_MindGoal dm2_towns_goals_7[] = {
    {0, 134, 12, 0, 0x000c, 0, -1, 0, 0, 20, 0},
};
static const DM2_MindGoal dm2_towns_goals_8[] = {
    {0, 134, 4, 0, 0x0004, 0, -1, 0, 0, 19, 1},
    {0, 134, 4, 0, 0x0004, 0, -1, 0, 0, 20, 0},
};
static const DM2_MindGoal dm2_towns_goals_9[] = {
    {26, 0, 0, 1, 0x0001, 4, 2, 0, 0, 32, 0},
};
static const DM2_MindGoal dm2_towns_goals_10[] = {
    {0, 0, 0, -1, 0x0000, 0, 0, 0, 0, 33, 0},
};
static const DM2_MindGoal dm2_towns_goals_11[] = {
    {12, 0, 0, -1, 0x0000, 12, 8, 0, 1, 22, 0},
};
static const DM2_MindGoal dm2_towns_goals_12[] = {
    {10, 0, 0, -1, 0x0fff, 0, 0, 1, 1, 2, 1},
    {25, 0, 0, -1, 0x0000, 8, 5, 1, 1, 23, 1},
    {0, 0, 0, 1, 0x0002, 3, 3, 1, 1, 17, 0},
};
static const DM2_MindGoal dm2_towns_goals_13[] = {
    {10, 0, 0, -1, 0x0fff, 0, 0, 1, 1, 2, 1},
    {16, 0, 0, 5, 0x007f, 0, 0, 1, 6, 1, 1},
    {0, 0, 0, 8, 0x0000, 0, -1, 0, 0, 29, 0},
};
static const DM2_MindGoal dm2_towns_goals_14[] = {
    {0, 0, 0, 1, 0x0008, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_15[] = {
    {0, 134, 8, 1, 0x000e, 9, 9, 1, 1, 17, 1},
    {0, 0, 0, 0, 0x0008, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 28, 0x0000, 0, -1, 0, 0, 14, 0},
};
static const DM2_MindGoal dm2_towns_goals_16[] = {
    {0, 0, 0, 1, 0x000e, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 27, 0x0000, 0, -1, 0, 0, 14, 0},
};
static const DM2_MindGoal dm2_towns_goals_17[] = {
    {7, 0, 0, -1, 0x0fff, 2, -1, 1, 1, 4, 0},
};
static const DM2_MindGoal dm2_towns_goals_18[] = {
    {9, 0, 0, 12, 0x0ff8, 8, 3, 1, 1, 2, 1},
    {15, 0, 0, 5, 0x007f, 8, 5, 1, 1, 1, 1},
    {24, 144, 0, 0, 0x0000, 16, 8, 1, 1, 21, 0},
};
static const DM2_MindGoal dm2_towns_goals_19[] = {
    {7, 0, 0, 3, 0x0ff8, 8, 3, 1, 1, 2, 1},
    {15, 0, 0, 14, 0x007f, 8, 5, 1, 1, 1, 0},
};
static const DM2_MindGoal dm2_towns_goals_20[] = {
    {2, 134, 8, 2, 0x0002, 5, 3, 1, 1, 28, 1},
    {0, 0, 0, 66, 0x0000, 0, -1, 0, 0, 27, 1},
    {0, 0, 0, 0, 0x0008, 0, -1, 0, 0, 20, 1},
    {0, 135, 0, 1, 0x0008, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_21[] = {
    {2, 0, 0, 1, 0x0001, 5, 3, 1, 1, 28, 1},
    {0, 0, 0, 82, 0x0000, 0, -1, 0, 0, 27, 0},
};
static const DM2_MindGoal dm2_towns_goals_22[] = {
    {7, 0, 0, -1, 0x0fff, 2, -1, 1, 1, 4, 1},
    {13, 0, 0, -1, 0x0000, 5, 3, 1, 1, 5, 1},
    {1, 0, 0, -1, 0x0000, 8, 3, 1, 1, 6, 0},
};
static const DM2_MindGoal dm2_towns_goals_23[] = {
    {8, 0, 0, 0, 0x0ff3, 0, -1, 1, 1, 2, 1},
    {7, 0, 0, 3, 0x0ff8, 8, 3, 1, 1, 2, 1},
    {8, 0, 0, 0, 0x0ff3, 8, 3, 1, 1, 2, 1},
    {7, 0, 0, 3, 0x0fff, 8, 3, 1, 1, 4, 1},
    {15, 0, 0, 5, 0x007f, 9, 6, 1, 6, 1, 1},
    {15, 0, 0, 14, 0x007f, 8, 5, -1, -1, 1, 1},
    {15, 0, 0, 5, 0x007f, 0, 0, 1, 6, 3, 1},
    {15, 0, 0, 14, 0x007f, 0, 0, -1, -1, 3, 0},
};
static const DM2_MindGoal dm2_towns_goals_24[] = {
    {10, 0, 0, -1, 0x0003, 0, 0, 1, 1, 4, 1},
    {2, 0, 0, 4, 0x0004, 5, 3, 1, 1, 28, 0},
};
static const DM2_MindGoal dm2_towns_goals_25[] = {
    {7, 0, 0, -1, 0x0fff, 9, 4, 1, 1, 2, 0},
};
static const DM2_MindGoal dm2_towns_goals_26[] = {
    {8, 0, 0, 0, 0x0ff3, 8, 5, 1, 1, 2, 0},
};
static const DM2_MindGoal dm2_towns_goals_27[] = {
    {12, 0, 0, -1, 0x0000, 12, 8, 0, 1, 7, 0},
};
static const DM2_MindGoal dm2_towns_goals_28[] = {
    {1, 0, 0, -1, 0x0000, 10, 10, 0, 1, 6, 1},
    {8, 0, 0, 0, 0x0ff3, 0, 0, 1, 1, 2, 0},
};
static const DM2_MindGoal dm2_towns_goals_29[] = {
    {12, 0, 0, -1, 0x0000, 32, 8, 0, 1, 7, 0},
};
static const DM2_MindGoal dm2_towns_goals_30[] = {
    {12, 0, 0, -1, 0x0000, 32, 8, 0, 1, 7, 1},
    {12, 0, 0, -1, 0x0000, 32, 8, 0, 1, 22, 0},
};
static const DM2_MindGoal dm2_towns_goals_31[] = {
    {4, 0, 0, -1, 0x0000, 16, 8, 0, 1, 22, 0},
};
static const DM2_MindGoal dm2_towns_goals_32[] = {
    {8, 0, 0, 0, 0x0ff3, 5, 5, 1, 1, 4, 1},
    {24, 0, 0, 0, 0x0000, 16, 8, 1, 1, 21, 0},
};
static const DM2_MindGoal dm2_towns_goals_33[] = {
    {7, 0, 0, -1, 0x0fff, 0, 0, 1, 1, 2, 1},
    {8, 0, 0, 0, 0x0ff3, 0, 0, 1, 1, 2, 1},
    {24, 145, 0, 0, 0x0000, 16, 8, 1, 1, 21, 0},
};
static const DM2_MindGoal dm2_towns_goals_34[] = {
    {1, 0, 0, -1, 0x0000, 7, 3, 0, 1, 6, 0},
};
static const DM2_MindGoal dm2_towns_goals_35[] = {
    {0, 12, 0, -1, 0x0000, 0, -1, 0, 1, 33, 0},
};
static const DM2_MindGoal dm2_towns_goals_36[] = {
    {18, 0, 0, 59, 0x0002, 7, 2, 0, 0, 10, 0},
};
static const DM2_MindGoal dm2_towns_goals_37[] = {
    {18, 0, 0, 59, 0x0000, 7, 2, 0, 0, 10, 1},
    {18, 0, 0, 60, 0x0000, 7, 2, 0, 0, 10, 0},
};
static const DM2_MindGoal dm2_towns_goals_38[] = {
    {19, 3, 63, 59, 0x0001, 0, 0, 0, 0, 11, 1},
    {0, 3, 63, 135, 0x0007, 0, -1, 1, 1, 26, 0},
};
static const DM2_MindGoal dm2_towns_goals_39[] = {
    {18, 0, 0, 59, 0x0000, 7, 7, 0, 0, 10, 1},
    {19, 0, 0, 59, 0x0000, 0, 0, 0, 0, 11, 1},
    {19, 0, 0, 59, 0x0001, 0, 0, 0, 0, 30, 1},
    {18, 0, 0, 60, 0x0000, 7, 7, 0, 0, 12, 1},
    {19, 0, 0, 60, 0x0000, 0, 0, 0, 0, 13, 1},
    {19, 0, 0, 60, 0x0001, 0, 0, 0, 0, 31, 1},
    {7, 0, 0, -1, 0x0ff8, 8, 3, 1, 4, 2, 1},
    {15, 0, 0, 16, 0x0077, 6, 2, 1, 6, 1, 1},
    {0, 0, 0, 1, 0x0009, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_40[] = {
    {18, 5, 0, 59, 0x0002, 7, 2, 0, 0, 10, 1},
    {18, 13, 63, 59, 0x0001, 7, 2, 0, 0, 10, 0},
};
static const DM2_MindGoal dm2_towns_goals_41[] = {
    {0, 135, 0, 0, 0x000f, 0, -1, 0, 0, 20, 0},
};
static const DM2_MindGoal dm2_towns_goals_42[] = {
    {18, 0, 0, 59, 0x0002, 7, 2, 0, 0, 10, 1},
    {18, 3, 16, 59, 0x0001, 7, 2, 0, 0, 10, 1},
    {19, 0, 0, 59, 0x0001, 0, 0, 0, 0, 11, 0},
};
static const DM2_MindGoal dm2_towns_goals_43[] = {
    {0, 3, 7, -1, 0x0007, 0, -1, 1, 1, 26, 1},
    {7, 0, 0, 144, 0x0ff8, 8, 3, 1, 1, 2, 1},
    {15, 0, 0, 144, 0x007f, 9, 6, 1, 8, 1, 0},
};
static const DM2_MindGoal dm2_towns_goals_44[] = {
    {0, 0, 0, 1, 0x0009, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0008, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_45[] = {
    {0, 135, 0, 1, 0x000a, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0009, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0002, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 0, 0x0008, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_46[] = {
    {22, 0, 0, -1, 0x0000, 8, 8, 1, 1, 15, 1},
    {0, 0, 0, 1, 0x0008, 14, 14, 1, 1, 17, 1},
    {0, 0, 0, 1, 0x0002, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0009, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0008, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 0, 0x000a, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_47[] = {
    {1, 0, 0, -1, 0x0000, 8, 3, 1, 1, 6, 1},
    {8, 0, 0, 9, 0x0fff, 0, 0, 1, 1, 4, 1},
    {0, 5, 0, -1, 0x0000, 0, -1, 0, 0, 34, 1},
    {0, 0, 0, 0, 0x0002, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_48[] = {
    {7, 0, 0, -1, 0x0fff, 8, 3, 1, 1, 2, 1},
    {2, 196, 0, 1, 0x000e, 4, 3, 1, 1, 24, 1},
    {5, 196, 0, 4, 0x0000, 8, 3, 1, 1, 18, 1},
    {0, 0, 0, 1, 0x0010, 14, 14, 1, 1, 17, 1},
    {0, 0, 0, 1, 0x0002, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_49[] = {
    {7, 0, 0, -1, 0x0fff, 4, 3, 1, 1, 2, 1},
    {8, 0, 0, 0, 0x0ff3, 4, 3, 1, 1, 2, 0},
};
static const DM2_MindGoal dm2_towns_goals_50[] = {
    {7, 0, 0, -1, 0x0004, 8, 3, 1, 6, 2, 1},
    {7, 0, 0, -1, 0x0fff, 8, -1, 1, 1, 2, 1},
    {0, 0, 0, 11, 0xffff, 0, -1, 1, 1, 26, 1},
    {22, 0, 0, -1, 0x0000, 8, 3, 1, 1, 15, 0},
};
static const DM2_MindGoal dm2_towns_goals_51[] = {
    {1, 0, 0, -1, 0x0000, 8, 3, 1, 1, 6, 1},
    {0, 0, 0, 0, 0x0002, 0, -1, 0, 0, 19, 1},
    {7, 129, 0, -1, 0x0fff, 5, 3, 1, 1, 2, 0},
};
static const DM2_MindGoal dm2_towns_goals_52[] = {
    {7, 0, 0, -1, 0x0fff, 3, 2, 1, 1, 2, 1},
    {0, 0, 0, 1, 0x0002, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_53[] = {
    {7, 8, 0, 11, 0x0004, 8, 6, 1, 6, 2, 1},
    {7, 0, 0, -1, 0x0fff, 8, 2, 1, 1, 4, 1},
    {15, 133, 0, 11, 0x007f, 0, -1, 1, 6, 1, 1},
    {0, 3, 11, 0, 0x0008, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_54[] = {
    {1, 0, 0, -1, 0x0000, 10, 3, 0, 1, 6, 1},
    {7, 0, 0, -1, 0x0fff, 8, 2, 1, 1, 4, 1},
    {0, 13, 11, 11, 0xffff, 0, -1, 1, 1, 26, 1},
    {0, 131, 11, 1, 0x0008, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_55[] = {
    {8, 0, 0, 0, 0x0ff3, 0, -1, 1, 1, 2, 1},
    {7, 0, 0, 3, 0x0fff, 8, 3, 1, 1, 2, 1},
    {8, 0, 0, 0, 0x0ff3, 8, 3, 1, 1, 2, 1},
    {15, 0, 0, 5, 0x007f, 9, 6, 1, 6, 1, 1},
    {15, 0, 0, 5, 0x007f, 0, 0, 1, 6, 3, 0},
};
static const DM2_MindGoal dm2_towns_goals_56[] = {
    {2, 0, 0, 0, 0x0000, 8, 3, 1, 1, 24, 1},
    {0, 2, 0, 0, 0x0001, 0, 0, 1, 1, 25, 0},
};
static const DM2_MindGoal dm2_towns_goals_57[] = {
    {0, 0, 0, 1, 0x0008, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_58[] = {
    {0, 9, 10, 0, 0x0008, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0002, 0, -1, 0, 0, 20, 0},
};
static const DM2_MindGoal dm2_towns_goals_59[] = {
    {7, 0, 0, -1, 0x0bff, 0, 0, 1, 1, 2, 1},
    {0, 0, 0, 27, 0x0000, 0, -1, 0, 0, 14, 0},
};
static const DM2_MindGoal dm2_towns_goals_60[] = {
    {0, 0, 0, 0, 0x0009, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0009, 0, -1, 0, 0, 20, 1},
    {15, 0, 0, 8, 0x007f, 5, 4, 1, 1, 1, 1},
    {0, 67, 8, 8, 0x0000, 0, -1, 0, 0, 29, 0},
};
static const DM2_MindGoal dm2_towns_goals_61[] = {
    {7, 134, 9, -1, 0x0bff, 8, 3, 1, 1, 2, 1},
    {10, 134, 9, -1, 0x0fff, 0, 0, 1, 1, 4, 1},
    {0, 0, 0, 1, 0x000a, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 1, 0x0008, 0, -1, 0, 0, 19, 0},
};
static const DM2_MindGoal dm2_towns_goals_62[] = {
    {0, 134, 8, 1, 0x000e, 9, 9, 1, 1, 17, 1},
    {0, 0, 0, 0, 0x0008, 0, -1, 0, 0, 19, 1},
    {0, 0, 0, 28, 0x0000, 0, -1, 0, 0, 14, 0},
};
static const DM2_MindGoal dm2_towns_goals_63[] = {
    {7, 0, 0, -1, 0x0001, 8, 3, 1, 1, 2, 1},
    {15, 134, 10, 5, 0x007f, 8, 5, 1, 1, 1, 1},
    {0, 0, 0, 1, 0x000a, 0, -1, 0, 0, 19, 1},
    {0, 3, 5, 78, 0xffff, 0, -1, 1, 1, 26, 0},
};
static const DM2_MindGoal dm2_towns_goals_64[] = {
    {2, 138, 0, 3, 0x0000, 6, 5, 1, 1, 24, 1},
    {7, 10, 0, -1, 0x0002, 1, 1, 1, 1, 2, 1},
    {7, 0, 0, -1, 0x0fff, 6, 4, 1, 1, 2, 1},
    {8, 0, 0, 0, 0x0ff3, 1, 1, 1, 1, 4, 0},
};
static const DM2_MindGoal dm2_towns_goals_65[] = {
    {2, 0, 0, 0, 0x0000, 8, 3, 1, 1, 24, 0},
};
static const DM2_MindGoal dm2_towns_goals_66[] = {
    {0, 15, 76, 1, 0x004c, 0, 0, 1, 1, 25, 0},
};
static const DM2_MindGoal dm2_towns_goals_67[] = {
    {7, 0, 0, -1, 0x0004, 8, 3, 1, 6, 2, 1},
    {7, 0, 0, -1, 0x0002, 8, -1, 1, 1, 2, 1},
    {0, 0, 0, 11, 0xffff, 0, -1, 1, 1, 26, 1},
    {22, 0, 0, -1, 0x0000, 8, 3, 1, 1, 15, 0},
};
static const DM2_MindGoal dm2_towns_goals_68[] = {
    {7, 0, 0, -1, 0x0002, 8, -1, 1, 1, 2, 1},
    {0, 0, 0, 11, 0xffff, 0, -1, 1, 1, 26, 1},
    {22, 0, 0, -1, 0x0000, 8, 3, 1, 1, 15, 0},
};
static const DM2_MindGoal dm2_towns_goals_69[] = {
    {1, 0, 0, -1, 0x0000, 10, 5, 0, 1, 6, 1},
    {8, 0, 0, 0, 0x0ff3, 8, 5, 1, 1, 2, 0},
};
static const DM2_MindGoal dm2_towns_goals_70[] = {
    {0, 14, 25, 30, 0x0000, 0, -1, 0, 0, 14, 1},
    {0, 14, 50, 29, 0x0000, 0, -1, 0, 0, 14, 1},
    {0, 14, 75, 28, 0x0000, 0, -1, 0, 0, 14, 1},
    {0, 14, 100, 27, 0x0000, 0, -1, 0, 0, 14, 0},
};
static const DM2_MindGoal dm2_towns_goals_71[] = {
    {5, 0, 0, 1, 0x0000, 8, 6, 1, 1, 18, 0},
};
static const DM2_MindEntry dm2_towns_list_0[] = {
    {1, 0, dm2_towns_goals_5},
    {42, -4, dm2_towns_goals_5},
    {33, 16, dm2_towns_goals_5},
    {14, -4, dm2_towns_goals_3},
};
static const DM2_MindEntry dm2_towns_list_1[] = {
    {6, 0, dm2_towns_goals_4},
    {27, 0, dm2_towns_goals_4},
    {1, 0, dm2_towns_goals_4},
};
static const DM2_MindEntry dm2_towns_list_2[] = {
    {6, 0, dm2_towns_goals_4},
    {33, 16, dm2_towns_goals_5},
    {27, 0, dm2_towns_goals_4},
    {1, 0, dm2_towns_goals_4},
};
static const DM2_MindEntry dm2_towns_list_3[] = {
    {12, 0, dm2_towns_goals_1},
    {26, 0, dm2_towns_goals_2},
};
static const DM2_MindEntry dm2_towns_list_4[] = {
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_5[] = {
    {33, 16, dm2_towns_goals_5},
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_6[] = {
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_7[] = {
    {17, 0, dm2_towns_goals_10},
};
static const DM2_MindEntry dm2_towns_list_8[] = {
    {40, 8, dm2_towns_goals_12},
    {31, 0, dm2_towns_goals_12},
    {5, 0, dm2_towns_goals_12},
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_9[] = {
    {5, 0, dm2_towns_goals_13},
    {3, 3, dm2_towns_goals_13},
    {32, 4, dm2_towns_goals_13},
    {14, 0, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_10[] = {
    {36, 16, dm2_towns_goals_15},
    {15, 6, dm2_towns_goals_15},
    {27, 0, dm2_towns_goals_4},
    {1, 0, dm2_towns_goals_4},
};
static const DM2_MindEntry dm2_towns_list_11[] = {
    {15, 16, dm2_towns_goals_15},
    {33, 16, dm2_towns_goals_14},
    {1, 0, dm2_towns_goals_5},
    {42, -4, dm2_towns_goals_5},
    {14, -2, dm2_towns_goals_3},
};
static const DM2_MindEntry dm2_towns_list_12[] = {
    {50, 6, dm2_towns_goals_15},
    {15, 6, dm2_towns_goals_15},
    {1, 0, dm2_towns_goals_5},
    {42, 3, dm2_towns_goals_5},
    {14, 2, dm2_towns_goals_3},
};
static const DM2_MindEntry dm2_towns_list_13[] = {
    {6, 0, dm2_towns_goals_4},
    {15, 3, dm2_towns_goals_16},
    {14, -4, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_14[] = {
    {33, 10, dm2_towns_goals_16},
    {15, 3, dm2_towns_goals_16},
    {26, 0, dm2_towns_goals_2},
};
static const DM2_MindEntry dm2_towns_list_15[] = {
    {33, 8, dm2_towns_goals_14},
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_16[] = {
    {48, 0, dm2_towns_goals_20},
    {37, 0, dm2_towns_goals_18},
    {1, 0, dm2_towns_goals_18},
    {3, 0, dm2_towns_goals_18},
    {14, -4, dm2_towns_goals_3},
    {49, 2, dm2_towns_goals_21},
    {2, 4, dm2_towns_goals_17},
};
static const DM2_MindEntry dm2_towns_list_17[] = {
    {48, 16, dm2_towns_goals_21},
    {51, 0, dm2_towns_goals_9},
    {1, 0, dm2_towns_goals_19},
    {3, 0, dm2_towns_goals_19},
    {37, 0, dm2_towns_goals_18},
    {33, 12, dm2_towns_goals_5},
    {14, -4, dm2_towns_goals_3},
    {49, 2, dm2_towns_goals_21},
    {2, 4, dm2_towns_goals_17},
};
static const DM2_MindEntry dm2_towns_list_18[] = {
    {33, 32, dm2_towns_goals_20},
    {34, 12, dm2_towns_goals_5},
    {37, 0, dm2_towns_goals_18},
    {1, 0, dm2_towns_goals_18},
    {3, 0, dm2_towns_goals_18},
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_19[] = {
    {51, 0, dm2_towns_goals_9},
    {4, -8, dm2_towns_goals_23},
    {1, 0, dm2_towns_goals_23},
    {3, 0, dm2_towns_goals_23},
    {33, 24, dm2_towns_goals_5},
    {53, 0, dm2_towns_goals_11},
    {2, 0, dm2_towns_goals_23},
    {13, 0, dm2_towns_goals_22},
    {14, 0, dm2_towns_goals_3},
};
static const DM2_MindEntry dm2_towns_list_20[] = {
    {6, 0, dm2_towns_goals_24},
    {3, 0, dm2_towns_goals_23},
    {42, 0, dm2_towns_goals_24},
    {27, 0, dm2_towns_goals_4},
    {1, 0, dm2_towns_goals_4},
};
static const DM2_MindEntry dm2_towns_list_21[] = {
    {1, 0, dm2_towns_goals_25},
    {42, 16, dm2_towns_goals_5},
    {53, 0, dm2_towns_goals_11},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_22[] = {
    {1, 0, dm2_towns_goals_26},
    {33, 0, dm2_towns_goals_8},
};
static const DM2_MindEntry dm2_towns_list_23[] = {
    {18, 0, dm2_towns_goals_27},
};
static const DM2_MindEntry dm2_towns_list_24[] = {
    {12, 0, dm2_towns_goals_28},
    {1, 0, dm2_towns_goals_28},
};
static const DM2_MindEntry dm2_towns_list_25[] = {
    {19, 0, dm2_towns_goals_29},
    {33, 0, dm2_towns_goals_8},
};
static const DM2_MindEntry dm2_towns_list_26[] = {
    {20, 0, dm2_towns_goals_30},
    {33, 0, dm2_towns_goals_8},
};
static const DM2_MindEntry dm2_towns_list_27[] = {
    {21, 0, dm2_towns_goals_31},
    {33, 0, dm2_towns_goals_8},
};
static const DM2_MindEntry dm2_towns_list_28[] = {
    {51, 0, dm2_towns_goals_9},
    {34, 12, dm2_towns_goals_5},
    {2, 0, dm2_towns_goals_32},
    {1, 0, dm2_towns_goals_5},
    {42, -8, dm2_towns_goals_5},
    {33, 0, dm2_towns_goals_5},
};
static const DM2_MindEntry dm2_towns_list_29[] = {
    {51, 0, dm2_towns_goals_9},
    {2, 0, dm2_towns_goals_32},
    {38, 0, dm2_towns_goals_32},
    {34, 0, dm2_towns_goals_7},
    {33, 0, dm2_towns_goals_8},
};
static const DM2_MindEntry dm2_towns_list_30[] = {
    {51, 0, dm2_towns_goals_9},
    {34, 12, dm2_towns_goals_5},
    {1, 0, dm2_towns_goals_5},
    {2, 0, dm2_towns_goals_32},
    {42, -8, dm2_towns_goals_5},
    {33, 0, dm2_towns_goals_8},
};
static const DM2_MindEntry dm2_towns_list_31[] = {
    {37, 0, dm2_towns_goals_33},
    {1, 0, dm2_towns_goals_33},
};
static const DM2_MindEntry dm2_towns_list_32[] = {
    {55, 0, dm2_towns_goals_38},
    {44, 0, dm2_towns_goals_36},
    {46, 0, dm2_towns_goals_43},
    {47, 0, dm2_towns_goals_43},
    {45, 0, dm2_towns_goals_37},
    {17, 0, dm2_towns_goals_35},
    {12, 0, dm2_towns_goals_34},
};
static const DM2_MindEntry dm2_towns_list_33[] = {
    {34, 0, dm2_towns_goals_41},
    {44, 0, dm2_towns_goals_40},
    {25, 0, dm2_towns_goals_39},
    {24, 0, dm2_towns_goals_39},
    {22, 0, dm2_towns_goals_39},
    {23, 0, dm2_towns_goals_39},
    {33, 0, dm2_towns_goals_39},
};
static const DM2_MindEntry dm2_towns_list_34[] = {
    {28, 0, dm2_towns_goals_43},
    {55, 0, dm2_towns_goals_38},
    {35, 0, dm2_towns_goals_42},
    {3, 0, dm2_towns_goals_43},
    {1, 0, dm2_towns_goals_43},
    {33, 0, dm2_towns_goals_44},
};
static const DM2_MindEntry dm2_towns_list_35[] = {
    {12, 0, dm2_towns_goals_34},
    {33, 75, dm2_towns_goals_45},
    {36, 0, dm2_towns_goals_46},
};
static const DM2_MindEntry dm2_towns_list_36[] = {
    {12, 0, dm2_towns_goals_34},
    {33, 75, dm2_towns_goals_45},
};
static const DM2_MindEntry dm2_towns_list_37[] = {
    {39, 0, dm2_towns_goals_46},
    {33, 0, dm2_towns_goals_46},
};
static const DM2_MindEntry dm2_towns_list_38[] = {
    {12, 0, dm2_towns_goals_47},
    {6, 0, dm2_towns_goals_47},
    {26, 0, dm2_towns_goals_47},
    {1, 0, dm2_towns_goals_48},
    {0, -3, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_39[] = {
    {36, 4, dm2_towns_goals_48},
    {51, 0, dm2_towns_goals_9},
    {1, 0, dm2_towns_goals_48},
    {7, 0, dm2_towns_goals_48},
    {42, 0, dm2_towns_goals_48},
    {34, 0, dm2_towns_goals_7},
    {12, 0, dm2_towns_goals_47},
    {33, 4, dm2_towns_goals_48},
};
static const DM2_MindEntry dm2_towns_list_40[] = {
    {12, 0, dm2_towns_goals_47},
    {33, 8, dm2_towns_goals_48},
    {0, -3, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_41[] = {
    {9, 2, dm2_towns_goals_49},
    {16, 56, dm2_towns_goals_0},
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_42[] = {
    {10, 0, dm2_towns_goals_50},
    {14, 0, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_43[] = {
    {28, 4, dm2_towns_goals_50},
    {10, 0, dm2_towns_goals_50},
    {27, 0, dm2_towns_goals_50},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_44[] = {
    {30, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_45[] = {
    {29, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_46[] = {
    {6, 0, dm2_towns_goals_4},
    {7, 6, dm2_towns_goals_51},
    {26, 0, dm2_towns_goals_2},
};
static const DM2_MindEntry dm2_towns_list_47[] = {
    {1, 0, dm2_towns_goals_52},
    {7, -6, dm2_towns_goals_52},
    {33, 0, dm2_towns_goals_52},
};
static const DM2_MindEntry dm2_towns_list_48[] = {
    {17, 0, dm2_towns_goals_10},
};
static const DM2_MindEntry dm2_towns_list_49[] = {
    {33, 0, dm2_towns_goals_53},
    {51, 0, dm2_towns_goals_9},
    {3, 2, dm2_towns_goals_53},
    {1, 0, dm2_towns_goals_53},
    {42, -4, dm2_towns_goals_5},
    {14, 0, dm2_towns_goals_3},
    {2, 0, dm2_towns_goals_53},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_50[] = {
    {12, 0, dm2_towns_goals_54},
    {28, 0, dm2_towns_goals_54},
    {33, 0, dm2_towns_goals_54},
    {14, 0, dm2_towns_goals_3},
    {2, 0, dm2_towns_goals_54},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_51[] = {
    {4, 0, dm2_towns_goals_55},
    {1, 0, dm2_towns_goals_55},
    {42, 4, dm2_towns_goals_5},
    {3, 0, dm2_towns_goals_55},
    {14, 0, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_52[] = {
    {43, 0, dm2_towns_goals_56},
    {42, 0, dm2_towns_goals_56},
    {14, 0, dm2_towns_goals_3},
};
static const DM2_MindEntry dm2_towns_list_53[] = {
    {33, 10, dm2_towns_goals_57},
    {1, 0, dm2_towns_goals_5},
    {42, 3, dm2_towns_goals_5},
    {14, -4, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_54[] = {
    {33, 10, dm2_towns_goals_57},
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_55[] = {
    {33, 0, dm2_towns_goals_58},
    {34, 0, dm2_towns_goals_58},
};
static const DM2_MindEntry dm2_towns_list_56[] = {
    {6, 0, dm2_towns_goals_4},
    {15, 3, dm2_towns_goals_59},
    {14, 0, dm2_towns_goals_3},
    {1, 0, dm2_towns_goals_59},
};
static const DM2_MindEntry dm2_towns_list_57[] = {
    {34, 6, dm2_towns_goals_60},
    {15, 6, dm2_towns_goals_62},
    {27, 0, dm2_towns_goals_4},
    {1, 0, dm2_towns_goals_4},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_58[] = {
    {52, 0, dm2_towns_goals_63},
    {6, 0, dm2_towns_goals_61},
    {3, 0, dm2_towns_goals_60},
    {32, 0, dm2_towns_goals_60},
    {28, 0, dm2_towns_goals_63},
    {34, 14, dm2_towns_goals_60},
    {1, 0, dm2_towns_goals_61},
    {33, 8, dm2_towns_goals_61},
    {42, -4, dm2_towns_goals_5},
    {14, -2, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_59[] = {
    {33, 10, dm2_towns_goals_61},
    {0, 0, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_60[] = {
    {6, 0, dm2_towns_goals_61},
    {50, 6, dm2_towns_goals_62},
    {36, 6, dm2_towns_goals_62},
    {1, 0, dm2_towns_goals_61},
    {42, 6, dm2_towns_goals_5},
    {14, 2, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_61[] = {
    {52, 0, dm2_towns_goals_63},
    {33, 6, dm2_towns_goals_63},
    {3, 0, dm2_towns_goals_60},
    {32, 0, dm2_towns_goals_60},
    {28, 0, dm2_towns_goals_63},
    {34, 24, dm2_towns_goals_60},
    {14, -4, dm2_towns_goals_3},
    {1, 2, dm2_towns_goals_61},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_62[] = {
    {3, 0, dm2_towns_goals_60},
    {6, 0, dm2_towns_goals_61},
    {32, 0, dm2_towns_goals_60},
    {34, 24, dm2_towns_goals_60},
    {1, 3, dm2_towns_goals_61},
    {14, -4, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_63[] = {
    {6, 0, dm2_towns_goals_4},
    {27, 0, dm2_towns_goals_4},
    {1, 0, dm2_towns_goals_4},
    {0, 3, dm2_towns_goals_0},
    {2, 0, dm2_towns_goals_64},
};
static const DM2_MindEntry dm2_towns_list_64[] = {
    {51, 0, dm2_towns_goals_9},
    {42, 0, dm2_towns_goals_64},
    {1, 0, dm2_towns_goals_64},
    {14, 0, dm2_towns_goals_3},
    {2, 0, dm2_towns_goals_64},
    {0, 2, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_65[] = {
    {42, 0, dm2_towns_goals_65},
    {14, 0, dm2_towns_goals_3},
};
static const DM2_MindEntry dm2_towns_list_66[] = {
    {51, 0, dm2_towns_goals_9},
    {53, 6, dm2_towns_goals_11},
    {14, 0, dm2_towns_goals_3},
};
static const DM2_MindEntry dm2_towns_list_67[] = {
    {43, 10, dm2_towns_goals_66},
    {1, 0, dm2_towns_goals_6},
    {14, 0, dm2_towns_goals_3},
    {0, 3, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_68[] = {
    {10, 0, dm2_towns_goals_67},
    {14, 0, dm2_towns_goals_3},
    {1, 0, dm2_towns_goals_67},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_69[] = {
    {10, 0, dm2_towns_goals_67},
    {1, 0, dm2_towns_goals_6},
    {42, 2, dm2_towns_goals_5},
    {53, 3, dm2_towns_goals_11},
    {33, 16, dm2_towns_goals_5},
    {14, -4, dm2_towns_goals_3},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_70[] = {
    {10, 0, dm2_towns_goals_68},
    {14, 0, dm2_towns_goals_3},
    {1, 0, dm2_towns_goals_68},
    {0, 4, dm2_towns_goals_0},
};
static const DM2_MindEntry dm2_towns_list_71[] = {
    {1, 0, dm2_towns_goals_69},
    {12, 0, dm2_towns_goals_69},
};
static const DM2_MindEntry dm2_towns_list_72[] = {
    {15, 0, dm2_towns_goals_70},
};
static const DM2_MindEntry dm2_towns_list_73[] = {
    {54, 0, dm2_towns_goals_71},
};
static const DM2_MindList dm2_towns_lists[74] = {
    {dm2_towns_list_0, 4},
    {dm2_towns_list_1, 3},
    {dm2_towns_list_2, 4},
    {dm2_towns_list_3, 2},
    {dm2_towns_list_4, 1},
    {dm2_towns_list_5, 2},
    {dm2_towns_list_6, 1},
    {dm2_towns_list_7, 1},
    {dm2_towns_list_8, 4},
    {dm2_towns_list_9, 5},
    {dm2_towns_list_10, 4},
    {dm2_towns_list_11, 5},
    {dm2_towns_list_12, 5},
    {dm2_towns_list_13, 4},
    {dm2_towns_list_14, 3},
    {dm2_towns_list_15, 2},
    {dm2_towns_list_16, 7},
    {dm2_towns_list_17, 9},
    {dm2_towns_list_18, 6},
    {dm2_towns_list_19, 9},
    {dm2_towns_list_20, 5},
    {dm2_towns_list_21, 4},
    {dm2_towns_list_22, 2},
    {dm2_towns_list_23, 1},
    {dm2_towns_list_24, 2},
    {dm2_towns_list_25, 2},
    {dm2_towns_list_26, 2},
    {dm2_towns_list_27, 2},
    {dm2_towns_list_28, 6},
    {dm2_towns_list_29, 5},
    {dm2_towns_list_30, 6},
    {dm2_towns_list_31, 2},
    {dm2_towns_list_32, 7},
    {dm2_towns_list_33, 7},
    {dm2_towns_list_34, 6},
    {dm2_towns_list_35, 3},
    {dm2_towns_list_36, 2},
    {dm2_towns_list_37, 2},
    {dm2_towns_list_38, 5},
    {dm2_towns_list_39, 8},
    {dm2_towns_list_40, 3},
    {dm2_towns_list_41, 3},
    {dm2_towns_list_42, 3},
    {dm2_towns_list_43, 4},
    {dm2_towns_list_44, 1},
    {dm2_towns_list_45, 1},
    {dm2_towns_list_46, 3},
    {dm2_towns_list_47, 3},
    {dm2_towns_list_48, 1},
    {dm2_towns_list_49, 8},
    {dm2_towns_list_50, 6},
    {dm2_towns_list_51, 6},
    {dm2_towns_list_52, 3},
    {dm2_towns_list_53, 5},
    {dm2_towns_list_54, 2},
    {dm2_towns_list_55, 2},
    {dm2_towns_list_56, 4},
    {dm2_towns_list_57, 5},
    {dm2_towns_list_58, 11},
    {dm2_towns_list_59, 2},
    {dm2_towns_list_60, 7},
    {dm2_towns_list_61, 9},
    {dm2_towns_list_62, 7},
    {dm2_towns_list_63, 5},
    {dm2_towns_list_64, 6},
    {dm2_towns_list_65, 2},
    {dm2_towns_list_66, 3},
    {dm2_towns_list_67, 4},
    {dm2_towns_list_68, 4},
    {dm2_towns_list_69, 7},
    {dm2_towns_list_70, 4},
    {dm2_towns_list_71, 2},
    {dm2_towns_list_72, 1},
    {dm2_towns_list_73, 1},
};
#define DM2_TOWNS_LIST_STROLL 6
#define DM2_TOWNS_LIST_IDLE 7
static const DM2_MindRule dm2_towns_rules_0[] = {
    {0x8000, 6}, {0x0000, 0},
};
static const DM2_MindRule dm2_towns_rules_1[] = {
    {0x8000, 6}, {0x0020, 1}, {0x4008, 2}, {0x0008, 1}, {0x0040, 1},
    {0x0004, 2}, {0x4000, 8}, {0x0000, 8},
};
static const DM2_MindRule dm2_towns_rules_2[] = {
    {0x8004, 5}, {0x8000, 6}, {0x0020, 1}, {0x0008, 1}, {0x0044, 0},
    {0x0040, 1}, {0x0004, 0}, {0x0000, 9},
};
static const DM2_MindRule dm2_towns_rules_3[] = {
    {0x8100, 15}, {0x8000, 6}, {0x0020, 1}, {0x0140, 11}, {0x0040, 1},
    {0x4008, 11}, {0x0008, 10}, {0x0100, 11}, {0x0004, 12}, {0x4000, 14},
    {0x0000, 13},
};
static const DM2_MindRule dm2_towns_rules_4[] = {
    {0x8000, 18}, {0x0008, 1}, {0x0040, 1}, {0x0020, 17}, {0x0004, 17},
    {0x4000, 17}, {0x0000, 16},
};
static const DM2_MindRule dm2_towns_rules_5[] = {
    {0x8000, 6}, {0x0008, 1}, {0x0040, 1}, {0x0000, 19},
};
static const DM2_MindRule dm2_towns_rules_6[] = {
    {0x8004, 5}, {0x8000, 6}, {0x0008, 1}, {0x0044, 19}, {0x0040, 1},
    {0x0004, 19}, {0xc021, 19}, {0x0000, 20},
};
static const DM2_MindRule dm2_towns_rules_7[] = {
    {0x8000, 6}, {0x0000, 21},
};
static const DM2_MindRule dm2_towns_rules_8[] = {
    {0x0010, 4}, {0x0000, 22},
};
static const DM2_MindRule dm2_towns_rules_9[] = {
    {0x0000, 23},
};
static const DM2_MindRule dm2_towns_rules_10[] = {
    {0x0000, 24},
};
static const DM2_MindRule dm2_towns_rules_11[] = {
    {0x0010, 4}, {0x0000, 25},
};
static const DM2_MindRule dm2_towns_rules_12[] = {
    {0x0010, 4}, {0x0000, 26},
};
static const DM2_MindRule dm2_towns_rules_13[] = {
    {0x0010, 4}, {0x0000, 27},
};
static const DM2_MindRule dm2_towns_rules_14[] = {
    {0x0010, 4}, {0x0020, 1}, {0x0008, 1}, {0x0040, 1}, {0x0004, 28},
    {0x0000, 29},
};
static const DM2_MindRule dm2_towns_rules_15[] = {
    {0x0010, 4}, {0x0020, 1}, {0x0008, 30}, {0x0040, 1}, {0x0004, 30},
    {0x0000, 30},
};
static const DM2_MindRule dm2_towns_rules_16[] = {
    {0x0000, 31},
};
static const DM2_MindRule dm2_towns_rules_17[] = {
    {0x8400, 36}, {0x8200, 34}, {0x8000, 7}, {0x0404, 37}, {0x0400, 35},
    {0x0004, 37}, {0x0040, 35}, {0x0008, 35}, {0x0100, 34}, {0x0200, 33},
    {0x0000, 32},
};
static const DM2_MindRule dm2_towns_rules_18[] = {
    {0x8004, 40}, {0x8000, 7}, {0x4008, 39}, {0x0008, 1}, {0x4044, 1},
    {0x0044, 39}, {0x0040, 1}, {0x0020, 39}, {0x0004, 39}, {0x4000, 38},
    {0x0000, 38},
};
static const DM2_MindRule dm2_towns_rules_19[] = {
    {0x0000, 41},
};
static const DM2_MindRule dm2_towns_rules_20[] = {
    {0x8000, 6}, {0x0020, 1}, {0x0008, 1}, {0x0040, 1}, {0x4000, 43},
    {0x0000, 42},
};
static const DM2_MindRule dm2_towns_rules_21[] = {
    {0x0100, 45}, {0x0000, 44},
};
static const DM2_MindRule dm2_towns_rules_22[] = {
    {0x8004, 5}, {0x8000, 7}, {0x0008, 1}, {0x0040, 1}, {0x0020, 47},
    {0x0004, 47}, {0x0000, 46},
};
static const DM2_MindRule dm2_towns_rules_23[] = {
    {0x0000, 48},
};
static const DM2_MindRule dm2_towns_rules_24[] = {
    {0x8004, 5}, {0x8000, 6}, {0x0020, 1}, {0x0008, 1}, {0x0040, 1},
    {0x0100, 50}, {0x0004, 0}, {0x0000, 49},
};
static const DM2_MindRule dm2_towns_rules_25[] = {
    {0x8000, 6}, {0x4008, 51}, {0x0008, 1}, {0x0040, 51}, {0x0000, 51},
};
static const DM2_MindRule dm2_towns_rules_26[] = {
    {0x8000, 6}, {0x0000, 52},
};
static const DM2_MindRule dm2_towns_rules_27[] = {
    {0x8100, 54}, {0x8000, 6}, {0x0020, 1}, {0x0008, 1}, {0x0040, 1},
    {0x0100, 53}, {0x0004, 55}, {0x0000, 56},
};
static const DM2_MindRule dm2_towns_rules_28[] = {
    {0x8100, 59}, {0x8000, 6}, {0x0020, 1}, {0x0144, 0}, {0x0040, 1},
    {0x000c, 60}, {0x0008, 57}, {0x4100, 58}, {0x0100, 58}, {0x4004, 60},
    {0x0004, 60}, {0xc022, 62}, {0x4000, 61}, {0x0000, 61},
};
static const DM2_MindRule dm2_towns_rules_29[] = {
    {0x8000, 6}, {0x0008, 63}, {0x0040, 63}, {0x0000, 64},
};
static const DM2_MindRule dm2_towns_rules_30[] = {
    {0x8000, 6}, {0x0000, 65},
};
static const DM2_MindRule dm2_towns_rules_31[] = {
    {0x8000, 6}, {0x0000, 66},
};
static const DM2_MindRule dm2_towns_rules_32[] = {
    {0x8000, 3}, {0x4008, 1}, {0x0008, 67}, {0x0040, 67}, {0x4000, 67},
    {0x0000, 67},
};
static const DM2_MindRule dm2_towns_rules_33[] = {
    {0x8004, 5}, {0x8000, 6}, {0x0020, 1}, {0x0008, 1}, {0x0044, 69},
    {0x0040, 1}, {0xc020, 69}, {0x0004, 69}, {0x4000, 1}, {0x0000, 68},
};
static const DM2_MindRule dm2_towns_rules_34[] = {
    {0x8004, 5}, {0x8000, 6}, {0x0020, 1}, {0x4008, 69}, {0x0008, 1},
    {0x0044, 69}, {0x0040, 1}, {0xc020, 69}, {0x0004, 69}, {0x4000, 70},
    {0x0000, 70},
};
static const DM2_MindRule dm2_towns_rules_35[] = {
    {0x0000, 71},
};
static const DM2_MindRule dm2_towns_rules_36[] = {
    {0x0000, 72},
};
static const DM2_MindRule dm2_towns_rules_37[] = {
    {0x8000, 7}, {0x0000, 73},
};
static const DM2_MindRule *const dm2_towns_rules[42] = {
    dm2_towns_rules_0, dm2_towns_rules_4, dm2_towns_rules_7, dm2_towns_rules_1,
    dm2_towns_rules_19, dm2_towns_rules_2, dm2_towns_rules_20, dm2_towns_rules_9,
    dm2_towns_rules_8, dm2_towns_rules_11, dm2_towns_rules_12, dm2_towns_rules_10,
    dm2_towns_rules_13, dm2_towns_rules_17, dm2_towns_rules_5, dm2_towns_rules_3,
    dm2_towns_rules_0, dm2_towns_rules_18, dm2_towns_rules_21, dm2_towns_rules_22,
    dm2_towns_rules_14, dm2_towns_rules_0, dm2_towns_rules_23, dm2_towns_rules_24,
    dm2_towns_rules_25, dm2_towns_rules_16, dm2_towns_rules_26, dm2_towns_rules_0,
    dm2_towns_rules_27, dm2_towns_rules_28, dm2_towns_rules_29, dm2_towns_rules_30,
    dm2_towns_rules_31, dm2_towns_rules_32, dm2_towns_rules_33, dm2_towns_rules_34,
    dm2_towns_rules_6, dm2_towns_rules_15, dm2_towns_rules_35, dm2_towns_rules_36,
    dm2_towns_rules_37, dm2_towns_rules_15,
};
static const uint8_t dm2_towns_steps_0[][7] = {
    {0x3f, 0xfb, 0xfd, 0x00, 0x00, 0x00, 0x00},
    {0x40, 0xfe, 0xfd, 0x00, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_1[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x04, 0x00},
    {0x53, 0xfe, 0xfd, 0x00, 0x00, 0x04, 0x01},
};
static const uint8_t dm2_towns_steps_2[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x05, 0x00},
    {0x53, 0xfe, 0xfd, 0x00, 0x00, 0x05, 0x01},
};
static const uint8_t dm2_towns_steps_3[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x02, 0x00},
    {0x52, 0xfe, 0xfd, 0x00, 0x00, 0x02, 0x01},
};
static const uint8_t dm2_towns_steps_4[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x03, 0x00},
    {0x52, 0xfe, 0xfd, 0x00, 0x00, 0x03, 0x01},
};
static const uint8_t dm2_towns_steps_5[][7] = {
    {0x52, 0xfe, 0xfd, 0x00, 0x00, 0x06, 0x00},
};
static const uint8_t dm2_towns_steps_6[][7] = {
    {0x52, 0xfe, 0xfd, 0x00, 0x00, 0x07, 0x00},
};
static const uint8_t dm2_towns_steps_7[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x02, 0x00},
};
static const uint8_t dm2_towns_steps_8[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x03, 0x00},
};
static const uint8_t dm2_towns_steps_9[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x0c, 0x00},
    {0x58, 0xfe, 0xfd, 0x00, 0x00, 0x0c, 0x01},
};
static const uint8_t dm2_towns_steps_10[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x0d, 0x00},
    {0x58, 0xfe, 0xfd, 0x00, 0x00, 0x0d, 0x01},
};
static const uint8_t dm2_towns_steps_11[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x09, 0x01},
};
static const uint8_t dm2_towns_steps_12[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x08, 0x00},
};
static const uint8_t dm2_towns_steps_13[][7] = {
    {0x41, 0xfe, 0xfd, 0x00, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_14[][7] = {
    {0x43, 0xfe, 0xfd, 0x00, 0x00, 0x01, 0x21},
};
static const uint8_t dm2_towns_steps_15[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x0a, 0x00},
};
static const uint8_t dm2_towns_steps_16[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x10, 0x00},
};
static const uint8_t dm2_towns_steps_17[][7] = {
    {0x54, 0xfb, 0xfb, 0x00, 0x00, 0x00, 0x00},
    {0x5e, 0xfb, 0xfb, 0x33, 0x00, 0x00, 0x00},
    {0x4f, 0xfe, 0xfd, 0xff, 0x00, 0x01, 0x0e},
};
static const uint8_t dm2_towns_steps_18[][7] = {
    {0x54, 0xfb, 0xfb, 0x00, 0x00, 0x00, 0x00},
    {0x4f, 0xfb, 0xfb, 0xff, 0x00, 0x01, 0x0e},
    {0x50, 0xfe, 0xfe, 0x00, 0x03, 0x01, 0x13},
};
static const uint8_t dm2_towns_steps_19[][7] = {
    {0x55, 0xfe, 0xfd, 0x00, 0x00, 0x01, 0x22},
};
static const uint8_t dm2_towns_steps_20[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x0b, 0x00},
};
static const uint8_t dm2_towns_steps_21[][7] = {
    {0x57, 0xfe, 0xfe, 0x00, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_22[][7] = {
    {0x57, 0xfe, 0xfe, 0x02, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_23[][7] = {
    {0x4e, 0xfe, 0xfe, 0xff, 0xff, 0x01, 0x1a},
};
static const uint8_t dm2_towns_steps_24[][7] = {
    {0x50, 0xfe, 0xfe, 0x00, 0x03, 0x01, 0x13},
};
static const uint8_t dm2_towns_steps_25[][7] = {
    {0x50, 0xfe, 0xfe, 0x00, 0x04, 0x01, 0x14},
};
static const uint8_t dm2_towns_steps_26[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x0f, 0x00},
};
static const uint8_t dm2_towns_steps_27[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x0f, 0x00},
    {0x5c, 0xfe, 0xfd, 0x00, 0x00, 0x0f, 0x01},
};
static const uint8_t dm2_towns_steps_28[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x01, 0x17},
};
static const uint8_t dm2_towns_steps_29[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x01, 0x18},
};
static const uint8_t dm2_towns_steps_30[][7] = {
    {0x5d, 0xfe, 0xfd, 0x00, 0x00, 0x01, 0x19},
};
static const uint8_t dm2_towns_steps_31[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x1c},
    {0x5f, 0xfb, 0xfd, 0xff, 0x00, 0x01, 0x1b},
    {0x50, 0xfe, 0xfe, 0x00, 0x04, 0x01, 0x14},
};
static const uint8_t dm2_towns_steps_32[][7] = {
    {0x4f, 0xfe, 0xfd, 0xff, 0x00, 0x01, 0x0e},
};
static const uint8_t dm2_towns_steps_33[][7] = {
    {0x5b, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x1d},
    {0x50, 0xfe, 0xfe, 0x00, 0x03, 0x01, 0x13},
};
static const uint8_t dm2_towns_steps_34[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x20},
    {0x60, 0xfe, 0xfd, 0x00, 0x00, 0x01, 0xe0},
};
static const uint8_t dm2_towns_steps_35[][7] = {
    {0x5a, 0xfb, 0xfd, 0x00, 0x00, 0x0e, 0x00},
    {0x5a, 0xfb, 0xfd, 0x01, 0x00, 0x0e, 0x01},
    {0x5a, 0xfe, 0xfd, 0x02, 0x00, 0x0e, 0x02},
};
static const uint8_t dm2_towns_steps_36[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x09, 0x00},
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x08, 0x00},
};
static const uint8_t dm2_towns_steps_37[][7] = {
    {0x50, 0xf8, 0xfb, 0x08, 0x12, 0x00, 0x00},
    {0x42, 0xf9, 0xfb, 0x05, 0x00, 0x00, 0x00},
    {0x50, 0xfb, 0xfb, 0x08, 0x11, 0x00, 0x00},
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x0a, 0x00},
    {0x41, 0xfe, 0xfd, 0x00, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_38[][7] = {
    {0x50, 0x03, 0xfb, 0x08, 0x12, 0x00, 0x00},
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x0a, 0x00},
    {0x42, 0xf9, 0xfb, 0x05, 0x00, 0x00, 0x00},
    {0x50, 0xfb, 0xfb, 0x08, 0x11, 0x00, 0x00},
    {0x51, 0xfb, 0xf9, 0x00, 0x00, 0x10, 0x16},
    {0x41, 0xfe, 0xfd, 0x00, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_39[][7] = {
    {0x50, 0xf8, 0xfb, 0x08, 0x12, 0x00, 0x00},
    {0x42, 0xf9, 0xfb, 0x05, 0x00, 0x00, 0x00},
    {0x50, 0xfb, 0xfb, 0x08, 0x11, 0x00, 0x00},
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x10, 0x16},
    {0x43, 0xfa, 0xfd, 0x00, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_40[][7] = {
    {0x50, 0xfe, 0xfe, 0x09, 0x01, 0x01, 0x0a},
};
static const uint8_t dm2_towns_steps_41[][7] = {
    {0x50, 0xfe, 0xfe, 0x08, 0x01, 0x01, 0x0a},
};
static const uint8_t dm2_towns_steps_42[][7] = {
    {0x50, 0xfe, 0xfe, 0x08, 0x01, 0x04, 0x00},
};
static const uint8_t dm2_towns_steps_43[][7] = {
    {0x50, 0xfe, 0xfe, 0x08, 0x01, 0x02, 0x00},
};
static const uint8_t dm2_towns_steps_44[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x0b},
    {0x4e, 0xfe, 0xfe, 0xff, 0xff, 0x01, 0x1a},
};
static const uint8_t dm2_towns_steps_45[][7] = {
    {0x54, 0xfb, 0xfb, 0x00, 0x00, 0x00, 0x00},
    {0x51, 0xfb, 0xf8, 0x00, 0x00, 0x0c, 0x00},
    {0x58, 0xfb, 0xfb, 0x00, 0x00, 0x0c, 0x01},
    {0x50, 0xfb, 0xfb, 0x02, 0x10, 0x00, 0x00},
    {0x50, 0xfe, 0xfe, 0x0a, 0x01, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_46[][7] = {
    {0x51, 0xfb, 0x0e, 0x00, 0x00, 0x01, 0x0a},
    {0x46, 0xfb, 0x04, 0x7f, 0x00, 0x01, 0x0b},
    {0x4d, 0xfb, 0xfb, 0x7f, 0x00, 0x01, 0x0b},
    {0x4e, 0xf9, 0xfb, 0x7f, 0x47, 0x00, 0x01},
    {0x46, 0xfb, 0x09, 0x7f, 0x01, 0x01, 0x0b},
    {0x4c, 0xfb, 0xfd, 0x03, 0x00, 0x01, 0x0b},
    {0x4d, 0xfb, 0xfb, 0x7f, 0x00, 0x01, 0x0b},
    {0x4c, 0xfb, 0xfd, 0x01, 0x00, 0x01, 0x0b},
    {0x4e, 0xf9, 0xfb, 0x7f, 0x47, 0x00, 0x01},
    {0x46, 0xfb, 0x0e, 0x7f, 0x03, 0x01, 0x0b},
    {0x4c, 0xfb, 0xfd, 0x01, 0x00, 0x01, 0x0b},
    {0x4d, 0xfb, 0xfb, 0x7f, 0x00, 0x01, 0x0b},
    {0x4c, 0xfb, 0xfd, 0x03, 0x00, 0x01, 0x0b},
    {0x4e, 0xf9, 0xfb, 0x7f, 0x47, 0x00, 0x01},
    {0x43, 0xfe, 0xfe, 0x00, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_47[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x01, 0x0a},
};
static const uint8_t dm2_towns_steps_48[][7] = {
    {0x51, 0xfe, 0xfd, 0x00, 0x00, 0x01, 0x0c},
};
static const uint8_t dm2_towns_steps_49[][7] = {
    {0x44, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x0b},
    {0x4e, 0xf9, 0xfb, 0x7f, 0x47, 0x00, 0x01},
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x0a},
    {0x46, 0x20, 0xfb, 0x7f, 0x01, 0x01, 0x0b},
    {0x46, 0x24, 0xfb, 0x7f, 0x03, 0x01, 0x0b},
    {0xf6, 0x00, 0x00, 0x00, 0x00, 0x01, 0x0b},
    {0x46, 0x0b, 0xfb, 0x7f, 0x00, 0x01, 0x0b},
    {0x45, 0x0b, 0xfb, 0x01, 0x01, 0x00, 0x00},
    {0x51, 0xfb, 0xfb, 0x00, 0x00, 0x04, 0x00},
    {0x45, 0xfb, 0xf9, 0x00, 0x01, 0x04, 0x01},
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x0a},
    {0x48, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x0b},
    {0x47, 0xfb, 0xfb, 0x7f, 0x00, 0x01, 0x0b},
    {0x4d, 0xfb, 0xfb, 0x47, 0x00, 0x01, 0x1e},
    {0x4e, 0xf9, 0xfb, 0xff, 0x47, 0x00, 0x01},
    {0xf6, 0x01, 0xff, 0x00, 0x00, 0x01, 0x1e},
    {0xf6, 0x00, 0x05, 0x00, 0x00, 0x01, 0x1e},
    {0x45, 0xfb, 0x28, 0x01, 0x02, 0x01, 0x1e},
    {0x49, 0xfb, 0xfa, 0x01, 0x00, 0x01, 0x1e},
    {0xf6, 0x00, 0x06, 0x00, 0x00, 0x41, 0x1e},
    {0x4a, 0xfb, 0x0d, 0x00, 0x00, 0x41, 0x1e},
    {0x4b, 0xfb, 0x0d, 0x00, 0x00, 0x41, 0x1e},
    {0x59, 0xfb, 0xfd, 0x03, 0x00, 0x41, 0x1e},
    {0x4c, 0xfb, 0xfd, 0x01, 0x00, 0x41, 0x1e},
    {0x4b, 0xfb, 0x1d, 0x01, 0x00, 0x41, 0x1e},
    {0x4c, 0xfb, 0xfd, 0x01, 0x00, 0x41, 0x1e},
    {0x4d, 0xfb, 0xfb, 0x7f, 0x00, 0x41, 0x1e},
    {0x46, 0x1f, 0xfb, 0x7f, 0x02, 0x01, 0x0b},
    {0x4e, 0xf9, 0x2a, 0x7f, 0x47, 0x00, 0x01},
    {0x4c, 0x0d, 0xfd, 0x03, 0x00, 0x41, 0x1e},
    {0x4e, 0xf9, 0x0b, 0x7f, 0x47, 0x00, 0x01},
    {0x4f, 0x1b, 0xfd, 0x1d, 0x00, 0x01, 0x0b},
    {0x4c, 0xfb, 0xfd, 0x03, 0x00, 0x01, 0x0b},
    {0x4d, 0xfb, 0xfb, 0x7f, 0x00, 0x01, 0x0b},
    {0x4c, 0xfb, 0xfd, 0x01, 0x00, 0x01, 0x0b},
    {0x4e, 0xf9, 0x04, 0x7f, 0x47, 0x00, 0x01},
    {0x4c, 0xfb, 0xfd, 0x01, 0x00, 0x01, 0x0b},
    {0x4d, 0xfb, 0xfb, 0x7f, 0x00, 0x01, 0x0b},
    {0x4c, 0xfb, 0xfd, 0x03, 0x00, 0x01, 0x0b},
    {0x4e, 0xf9, 0x05, 0x7f, 0x47, 0x00, 0x01},
    {0x4d, 0xfb, 0xfb, 0x7f, 0x00, 0x01, 0x0b},
    {0x4e, 0x05, 0x05, 0x7f, 0x47, 0x00, 0x01},
    {0x50, 0xfe, 0xfe, 0x09, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_50[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x0c},
    {0x4e, 0xf9, 0xfb, 0x7f, 0x47, 0x00, 0x01},
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x01, 0x0c},
    {0x46, 0x09, 0xfb, 0x29, 0x02, 0x01, 0x1f},
    {0x46, 0xf8, 0x0a, 0xa8, 0x02, 0x01, 0x1f},
    {0x46, 0xf8, 0x0a, 0xa8, 0x02, 0x01, 0x1f},
    {0x4f, 0xfa, 0xfd, 0x1f, 0x00, 0x01, 0x0d},
    {0x4f, 0xfb, 0xfd, 0x1d, 0x00, 0x01, 0x0d},
    {0x61, 0x03, 0x05, 0x14, 0x00, 0x01, 0x1f},
    {0x4f, 0x05, 0x05, 0x1e, 0x00, 0x01, 0x0d},
    {0x46, 0xfb, 0x0f, 0x28, 0x00, 0x01, 0x1f},
    {0x59, 0xfb, 0xfd, 0x00, 0x00, 0x41, 0x1f},
    {0x4d, 0xfb, 0xfb, 0x7f, 0x00, 0x41, 0x1f},
    {0x4e, 0xf9, 0xfb, 0xbe, 0xfe, 0x40, 0x01},
    {0x59, 0xfb, 0xfd, 0x01, 0x00, 0x41, 0x1f},
    {0x46, 0xfb, 0xf8, 0x47, 0x02, 0x01, 0x1f},
    {0x4f, 0xfa, 0xfd, 0x1d, 0x00, 0x01, 0x1f},
    {0x46, 0x16, 0xfb, 0x28, 0x02, 0x01, 0x1f},
    {0x46, 0x16, 0xfb, 0x28, 0x03, 0x01, 0x1f},
    {0x46, 0x16, 0xfb, 0xa8, 0x00, 0x01, 0x1f},
    {0x46, 0x16, 0xfb, 0xa8, 0x01, 0x01, 0x1f},
    {0x4f, 0x18, 0x18, 0x1d, 0x00, 0x01, 0x1f},
    {0x4c, 0x03, 0x03, 0x01, 0x00, 0x01, 0x1f},
    {0x59, 0x04, 0x09, 0x03, 0x00, 0x01, 0x1f},
    {0x62, 0xfb, 0xf8, 0x3e, 0xff, 0x00, 0x00},
    {0x47, 0x03, 0x03, 0x3e, 0x00, 0x01, 0x1f},
    {0x50, 0xfe, 0xfe, 0x09, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_51[][7] = {
    {0x56, 0xfe, 0xfd, 0x00, 0x00, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_52[][7] = {
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x04, 0x00},
    {0x42, 0xf9, 0xfb, 0x4e, 0x00, 0x00, 0x00},
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x02, 0x00},
    {0x4e, 0xf9, 0xfb, 0x4e, 0xfe, 0x00, 0x01},
    {0x50, 0xfe, 0xfe, 0x0a, 0x11, 0x00, 0x00},
};
static const uint8_t dm2_towns_steps_53[][7] = {
    {0x50, 0xf8, 0xfb, 0x08, 0x12, 0x00, 0x00},
    {0x42, 0xf9, 0xfb, 0x05, 0x00, 0x00, 0x00},
    {0x50, 0xfb, 0xfb, 0x08, 0x11, 0x00, 0x00},
    {0x51, 0xfb, 0xfd, 0x00, 0x00, 0x0b, 0x00},
    {0x43, 0xfa, 0xfd, 0x00, 0x00, 0x00, 0x00},
};
static const DM2_MindMachine dm2_towns_machines[56] = {
    {dm2_towns_steps_0, (int)(sizeof(dm2_towns_steps_0) / 7)},
    {dm2_towns_steps_3, (int)(sizeof(dm2_towns_steps_3) / 7)},
    {dm2_towns_steps_4, (int)(sizeof(dm2_towns_steps_4) / 7)},
    {dm2_towns_steps_1, (int)(sizeof(dm2_towns_steps_1) / 7)},
    {dm2_towns_steps_2, (int)(sizeof(dm2_towns_steps_2) / 7)},
    {dm2_towns_steps_5, (int)(sizeof(dm2_towns_steps_5) / 7)},
    {dm2_towns_steps_6, (int)(sizeof(dm2_towns_steps_6) / 7)},
    {dm2_towns_steps_7, (int)(sizeof(dm2_towns_steps_7) / 7)},
    {dm2_towns_steps_8, (int)(sizeof(dm2_towns_steps_8) / 7)},
    {dm2_towns_steps_51, (int)(sizeof(dm2_towns_steps_51) / 7)},
    {dm2_towns_steps_9, (int)(sizeof(dm2_towns_steps_9) / 7)},
    {dm2_towns_steps_10, (int)(sizeof(dm2_towns_steps_10) / 7)},
    {dm2_towns_steps_11, (int)(sizeof(dm2_towns_steps_11) / 7)},
    {dm2_towns_steps_36, (int)(sizeof(dm2_towns_steps_36) / 7)},
    {dm2_towns_steps_12, (int)(sizeof(dm2_towns_steps_12) / 7)},
    {dm2_towns_steps_32, (int)(sizeof(dm2_towns_steps_32) / 7)},
    {dm2_towns_steps_13, (int)(sizeof(dm2_towns_steps_13) / 7)},
    {dm2_towns_steps_14, (int)(sizeof(dm2_towns_steps_14) / 7)},
    {dm2_towns_steps_15, (int)(sizeof(dm2_towns_steps_15) / 7)},
    {dm2_towns_steps_37, (int)(sizeof(dm2_towns_steps_37) / 7)},
    {dm2_towns_steps_38, (int)(sizeof(dm2_towns_steps_38) / 7)},
    {dm2_towns_steps_39, (int)(sizeof(dm2_towns_steps_39) / 7)},
    {dm2_towns_steps_47, (int)(sizeof(dm2_towns_steps_47) / 7)},
    {dm2_towns_steps_48, (int)(sizeof(dm2_towns_steps_48) / 7)},
    {dm2_towns_steps_49, (int)(sizeof(dm2_towns_steps_49) / 7)},
    {dm2_towns_steps_50, (int)(sizeof(dm2_towns_steps_50) / 7)},
    {dm2_towns_steps_19, (int)(sizeof(dm2_towns_steps_19) / 7)},
    {dm2_towns_steps_20, (int)(sizeof(dm2_towns_steps_20) / 7)},
    {dm2_towns_steps_23, (int)(sizeof(dm2_towns_steps_23) / 7)},
    {dm2_towns_steps_21, (int)(sizeof(dm2_towns_steps_21) / 7)},
    {dm2_towns_steps_22, (int)(sizeof(dm2_towns_steps_22) / 7)},
    {dm2_towns_steps_35, (int)(sizeof(dm2_towns_steps_35) / 7)},
    {dm2_towns_steps_33, (int)(sizeof(dm2_towns_steps_33) / 7)},
    {dm2_towns_steps_24, (int)(sizeof(dm2_towns_steps_24) / 7)},
    {dm2_towns_steps_25, (int)(sizeof(dm2_towns_steps_25) / 7)},
    {dm2_towns_steps_46, (int)(sizeof(dm2_towns_steps_46) / 7)},
    {dm2_towns_steps_17, (int)(sizeof(dm2_towns_steps_17) / 7)},
    {dm2_towns_steps_26, (int)(sizeof(dm2_towns_steps_26) / 7)},
    {dm2_towns_steps_27, (int)(sizeof(dm2_towns_steps_27) / 7)},
    {dm2_towns_steps_45, (int)(sizeof(dm2_towns_steps_45) / 7)},
    {dm2_towns_steps_28, (int)(sizeof(dm2_towns_steps_28) / 7)},
    {dm2_towns_steps_14, (int)(sizeof(dm2_towns_steps_14) / 7)},
    {dm2_towns_steps_29, (int)(sizeof(dm2_towns_steps_29) / 7)},
    {dm2_towns_steps_30, (int)(sizeof(dm2_towns_steps_30) / 7)},
    {dm2_towns_steps_41, (int)(sizeof(dm2_towns_steps_41) / 7)},
    {dm2_towns_steps_40, (int)(sizeof(dm2_towns_steps_40) / 7)},
    {dm2_towns_steps_42, (int)(sizeof(dm2_towns_steps_42) / 7)},
    {dm2_towns_steps_43, (int)(sizeof(dm2_towns_steps_43) / 7)},
    {dm2_towns_steps_31, (int)(sizeof(dm2_towns_steps_31) / 7)},
    {dm2_towns_steps_31, (int)(sizeof(dm2_towns_steps_31) / 7)},
    {dm2_towns_steps_18, (int)(sizeof(dm2_towns_steps_18) / 7)},
    {dm2_towns_steps_34, (int)(sizeof(dm2_towns_steps_34) / 7)},
    {dm2_towns_steps_52, (int)(sizeof(dm2_towns_steps_52) / 7)},
    {dm2_towns_steps_16, (int)(sizeof(dm2_towns_steps_16) / 7)},
    {dm2_towns_steps_53, (int)(sizeof(dm2_towns_steps_53) / 7)},
    {dm2_towns_steps_44, (int)(sizeof(dm2_towns_steps_44) / 7)},
};
static const uint32_t dm2_towns_flags[42] = {
    0x00000u, 0x00000u, 0x00020u, 0x00180u, 0x000e8u, 0x00020u,
    0x00000u, 0x0008cu, 0x00084u, 0x0008cu, 0x0008cu, 0x000a4u,
    0x00084u, 0x00001u, 0x00000u, 0x00100u, 0x00000u, 0x00002u,
    0x000e8u, 0x00000u, 0x00080u, 0x00000u, 0x000e8u, 0x00000u,
    0x00000u, 0x000a0u, 0x00020u, 0x00002u, 0x00020u, 0x01100u,
    0x00001u, 0x00060u, 0x00001u, 0x00a1bu, 0x00201u, 0x00202u,
    0x00200u, 0x00080u, 0x00080u, 0x000e8u, 0x0040au, 0x00084u,
};
