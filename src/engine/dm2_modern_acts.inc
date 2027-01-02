/* What the creatures of DM2 do in each of their pictures. Included by
 * m11_dm2_modern.c.
 *
 * DM2 draws every step of a blow and of a death as a picture of its own (GDAT
 * category CREATURES, one field for each). SKWIN's CREATURE_SEQ tables choose
 * the field, so the field says more than the order that the creature carries
 * out: the same order raises an axe, holds it and brings it down.
 *
 * One letter stands for one picture, from the given field on:
 *   .       stands or walks
 *   1 to 9  a tenth each of the strike: 4 holds the arms at their highest
 *   A       the blow lands
 *   L       the same as 4, with lightning between the hands
 *   Z       the same as A, with lightning between the hands
 *   a to e  falls on its back, e lies
 *   p to t  sinks together, t is a heap
 *   u, v    the heap of s and t comes apart
 *   w to z  comes apart, z is the last of it
 *   X, Y    only a few specks are left */
typedef struct CreatureActs {
    uint8_t type, first;
    const char *acts;
} CreatureActs;

static const CreatureActs s_acts[] = {
    /* Thorn Demon: bites, then the claws of its back, front and side. */
    { 0, 0x01, "3A5A3.5A" }, { 0, 0x14, "5A4" }, { 0, 0x40, "3AA..3" }, { 0, 0x46, "5A3.35A3" },
    /* Slime: it flattens to a puddle and rises again as it crawls. */
    { 9, 0x01, "3578A635AA85..q.rrqqrqqr....qqqq....q" }, { 9, 0x26, "358AA5" }, { 9, 0x2e, "pqrstt" },
    { 12, 0x12, "35AA5.35AA5.35AA5." },             /* stone giant throws itself */
    { 12, 0x25, "3448A.3448A.3448A.3448A" }, { 12, 0x65, "abbcde" },
    { 13, 0x01, "abcde.2444" }, { 13, 0x20, "44A" }, /* beaked plant */
    { 14, 0x01, "2344A..ace.24A8" }, { 14, 0x47, "2344A" }, /* barbarian */
    { 15, 0x01, "3A8.3A3...pqs" },                  /* cave crawler */
    { 16, 0x01, "235ZZ.235ZZ.235ZZ" }, { 16, 0x18, "wxyzz" }, /* spectre */
    { 18, 0x14, "5.5.A.A" }, { 18, 0x2e, "w...x...y...z" }, /* Tree Gorgon */
    { 23, 0x01, "3468A.3468A.3478A.34444.34444.33444.4" }, /* Lord Dragoth */
    { 29, 0x07, "3A8" }, { 29, 0x2a, "wxyz" }, { 29, 0x41, "44AA..44A8" }, /* archer larva */
    { 31, 0x01, "37A.37A.37A.pqstt" },              /* mage with tridents */
    { 32, 0x01, "37Z.3ZZ.3ZZ.pqstt" },              /* hooded mage */
    { 34, 0x04, "A" }, { 34, 0x09, "A" },           /* merchant shows and points */
    { 38, 0x01, "346A8.346A8.346A8.wxyzz" },         /* Mummy */
    { 44, 0x01, "abccde35A83.35A" }, { 44, 0x18, "5A5" }, /* horse-headed fighter */
    { 56, 0x06, "35AA" }, { 56, 0x15, "35AA" }, { 56, 0x2d, "wwxxyz" }, /* tusk plant */
    { 65, 0x01, "3484A.3484A.34A4Atsq..tsq..tsq" }, /* Skeleton, rises from the ground */
    { 66, 0x12, "348468AA847A4A847A..44" }, { 66, 0x2b, "244" }, { 66, 0x31, "344..344" },
    { 66, 0x4f, "44...444" }, { 66, 0x5a, "3444ce34444" }, { 66, 0x77, "244A8" }, /* axe warriors */
    { 68, 0x04, "A" }, { 68, 0x09, "A" }, { 68, 0x2e, "4ZZ..A" }, /* and one that casts */
    { 72, 0x12, "348468AA847A4A847A..44" }, { 72, 0x2b, "244" }, { 72, 0x31, "344..344" },
    { 72, 0x4f, "44...444" }, { 72, 0x5a, "3444ce34444" }, { 72, 0x77, "244A8" },
    { 74, 0x09, "AA8bcdeee" }, { 74, 0x4f, "4AA3.4AA..35A6" }, /* wolf */
    { 82, 0x02, "bcde.247A8.247A8.247A8" }, { 82, 0x2b, "2LLLL" } /* lion man */
};

/* The editions for the Amiga and the FM Towns number most creatures in an
 * older way: four pictures for one pose, for the back, the left, the front and
 * the right. Here one letter stands for one pose, and first is the pose, which
 * is the field divided by four. Pose 0 to 3 walk, 4 stands, 5 and 6 strike and
 * 11 to 14 die. An edition shows a whole blow with one or two pictures. */
