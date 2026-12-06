/* Keep source/side-effect oracles active in Release builds. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dm1_v1_i34e_end_anim_pc34.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t bytes[8192];
static size_t used;
static void word(uint8_t *p, unsigned n) {
    p[0] = (uint8_t)(n >> 8);
    p[1] = (uint8_t)n;
}
static size_t rec(const char *tag, unsigned a, const uint8_t *p, size_t n) {
    size_t at = used;
    assert(used + 6 + n <= sizeof(bytes));
    bytes[used] = tag[0];
    bytes[used + 1] = tag[1];
    word(bytes + used + 2, (unsigned)n);
    word(bytes + used + 4, a);
    if (n)
        memcpy(bytes + used + 6, p, n);
    used += 6 + n;
    return at;
}
static void fresh(void) {
    static const uint8_t an[] = {1, 64, 0, 200, 0, 4, 0, 0};
    used = 0;
    rec("AN", 0, an, 8);
}
static size_t frame(unsigned a) {
    static const uint8_t opaque[5] = {0, 0, 0, 0, 0};
    return rec("DL", a, opaque, 5);
}
static unsigned drain(DM1_V1I34EEndAnimPc34 *v, size_t *positions,
                      unsigned capacity) {
    DM1_V1I34EEndEventPc34 e;
    int rc;
    unsigned count = 0;
    while ((rc = dm1_v1_i34e_end_anim_pc34_next(v, &e)) > 0) {
        if (e.kind == DM1_V1_I34E_END_FRAME) {
            assert(count < capacity);
            positions[count++] = e.offset;
        }
    }
    assert(rc == 0);
    return count;
}
static int fails(DM1_V1I34EEndAnimPc34 *v) {
    DM1_V1I34EEndEventPc34 e;
    int rc;
    unsigned count = 0;
    while ((rc = dm1_v1_i34e_end_anim_pc34_next(v, &e)) > 0)
        assert(++count < 100000);
    return rc == -1;
}
static void loop_tests(void) {
    for (unsigned count = 0; count <= 11; count++) {
        fresh();
        rec("FO", count, NULL, 0);
        size_t a = frame(4), b = frame(5);
        rec("NE", 0, NULL, 0);
        size_t c = frame(6);
        rec("DO", 0, NULL, 0);
        rec("BN", 0, NULL, 0);
        size_t r = frame(7);
        DM1_V1I34EEndAnimPc34 v;
        size_t pos[32];
        assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 1000, 0, 0, 1));
        unsigned n = drain(&v, pos, 32);
        unsigned repeats = count >= 2 && count <= 10 ? count - 1 : 0;
        assert(n == 3 + 2 * repeats && pos[0] == a && pos[1] == b);
        for (unsigned j = 0; j < repeats; j++)
            assert(pos[2 + 2 * j] == c && pos[3 + 2 * j] == b);
        assert(pos[n - 1] == r && v.depth == 0 && v.pending_jump == SIZE_MAX);
    }
    fresh();
    rec("FO", 2, NULL, 0);
    frame(4);
    rec("FO", 2, NULL, 0);
    frame(4);
    frame(4);
    rec("NE", 0, NULL, 0);
    frame(4);
    rec("NE", 0, NULL, 0);
    frame(4);
    frame(4);
    DM1_V1I34EEndAnimPc34 v;
    size_t pos[32];
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 1000, 0, 0, 1));
    assert(drain(&v, pos, 32) == 11);
    /* Pending NE crosses a non-frame; final iteration skips only that BR. */
    fresh();
    rec("FO", 2, NULL, 0);
    size_t a = frame(4), b = frame(4);
    rec("NE", 0, NULL, 0);
    rec("BR", 1, NULL, 0);
    size_t c = frame(4);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 1000, 0, 0, 1));
    assert(drain(&v, pos, 32) == 5);
    assert(pos[0] == a && pos[1] == b && pos[2] == c && pos[3] == b &&
           pos[4] == c);
    puts("PASS loop "
         "counts0..11,nesting,pending-after-frame,final-record-skip,DO/"
         "BNdefaultskip");
}
static void event_tests(void) {
    fresh();
    uint8_t sd[] = {0, 3, 128, 255, 0, 99};
    rec("SD", 0, sd, sizeof(sd));
    rec("TD", 685, NULL, 0);
    rec("SO", 1, NULL, 0);
    rec("SO", 2, NULL, 0);
    rec("WA", 1, NULL, 0);
    rec("WA", 3, NULL, 0);
    uint8_t p8[16] = {0}, pl[66] = {0};
    word(pl, 16);
    for (unsigned i = 0; i < 16; i++) {
        pl[2 + 4 * i] = (uint8_t)i;
        pl[3 + 4 * i] = (uint8_t)i;
    }
    rec("P8", 0, p8, 16);
    rec("PL", 0, pl, 66);
    rec("PL", 0, pl, 66);
    rec("BR", 1, NULL, 0);
    frame(8);
    uint8_t before[8192];
    memcpy(before, bytes, used);
    DM1_V1I34EEndAnimPc34 v;
    DM1_V1I34EEndEventPc34 e;
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 1000, 1, 1, 0));
    unsigned count[DM1_V1_I34E_END_DONE + 1] = {0};
    DM1_V1I34EEndEventKindPc34 last = 0;
    int rc;
    while ((rc = dm1_v1_i34e_end_anim_pc34_next(&v, &e)) > 0) {
        assert(e.kind <= DM1_V1_I34E_END_DONE);
        count[e.kind]++;
        if (e.kind == DM1_V1_I34E_END_SOUND) {
            assert(e.requested_rate == 5000 && e.volume == 3);
            if (e.resource_id == 1)
                assert(e.signed_pcm && e.sample_count == 3 &&
                       e.bytes[0] == 128 && e.bytes[1] == 255 &&
                       e.bytes[2] == 0);
            else
                assert(e.graphics_entry == 685 && !e.bytes && !e.signed_pcm);
        }
        if (e.kind == DM1_V1_I34E_END_WAIT_COUNTER) {
            assert(e.attribute == 8 && last == DM1_V1_I34E_END_CURTAIN);
        }
        last = e.kind;
    }
    assert(rc == 0 && !memcmp(before, bytes, used));
    assert(count[DM1_V1_I34E_END_ERASE] == 2 &&
           count[DM1_V1_I34E_END_CLEAR] == 1 &&
           count[DM1_V1_I34E_END_RESOURCE] == 2 &&
           count[DM1_V1_I34E_END_SOUND] == 2 &&
           count[DM1_V1_I34E_END_WAIT_SOUND] == 1 &&
           count[DM1_V1_I34E_END_PALETTE_PL] == 1 &&
           count[DM1_V1_I34E_END_PALETTE_P8] == 1 &&
           count[DM1_V1_I34E_END_DONE] == 1);
    assert(dm1_v1_i34e_end_anim_pc34_next(&v, &e) == 0);
    puts("PASS const "
         "signedSD,TDreference,SOrequested5000volume3,WA,palettecache,frame/"
         "wait,curtains/erase");
}
static void malformed_tests(void) {
    DM1_V1I34EEndAnimPc34 v;
    fresh();
    rec("NE", 0, NULL, 0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    rec("SO", 0, NULL, 0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    rec("TD", 1, NULL, 0);
    rec("SO", 2, NULL, 0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    for (int i = 0; i < 33; i++)
        rec("TD", i, NULL, 0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    for (int i = 0; i < 17; i++)
        rec("FO", 2, NULL, 0);
    frame(0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    rec("FO", 2, NULL, 0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    rec("FO", 2, NULL, 0);
    frame(0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    uint8_t sd[] = {0, 5, 0};
    rec("SD", 0, sd, 3);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    rec("P8", 0, NULL, 0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    rec("PL", 0, NULL, 0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    rec("DL", 0, NULL, 0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1) &&
           fails(&v));
    fresh();
    frame(0);
    assert(dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 1, 0, 0, 1) &&
           fails(&v));
    assert(!dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 0, 0, 0, 1));
    assert(!dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used - 1, 100, 0, 0, 1));
    bytes[6] = 0;
    assert(!dm1_v1_i34e_end_anim_pc34_init(&v, bytes, used, 100, 0, 0, 1));
    puts("PASS "
         "badstack,resourcebounds,truncation,palette/"
         "framebounds,transitionbudget");
}

static void test_resources(void) {
    /* Two unequal stored records; expanded sizes deliberately disagree.
     * F8306 must locate by stored size and never attempt decompression. */
    uint8_t bytes[29] = {1, 128, 2, 0, 4, 0, 5, 0, 99, 0, 88, 0};
    uint8_t before[sizeof(bytes)];
    DM1_V1I34EEndResourcesPc34 r;
    DM1_V1I34EEndPcmPc34 pcm;
    bytes[20] = 0;
    bytes[21] = 2;
    bytes[22] = 0;
    bytes[23] = 255;
    bytes[24] = 0;
    bytes[25] = 3;
    bytes[26] = 128;
    bytes[27] = 129;
    bytes[28] = 127;
    memcpy(before, bytes, sizeof(bytes));
    assert(dm1_v1_i34e_end_resources_pc34_init(&r, bytes, sizeof(bytes)));
    assert(dm1_v1_i34e_end_resources_pc34_pcm(&r, 1, &pcm));
    assert(pcm.samples == bytes + 26 && pcm.count == 3 && pcm.volume == 3 &&
           pcm.requested_rate == 5000 && pcm.timer_divisor == 238);
    assert(dm1_v1_i34e_end_resources_pc34_pcm(&r, 0, &pcm) && pcm.count == 2 &&
           pcm.samples[0] == 0 && pcm.samples[1] == 255);
    assert(!memcmp(before, bytes, sizeof(bytes)));
    assert(!dm1_v1_i34e_end_resources_pc34_pcm(&r, 2, &pcm) && !pcm.samples);
    bytes[25] = 4;
    assert(!dm1_v1_i34e_end_resources_pc34_pcm(&r, 1, &pcm) && !pcm.samples);
    bytes[25] = 0;
    assert(dm1_v1_i34e_end_resources_pc34_pcm(&r, 1, &pcm) && !pcm.count);
    bytes[4] = 255;
    assert(!dm1_v1_i34e_end_resources_pc34_init(&r, bytes, sizeof(bytes)) &&
           !r.bytes);
    assert(!dm1_v1_i34e_end_resources_pc34_init(&r, bytes, 3));
    assert(!dm1_v1_i34e_end_resources_pc34_init(&r, bytes, 19));
    assert(!dm1_v1_i34e_end_resources_pc34_init(&r, NULL, 0));
}

int main(void) {
    test_resources();
    loop_tests();
    event_tests();
    malformed_tests();
    puts("PASS bounded I34E END control and resource component");
    return 0;
}
