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
 *   w to z  comes apart, z is the last of it */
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

typedef struct CreatureAct {
    float strike;  /* 0 to 1 */
    float fall;    /* radians that it has fallen back */
    float tall;    /* 1 stands */
    float gone;    /* 0 is whole */
    int sparks;    /* lightning between its hands */
} CreatureAct;

/* Find what picture p shows. Return 0 for a type whose order has to tell. */
static int creature_act(const DM2_ModernPicture *p, CreatureAct *act)
{
    static const float back[5] = { 0.25f, 0.55f, 0.85f, 1.20f, 1.45f };
    static const float heap[5] = { 0.85f, 0.65f, 0.45f, 0.28f, 0.14f };
    int known = 0;
    *act = (CreatureAct){ 0, 0, 1.0f, 0, 0 };
    for (size_t i = 0; i < sizeof(s_acts) / sizeof(s_acts[0]); ++i) {
        const int at = p->field - s_acts[i].first;
        char c;
        if (s_acts[i].type != p->type) continue;
        known = 1;
        if (at < 0 || at >= (int)strlen(s_acts[i].acts)) continue;
        c = s_acts[i].acts[at];
        if (c >= '1' && c <= '9') act->strike = 0.1f * (float)(c - '0');
        else if (c == 'A' || c == 'Z') act->strike = 1.0f;
        else if (c == 'L') act->strike = 0.4f;
        else if (c >= 'a' && c <= 'e') act->fall = back[c - 'a'];
        else if (c >= 'p' && c <= 't') act->tall = heap[c - 'p'];
        else if (c >= 'w' && c <= 'z') act->gone = 0.2f + 0.2f * (float)(c - 'w');
        act->sparks = c == 'L' || c == 'Z';
    }
    return known;
}