static const CreatureActs s_old_acts[] = {
    { 0, 5, "5A" }, { 0, 11, ".suv" },
    { 9, 5, "3A" }, { 9, 11, "qrst" },
    { 12, 17, "qq..44AAq4A" }, { 12, 50, "A" }, { 12, 55, "45" },
    { 13, 11, "zXYY" }, { 13, 41, "A" },
    { 14, 5, "A" }, { 14, 11, "44be" }, { 14, 17, "qq.3" }, { 14, 41, "4" },
    { 15, 5, "A" }, { 15, 11, "zXYY" }, { 15, 16, "5" },
    { 16, 5, "ZZ" }, { 16, 11, "wxyz" },
    { 18, 5, "5A" }, { 18, 11, "xzXY" },
    { 23, 5, "5A" }, { 23, 11, "wxyz" }, { 23, 42, "A" },
    { 29, 5, "3A" }, { 29, 19, "55..AA" }, { 29, 49, "5" },
    { 31, 5, "7Z" }, { 31, 11, "zXYY" }, { 31, 41, "Z" },
    { 32, 5, "7Z" }, { 32, 11, "zXYY" }, { 32, 41, "Z" },
    { 34, 17, "pp" }, { 34, 26, "A" }, { 34, 46, "A" }, { 34, 50, "5" },
    { 38, 5, "A" }, { 38, 11, "wxyz" },
    { 44, 5, "A" }, { 44, 50, "5" },
    { 56, 5, "A" }, { 56, 11, "pqrr" },
    { 65, 5, "A" }, { 65, 7, "sq" },
    { 66, 5, "5Aqq" }, { 66, 17, "qq..444" },
    { 67, 17, "pp" }, { 67, 26, "A" }, { 67, 46, "A" }, { 67, 50, "5" },
    { 68, 17, "pp" }, { 68, 26, "A" }, { 68, 46, "A" }, { 68, 50, "5" },
    { 72, 5, "5Aqq" }, { 72, 17, "qq..444" },
    { 74, 5, "A" },
    { 82, 5, "AL" }
};

/* Return 1 if creature type is numbered in the older way. The Amiga has the
 * seven below as the PC has them, and the FM Towns has none. */
static int old_poses(const DM2_ModernScene *scene, int type)
{
    return scene->sixteen && (scene->towns || !(type == 31 || type == 32 || type == 65 ||
        type == 66 || type == 72 || type == 73 || type == 74));
}

typedef struct CreatureAct {
    float strike;  /* 0 to 1 */
    float fall;    /* radians that it has fallen back */
    float tall;    /* 1 stands */
    float gone;    /* 0 is whole */
    int sparks;    /* lightning between its hands */
} CreatureAct;

/* Find what picture p shows. Return 0 for a type whose order has to tell. */
static int creature_act(const DM2_ModernScene *scene, const DM2_ModernPicture *p,
                        CreatureAct *act)
{
    static const float back[5] = { 0.25f, 0.55f, 0.85f, 1.20f, 1.45f };
    static const float heap[5] = { 0.85f, 0.65f, 0.45f, 0.28f, 0.14f };
    const int old = old_poses(scene, p->type);
    const CreatureActs *acts = old ? s_old_acts : s_acts;
    const size_t count = old ? sizeof(s_old_acts) / sizeof(s_old_acts[0]) :
        sizeof(s_acts) / sizeof(s_acts[0]);
    int known = 0;
    *act = (CreatureAct){ 0, 0, 1.0f, 0, 0 };
    for (size_t i = 0; i < count; ++i) {
        const int at = (old ? p->field >> 2 : p->field) - acts[i].first;
        char c;
        if (acts[i].type != p->type) continue;
        known = 1;
        if (at < 0 || at >= (int)strlen(acts[i].acts)) continue;
        c = acts[i].acts[at];
        if (c >= '1' && c <= '9') act->strike = 0.1f * (float)(c - '0');
        else if (c == 'A' || c == 'Z') act->strike = 1.0f;
        else if (c == 'L') act->strike = 0.4f;
        else if (c >= 'a' && c <= 'e') act->fall = back[c - 'a'];
        else if (c >= 'p' && c <= 't') act->tall = heap[c - 'p'];
        else if (c == 'u' || c == 'v') {
            act->tall = heap[c - 'u' + 3];
            act->gone = c == 'u' ? 0.5f : 0.8f;
        } else if (c == 'X' || c == 'Y') act->gone = c == 'X' ? 0.90f : 0.96f;
        else if (c >= 'w' && c <= 'z') act->gone = 0.2f + 0.2f * (float)(c - 'w');
        act->sparks = c == 'L' || c == 'Z';
    }
    return known;
}
