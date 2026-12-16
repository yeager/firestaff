#include "theron_v1_scene_stage_owner_jp.h"
#include "theron_v1_startup_runtime_entry.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *field(const char *line, const char *key)
{
    const char *p = strstr(line, key);
    assert(p);
    return p + strlen(key);
}

static void bytes(const char *line, const char *key, uint8_t *out, size_t count)
{
    const char *p = field(line, key);
    for (size_t i = 0; i < count; ++i) {
        unsigned b;
        assert(sscanf(p + 2*i, "%2x", &b) == 1);
        out[i] = (uint8_t)b;
    }
}

static void check_trace(const TheronV1SceneStageOwnerJP *s)
{
    const char *post_path = getenv("FIRESTAFF_THERON_V1_STAGE_POST_TRACE");
    if (post_path) {
        FILE *f = fopen(post_path, "r");
        assert(f);
        char line[2048];
        bool found = false;
        while (fgets(line, sizeof line, f))
            if (strstr(line, "pc=d6a9 ")) {
                uint8_t timers[28], a[28], b[28], planes[320], sum[4];
                bytes(line, "timers=", timers, sizeof timers);
                bytes(line, "values_a=", a, sizeof a);
                bytes(line, "values_b=", b, sizeof b);
                bytes(line, "planes=", planes, sizeof planes);
                bytes(line, "sum=", sum, sizeof sum);
                assert(!memcmp(s->post.timers, timers, sizeof timers));
                assert(!memcmp(s->post.values_a, a, sizeof a));
                assert(!memcmp(s->post.values_b, b, sizeof b));
                for (unsigned p = 0; p < 4; ++p)
                    assert(!memcmp(s->post.planes[p], planes+80*p, 80));
                assert(s->sum == ((uint32_t)sum[0] | (uint32_t)sum[1]<<8 |
                    (uint32_t)sum[2]<<16 | (uint32_t)sum[3]<<24));
                found = true;
            }
        fclose(f);
        assert(found);
    }
    const char *owner_path = getenv("FIRESTAFF_THERON_V1_STAGE_OWNER_TRACE");
    if (owner_path) {
        FILE *f = fopen(owner_path, "r");
        assert(f);
        char line[1024];
        bool found = false;
        while (fgets(line, sizeof line, f))
            if (strstr(line, "pc=cc02 ")) {
                uint8_t bounds[48], seed[2];
                bytes(line, "bounds=", bounds, sizeof bounds);
                bytes(line, "seed=", seed, sizeof seed);
                assert(!memcmp(s->bounds, bounds, sizeof bounds));
                assert(s->random_seed == (uint16_t)(seed[0] | (uint16_t)seed[1]<<8));
                assert(s->active_count == strtoul(field(line, "da="), NULL, 16));
                found = true;
            }
        fclose(f);
        assert(found);
    }
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    const char *md5 = !strcmp(argv[1], "iso") ? THERON_TRACK02_MD5_JP_ISO :
        !strcmp(argv[1], "bin") ? THERON_TRACK02_MD5_JP_BIN : NULL;
    assert(md5);
    FILE *f = fopen(argv[2], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *media = malloc((size_t)length);
    Theron_V1_World *world = calloc(1, sizeof *world);
    assert(media && world && fread(media, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    TheronV1SceneRecordPayloadJP snapshot;
    assert(theron_v1_scene_record_payload_read_jp(media, (size_t)length, md5, &snapshot));
    theron_v1_world_init(world);
    assert(theron_v1_startup_runtime_load_initial_level_verified_only(world,
        media, (size_t)length, md5, THERON_DUNGEON_1_AKUTUBA, NULL, 0));
    TheronV1SceneStageOwnerJP state = {0}, before;
    state.enabled = 1; state.direction = 1; state.random_seed = 0x2942;
    uint8_t override[7] = {0};
    TheronV1SceneRecordPayload receipt, old;
    memset(&receipt, 0xa5, sizeof receipt);
    old = receipt; before = state;
    assert(!theron_v1_scene_stage_prepare_jp(&state, &snapshot, world,
        1, 0, 0, 0, override, true, &receipt));
    assert(!theron_v1_scene_stage_prepare_jp(&state, &snapshot, world,
        1, 0, -1, 0, override, false, &receipt));
    assert(!memcmp(&state, &before, sizeof state) && !memcmp(&receipt, &old, sizeof old));
    theron_v1_party_place(world, 0, 0, 1);
    assert(!theron_v1_scene_stage_prepare_party_jp(&state, &snapshot, world,
        THERON_TRACK02_MD5_US_BIN, override, false, &receipt));
    assert(!memcmp(&state, &before, sizeof state) && !memcmp(&receipt, &old, sizeof old));
    assert(theron_v1_scene_stage_prepare_party_jp(&state, &snapshot, world,
        md5, override, false, &receipt));
    assert(receipt.ground_ref == 0x0400 && receipt.record.selected_handle == 0x0800);
    assert(state.active_count == 1 && state.busy == 1 && state.random_seed == 0x621a);
    assert(state.slots[0].direction == 1 && state.slots[0].flags == 4 &&
        state.slots[0].initial_direction == 1);
    assert(state.words[0][0] == 0x0660 && state.words[0][1] == 0x063e);
    check_trace(&state);
    before = state;
    assert(!theron_v1_scene_stage_prepare_jp(&state, &snapshot, world,
        1, 0, 0, 0, override, false, &receipt));
    assert(!memcmp(&state, &before, sizeof state));
    /* The source can release $2DF9 before a later allocation. */
    state.busy = 0;
    assert(theron_v1_scene_stage_prepare_jp(&state, &snapshot, world,
        1, 0, 0, 0, override, false, &receipt));
    assert(state.active_count == 2 && state.busy == 2 &&
        state.slots[0].direction == 1 && state.slots[1].direction == 2 &&
        state.slots[1].flags == 4);
    /* Exercise the source's stage-0 override using actual decoded words. */
    uint16_t replacement[3] = {state.words[0][0], state.words[0][1], receipt.bounds[2]};
    state = (TheronV1SceneStageOwnerJP){0};
    state.enabled = 1; state.direction = 1; state.random_seed = 0x2942;
    override[0] = 1;
    for (unsigned i = 0; i < 3; ++i) {
        override[1+2*i] = (uint8_t)replacement[i];
        override[2+2*i] = (uint8_t)(replacement[i] >> 8);
    }
    assert(theron_v1_scene_stage_prepare_jp(&state, &snapshot, world,
        1, 0, 0, 0, override, false, &receipt));
    for (unsigned i = 0; i < 3; ++i)
        assert(state.bounds[16*i] == override[1+2*i] &&
               state.bounds[16*i+4] == override[2+2*i]);
    free(world); free(media);
    puts("PASS: JP scene stage ownership");
    return 0;
}
