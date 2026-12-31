/* CSBWin DSA.cpp STKOP_Copy runtime transaction regression. */
#include "csb_v1_runtime_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CSB_TEST_THING_TYPE_TEXTSTRING 2u

typedef struct {
    int prepare_count;
    int commit_count;
    int32_t selector;
    uint32_t value;
} IndirectCharacterStore;

static int indirect_prepare_character_store(void *user,
                                            int32_t selector,
                                            uint32_t values[59],
                                            uint32_t word_count)
{
    IndirectCharacterStore *store = user;
    if (!store || !values || word_count != 1u) return -1;
    ++store->prepare_count;
    store->selector = selector;
    store->value = values[0];
    return 1;
}

static int indirect_commit_character_store(void *user,
                                           int32_t selector,
                                           const uint32_t values[59],
                                           uint32_t word_count)
{
    IndirectCharacterStore *store = user;
    if (!store || !values || word_count != 1u) return 0;
    ++store->commit_count;
    store->selector = selector;
    store->value = values[0];
    return 1;
}

static void check(int condition, const char *message)
{
    if (condition) printf("PASS: %s\n", message);
    else {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static void configure_action(CSB_V1_DSAImportedAction *action,
                             uint16_t *words, int word_count)
{
    memset(action, 0, sizeof(*action));
    action->dsa_id = 19u;
    action->state_index = 2u;
    action->column = 0u;
    action->program_words = words;
    action->program_word_count = word_count;
}

static void put_le16(uint8_t *bytes, size_t offset, uint16_t value)
{
    bytes[offset] = (uint8_t)value;
    bytes[offset + 1u] = (uint8_t)(value >> 8);
}

static void put_le32(uint8_t *bytes, size_t offset, uint32_t value)
{
    bytes[offset] = (uint8_t)value;
    bytes[offset + 1u] = (uint8_t)(value >> 8);
    bytes[offset + 2u] = (uint8_t)(value >> 16);
    bytes[offset + 3u] = (uint8_t)(value >> 24);
}

static uint32_t read_le32(const uint8_t *bytes, size_t offset)
{
    return (uint32_t)bytes[offset] |
           ((uint32_t)bytes[offset + 1u] << 8) |
           ((uint32_t)bytes[offset + 2u] << 16) |
           ((uint32_t)bytes[offset + 3u] << 24);
}

static uint32_t fnv1a32(const uint8_t *bytes, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;

    for (i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

typedef struct {
    int calls;
    int32_t cloud_type;
    int32_t size;
    uint32_t location;
} CloudStore;

typedef struct {
    int calls;
    int32_t source_type;
    uint32_t source_object_mask;
    uint32_t source_position_mask;
    uint32_t source_location;
    uint32_t source_depth;
    int32_t destination_type;
    uint32_t destination_object_mask;
    uint32_t destination_position_mask;
    uint32_t destination_location;
    uint32_t destination_depth;
} MoveStore;

typedef struct {
    int calls;
    uint32_t object;
    int32_t location;
} DeleteStore;

typedef struct {
    int calls;
    uint32_t object;
    int32_t location;
    uint32_t position_mask;
} AddStore;

typedef struct { int calls; uint32_t v[7]; } ThrowStore;
static int commit_throw(void *user, uint32_t a, uint32_t b, uint32_t c,
                        uint32_t d, uint32_t e, uint32_t f, uint32_t g)
{
    ThrowStore *s = user;
    if (!s) return 0;
    ++s->calls; s->v[0] = a; s->v[1] = b; s->v[2] = c; s->v[3] = d;
    s->v[4] = e; s->v[5] = f; s->v[6] = g; return 1;
}

typedef struct {
    int calls;
    int filtered;
    int32_t parameters[14];
} CastStore;

static int commit_cast(void *user, const int32_t parameters[14], int filtered)
{
    CastStore *store = user;
    if (!store || !parameters) return 0;
    ++store->calls;
    store->filtered = filtered;
    memcpy(store->parameters, parameters, sizeof(store->parameters));
    return 1;
}

static void test_cast_transaction(void)
{
    uint16_t cast_words[] = { 0x0acbu };
    uint16_t filtered_words[] = { 0x1dcbu };
    uint16_t rollback_words[] = { 0x0acbu, 0u };
    uint32_t parameters[14] = {
        0u, 1234u, 2u, UINT32_MAX, UINT32_MAX, 0x0421u, 3u,
        UINT32_MAX, UINT32_MAX, 2u, UINT32_MAX, UINT32_MAX,
        UINT32_MAX, UINT32_MAX
    };
    CSB_V1_ChaosMagicState state;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSAStackContext context;
    CSB_V1_CSBWinDSAStackExecution execution;
    CSB_V1_CSBWinDSACoreProgramReceipt receipt;
    CastStore store;

    memset(&state, 0, sizeof(state));
    memset(&context, 0, sizeof(context));
    memset(&store, 0, sizeof(store));
    configure_action(&action, cast_words,
                     (int)(sizeof(cast_words) / sizeof(cast_words[0])));
    state.imported_actions = &action;
    state.imported_action_count = 1;
    context.parameters = parameters;
    context.parameter_count = 14;
    context.cast_spell = commit_cast;
    context.dungeon_user = &store;
    check(csb_v1_csbwin_dsa_verify_authenticated_core_program(
              &state, action.dsa_id, action.state_index, 0, &receipt) ==
              CSB_V1_CSBWIN_DSA_CORE_OK && receipt.stack_core &&
              receipt.requires_runtime_owner,
          "STKOP_Cast is admitted only as a runtime-owned CSBWin DSA action");
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK &&
              store.calls == 1 && !store.filtered &&
              store.parameters[1] == 1234 && store.parameters[2] == 2 &&
              store.parameters[13] == -1 &&
              execution.cast_spell_count == 1u &&
              !execution.last_cast_spell_filtered,
          "STKOP_Cast commits CSBWin's complete SPELL_PARAMETERS block");

    configure_action(&action, filtered_words,
                     (int)(sizeof(filtered_words) / sizeof(filtered_words[0])));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK &&
              store.calls == 1 && store.filtered &&
              execution.cast_spell_count == 1u &&
              execution.last_cast_spell_filtered,
          "STKOP_FilteredCast retains CSBWin's spell-filter flag");

    configure_action(&action, rollback_words,
                     (int)(sizeof(rollback_words) / sizeof(rollback_words[0])));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) != CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 0,
          "STKOP_Cast is not published after a later invalid source word");
}

static void test_throw_transaction(void)
{
    uint16_t words[] = { 0x0686u, 0xff80u, 0x0686u, 0x20u, 0x0686u, 0x40u,
                         0x0686u, 1u, 0x0686u, 8u, 0x0686u, 50u,
                         0x0686u, 2u, 0x0f4bu };
    uint16_t indirect[] = { 0x168bu };
    uint32_t params[] = { 89u, 7u, 2u, 50u, 8u, 1u, 0x40u, 0x20u, 0xff80u, 0u, 0u };
    CSB_V1_ChaosMagicState state; CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSAStackContext context; CSB_V1_CSBWinDSAStackExecution execution;
    ThrowStore store;
    memset(&state, 0, sizeof(state)); memset(&context, 0, sizeof(context)); memset(&store, 0, sizeof(store));
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    state.imported_actions = &action; state.imported_action_count = 1;
    context.throw_object = commit_throw; context.dungeon_user = &store;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(&state, action.dsa_id,
              action.state_index, 0, &context, &execution) == CSB_V1_CSBWIN_DSA_STACK_OK &&
              store.calls == 1 && store.v[0] == 0xff80u && store.v[1] == 0x20u &&
              store.v[2] == 0x40u && store.v[3] == 1u && store.v[4] == 8u &&
              store.v[5] == 50u && store.v[6] == 2u,
          "STKOP_Throw commits CSBWin's exact seven-word request after acceptance");
    configure_action(&action, indirect, 1); context.parameters = params;
    context.parameter_count = (int)(sizeof(params) / sizeof(params[0])); store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(&state, action.dsa_id,
              action.state_index, 0, &context, &execution) == CSB_V1_CSBWIN_DSA_STACK_OK &&
              store.calls == 1 && store.v[0] == 0xff80u && store.v[1] == 0x20u &&
              store.v[2] == 0x40u && store.v[3] == 1u && store.v[4] == 8u &&
              store.v[5] == 50u && store.v[6] == 2u,
          "STKOP_I_Throw expands through the same source-owned transaction");
}

static int commit_add(void *user, uint32_t object, int32_t location,
                      uint32_t position_mask)
{
    AddStore *store = user;
    if (!store) return 0;
    ++store->calls;
    store->object = object;
    store->location = location;
    store->position_mask = position_mask;
    return 1;
}

static void test_add_transaction(void)
{
    uint16_t words[] = {
        0x0686u, 4u, 0x0686u, 0u, 0x0686u, 0x1400u, 0x028bu
    };
    uint16_t rollback_words[] = {
        0x0686u, 4u, 0x0686u, 0u, 0x0686u, 0x1400u, 0x028bu, 0u
    };
    uint16_t indirect_words[] = { 0x168bu };
    uint32_t indirect_parameters[] = { 80u, 3u, 0x1400u, 0u, 4u, 0u, 0u };
    CSB_V1_ChaosMagicState state;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSAStackContext context;
    CSB_V1_CSBWinDSAStackExecution execution;
    AddStore store;

    memset(&state, 0, sizeof(state));
    memset(&context, 0, sizeof(context));
    memset(&store, 0, sizeof(store));
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    state.imported_actions = &action;
    state.imported_action_count = 1;
    context.add_object = commit_add;
    context.dungeon_user = &store;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 1 &&
              store.object == 0x1400u && store.location == 0 &&
              store.position_mask == 4u,
          "STKOP_Add commits the exact CSBWin source object, cell and position");

    configure_action(&action, indirect_words,
                     (int)(sizeof(indirect_words) / sizeof(indirect_words[0])));
    context.parameters = indirect_parameters;
    context.parameter_count = (int)(sizeof(indirect_parameters) /
                                    sizeof(indirect_parameters[0]));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 1 &&
              store.object == 0x1400u && store.location == 0 &&
              store.position_mask == 4u,
          "STKOP_I_Add expands through the same source-owned transaction");
    context.parameters = NULL;
    context.parameter_count = 0;

    configure_action(&action, rollback_words,
                     (int)(sizeof(rollback_words) / sizeof(rollback_words[0])));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) != CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 0,
          "STKOP_Add rolls back when a later source word is rejected");
}

static int commit_delete(void *user, uint32_t object, int32_t location)
{
    DeleteStore *store = user;
    if (!store) return 0;
    ++store->calls;
    store->object = object;
    store->location = location;
    return 1;
}

static void test_delete_transaction(void)
{
    uint16_t words[] = { 0x0686u, 0x1400u, 0x0686u, 0x0020u, 0x024bu };
    uint16_t rollback_words[] = {
        0x0686u, 0x1400u, 0x0686u, 0x0020u, 0x024bu, 0u
    };
    uint16_t indirect_words[] = { 0x168bu };
    uint32_t indirect_parameters[] = { 79u, 2u, 0x0020u, 0x1400u, 0u, 0u };
    CSB_V1_ChaosMagicState state;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSAStackContext context;
    CSB_V1_CSBWinDSAStackExecution execution;
    DeleteStore store;

    memset(&state, 0, sizeof(state));
    memset(&context, 0, sizeof(context));
    memset(&store, 0, sizeof(store));
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    state.imported_actions = &action;
    state.imported_action_count = 1;
    context.delete_object = commit_delete;
    context.dungeon_user = &store;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 1 &&
              store.object == 0x1400u && store.location == 0x0020,
          "STKOP_Del commits the exact CSBWin object and location after acceptance");

    configure_action(&action, indirect_words,
                     (int)(sizeof(indirect_words) / sizeof(indirect_words[0])));
    context.parameters = indirect_parameters;
    context.parameter_count = (int)(sizeof(indirect_parameters) /
                                    sizeof(indirect_parameters[0]));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 1 &&
              store.object == 0x1400u && store.location == 0x0020,
          "STKOP_I_Del expands through the same source-owned transaction");
    context.parameters = NULL;
    context.parameter_count = 0;

    configure_action(&action, rollback_words,
                     (int)(sizeof(rollback_words) / sizeof(rollback_words[0])));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) != CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 0,
          "STKOP_Del rolls back when a later source word is rejected");
}

static int commit_move(void *user, int32_t source_type,
                       uint32_t source_object_mask,
                       uint32_t source_position_mask,
                       uint32_t source_location, uint32_t source_depth,
                       int32_t destination_type,
                       uint32_t destination_object_mask,
                       uint32_t destination_position_mask,
                       uint32_t destination_location,
                       uint32_t destination_depth)
{
    MoveStore *store = user;
    if (!store) return 0;
    ++store->calls;
    store->source_type = source_type;
    store->source_object_mask = source_object_mask;
    store->source_position_mask = source_position_mask;
    store->source_location = source_location;
    store->source_depth = source_depth;
    store->destination_type = destination_type;
    store->destination_object_mask = destination_object_mask;
    store->destination_position_mask = destination_position_mask;
    store->destination_location = destination_location;
    store->destination_depth = destination_depth;
    return 1;
}

static void test_move_transaction(void)
{
    uint16_t words[] = {
        0x0686u, 1u, 0x0686u, 0x20u, 0x0686u, 4u,
        0x0686u, 0x0203u, 0x0686u, 0u,
        0x0686u, 1u, 0x0686u, 0u, 0x0686u, 8u,
        0x0686u, 0x0421u, 0x0686u, 0u, 0x124bu
    };
    uint16_t rollback_words[] = {
        0x0686u, 1u, 0x0686u, 0x20u, 0x0686u, 4u,
        0x0686u, 0x0203u, 0x0686u, 0u,
        0x0686u, 1u, 0x0686u, 0u, 0x0686u, 8u,
        0x0686u, 0x0421u, 0x0686u, 0u, 0x124bu, 0u
    };
    uint16_t indirect_words[] = { 0x168bu };
    uint16_t multi_position_words[] = {
        0x0686u, 1u, 0x0686u, 0x20u, 0x0686u, 4u,
        0x0686u, 0x0203u, 0x0686u, 0u,
        0x0686u, 1u, 0x0686u, 0u, 0x0686u, 12u,
        0x0686u, 0x0421u, 0x0686u, 0u, 0x124bu
    };
    uint32_t indirect_parameters[] = {
        86u, 10u,
        0u, 0x0421u, 8u, 0u, 1u,
        0u, 0x0203u, 4u, 0x20u, 1u,
        0u, 0u
    };
    CSB_V1_ChaosMagicState state;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSAStackContext context;
    CSB_V1_CSBWinDSAStackExecution execution;
    MoveStore store;

    memset(&state, 0, sizeof(state));
    memset(&context, 0, sizeof(context));
    memset(&store, 0, sizeof(store));
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    state.imported_actions = &action;
    state.imported_action_count = 1;
    context.move_object = commit_move;
    context.dungeon_user = &store;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK &&
              store.calls == 1 && store.source_type == 1 &&
              store.source_object_mask == 0x20u &&
              store.source_position_mask == 4u && store.source_location == 0x0203u &&
              store.source_depth == 0u && store.destination_type == 1 &&
              store.destination_object_mask == 0u &&
              store.destination_position_mask == 8u &&
              store.destination_location == 0x0421u &&
              store.destination_depth == 0u,
          "STKOP_Move commits the exact CSBWin ten-word request after acceptance");

    configure_action(&action, indirect_words,
                     (int)(sizeof(indirect_words) / sizeof(indirect_words[0])));
    context.parameters = indirect_parameters;
    context.parameter_count = (int)(sizeof(indirect_parameters) /
                                    sizeof(indirect_parameters[0]));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 1 &&
              store.source_type == 1 && store.source_object_mask == 0x20u &&
              store.destination_type == 1 &&
              store.destination_position_mask == 8u,
          "STKOP_I_Move expands through the same source-owned transaction");
    context.parameters = NULL;
    context.parameter_count = 0;

    configure_action(&action, multi_position_words,
                     (int)(sizeof(multi_position_words) /
                           sizeof(multi_position_words[0])));
    context.random_state_valid = 1;
    context.random_state = 0u;
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 1 &&
              store.destination_position_mask == 4u &&
              context.random_state == 11u,
          "STKOP_Move consumes CSBWin STRandom for a multi-position destination");

    configure_action(&action, rollback_words,
                     (int)(sizeof(rollback_words) / sizeof(rollback_words[0])));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) != CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 0,
          "STKOP_Move rolls back when a later source word is rejected");
}

static int commit_cloud(void *user, int32_t cloud_type, int32_t size,
                        uint32_t location)
{
    CloudStore *store = user;
    if (!store) return 0;
    ++store->calls;
    store->cloud_type = cloud_type;
    store->size = size;
    store->location = location;
    return 1;
}

static void test_create_cloud_transaction(void)
{
    uint16_t cloud_words[] = {
        0x0686u, 0x0203u, 0x0686u, 7u, 0x0686u, 23u, 0x110bu
    };
    uint16_t invalid_type_words[] = {
        0x0686u, 0x0203u, 0x0686u, 99u, 0x0686u, 23u, 0x110bu
    };
    uint16_t rollback_words[] = {
        0x0686u, 0x0203u, 0x0686u, 7u, 0x0686u, 23u, 0x110bu, 0u
    };
    uint16_t indirect_words[] = { 0x168bu };
    uint32_t indirect_parameters[] = {
        /* EX_AMPERSAND pushes P5, P4, P3: direct CreateCloud therefore
         * receives its source pop order (size, type, location). */
        81u, 3u, 23u, 7u, 0x0203u, 0u, 0u
    };
    CSB_V1_ChaosMagicState state;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSAStackContext context;
    CSB_V1_CSBWinDSAStackExecution execution;
    CloudStore store;

    memset(&state, 0, sizeof(state));
    memset(&context, 0, sizeof(context));
    memset(&store, 0, sizeof(store));
    configure_action(&action, cloud_words,
                     (int)(sizeof(cloud_words) / sizeof(cloud_words[0])));
    state.imported_actions = &action;
    state.imported_action_count = 1;
    context.create_cloud = commit_cloud;
    context.dungeon_user = &store;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK &&
              store.calls == 1 && store.cloud_type == 7 && store.size == 23 &&
              store.location == 0x0203u && execution.create_cloud_count == 1u,
          "STKOP_CreateCloud commits the exact source request after acceptance");

    configure_action(&action, indirect_words,
                     (int)(sizeof(indirect_words) / sizeof(indirect_words[0])));
    context.parameters = indirect_parameters;
    context.parameter_count = (int)(sizeof(indirect_parameters) /
                                    sizeof(indirect_parameters[0]));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK &&
              store.calls == 1 && store.cloud_type == 7 && store.size == 23 &&
              store.location == 0x0203u && execution.create_cloud_count == 1u,
          "STKOP_I_Indirect expands I_CreateCloud through the same transaction");

    context.parameters = NULL;
    context.parameter_count = 0;

    configure_action(&action, invalid_type_words,
                     (int)(sizeof(invalid_type_words) / sizeof(invalid_type_words[0])));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) == CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 0,
          "STKOP_CreateCloud preserves CSBWin's silent illegal-type no-op");

    configure_action(&action, rollback_words,
                     (int)(sizeof(rollback_words) / sizeof(rollback_words[0])));
    store.calls = 0;
    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, action.dsa_id, action.state_index, 0, &context,
              &execution) != CSB_V1_CSBWIN_DSA_STACK_OK && store.calls == 0,
          "STKOP_CreateCloud rolls back when a later source word is rejected");
}

static void test_parameter_message_runtime_binding(void)
{
    /* STKOP_Message consumes (target, type, count, delay) and the live DSA
     * parameter stack.  This DB11 tail contains one genuine, source-sized
     * free node for the resulting two-parameter EXPOOL record. */
    uint8_t tail[2u * CSB_V1_CSBWIN_EXPOOL_BLOCK_BYTES] = { 0 };
    uint8_t empty_tail[2u * CSB_V1_CSBWIN_EXPOOL_BLOCK_BYTES] = { 0 };
    uint8_t tail_before[sizeof(tail)];
    uint16_t words[] = {
        0x0686u, 0x0488u, 0x0686u, 2u, 0x0686u, 2u,
        0x0686u, 5u, 0x0a8bu
    };
    uint16_t rejected_words[] = {
        0x0686u, 0x0488u, 0x0686u, 2u, 0x0686u, 2u,
        0x0686u, 5u, 0x0a8bu, 0x0000u
    };
    uint16_t zero_words[] = {
        0x0686u, 0x0488u, 0x0686u, 2u, 0x0686u, 0u,
        0x0686u, 5u, 0x0a8bu
    };
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSARuntimeExecutionReceipt_PC34 receipt;
    int parameters[] = { 0x11223344, 0x55667788 };

    /* EXPOOL::enlarge layout: block 64 holds 4-word nodes, and the free-list
     * header for a four-word write points to its first node at 65. */
    put_le16(tail, 64u * 4u + 2u, 4u);
    put_le32(tail, 4u * 4u, 65u);

    csb_v1_runtime_init(&profile, NULL);
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = 6u;
    profile.csbwin_timer_summary_total = 6u;
    profile.csbwin_max_timers = 6u;
    profile.csbwin_first_avail_timer = 0u;
    profile.csbwin_appended_tail_valid = 1;
    profile.csbwin_appended_tail_size = sizeof(tail);
    profile.csbwin_appended_tail_preserved_size = sizeof(tail);
    memcpy(profile.csbwin_appended_tail, tail, sizeof(tail));
    profile.csbwin_appended_tail_fnv1a = fnv1a32(tail, sizeof(tail));
    configure_action(&action, words,
                     (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;

    memset(&receipt, 0, sizeof(receipt));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, parameters, 2, NULL) == 1 &&
              profile.csbwin_num_timer == 1u &&
              profile.csbwin_timer_queue_summary_count == 1u &&
              profile.csbwin_timer_queue[0] == 0u &&
              profile.csbwin_timers[0].function == 101u &&
              profile.csbwin_timers[0].time == 5u &&
              profile.csbwin_timers[0].level == 1u &&
              profile.csbwin_timers[0].ubyte5 == 0u &&
              profile.csbwin_timers[0].ubyte6 == 4u &&
              profile.csbwin_timers[0].ubyte7 == 8u &&
              profile.csbwin_timers[0].ubyte8 == 0u &&
              profile.csbwin_timers[0].ubyte9 == 2u &&
              profile.csbwin_parameter_message_sequence == 1u &&
              read_le32(profile.csbwin_appended_tail, 37u * 4u) == 65u &&
              read_le32(profile.csbwin_appended_tail, 66u * 4u) ==
                  0x01000000u &&
              read_le32(profile.csbwin_appended_tail, 67u * 4u) ==
                  0x11223344u &&
              read_le32(profile.csbwin_appended_tail, 68u * 4u) ==
                  0x55667788u &&
              csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
                  &profile, &receipt) == 1 &&
              receipt.parameter_message_created_count == 1u &&
              receipt.last_parameter_message_timer_index == 0u &&
              receipt.last_parameter_message_queue_slot == 0u &&
              receipt.last_parameter_message_tail_fnv1a ==
                  profile.csbwin_appended_tail_fnv1a,
          "STKOP_Message commits one CSBWin timer, EXPOOL record and receipt");

    /* EXPOOL::Write with NumParam == 0 remains a live two-word record, not
     * SetSkin-style deletion. This separate source-shaped free list has only
     * two-word nodes, so accepting it with a synthetic payload would fail. */
    put_le16(empty_tail, 64u * 4u + 2u, 2u);
    put_le32(empty_tail, 2u * 4u, 65u);
    csb_v1_runtime_init(&profile, NULL);
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = 6u;
    profile.csbwin_timer_summary_total = 6u;
    profile.csbwin_max_timers = 6u;
    profile.csbwin_appended_tail_valid = 1;
    profile.csbwin_appended_tail_size = sizeof(empty_tail);
    profile.csbwin_appended_tail_preserved_size = sizeof(empty_tail);
    memcpy(profile.csbwin_appended_tail, empty_tail, sizeof(empty_tail));
    profile.csbwin_appended_tail_fnv1a = fnv1a32(empty_tail,
                                                  sizeof(empty_tail));
    configure_action(&action, zero_words,
                     (int)(sizeof(zero_words) / sizeof(zero_words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    memset(&receipt, 0, sizeof(receipt));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.csbwin_num_timer == 1u &&
              profile.csbwin_timers[0].function == 101u &&
              read_le32(profile.csbwin_appended_tail, 37u * 4u) == 65u &&
              read_le32(profile.csbwin_appended_tail, 66u * 4u) ==
                  0x01000000u &&
              csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
                  &profile, &receipt) == 1 &&
              receipt.parameter_message_created_count == 1u,
          "zero-parameter STKOP_Message retains its source-sized EXPOOL record");

    /* Restore the four-word free node and exercise rollback after MESSAGE
     * itself has staged its timer and DB11 record. */
    csb_v1_runtime_init(&profile, NULL);
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = 6u;
    profile.csbwin_timer_summary_total = 6u;
    profile.csbwin_max_timers = 6u;
    profile.csbwin_appended_tail_valid = 1;
    profile.csbwin_appended_tail_size = sizeof(tail);
    profile.csbwin_appended_tail_preserved_size = sizeof(tail);
    memcpy(profile.csbwin_appended_tail, tail, sizeof(tail));
    profile.csbwin_appended_tail_fnv1a = fnv1a32(tail, sizeof(tail));
    configure_action(&action, rejected_words,
                     (int)(sizeof(rejected_words) / sizeof(rejected_words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    memcpy(tail_before, profile.csbwin_appended_tail, sizeof(tail_before));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, parameters, 2, NULL) == 0 &&
              profile.csbwin_num_timer == 0u &&
              memcmp(profile.csbwin_appended_tail, tail_before,
                     sizeof(tail_before)) == 0,
          "later unsupported DSA word rolls back the timer and EXPOOL write");
}

static void test_textfetch_textsay_runtime_binding(void)
{
    /* One source-shaped DB2 and its F0507 text words.  TEXT@ is deliberately
     * independent of DB2 visibility in CSBWin DSA.cpp. */
    uint8_t raw[128] = { 0 };
    uint16_t text_words[] = {
        0x0686u, (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10),
        0x0686u, 0u, 0x19cbu,
        0x0686u, 0u, 0x0686u, 4u, 0x1a0bu
    };
    uint16_t text_then_unknown_words[] = {
        0x0686u, (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10),
        0x0686u, 0u, 0x19cbu,
        0x0686u, 0u, 0x0686u, 4u, 0x1a0bu, 0x0000u
    };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSARuntimeExecutionReceipt_PC34 receipt;

    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.text_data_base = 104;
    dungeon.text_word_count = 2;
    dungeon.thing_data_bases[CSB_TEST_THING_TYPE_TEXTSTRING] = 100;
    dungeon.thing_type_counts[CSB_TEST_THING_TYPE_TEXTSTRING] = 1;
    put_le16(raw, 100u, 0xfffeu);
    put_le16(raw, 102u, 0u);
    /* H,E,L and the ReDMCSB F0507 end marker. */
    put_le16(raw, 104u, (uint16_t)((7u << 10) | (4u << 5) | 11u));
    put_le16(raw, 106u, (uint16_t)(31u << 10));

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, text_words,
                     (int)(sizeof(text_words) / sizeof(text_words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;

    profile.game_time = 42u;
    profile.csb_party_text_rows_receipt.valid = 1;
    profile.csb_party_text_rows_receipt.source_game_time = 41u;
    strcpy(profile.csb_party_text_rows_receipt.rows[3], "BEFORE");
    profile.csb_party_text_row_colors[3] = 9u;
    profile.csb_party_text_row_game_times[3] = 41u;
    memset(&receipt, 0, sizeof(receipt));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.csbwin_text_message_receipt.valid &&
              profile.csbwin_text_message_receipt.source_color == 4 &&
              strcmp(profile.csbwin_text_message_receipt.text, "HEL") == 0 &&
              csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
                  &profile, &receipt) == 1 && receipt.text_message_changed &&
              receipt.text_message_after.valid &&
              receipt.text_message_after.source_color == 4 &&
              strcmp(receipt.text_message_after.text, "HEL") == 0,
          "TEXT@ and TEXTSAY publish a real DB2/F0507 text receipt");
    check(profile.csb_party_text_rows_receipt.valid &&
              strcmp(profile.csb_party_text_rows_receipt.rows[2], "BEFORE") == 0 &&
              strcmp(profile.csb_party_text_rows_receipt.rows[3], "HEL") == 0 &&
              profile.csb_party_text_row_colors[2] == 9u &&
              profile.csb_party_text_row_colors[3] == 4u,
          "TEXTSAY publishes its C015 row and retains the previous color");

    memset(&profile.csbwin_text_message_receipt, 0,
           sizeof(profile.csbwin_text_message_receipt));
    configure_action(&action, text_then_unknown_words,
                     (int)(sizeof(text_then_unknown_words) /
                           sizeof(text_then_unknown_words[0])));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 0 &&
              !profile.csbwin_text_message_receipt.valid &&
              profile.csbwin_text_message_receipt.text[0] == '\0' &&
              strcmp(profile.csb_party_text_rows_receipt.rows[2], "BEFORE") == 0 &&
              strcmp(profile.csb_party_text_rows_receipt.rows[3], "HEL") == 0,
          "failed later DSA text opcode cannot publish a DB2 text receipt or rows");

    {
        /* TEXT@ with an invalid DB2 leaves the prior local text untouched.
         * CSBWin DSA.cpp:3179-3185 checks the record before SetText. */
        uint16_t invalid_fetch_words[] = {
            0x0686u, (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10),
            0x0686u, 0u, 0x19cbu,
            0x0686u, 0xffffu, 0x0686u, 0u, 0x19cbu,
            0x0686u, 0u, 0x0686u, 4u, 0x1a0bu
        };
        configure_action(&action, invalid_fetch_words,
            (int)(sizeof(invalid_fetch_words) / sizeof(invalid_fetch_words[0])));
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  profile.csbwin_text_message_receipt.valid &&
                  strcmp(profile.csbwin_text_message_receipt.text, "HEL") == 0,
              "invalid TEXT@ preserves the preceding local text");
    }

    /* F0507's code 28 is a line feed in SCROLL text. CSBWin
     * PrintWithSubstitution queues that line feed for F0047. */
    memset(&profile.csb_party_text_rows_receipt, 0,
           sizeof(profile.csb_party_text_rows_receipt));
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    put_le16(raw, 104u, (uint16_t)((7u << 10) | (4u << 5) | 11u));
    put_le16(raw, 106u, (uint16_t)((28u << 10) | (14u << 5) | 31u));
    configure_action(&action, text_words,
                     (int)(sizeof(text_words) / sizeof(text_words[0])));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.csb_party_text_rows_receipt.valid &&
              strcmp(profile.csb_party_text_rows_receipt.rows[2], "HEL") == 0 &&
              strcmp(profile.csb_party_text_rows_receipt.rows[3], "O") == 0,
          "Atari TEXTSAY publishes source-decoded embedded line feeds");

    /* F31E/J F0047 also consumes code 28 as a line feed. */
    for (int variant = CSB_V1_VARIANT_FMTOWNS_EN;
         variant <= CSB_V1_VARIANT_FMTOWNS_JA; ++variant) {
        memset(&profile.csb_party_text_rows_receipt, 0,
               sizeof(profile.csb_party_text_rows_receipt));
        profile.variant_id = (CSB_V1_VariantId)variant;
        configure_action(&action, text_words,
                         (int)(sizeof(text_words) / sizeof(text_words[0])));
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  profile.csb_party_text_rows_receipt.valid &&
                  strcmp(profile.csb_party_text_rows_receipt.rows[2], "HEL") == 0 &&
                  strcmp(profile.csb_party_text_rows_receipt.rows[3], "O") == 0 &&
                  profile.csb_party_text_row_colors[3] == 4u,
              "FM Towns TEXTSAY publishes source-decoded embedded line feeds");
    }

    {
        /* Bind a synthetic M653 to exercise the live F31E C015 owner.
         * F0047 prints HEL after creating the row for its line feed,
         * then prints O at column zero. */
        uint8_t font[768] = {0};
        const unsigned chars[] = {'H', 'E', 'L', 'O'};
        for (size_t i = 0; i < sizeof(chars) / sizeof(chars[0]); ++i) {
            unsigned bit = chars[i] * 8u + 3u;
            font[bit / 8u] |= (uint8_t)(0x80u >> (bit % 8u));
        }
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        check(csb_v1_runtime_bind_amiga_message_font(&profile, font, sizeof(font)),
              "F31E binds the source M653 bitmap");
        configure_action(&action, text_words,
                         (int)(sizeof(text_words) / sizeof(text_words[0])));
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  profile.csb_party_text_rows_receipt.amiga_bound &&
                  !profile.csb_party_text_rows_receipt.amiga_area.scroll_pending &&
                  profile.csb_party_text_rows_receipt.amiga_area.screen[21][0] == 4 &&
                  profile.csb_party_text_rows_receipt.amiga_area.screen[21][6] == 4,
              "F31E TEXTSAY publishes the synchronous native C015 bitmap");
        profile.csb_party_text_rows_receipt.amiga_bound = 0;
    }

    {
        uint16_t name_words[] = {
            0x0686u, 0x33u, 0x0686u, 1u, 0x1e8bu,
            0x0686u, 1u, 0x0686u, 4u, 0x1a0bu
        };
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.Champions[0].Fingerprint = 0x33u;
        strcpy(profile.party_state.Champions[0].Name, "HALK");
        configure_action(&action, name_words,
                         (int)(sizeof(name_words) / sizeof(name_words[0])));
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  profile.csbwin_text_message_receipt.valid &&
                  strcmp(profile.csbwin_text_message_receipt.text, "HALK") == 0,
              "CHAR NAME fetch resolves the party fingerprint before TEXTSAY");
    }
}

static void test_say_resolves_first_db2(void)
{
    uint8_t raw[128] = { 0 };
    uint16_t words[] = { 0x0686u, 0u, 0x0686u, 4u, 0x0bcbu };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;

    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 80;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 90;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[CSB_TEST_THING_TYPE_TEXTSTRING] = 100;
    dungeon.thing_type_counts[CSB_TEST_THING_TYPE_TEXTSTRING] = 1;
    dungeon.text_data_base = 104;
    dungeon.text_word_count = 2;
    raw[80] = 0x10u;
    put_le16(raw, 60u, 0u);
    put_le16(raw, 90u, (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10));
    put_le16(raw, 100u, THING_ENDOFLIST);
    put_le16(raw, 102u, 0u);
    put_le16(raw, 104u, (uint16_t)((7u << 10) | (4u << 5) | 11u));
    put_le16(raw, 106u, (uint16_t)(31u << 10));

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.csbwin_text_message_receipt.valid &&
              profile.csbwin_text_message_receipt.source_color == 4 &&
              strcmp(profile.csbwin_text_message_receipt.text, "HEL") == 0,
          "SAY finds the first DB2 at the square");

    {
        /* CSBWin DSA.cpp:3156-3162 breaks from SAY for invalid
         * locations or squares with no DB2, then executes the next opcode. */
        uint16_t say_then_noops[] = {
            0x0686u, 0u, 0x0686u, 4u, 0x0bcbu,
            0x0686u, 32u, 0x0686u, 5u, 0x0bcbu,
            0x0686u, 1024u, 0x0686u, 6u, 0x0bcbu
        };
        dungeon.level_widths[0] = 2;
        put_le16(raw, 62u, 1u);
        raw[81] = 0u;
        memset(&profile.csbwin_text_message_receipt, 0,
               sizeof(profile.csbwin_text_message_receipt));
        configure_action(&action, say_then_noops,
                         (int)(sizeof(say_then_noops) / sizeof(say_then_noops[0])));
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  strcmp(profile.csbwin_text_message_receipt.text, "HEL") == 0 &&
                  profile.csbwin_text_message_receipt.source_color == 4u,
              "SAY skips empty and invalid squares without aborting the action");
    }
}

static void test_copyteleporter_runtime_receipt(void)
{
    uint8_t raw[96] = { 0 };
    uint16_t words[] = { 0x0284u, 0u, 0x0020u };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSARuntimeExecutionReceipt_PC34 receipt;
    CSB_V1_CSBWinDSACoreProgramReceipt core;

    memset(&dungeon, 0, sizeof(dungeon));
    /* Two real byte-map teleporter squares: column starts at 60, map at 64,
     * first-Thing table at 66, and two DB1 records at 70/76. */
    raw[60] = 0u; raw[61] = 0u;
    raw[62] = 1u; raw[63] = 0u;
    raw[64] = 0xbcu;
    raw[65] = 0xb0u;
    raw[66] = 0u; raw[67] = 4u;
    raw[68] = 1u; raw[69] = 4u;
    raw[70] = 0xffu; raw[71] = 0xffu;
    raw[76] = 0xffu; raw[77] = 0xffu;
    raw[72] = 0x15u; raw[73] = 0x6cu;
    raw[74] = 0x00u; raw[75] = 0x35u;
    raw[78] = 0x00u; raw[79] = 0x00u;
    raw[80] = 0x00u; raw[81] = 0x00u;
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 64;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[1] = 70;
    dungeon.thing_type_counts[1] = 2;

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words,
                     (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;

    memset(&receipt, 0, sizeof(receipt));
    memset(&core, 0, sizeof(core));
    check(csb_v1_csbwin_dsa_verify_authenticated_core_program(
              &profile.csbwin_extended_dsa_state, action.dsa_id,
              action.state_index, 0, &core) == CSB_V1_CSBWIN_DSA_CORE_OK &&
              core.valid && core.requires_runtime_owner &&
              csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              raw[65] == raw[64] && memcmp(raw + 78, raw + 72, 4u) == 0 &&
              csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
                  &profile, &receipt) == 1 &&
              receipt.teleporter_copy_count == 1u &&
              receipt.last_teleporter_copy_source_location == 0u &&
              receipt.last_teleporter_copy_destination_location == 0x0020u &&
              memcmp(receipt.last_teleporter_copy_source_before,
                     receipt.last_teleporter_copy_destination_after,
                     sizeof(receipt.last_teleporter_copy_source_before)) == 0,
          "COPYTELEPORTER publishes source-owned DB1/CELLFLAG pre/post receipt");
    raw[78] ^= 1u;
    check(csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
              &profile, &receipt) == 0,
          "COPYTELEPORTER receipt rejects destination DB1 drift");
}

/* CSBWin DSA.cpp STKOP_TeleportParty calls MoveObject. Code11f52.cpp
 * removes and adds the party through PlaceOrRemoveObjectInRoom.
 * A same-map corridor departure/arrival therefore triggers C003 HOLD. */
static void test_teleport_party_floor_sensor(void)
{
    for (int arrival = 0; arrival < 2; ++arrival) {
        uint8_t raw[96] = {0};
        uint16_t words[] = {0x0686u, 0x0020u, 0x0f8bu};
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
        CSB_V1_DSAImportedAction action;
        memset(&dungeon, 0, sizeof(dungeon));
        raw[0] = raw[1] = 0x20u;
        raw[2] = 0xc0u; /* closed fakewall, the remote sensor target */
        raw[arrival ? 1 : 0] |= 0x10u;
        raw[66] = 0u; /* first C03 sensor */
        raw[67] = 3u << 2;
        raw[68] = 0xfeu; raw[69] = 0xffu;
        raw[70] = 3u; /* C003 floor party */
        raw[72] = (3u << 3) | 0x40u; /* HOLD, audible */
        raw[74] = 2u << 6; /* target x=2,y=0 */
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 3;
        dungeon.level_heights[0] = 1;
        dungeon.square_bytes = 1;
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 1;
        dungeon.thing_data_bases[3] = 68;
        dungeon.thing_type_counts[3] = 1;
        /* Column prefix counts: x=0 through x=2. */
        raw[60] = 0;
        raw[62] = arrival ? 0 : 1;
        raw[64] = 1;
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.csbwin_extended_features_valid = 1;
        profile.party_state_valid = 1;
        profile.party_x = profile.party_y = 0;
        profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
        profile.champion_count = profile.party_state.ChampionCount = 1;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].MaximumHealth = 100;
        configure_action(&action, words, 3);
        profile.csbwin_extended_dsa_state.imported_actions = &action;
        profile.csbwin_extended_dsa_state.imported_action_count = 1;
        memset(&runner, 0, sizeof(runner));
        runner.programs = &profile.csbwin_extended_dsa_state;
        runner.dsa_id = action.dsa_id;
        runner.state_index = action.state_index;
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  profile.party_x == 1 && profile.timeline_queue.eventCount == 1 &&
                  profile.audio_runtime.totalRequests == 1,
              arrival ? "TELEPORTPARTY triggers destination floor sensor"
                      : "TELEPORTPARTY triggers source floor sensor");
    }
}

/* MOVESENS.C F0267:810-817 deletes the group before the party
 * addition sensor pass. The C003 sensor sits ahead of the C04 group. */
static void test_teleport_party_empty_group(void)
{
    uint8_t raw[112] = {0};
    uint16_t words[] = {0x0686u, 0x0020u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = 0x20u; raw[1] = 0x30u; raw[2] = 0xc0u;
    raw[62] = 0; raw[64] = 1;
    raw[66] = 0; raw[67] = 3u << 2;
    raw[68] = 0; raw[69] = 4u << 2; /* next C04 */
    raw[70] = 3; raw[72] = 3u << 3; raw[74] = 2u << 6;
    raw[80] = raw[81] = raw[82] = 0xfeu; raw[83] = 0xffu;
    raw[80] = 0xfeu; raw[81] = 0xffu; /* C04 next */
    raw[84] = 10; raw[85] = 0xffu; raw[86] = 40;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1; dungeon.level_widths[0] = 3;
    dungeon.level_heights[0] = 1; dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 66; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 68; dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[4] = 80; dungeon.thing_type_counts[4] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.active_group_state_count = 1;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = 4u << 10;
    profile.active_group_state[0].map_x = 1;
    {
        struct DM1_Event_V1 event;
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
        event.map_time = DM1_MAP_TIME_MAKE(0, 10);
        event.b_mapX = 1;
        check(dm1v1_event_add(&profile.timeline_queue, &event) >= 0,
              "TELEPORTPARTY group fixture queues its behavior event");
    }
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.party_x == 1 && raw[80] == 0xffu && raw[81] == 0xffu &&
              profile.active_group_state_count == 0 &&
              !profile.active_group_state[0].valid &&
              profile.timeline_queue.eventCount == 1,
          "TELEPORTPARTY deletes empty destination group before floor sensor");
}

/* NEWMAP.C F0003 calls F0195 and F0337. GAMELOOP.C then
 * calls F0267 without a source square for the destination F0276. */
static void test_teleport_party_crossmap_sensors(void)
{
    uint8_t raw[144] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    int seen_source = 0, seen_destination = 0;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = 0x30u; raw[1] = 0xc0u; raw[2] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u; raw[5] = 0x20u;
    /* Level 0 columns 0..2, then level 1 columns 0..2. */
    raw[78] = raw[80] = raw[82] = raw[84] = 1;
    raw[86] = 2;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[98] = 1; raw[99] = 3u << 2;
    raw[104] = raw[112] = 0xfeu; raw[105] = raw[113] = 0xffu;
    raw[106] = raw[114] = 3;
    raw[108] = raw[116] = (3u << 3) | 0x40u;
    raw[110] = 1u << 6; /* source map fakewall at x=1 */
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3;
    dungeon.map_difficulty[1] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 2;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.MagicalLightAmount = 30;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int accepted = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
        &profile, &runner, &action, NULL, 0, NULL);
    for (int i = 0; i < profile.timeline_queue.eventCount; ++i) {
        const struct DM1_Event_V1 *event =
            &profile.timeline_queue.events[profile.timeline_queue.timeline[i]];
        if (DM1_MAP_TIME_MAP(event->map_time) == 0) ++seen_source;
        if (DM1_MAP_TIME_MAP(event->map_time) == 1) ++seen_destination;
    }
    check(accepted == 1 && profile.current_level == 1 && profile.party_x == 1 &&
              seen_source == 1 && seen_destination == 1 &&
              profile.audio_runtime.totalRequests == 2 &&
              profile.dungeon_view_palette_index == 3,
          "TELEPORTPARTY cross-map releases and adds sensors around F0003");
}

/* MOVESENS.C F0267:810-821 removes a destination group before
 * F0003/F0195 and the party arrival sensor on a different map. */
static void test_teleport_party_crossmap_group(void)
{
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = 0x30u; raw[1] = 0xc0u; raw[2] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u; raw[5] = 0x20u;
    raw[78] = raw[80] = raw[82] = raw[84] = 1; raw[86] = 2;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[98] = 1; raw[99] = 3u << 2;
    raw[104] = 0xfeu; raw[105] = 0xffu;
    raw[112] = 0; raw[113] = 4u << 2; /* next C04 */
    raw[106] = raw[114] = 3;
    raw[108] = raw[116] = 3u << 3;
    raw[110] = 1u << 6;
    raw[120] = raw[122] = 0xfeu; raw[121] = raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 2;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.current_level == 1 && profile.party_x == 1 &&
              raw[120] == 0xffu && raw[121] == 0xffu &&
              raw[112] == 0xfeu && raw[113] == 0xffu &&
              profile.active_group_state_count == 0 &&
              profile.timeline_queue.eventCount == 2,
          "TELEPORTPARTY removes cross-map destination group before activation");
}

/* GROUP.C F0188:724-734 draws a random cell for the carried Slot
 * object, moves it to the floor, then requests a classified thud. */
static void test_teleport_party_crossmap_carried(void)
{
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = 0x30u; raw[1] = 0xc0u; raw[2] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u; raw[5] = 0x20u;
    raw[78] = raw[80] = raw[82] = raw[84] = 1; raw[86] = 2;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[98] = 1; raw[99] = 3u << 2;
    raw[104] = 0xfeu; raw[105] = 0xffu;
    raw[112] = 0; raw[113] = 4u << 2; /* next C04 */
    raw[106] = raw[114] = 3;
    raw[108] = raw[116] = 3u << 3;
    raw[110] = 1u << 6;
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0; raw[123] = 5u << 2;
    raw[136] = 0xfeu; raw[137] = 0xffu; raw[138] = 23;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 2;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 136; dungeon.thing_type_counts[5] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.csbwin_gameblock2_summary_valid = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.current_level == 1 && profile.party_x == 1 &&
              raw[120] == 0xffu && raw[121] == 0xffu &&
              raw[112] == 0 && (raw[113] & 0x3fu) == (5u << 2) &&
              (raw[113] >> 6) == ((((0x1234u * 0xbb40e62du + 11u) >> 8) & 0xffffu) % 4u) &&
              profile.csbwin_random_seed == 0x1234u * 0xbb40e62du + 11u &&
              runner.random_state == profile.csbwin_random_seed &&
              profile.audio_runtime.totalRequests == 1 &&
              profile.active_group_state_count == 0 &&
              profile.timeline_queue.eventCount == 2,
          "TELEPORTPARTY drops carried weapon with source random cell");
}

/* GROUP.C F0189/F0181 removes the destination group's C29..C41.
 * A restored CSBWin TIMER and its materialized event must disappear
 * together while an unrelated timer keeps its source slot. */
static void test_teleport_party_crossmap_saved_timer(void)
{
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[3] = raw[5] = 0x20u;
    raw[4] = 0x30u; raw[86] = 1;
    raw[96] = 0; raw[97] = 4u << 2;
    raw[120] = raw[122] = 0xfeu; raw[121] = raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
    profile.csbwin_max_timers = 4;
    profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
        profile.csbwin_timer_queue_summary_total = 2;
    profile.csbwin_timer_queue[0] = 0; profile.csbwin_timer_queue[1] = 1;
    profile.csbwin_first_avail_timer = 2;
    profile.csbwin_timers[0].valid = 1;
    profile.csbwin_timers[0].source_index = 0;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].level = 1;
    profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[0].ubyte6 = 1;
    profile.csbwin_timers[1].valid = 1;
    profile.csbwin_timers[1].source_index = 1;
    profile.csbwin_timers[1].time = 20;
    profile.csbwin_timers[1].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[1].ubyte6 = 2;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 2,
          "TELEPORTPARTY fixture materializes two saved timers");
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              profile.csbwin_num_timer == 1 &&
              profile.csbwin_timer_queue_summary_count == 1 &&
              profile.csbwin_timer_queue[0] == 1 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE &&
              profile.csbwin_timers[1].function == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1 &&
              profile.timeline_queue.eventCount == 1 &&
              profile.timeline_queue.events[profile.timeline_queue.timeline[0]].b_mapX == 2,
          "TELEPORTPARTY removes only destination group saved TIMER");
}

/* Timer.cpp SetTimer map-timer allocation and duplicate replacement
 * must remain paired with F0181's restored group timer removal. */
/* GROUP.C F0188:716-721 drops the fixed possessions before F0189.
 * F0186:625-643 allocates the golem's one weapon before drawing its
 * centered cell. A full weapon pool skips that draw but still requests
 * the metallic thud. MOVESENS.C F0267 removes the saved group TIMER. */
/* MOVESENS.C F0267 removes the destination C04 before adding party sensors. */
static void test_teleport_party_samemap_saved_timer(void)
{
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0020u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[3] = raw[5] = 0x20u;
    raw[1] = 0x30u; raw[4] = 0x20u;
    /* The thing list is on column 1, so every later column counts it. */
    raw[80] = raw[82] = raw[84] = raw[86] = 1;
    raw[96] = 0; raw[97] = 4u << 2;
    raw[120] = raw[122] = 0xfeu; raw[121] = raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
    profile.csbwin_max_timers = 4;
    profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
        profile.csbwin_timer_queue_summary_total = 2;
    profile.csbwin_timer_queue[0] = 0; profile.csbwin_timer_queue[1] = 1;
    profile.csbwin_first_avail_timer = 2;
    profile.csbwin_timers[0].valid = 1;
    profile.csbwin_timers[0].source_index = 0;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].level = 0;
    profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[0].ubyte6 = 1;
    profile.csbwin_timers[1].valid = 1;
    profile.csbwin_timers[1].source_index = 1;
    profile.csbwin_timers[1].time = 20;
    profile.csbwin_timers[1].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[1].ubyte6 = 2;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 2,
          "TELEPORTPARTY fixture materializes two saved timers");
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    check(result == 1 &&
              profile.current_level == 0 && profile.party_x == 1 && raw[120] == 0xffu &&
              profile.csbwin_num_timer == 1 &&
              profile.csbwin_timer_queue_summary_count == 1 &&
              profile.csbwin_timer_queue[0] == 1 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE &&
              profile.csbwin_timers[1].function == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1 &&
              profile.timeline_queue.eventCount == 1 &&
              profile.timeline_queue.events[profile.timeline_queue.timeline[0]].b_mapX == 2,
          "TELEPORTPARTY same-map removes destination group saved TIMER");
}

/* Timer.cpp SetTimer map-timer allocation and duplicate replacement
 * must remain paired with F0181's restored group timer removal. */
/* GROUP.C F0188:716-721 drops the fixed possessions before F0189.
 * F0186:625-643 allocates the golem's one weapon before drawing its
 * centered cell. A full weapon pool skips that draw but still requests
 * the metallic thud. MOVESENS.C F0267 removes the saved group TIMER. */
static void test_teleport_party_crossmap_fixed_golem(void)
{
    for (int available = 0; available < 2; ++available) {
        uint8_t raw[160] = {0};
        uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
        CSB_V1_DSAImportedAction action;
        uint32_t seed = 0x1234u;
        uint32_t next = seed * 0xbb40e62du + 11u;
        unsigned cell = ((next >> 8) & 0xffffu) % 4u;
        memset(&dungeon, 0, sizeof(dungeon));
        raw[0] = 0x30u; raw[1] = 0xc0u; raw[2] = raw[3] = raw[5] = 0x20u;
        raw[4] = 0x30u;
        raw[78] = raw[80] = raw[82] = raw[84] = 1; raw[86] = 2;
        raw[96] = 0; raw[97] = 3u << 2;
        raw[98] = 0; raw[99] = 4u << 2;
        raw[104] = 0xfeu; raw[105] = 0xffu;
        raw[106] = 3; raw[108] = 3u << 3; raw[110] = 1u << 6;
        raw[120] = raw[122] = 0xfeu; raw[121] = raw[123] = 0xffu;
        raw[124] = 9; raw[125] = 0xffu; raw[126] = 40;
        raw[144] = 0xffu; raw[145] = 0xffu;
        dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
        dungeon.level_count = 2;
        dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
        dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
        dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
        dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 2;
        dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
        dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
        dungeon.thing_data_bases[5] = 144; dungeon.thing_type_counts[5] = available;
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.csbwin_extended_features_valid = 1;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = seed;
        profile.csbwin_gameblock2_summary_valid = 1;
        profile.party_state_valid = 1;
        profile.party_x = profile.party_y = 0;
        profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
        profile.champion_count = profile.party_state.ChampionCount = 1;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].MaximumHealth = 100;
        profile.csbwin_body_runtime_summary_valid = 1;
        profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
        profile.csbwin_max_timers = 4;
        profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
            profile.csbwin_timer_queue_summary_total = 1;
        profile.csbwin_timer_queue[0] = 0;
        profile.csbwin_first_avail_timer = 1;
        profile.csbwin_timers[0].valid = 1;
        profile.csbwin_timers[0].source_index = 0;
        profile.csbwin_timers[0].time = 10u;
        profile.csbwin_timers[0].level = 1;
        profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
        profile.csbwin_timers[0].ubyte6 = 1;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
              "fixed golem fixture restores group timer");
        configure_action(&action, words, 3);
        profile.csbwin_extended_dsa_state.imported_actions = &action;
        profile.csbwin_extended_dsa_state.imported_action_count = 1;
        memset(&runner, 0, sizeof(runner));
        runner.programs = &profile.csbwin_extended_dsa_state;
        runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  profile.current_level == 1 && raw[120] == 0xffu &&
                  profile.csbwin_timers[0].function == DM1_EVENT_NONE &&
                  profile.csbwin_random_seed == (available ? next : seed) &&
                  runner.random_state == profile.csbwin_random_seed &&
                  profile.audio_runtime.totalRequests == 1 &&
                  (!available || (raw[144] == 0xfeu && raw[145] == 0xffu &&
                    raw[146] == 24 && raw[98] == 0 &&
                    raw[99] == (uint8_t)((5u << 2) | (cell << 6)))),
              available ? "TELEPORTPARTY drops centered golem fixed weapon"
                        : "TELEPORTPARTY skips fixed cell RNG on full pool");
    }
}

/* GROUP.C F0188:716-734: fixed drops precede the Slot chain. */
static void test_teleport_party_crossmap_fixed_carried(void)
{
    for (int available = 0; available < 2; ++available) {
        uint8_t raw[160] = {0};
        uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
        CSB_V1_DSAImportedAction action;
        uint32_t seed = 0x1234u;
        uint32_t next = seed * 0xbb40e62du + 11u;
        uint32_t second = next * 0xbb40e62du + 11u;
        unsigned fixed_cell = ((next >> 8) & 0xffffu) % 4u;
        unsigned carried_cell = (((available ? second : next) >> 8) & 0xffffu) % 4u;
        uint32_t final_seed = available ? second : next;
        memset(&dungeon, 0, sizeof(dungeon));
        raw[0] = 0x30u; raw[1] = 0xc0u; raw[2] = raw[3] = raw[5] = 0x20u;
        raw[4] = 0x30u;
        raw[78] = raw[80] = raw[82] = raw[84] = 1; raw[86] = 2;
        raw[96] = 0; raw[97] = 3u << 2;
        raw[98] = 0; raw[99] = 4u << 2;
        raw[104] = 0xfeu; raw[105] = 0xffu;
        raw[106] = 3; raw[108] = 3u << 3; raw[110] = 1u << 6;
        raw[120] = raw[122] = 0xfeu; raw[121] = raw[123] = 0xffu;
        raw[124] = 9; raw[125] = 0xffu; raw[126] = 40;
        raw[122] = 0; raw[123] = 5u << 2;
        raw[144] = 0xfeu; raw[145] = 0xffu; raw[146] = 23;
        raw[148] = 0xffu; raw[149] = 0xffu;
        dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
        dungeon.level_count = 2;
        dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
        dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
        dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
        dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 2;
        dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
        dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
        dungeon.thing_data_bases[5] = 144; dungeon.thing_type_counts[5] = 1 + available;
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.csbwin_extended_features_valid = 1;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = seed;
        profile.csbwin_gameblock2_summary_valid = 1;
        profile.party_state_valid = 1;
        profile.party_x = profile.party_y = 0;
        profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
        profile.champion_count = profile.party_state.ChampionCount = 1;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].MaximumHealth = 100;
        profile.csbwin_body_runtime_summary_valid = 1;
        profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
        profile.csbwin_max_timers = 4;
        profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
            profile.csbwin_timer_queue_summary_total = 1;
        profile.csbwin_timer_queue[0] = 0;
        profile.csbwin_first_avail_timer = 1;
        profile.csbwin_timers[0].valid = 1;
        profile.csbwin_timers[0].source_index = 0;
        profile.csbwin_timers[0].time = 10u;
        profile.csbwin_timers[0].level = 1;
        profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
        profile.csbwin_timers[0].ubyte6 = 1;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
              "fixed golem fixture restores group timer");
        configure_action(&action, words, 3);
        profile.csbwin_extended_dsa_state.imported_actions = &action;
        profile.csbwin_extended_dsa_state.imported_action_count = 1;
        memset(&runner, 0, sizeof(runner));
        runner.programs = &profile.csbwin_extended_dsa_state;
        runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
        int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL);
        check(result == 1 &&
                  profile.current_level == 1 && raw[120] == 0xffu &&
                  profile.csbwin_timers[0].function == DM1_EVENT_NONE &&
                  profile.csbwin_random_seed == final_seed &&
                  runner.random_state == profile.csbwin_random_seed &&
                  profile.audio_runtime.totalRequests == 2 &&
                  (available
                   ? (raw[98] == 1 && raw[99] == (uint8_t)((5u << 2) | (fixed_cell << 6)) &&
                      raw[148] == 0 && raw[149] == (uint8_t)((5u << 2) | (carried_cell << 6)) &&
                      raw[150] == 24 && raw[144] == 0xfeu)
                   : (raw[98] == 0 && raw[99] == (uint8_t)((5u << 2) | (carried_cell << 6)))),
              available ? "TELEPORTPARTY drops fixed before carried weapon"
                        : "TELEPORTPARTY drops carried weapon with full fixed pool");
    }
}

static void test_teleport_party_crossmap_saved_sensor_timer(void)
{
    for (int duplicate = 0; duplicate < 2; ++duplicate) {
        uint8_t raw[160] = {0};
        uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
        CSB_V1_DSAImportedAction action;
        memset(&dungeon, 0, sizeof(dungeon));
        raw[0] = 0x30u; raw[1] = 0xc0u; raw[2] = raw[3] = raw[5] = 0x20u;
        raw[4] = 0x30u;
        raw[78] = raw[80] = raw[82] = raw[84] = 1; raw[86] = 2;
        raw[96] = 0; raw[97] = 3u << 2;
        raw[98] = 0; raw[99] = 4u << 2;
        raw[104] = 0xfeu; raw[105] = 0xffu;
        raw[106] = 3; raw[108] = 3u << 3; raw[110] = 1u << 6;
        raw[120] = raw[122] = 0xfeu; raw[121] = raw[123] = 0xffu;
        raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
        dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
        dungeon.level_count = 2;
        dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
        dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
        dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
        dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 2;
        dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
        dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.csbwin_extended_features_valid = 1;
        profile.party_state_valid = 1;
        profile.party_x = profile.party_y = 0;
        profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
        profile.champion_count = profile.party_state.ChampionCount = 1;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].MaximumHealth = 100;
        profile.csbwin_body_runtime_summary_valid = 1;
        profile.csbwin_delete_duplicate_timers = duplicate;
        profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
        profile.csbwin_max_timers = 4;
        profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
            profile.csbwin_timer_queue_summary_total = 2;
        profile.csbwin_timer_queue[0] = duplicate ? 1 : 0;
        profile.csbwin_timer_queue[1] = duplicate ? 0 : 1;
        profile.csbwin_first_avail_timer = 2;
        profile.csbwin_timers[0].valid = 1; profile.csbwin_timers[0].source_index = 0;
        profile.csbwin_timers[0].time = 10u;
        profile.csbwin_timers[0].level = 1;
        profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
        profile.csbwin_timers[0].ubyte6 = 1;
        profile.csbwin_timers[1].valid = 1; profile.csbwin_timers[1].source_index = 1;
        profile.csbwin_timers[1].time = duplicate ? 0 : 20;
        profile.csbwin_timers[1].function = duplicate ? DM1_EVENT_FAKEWALL :
            DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
        profile.csbwin_timers[1].ubyte6 = duplicate ? 1 : 2;
        profile.csbwin_timers[1].ubyte9 = DM1_EFFECT_SET;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 2,
              "TELEPORTPARTY sensor fixture restores timers");
        configure_action(&action, words, 3);
        profile.csbwin_extended_dsa_state.imported_actions = &action;
        profile.csbwin_extended_dsa_state.imported_action_count = 1;
        memset(&runner, 0, sizeof(runner));
        runner.programs = &profile.csbwin_extended_dsa_state;
        runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  profile.current_level == 1 && raw[120] == 0xffu &&
                  profile.csbwin_timers[0].function == DM1_EVENT_NONE &&
                  profile.csbwin_num_timer == (duplicate ? 1 : 2) &&
                  profile.timeline_queue.eventCount == (duplicate ? 1 : 2) &&
                  (duplicate ? profile.csbwin_timers[1].ubyte9 :
                      profile.csbwin_timers[2].ubyte9) == DM1_EFFECT_CLEAR &&
                  (duplicate ? profile.csbwin_timers[1].function :
                      profile.csbwin_timers[2].function) == DM1_EVENT_FAKEWALL,
              duplicate ? "TELEPORTPARTY replaces matching saved sensor TIMER"
                        : "TELEPORTPARTY allocates source sensor TIMER");
    }
}

/* GROUP.C F0188 drops a carried weapon through F0267. The C004
 * floor sensor then allocates a source TIMER for its remote target. */
static void test_teleport_party_crossmap_object_sensor(void)
{
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = (47u << 7) | 4u; raw[107] = (47u << 7) >> 8;
    raw[108] = 3u << 3; /* HOLD, remote to map 1 x=0 */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0; raw[123] = 5u << 2;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[136] = 0xfeu; raw[137] = 0xffu; raw[138] = 23;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 136; dungeon.thing_type_counts[5] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_gameblock2_summary_valid = profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
    profile.csbwin_max_timers = 4;
    profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
        profile.csbwin_timer_queue_summary_total = 1;
    profile.csbwin_timer_queue[0] = 0; profile.csbwin_first_avail_timer = 1;
    profile.csbwin_timers[0].valid = 1; profile.csbwin_timers[0].source_index = 0;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].level = 1;
    profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[0].ubyte6 = 1;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
          "TELEPORTPARTY object fixture restores group timer");
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              (raw[105] & 0x3fu) == (5u << 2) &&
              profile.csbwin_random_seed == 0x1234u * 0xbb40e62du + 11u &&
              profile.csbwin_timers[0].function == DM1_EVENT_FAKEWALL &&
              profile.csbwin_timers[0].level == 1 &&
              profile.csbwin_timers[0].ubyte9 == DM1_EFFECT_SET &&
              profile.csbwin_timer_queue[0] == 0 &&
              profile.csbwin_num_timer == 1 && profile.timeline_queue.eventCount == 1,
          "TELEPORTPARTY carried weapon triggers saved C004 sensor TIMER");
}

/* F0186 moves the fixed weapon through F0267 before F0189 deletes C04. */
static void test_teleport_party_crossmap_fixed_sensor(void)
{
    for (int scenario = 0; scenario < 4; ++scenario) {
    int matching = scenario >> 1;
    int carried = scenario & 1;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    unsigned sensor_type = matching ? 48u : 46u;
    raw[106] = (sensor_type << 7) | 4u; raw[107] = (sensor_type << 7) >> 8;
    raw[108] = 3u << 3; /* HOLD, remote to map 1 x=0 */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 9; raw[125] = 0xffu; raw[126] = 40;
    raw[136] = 0xffu; raw[137] = 0xffu;
    if (carried) {
        raw[122] = 1; raw[123] = 5u << 2;
        raw[140] = 0xfeu; raw[141] = 0xffu; raw[142] = 23;
    }
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 136; dungeon.thing_type_counts[5] = 1 + carried;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_gameblock2_summary_valid = profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
    profile.csbwin_max_timers = 4;
    profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
        profile.csbwin_timer_queue_summary_total = 1;
    profile.csbwin_timer_queue[0] = 0; profile.csbwin_first_avail_timer = 1;
    profile.csbwin_timers[0].valid = 1; profile.csbwin_timers[0].source_index = 0;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].level = 1;
    profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[0].ubyte6 = 1;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
          "TELEPORTPARTY fixed sensor fixture restores group timer");
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              (raw[105] & 0x3fu) == (5u << 2) &&
              raw[136] == (carried ? 1u : 0xfeu) && raw[138] == 24 &&
              profile.audio_runtime.totalRequests == 1 + carried &&
              profile.csbwin_random_seed == (carried
                  ? (0x1234u * 0xbb40e62du + 11u) * 0xbb40e62du + 11u
                  : 0x1234u * 0xbb40e62du + 11u) &&
              (matching
               ? (profile.csbwin_timers[0].function == DM1_EVENT_FAKEWALL &&
                  profile.csbwin_timers[0].level == 1 &&
                  profile.csbwin_timers[0].ubyte9 == DM1_EFFECT_SET &&
                  profile.csbwin_timer_queue[0] == 0)
               : profile.csbwin_timers[0].function == DM1_EVENT_NONE) &&
              profile.csbwin_num_timer == matching &&
              profile.timeline_queue.eventCount == matching,
          matching
              ? (carried ? "TELEPORTPARTY fixed C004 precedes carried weapon"
                         : "TELEPORTPARTY fixed weapon triggers C004 TIMER")
              : (carried ? "TELEPORTPARTY nonmatching C004 with carried weapon"
                         : "TELEPORTPARTY nonmatching C004 skips TIMER"));
    }
}

/* F0276 C001/C002/C007 observe group removal after the fixed drop. */
static void test_teleport_party_crossmap_group_sensor(void)
{
    for (int scenario = 0; scenario < 6; ++scenario) {
    int available = scenario & 1;
    int sensor_type = (scenario >> 1) == 0 ? 1 :
                      (scenario >> 1) == 1 ? 2 : 7;
    int clears = sensor_type != 1 || !available;
    int sets = (sensor_type == 1 && !available) || sensor_type == 2;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = sensor_type;
    raw[108] = 3u << 3; /* HOLD, remote to map 1 x=0 */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 9; raw[125] = 0xffu; raw[126] = 40;
    raw[136] = 0xffu; raw[137] = 0xffu;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 136; dungeon.thing_type_counts[5] = available;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_gameblock2_summary_valid = profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
    profile.csbwin_max_timers = 4;
    profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
        profile.csbwin_timer_queue_summary_total = 1;
    profile.csbwin_timer_queue[0] = 0; profile.csbwin_first_avail_timer = 1;
    profile.csbwin_timers[0].valid = 1; profile.csbwin_timers[0].source_index = 0;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].level = 1;
    profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[0].ubyte6 = 1;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
          "TELEPORTPARTY fixed sensor fixture restores group timer");
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              (available ? (raw[105] & 0x3fu) == (5u << 2)
                         : (raw[104] == 0xfeu && raw[105] == 0xffu)) &&
              profile.audio_runtime.totalRequests == 1 &&
              profile.csbwin_random_seed == (available
                  ? 0x1234u * 0xbb40e62du + 11u : 0x1234u) &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY group sensor observes fixed drop occupancy");
    }
}

/* F0276 C001/C002/C007 see an empty square after C04 removal. */
/* F0188 drops the carried object before F0276 observes C04 removal. */
static void test_teleport_party_crossmap_carried_group_sensor(void)
{
    for (int scenario = 0; scenario < 6; ++scenario) {
    int hold = scenario & 1;
    int sensor_type = (scenario >> 1) == 0 ? 1 :
                      (scenario >> 1) == 1 ? 2 : 7;
    int clears = hold && sensor_type != 1;
    int sets = sensor_type == 2;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = sensor_type;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD, remote to map 1 x=0 */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[122] = 0; raw[123] = 5u << 2;
    raw[136] = 0xfeu; raw[137] = 0xffu; raw[138] = 23;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 136; dungeon.thing_type_counts[5] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_gameblock2_summary_valid = profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
    profile.csbwin_max_timers = 4;
    profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
        profile.csbwin_timer_queue_summary_total = 1;
    profile.csbwin_timer_queue[0] = 0; profile.csbwin_first_avail_timer = 1;
    profile.csbwin_timers[0].valid = 1; profile.csbwin_timers[0].source_index = 0;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].level = 1;
    profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[0].ubyte6 = 1;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
          "TELEPORTPARTY fixed sensor fixture restores group timer");
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              (raw[105] & 0x3fu) == (5u << 2) &&
              profile.audio_runtime.totalRequests == 1 &&
              profile.csbwin_random_seed == 0x1234u * 0xbb40e62du + 11u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY group sensor observes carried drop occupancy");
    }
}

/* F0276 C001/C002/C007 see an empty square after C04 removal. */
/* F0276 C003/C008/C009 ignore the carried drop and test the arriving party. */
static void test_teleport_party_crossmap_carried_party_sensor(void)
{
    for (int scenario = 0; scenario < 10; ++scenario) {
    int hold = scenario & 1;
    int test_case = scenario >> 1;
    int sensor_type = test_case < 2 ? 3 : test_case == 2 ? 8 : 9;
    int data = test_case == 0 ? 1 : test_case == 1 ? 2 :
               test_case == 2 ? 47 : test_case == 3 ? 20 : 21;
    int triggered = test_case == 0 || test_case == 3;
    int clears = hold && !triggered;
    int sets = triggered;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = (data << 7) | sensor_type; raw[107] = (data << 7) >> 8;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD, remote to map 1 x=0 */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[122] = 0; raw[123] = 5u << 2;
    raw[136] = 0xfeu; raw[137] = 0xffu; raw[138] = 23;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 136; dungeon.thing_type_counts[5] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_gameblock2_summary_valid = profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
    profile.csbwin_max_timers = 4;
    profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
        profile.csbwin_timer_queue_summary_total = 1;
    profile.csbwin_timer_queue[0] = 0; profile.csbwin_first_avail_timer = 1;
    profile.csbwin_timers[0].valid = 1; profile.csbwin_timers[0].source_index = 0;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].level = 1;
    profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[0].ubyte6 = 1;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
          "TELEPORTPARTY fixed sensor fixture restores group timer");
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              (raw[105] & 0x3fu) == (5u << 2) &&
              profile.audio_runtime.totalRequests == 1 &&
              profile.csbwin_random_seed == 0x1234u * 0xbb40e62du + 11u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY party sensor observes arrival after carried drop");
    }
}

/* F0276 C001/C002/C007 see an empty square after C04 removal. */
static void test_teleport_party_crossmap_empty_group_sensor(void)
{
    for (int scenario = 0; scenario < 6; ++scenario) {
    int hold = scenario & 1;
    int sensor_type = (scenario >> 1) == 0 ? 1 :
                      (scenario >> 1) == 1 ? 2 : 7;
    int clears = hold;
    int sets = sensor_type != 7;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = sensor_type;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD or SET */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[136] = 0xffu; raw[137] = 0xffu;
    dungeon.raw_data = raw; dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 3; dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 96; dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 104; dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[4] = 120; dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 136; dungeon.thing_type_counts[5] = 0;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_gameblock2_summary_valid = profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 4;
    profile.csbwin_max_timers = 4;
    profile.csbwin_num_timer = profile.csbwin_timer_queue_summary_count =
        profile.csbwin_timer_queue_summary_total = 1;
    profile.csbwin_timer_queue[0] = 0; profile.csbwin_first_avail_timer = 1;
    profile.csbwin_timers[0].valid = 1; profile.csbwin_timers[0].source_index = 0;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].level = 1;
    profile.csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile.csbwin_timers[0].ubyte6 = 1;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
          "TELEPORTPARTY fixed sensor fixture restores group timer");
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              raw[104] == 0xfeu && raw[105] == 0xffu &&
              profile.audio_runtime.totalRequests == 0 &&
              profile.csbwin_random_seed == 0x1234u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY empty group sensor observes removal and arrival");
    }
}

/* F0276 C003 observes party arrival; C004 ignores both party and C04. */
/* Shared source fixture for C003/C004/C008/C009 arrival sensors. */
static void init_crossmap_sensor_fixture(
    CSB_V1_DungeonData *dungeon, CSB_V1_RuntimeProfile *profile,
    uint8_t raw[160], int item_count, int variant)
{
    dungeon->raw_data = raw; dungeon->raw_size = 160;
    dungeon->level_count = 2;
    dungeon->level_widths[0] = dungeon->level_widths[1] = 3;
    dungeon->level_heights[0] = dungeon->level_heights[1] = 1;
    dungeon->level_offsets[1] = 3; dungeon->square_bytes = 1;
    dungeon->square_first_thing_base = 96; dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[3] = 104; dungeon->thing_type_counts[3] = 1;
    dungeon->thing_data_bases[4] = 120; dungeon->thing_type_counts[4] = 1;
    dungeon->thing_data_bases[5] = 136; dungeon->thing_type_counts[5] = item_count;
    csb_v1_runtime_init(profile, NULL);
    profile->dungeon_handle = dungeon;
    if (variant >= 0) profile->variant_id = (CSB_V1_VariantId)variant;
    profile->csbwin_extended_features_valid = 1;
    profile->csbwin_gameblock2_summary_valid = profile->csbwin_random_seed_valid = 1;
    profile->csbwin_random_seed = 0x1234u;
    profile->csbwin_body_runtime_summary_valid = 1;
    profile->csbwin_timer_summary_count = profile->csbwin_timer_summary_total = 4;
    profile->csbwin_max_timers = 4;
    profile->csbwin_num_timer = profile->csbwin_timer_queue_summary_count =
        profile->csbwin_timer_queue_summary_total = 1;
    profile->csbwin_timer_queue[0] = 0; profile->csbwin_first_avail_timer = 1;
    profile->csbwin_timers[0].valid = 1; profile->csbwin_timers[0].source_index = 0;
    profile->csbwin_timers[0].time = 10u;
    profile->csbwin_timers[0].level = 1;
    profile->csbwin_timers[0].function = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1;
    profile->csbwin_timers[0].ubyte6 = 1;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(profile) == 1,
          "TELEPORTPARTY fixed sensor fixture restores group timer");
}

static void test_teleport_party_crossmap_party_object_sensor(void)
{
    for (int scenario = 0; scenario < 4; ++scenario) {
    int hold = scenario & 1;
    int sensor_type = (scenario >> 1) == 0 ? 3 : 4;
    int clears = 0;
    int sets = sensor_type == 3;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = sensor_type;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD or SET */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[136] = 0xffu; raw[137] = 0xffu;
    init_crossmap_sensor_fixture(&dungeon, &profile, raw, 0, -1);
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              raw[104] == 0xfeu && raw[105] == 0xffu &&
              profile.audio_runtime.totalRequests == 0 &&
              profile.csbwin_random_seed == 0x1234u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY party and object sensors distinguish empty group arrival");
    }
}

/* F0276 C003 compares the party direction ordinal on addition only. */
/* F0276 C008 delegates to F0274, including the leader hand. */
/* F0276 C009 compares the compiled edition version on party addition. */
/* F0276 C004 checks object type during F0188’s carried drop. */
/* F0188 has no fixed or carried drops for this group. F0276 sees one C04. */
static void test_teleport_party_crossmap_multi_group_sensor(void)
{
    for (int scenario = 0; scenario < 18; ++scenario) {
    int hold = scenario & 1;
    int count = 2 + (scenario / 2) % 3;
    int sensor_type = scenario / 6 == 0 ? 1 : scenario / 6 == 1 ? 2 : 7;
    int clears = hold;
    int sets = sensor_type != 7;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = sensor_type;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD or SET */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10;
    raw[125] = count == 2 ? 0x04u : count == 3 ? 0x24u : 0xe4u;
    raw[126] = raw[128] = raw[130] = raw[132] = 40;
    raw[134] = (count - 1) << 5;
    raw[136] = 0xffu; raw[137] = 0xffu;
    init_crossmap_sensor_fixture(&dungeon, &profile, raw, 0, -1);
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              raw[104] == 0xfeu && raw[105] == 0xffu &&
              profile.audio_runtime.totalRequests == 0 &&
              profile.csbwin_random_seed == 0x1234u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY multi-creature group sensor handoff");
    }
}

/* F0276 C003 compares the party direction ordinal on addition only. */
/* F0276 C008 delegates to F0274, including the leader hand. */
/* F0276 C009 compares the compiled edition version on party addition. */
/* F0276 C004 checks object type during F0188’s carried drop. */
/* F0276 observes the floor object remaining after C04 removal. */
static void test_teleport_party_crossmap_floor_object_sensor(void)
{
    for (int scenario = 0; scenario < 6; ++scenario) {
    int hold = scenario & 1;
    int sensor_type = scenario / 2 == 0 ? 1 : scenario / 2 == 1 ? 2 : 7;
    int clears = hold && sensor_type != 1;
    int sets = sensor_type == 2;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = sensor_type;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD or SET */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[120] = 0; raw[121] = 5u << 2;
    raw[136] = 0xfeu; raw[137] = 0xffu; raw[138] = 23;
    init_crossmap_sensor_fixture(&dungeon, &profile, raw, 1, -1);
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              raw[104] == 0 && (raw[105] & 0x3fu) == (5u << 2) &&
              raw[136] == 0xfeu && raw[137] == 0xffu &&
              profile.audio_runtime.totalRequests == 0 &&
              profile.csbwin_random_seed == 0x1234u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY floor object remains during group handoff");
    }
}

/* F0276 C003 compares the party direction ordinal on addition only. */
/* F0276 C008 delegates to F0274, including the leader hand. */
/* F0276 C009 compares the compiled edition version on party addition. */
/* F0276 C004 checks object type during F0188’s carried drop. */
static void test_teleport_party_crossmap_carried_object_sensor(void)
{
    for (int scenario = 0; scenario < 4; ++scenario) {
    int hold = scenario & 1;
    int matching = scenario >> 1;
    int object_type = matching ? 47 : 46;
    int clears = 0;
    int sets = matching;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = (object_type << 7) | 4u; raw[107] = (object_type << 7) >> 8;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD or SET */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[122] = 0; raw[123] = 5u << 2;
    raw[136] = 0xfeu; raw[137] = 0xffu; raw[138] = 23;
    init_crossmap_sensor_fixture(&dungeon, &profile, raw, 1, -1);
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              (raw[105] & 0x3fu) == (5u << 2) &&
              profile.audio_runtime.totalRequests == 1 &&
              profile.csbwin_random_seed == 0x1234u * 0xbb40e62du + 11u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY C004 checks carried weapon type before arrival");
    }
}

/* F0276 C003 compares the party direction ordinal on addition only. */
/* F0276 C008 delegates to F0274, including the leader hand. */
/* F0276 C009 compares the compiled edition version on party addition. */
static void test_teleport_party_crossmap_version_sensor(void)
{
    for (int scenario = 0; scenario < 16; ++scenario) {
    int hold = scenario & 1;
    static const int variants[4] = { CSB_V1_VARIANT_ST20_EN,
        CSB_V1_VARIANT_ST21_EN, CSB_V1_VARIANT_AMIGA31_EN,
        CSB_V1_VARIANT_AMIGA35_EN };
    static const int versions[4] = { 20, 21, 31, 35 };
    int variant_index = scenario >> 2;
    int version = versions[variant_index] + ((scenario >> 1) & 1);
    int clears = hold && ((scenario >> 1) & 1);
    int sets = !((scenario >> 1) & 1);
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = (version << 7) | 9u; raw[107] = (version << 7) >> 8;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD or SET */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[136] = 0xffu; raw[137] = 0xffu;
    init_crossmap_sensor_fixture(&dungeon, &profile, raw, 0, variants[variant_index]);
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              raw[104] == 0xfeu && raw[105] == 0xffu &&
              profile.audio_runtime.totalRequests == 0 &&
              profile.csbwin_random_seed == 0x1234u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY C009 respects edition version on arrival");
    }
}

/* F0276 C003 compares the party direction ordinal on addition only. */
/* F0276 C008 delegates to F0274, including the leader hand. */
static void test_teleport_party_crossmap_possession_sensor(void)
{
    for (int scenario = 0; scenario < 8; ++scenario) {
    int hold = scenario & 1;
    int owner = scenario >> 1; /* 0 absent, 1 living slot, 2 dead slot, 3 hand */
    int owns = owner == 1 || owner == 3;
    int clears = hold && !owns;
    int sets = owns;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = (47u << 7) | 8u; raw[107] = (47u << 7) >> 8;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD or SET */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[136] = 0xfeu; raw[137] = 0xffu; raw[138] = 23;
    init_crossmap_sensor_fixture(&dungeon, &profile, raw, 1, -1);
    profile.party_state_valid = 1;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = owner == 2 ? 0 : 100;
    if (owner == 1 || owner == 2)
        profile.party_state.Champions[0].Slots[0] = 5u << 10;
    if (owner == 3) profile.party_state.LeaderHandThing = 5u << 10;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              raw[104] == 0xfeu && raw[105] == 0xffu &&
              profile.audio_runtime.totalRequests == 0 &&
              profile.csbwin_random_seed == 0x1234u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY C008 queries living slots and leader hand on arrival");
    }
}

/* F0276 C003 compares the party direction ordinal on addition only. */
static void test_teleport_party_crossmap_direction_sensor(void)
{
    for (int scenario = 0; scenario < 16; ++scenario) {
    int hold = scenario & 1;
    int direction = (scenario >> 1) & 3;
    int matching = scenario >> 3;
    int ordinal = ((direction + !matching) & 3) + 1;
    int clears = hold && !matching;
    int sets = matching;
    uint8_t raw[160] = {0};
    uint16_t words[] = {0x0686u, 0x0420u, 0x0f8bu};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon));
    raw[0] = raw[1] = raw[2] = raw[5] = 0x20u;
    raw[3] = 0xc0u; raw[4] = 0x30u;
    raw[86] = 1;
    raw[96] = 0; raw[97] = 3u << 2;
    raw[104] = 0; raw[105] = 4u << 2;
    raw[106] = (ordinal << 7) | 3u; raw[107] = (ordinal << 7) >> 8;
    raw[108] = (hold ? 3u : 0u) << 3; /* HOLD or SET */
    raw[120] = 0xfeu; raw[121] = 0xffu;
    raw[122] = 0xfeu; raw[123] = 0xffu;
    raw[124] = 10; raw[125] = 0xffu; raw[126] = 40;
    raw[136] = 0xffu; raw[137] = 0xffu;
    init_crossmap_sensor_fixture(&dungeon, &profile, raw, 0, -1);
    profile.party_state_valid = 1;
    profile.party_dir = direction;
    profile.party_state.PartyDirection = direction;
    profile.party_x = profile.party_y = 0;
    profile.party_state.PartyMapX = profile.party_state.PartyMapY = 0;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    configure_action(&action, words, 3);
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    int result = csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL);
    int actual_clears = 0, actual_sets = 0;
    for (int i = 0; i < 4; ++i) {
        if (profile.csbwin_timers[i].function == DM1_EVENT_FAKEWALL &&
            profile.csbwin_timers[i].level == 1) {
            actual_clears += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_CLEAR;
            actual_sets += profile.csbwin_timers[i].ubyte9 == DM1_EFFECT_SET;
        }
    }
    check(result == 1 &&
              profile.current_level == 1 && raw[120] == 0xffu &&
              raw[104] == 0xfeu && raw[105] == 0xffu &&
              profile.audio_runtime.totalRequests == 0 &&
              profile.csbwin_random_seed == 0x1234u &&
              actual_clears == clears && actual_sets == sets &&
              profile.csbwin_num_timer == clears + sets &&
              profile.timeline_queue.eventCount == clears + sets,
          "TELEPORTPARTY directional C003 uses arrival facing");
    }
}

static void test_teleport_party_runtime_receipt(void)
{
    uint8_t raw[72] = { 0 };
    uint16_t words[] = { 0x0686u, 0x0020u, 0x0f8bu };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSARuntimeExecutionReceipt_PC34 receipt;
    CSB_V1_CSBWinDSACoreProgramReceipt core;

    memset(&dungeon, 0, sizeof(dungeon));
    /* One loaded two-cell level. LOCATIONREL 0x0020 is (p=0,l=0,x=1,y=0). */
    raw[60] = 0u; raw[61] = 0u;
    raw[62] = 1u; raw[63] = 0u;
    raw[64] = 0x20u;
    raw[65] = 0x20u;
    raw[66] = 0xfeu; raw[67] = 0xffu;
    raw[68] = 0xfeu; raw[69] = 0xffu;
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 64;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.party_state_valid = 1;
    profile.party_dir = CSB_V1_DIR_EAST;
    profile.party_state.PartyDirection = CSB_V1_DIR_EAST;
    configure_action(&action, words,
                     (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;

    memset(&receipt, 0, sizeof(receipt));
    memset(&core, 0, sizeof(core));
    check(csb_v1_csbwin_dsa_verify_authenticated_core_program(
              &profile.csbwin_extended_dsa_state, action.dsa_id,
              action.state_index, 0, &core) == CSB_V1_CSBWIN_DSA_CORE_OK &&
              core.valid && core.requires_runtime_owner &&
              csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.current_level == 0 && profile.party_z == 0 &&
              profile.party_x == 1 && profile.party_y == 0 &&
              profile.party_dir == CSB_V1_DIR_EAST && profile.party_state.PartyMapX == 1 &&
              profile.party_state.PartyMapY == 0 &&
              csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
                  &profile, &receipt) == 1 &&
              receipt.teleport_party_count == 1u &&
              receipt.last_teleport_party_destination == 0x0020u,
          "TELEPORTPARTY adds LOCATIONREL rotation to the existing facing");
    profile.party_dir = CSB_V1_DIR_NORTH;
    check(csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
              &profile, &receipt) == 0,
          "TELEPORTPARTY receipt rejects post-publication facing drift");
    profile.party_dir = CSB_V1_DIR_EAST;
    profile.party_x = 0;
    check(csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
              &profile, &receipt) == 0,
          "TELEPORTPARTY receipt rejects post-publication party-pose drift");
}

static void test_move_runtime_cell_owner(void)
{
    uint8_t raw[80] = { 0 };
    uint16_t words[] = {
        0x0686u, 1u, 0x0686u, 1u << 5, 0x0686u, 4u,
        0x0686u, 0u, 0x0686u, 0u,
        0x0686u, 1u, 0x0686u, 0u, 0x0686u, 8u,
        0x0686u, 0x0020u, 0x0686u, 0u, 0x124bu
    };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSACoreProgramReceipt core;

    memset(&dungeon, 0, sizeof(dungeon));
    /* Two byte-map object-list cells.  Source Thing is DB5 index zero at
     * position two; destination gets the CSBWin-selected position three. */
    raw[60] = 0u; raw[61] = 0u;
    raw[62] = 1u; raw[63] = 0u;
    raw[64] = 0x10u; raw[65] = 0x10u;
    put_le16(raw, 66u, 0x9400u);
    put_le16(raw, 68u, 0xfffeu);
    put_le16(raw, 70u, 0xfffeu);
    put_le16(raw, 72u, 0u);
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 64;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[5] = 70;
    dungeon.thing_type_counts[5] = 1;

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    memset(&core, 0, sizeof(core));
    check(csb_v1_csbwin_dsa_verify_authenticated_core_program(
              &profile.csbwin_extended_dsa_state, action.dsa_id,
              action.state_index, 0, &core) == CSB_V1_CSBWIN_DSA_CORE_OK &&
              core.valid && core.requires_runtime_owner &&
              csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              /* F0164 closes the emptied source square's slot. */
              raw[64] == 0x00u && raw[65] == 0x10u &&
              raw[66] == 0x00u && raw[67] == 0xd4u &&
              raw[68] == 0xffu && raw[69] == 0xffu,
          "STKOP_Move commits a loaded PC3.4 cell object with the requested position");
}

static void test_move_runtime_cell_sensors(void)
{
    for (int transit = 0; transit < 2; ++transit) {
    uint8_t raw[160] = { 0 };
    uint16_t words[] = {
        0x0686u, 1u, 0x0686u, 1u << 5, 0x0686u, 4u,
        0x0686u, 0u, 0x0686u, 0u,
        0x0686u, 1u, 0x0686u, 0u, 0x0686u, 4u,
        0x0686u, 0x0020u, 0x0686u, 0u, 0x124bu
    };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSACoreProgramReceipt core;

    memset(&dungeon, 0, sizeof(dungeon));
    /* F0267/F0276: move a cell weapon off one HOLD floor sensor
     * onto another. The sensors target distinct fakewalls. */
    put_le16(raw, 62u, 1u);
    put_le16(raw, 64u, 2u);
    raw[72] = 0x30u;
    raw[73] = transit ? 0xb8u : 0x30u;
    raw[74] = transit ? 0x30u : 0x20u;
    raw[75] = raw[76] = 0xc0u;
    raw[77] = 0x20u;
    put_le16(raw, 80u, 3u << 10);
    put_le16(raw, 82u, transit ? (1u << 10) : ((3u << 10) | 1u));
    put_le16(raw, 84u, (3u << 10) | 1u);
    put_le16(raw, 96u, 0x9400u); /* source sensor -> weapon cell 2 */
    put_le16(raw, 98u, 1u);
    put_le16(raw, 100u, 3u << 3);
    put_le16(raw, 102u, 3u << 6);
    put_le16(raw, 104u, THING_ENDOFLIST);
    put_le16(raw, 106u, 1u);
    put_le16(raw, 108u, 3u << 3);
    put_le16(raw, 110u, 4u << 6); /* target square 4 */
    put_le16(raw, 120u, THING_ENDOFLIST);
    raw[122] = 23;
    put_le16(raw, 136u, THING_ENDOFLIST);
    put_le16(raw, 138u, (2u << 13) | 2u); /* Object/party scope, target x=2. */
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 6;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 72;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 80;
    dungeon.square_first_thing_count = transit ? 3 : 2;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = transit ? 1 : 0;
    dungeon.thing_data_bases[3] = 96;
    dungeon.thing_type_counts[3] = 2;
    dungeon.thing_data_bases[5] = 120;
    dungeon.thing_type_counts[5] = 1;

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.party_x = 5;
    profile.csbwin_gameblock2_summary_valid = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.party_y = 0;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    memset(&core, 0, sizeof(core));
    check(csb_v1_csbwin_dsa_verify_authenticated_core_program(
              &profile.csbwin_extended_dsa_state, action.dsa_id,
              action.state_index, 0, &core) == CSB_V1_CSBWIN_DSA_CORE_OK &&
              core.valid && core.requires_runtime_owner &&
              csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              raw[96] == 0xfeu && raw[97] == 0xffu &&
              raw[104] == 0x00u && raw[105] == 0x94u &&
              profile.timeline_queue.eventCount == 2 &&
              /* Source CLEAR and destination SET survive the MOVE. */
              ((profile.timeline_queue.events[profile.timeline_queue.timeline[0]].b_mapX == 3 &&
                profile.timeline_queue.events[profile.timeline_queue.timeline[0]].c_effect == DM1_EFFECT_CLEAR &&
                profile.timeline_queue.events[profile.timeline_queue.timeline[1]].b_mapX == 4 &&
                profile.timeline_queue.events[profile.timeline_queue.timeline[1]].c_effect == DM1_EFFECT_SET) ||
               (profile.timeline_queue.events[profile.timeline_queue.timeline[1]].b_mapX == 3 &&
                profile.timeline_queue.events[profile.timeline_queue.timeline[1]].c_effect == DM1_EFFECT_CLEAR &&
                profile.timeline_queue.events[profile.timeline_queue.timeline[0]].b_mapX == 4 &&
                profile.timeline_queue.events[profile.timeline_queue.timeline[0]].c_effect == DM1_EFFECT_SET)),
          "STKOP_Move processes source and destination floor sensors");
    if (!transit) {
        check(profile.csbwin_random_seed ==
                  (uint32_t)((uint32_t)(0x1234u * 0xbb40e62du + 11u) * 0xbb40e62du + 11u),
              "STKOP_Move corridor destination consumes two STRandom draws");
    }
    }
}

static void test_move_runtime_same_square_sensor(void)
{
    uint8_t raw[160] = { 0 };
    uint16_t words[] = {
        0x0686u, 1u, 0x0686u, 1u << 5, 0x0686u, 4u,
        0x0686u, 0u, 0x0686u, 0u, 0x0686u, 1u,
        0x0686u, 0u, 0x0686u, 4u, 0x0686u, 0u, 0x0686u, 0u, 0x124bu
    };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSACoreProgramReceipt core;

    memset(&dungeon, 0, sizeof(dungeon));
    /* CSBWin MoveObject.cpp FindCellSource/FindCellDestination remove
     * then place even within one cell-list. F0267/F0276 observes the
     * removal before the once-only HOLD sensor disables itself. */
    raw[72] = 0x30u;
    raw[73] = 0xc0u;
    raw[74] = 0x20u;
    put_le16(raw, 80u, 3u << 10);
    put_le16(raw, 96u, 0x9400u);
    put_le16(raw, 98u, 1u);
    put_le16(raw, 100u, (3u << 3) | 4u);
    put_le16(raw, 102u, 1u << 6);
    put_le16(raw, 120u, THING_ENDOFLIST);
    raw[122] = 23;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 3;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 72;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 80;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 96;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 120;
    dungeon.thing_type_counts[5] = 1;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.party_x = 2;
    profile.csbwin_gameblock2_summary_valid = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x1234u;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    memset(&core, 0, sizeof(core));
    check(csb_v1_csbwin_dsa_verify_authenticated_core_program(
              &profile.csbwin_extended_dsa_state, action.dsa_id,
              action.state_index, 0, &core) == CSB_V1_CSBWIN_DSA_CORE_OK &&
              core.valid && core.requires_runtime_owner &&
              csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              raw[96] == 0x00u && raw[97] == 0x94u &&
              (raw[98] & 0x7fu) == 0 &&
              profile.timeline_queue.eventCount == 1 &&
              profile.timeline_queue.events[profile.timeline_queue.timeline[0]].b_mapX == 1 &&
              profile.timeline_queue.events[profile.timeline_queue.timeline[0]].c_effect == DM1_EFFECT_CLEAR,
          "STKOP_Move within square removes and places across floor sensor");
    check(profile.csbwin_random_seed ==
              (uint32_t)((uint32_t)(0x1234u * 0xbb40e62du + 11u) * 0xbb40e62du + 11u),
          "STKOP_Move valid one-bit destination checks consume two STRandom draws");
    {
        uint32_t before = profile.csbwin_random_seed;
        words[3] = 1u << 7; /* No such object at the source. */
        configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
                  profile.csbwin_random_seed == before,
              "STKOP_Move missing source consumes no destination STRandom draws");
    }
}

static void test_delete_runtime_cell_owner(void)
{
    uint8_t raw[80] = { 0 };
    uint16_t words[] = { 0x0686u, 0x1400u, 0x0686u, 0u, 0x024bu };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSACoreProgramReceipt core;

    memset(&dungeon, 0, sizeof(dungeon));
    raw[60] = 0u; raw[61] = 0u;
    raw[64] = 0x10u;
    put_le16(raw, 66u, 0x1400u);
    put_le16(raw, 70u, 0xfffeu);
    put_le16(raw, 72u, 0u);
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 64;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[5] = 70;
    dungeon.thing_type_counts[5] = 1;

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    memset(&core, 0, sizeof(core));
    check(csb_v1_csbwin_dsa_verify_authenticated_core_program(
              &profile.csbwin_extended_dsa_state, action.dsa_id,
              action.state_index, 0, &core) == CSB_V1_CSBWIN_DSA_CORE_OK &&
              core.valid && core.requires_runtime_owner &&
              csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              raw[66] == 0xfeu && raw[67] == 0xffu &&
              raw[70] == 0xffu && raw[71] == 0xffu,
          "STKOP_Del unlinks a loaded PC3.4 object and returns its DB record to F0166");
}

static void test_add_runtime_cell_owner(void)
{
    uint8_t raw[80] = { 0 };
    uint16_t words[] = {
        0x0686u, 4u, 0x0686u, 0u, 0x0686u, 0x1400u, 0x028bu
    };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;

    memset(&dungeon, 0, sizeof(dungeon));
    raw[60] = 0u; raw[61] = 0u;
    raw[64] = 0x10u;
    put_le16(raw, 66u, 0x1400u);
    put_le16(raw, 70u, 0xfffeu);
    raw[72] = 0x35u; raw[73] = 0x71u;
    put_le16(raw, 74u, 0xffffu);
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 64;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[5] = 70;
    dungeon.thing_type_counts[5] = 2;

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              raw[70] == 0x01u && raw[71] == 0x94u &&
              raw[74] == 0xfeu && raw[75] == 0xffu &&
              raw[76] == 0x35u && raw[77] == 0x71u,
          "STKOP_Add uses F0166 and appends a positional PC3.4 DB5 copy");
}

static void test_throw_runtime_magic_owner(void)
{
    uint8_t raw[80] = { 0 };
    uint16_t words[] = { 0x0686u, 0xff80u, 0x0686u, 0u, 0x0686u, 0u,
                         0x0686u, 1u, 0x0686u, 8u, 0x0686u, 50u,
                         0x0686u, 2u, 0x0f4bu };
    CSB_V1_DungeonData dungeon; CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner; CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon)); raw[60] = 0u; raw[61] = 0u; raw[64] = 0x10u;
    put_le16(raw, 66u, 0xfffeu);
    dungeon.raw_data = raw; dungeon.raw_size = (int)sizeof(raw); dungeon.level_count = 1;
    dungeon.level_widths[0] = 1; dungeon.level_heights[0] = 1; dungeon.level_offsets[0] = 64;
    dungeon.square_bytes = 1; dungeon.square_first_thing_base = 66; dungeon.square_first_thing_count = 1;
    csb_v1_runtime_init(&profile, NULL); profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner)); runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.projectiles.count == 1 &&
              profile.projectiles.entries[0].projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
              profile.projectiles.entries[0].mapX == 0 && profile.projectiles.entries[0].mapY == 0 &&
              profile.projectiles.entries[0].direction == 1 &&
              profile.projectiles.entries[0].kineticEnergy == 8 &&
              profile.projectiles.entries[0].attack == 50,
          "STKOP_Throw binds original FIREBALL Thing to CSB F0810 and timeline");
}

static void test_indirect_throw_runtime_magic_owner(void)
{
    uint8_t raw[80] = { 0 };
    uint16_t words[] = { 0x168bu };
    int parameters[] = { 89, 7, 2, 50, 8, 1, 0, 0, 0xff80, 0, 0 };
    CSB_V1_DungeonData dungeon; CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner; CSB_V1_DSAImportedAction action;
    memset(&dungeon, 0, sizeof(dungeon)); raw[60] = 0u; raw[61] = 0u; raw[64] = 0x10u;
    put_le16(raw, 66u, 0xfffeu);
    dungeon.raw_data = raw; dungeon.raw_size = (int)sizeof(raw); dungeon.level_count = 1;
    dungeon.level_widths[0] = 1; dungeon.level_heights[0] = 1; dungeon.level_offsets[0] = 64;
    dungeon.square_bytes = 1; dungeon.square_first_thing_base = 66; dungeon.square_first_thing_count = 1;
    csb_v1_runtime_init(&profile, NULL); profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, words, (int)(sizeof(words) / sizeof(words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner)); runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id; runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, parameters,
              (int)(sizeof(parameters) / sizeof(parameters[0])), NULL) == 1 &&
              profile.projectiles.count == 1 &&
              profile.projectiles.entries[0].projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
              profile.projectiles.entries[0].direction == 1 &&
              profile.projectiles.entries[0].kineticEnergy == 8 &&
              profile.projectiles.entries[0].attack == 50,
          "STKOP_I_Throw binds the parameter-owned FIREBALL to CSB F0810");
}

static void test_indirect_local_variable_char_store(void)
{
    /* CSBWin DSA.cpp EX_AMPERSAND I_Indirect format. P3=count, P4=DSAVARS
     * index and P5=character selector become the direct CHAR! stack words;
     * P7 writes the selected action-local DSAVARS entry before CHAR! runs. */
    uint16_t words[] = { 0x168bu };
    uint32_t parameters[] = {
        85u, 3u, 1u, 0u, 1u, 1u, 0x12345678u, 0u
    };
    CSB_V1_DSAImportedAction action;
    CSB_V1_ChaosMagicState state;
    CSB_V1_CSBWinDSAStackContext context;
    CSB_V1_CSBWinDSAStackExecution execution;
    IndirectCharacterStore store;

    memset(&action, 0, sizeof(action));
    csb_v1_chaos_init(&state);
    memset(&context, 0, sizeof(context));
    memset(&store, 0, sizeof(store));
    action.dsa_id = 23u;
    action.state_index = 1u;
    action.program_words = words;
    action.program_word_count = (int)(sizeof(words) / sizeof(words[0]));
    state.imported_actions = &action;
    state.imported_action_count = 1;
    context.parameters = parameters;
    context.parameter_count = (int)(sizeof(parameters) / sizeof(parameters[0]));
    context.dungeon_user = &store;
    context.prepare_character_store = indirect_prepare_character_store;
    context.set_character_info = indirect_commit_character_store;

    check(csb_v1_csbwin_dsa_execute_authenticated_stack_action(
              &state, 23, 1u, 0, &context, &execution) ==
              CSB_V1_CSBWIN_DSA_STACK_OK &&
              store.prepare_count == 1 && store.commit_count == 1 &&
              store.selector == 1 && store.value == 0x12345678u &&
              execution.stack_depth == 0u,
          "STKOP_I_Indirect applies action-local DSAVARS before CHAR!");
}

static void test_monster_group_timer_and_item16_runtime_binding(void)
{
    uint8_t raw[144] = { 0 };
    const uint16_t sensor = (uint16_t)(THING_TYPE_SENSOR << 10);
    const uint16_t group = (uint16_t)(THING_TYPE_GROUP << 10);
    uint16_t delete_words[] = {
        0x0686u, 0u, 0x0686u, 0u, 0x17cbu
    };
    uint16_t insert_words[] = {
        0x0686u, 0u, 0x0686u, 0x0fu, 0x180bu
    };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSARuntimeExecutionReceipt_PC34 receipt;

    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 80;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 90;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[THING_TYPE_SENSOR] = 100;
    dungeon.thing_type_counts[THING_TYPE_SENSOR] = 1;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 108;
    dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
    raw[80] = 0x10u;
    put_le16(raw, 60u, 0u);
    put_le16(raw, 90u, sensor);
    put_le16(raw, 100u, group);
    put_le16(raw, 108u, THING_ENDOFLIST);
    raw[112] = 3u;
    raw[113] = 0; /* Party-level DB4 stores ITEM16 index. */
    put_le16(raw, 114u, 0x0111u);
    put_le16(raw, 116u, 0x0222u);
    put_le16(raw, 122u, 0x0026u); /* Two creatures and CSBWin fear state. */

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_gameblock2_summary_valid = profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 18u;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_item16_summary_count = 1u;
    profile.csbwin_item16_summary_total = 1u;
    profile.csbwin_item16[0].valid = 1;
    profile.csbwin_item16[0].monster_index = group;
    profile.csbwin_item16[0].positions = 0x08u;
    profile.csbwin_item16[0].facings = 0x09u;
    profile.csbwin_item16[0].current_x = 0u;
    profile.csbwin_item16[0].current_y = 0u;
    profile.csbwin_item16[0].single_monster_status[0] = 0x41u;
    profile.csbwin_item16[0].single_monster_status[1] = 0x72u;
    check(csb_v1_runtime_materialize_csbwin_item16_summaries(&profile) == 1,
          "DELMON runtime fixture materializes its CSBWin ITEM16 owner");
    profile.csbwin_timer_summary_count = 4u;
    profile.csbwin_timer_summary_total = 4u;
    profile.csbwin_max_timers = 4u;
    profile.csbwin_num_timer = 2u;
    profile.csbwin_timer_queue_summary_count = 2u;
    profile.csbwin_timer_queue_summary_total = 2u;
    profile.csbwin_timer_queue[0] = 0u;
    profile.csbwin_timer_queue[1] = 1u;
    profile.csbwin_first_avail_timer = 2u;
    profile.csbwin_timers[0].valid = 1;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = 10u;
    profile.csbwin_timers[0].function = 33u;
    profile.csbwin_timers[0].level = 0u;
    profile.csbwin_timers[1].valid = 1;
    profile.csbwin_timers[1].source_index = 1u;
    profile.csbwin_timers[1].time = 11u;
    profile.csbwin_timers[1].function = 34u;
    profile.csbwin_timers[1].level = 0u;
    profile.csbwin_timers[2].function = DM1_EVENT_NONE;
    profile.csbwin_timers[3].function = DM1_EVENT_NONE;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 2,
          "DELMON runtime fixture materializes CSBWin A0/A1 timers");
    configure_action(&action, delete_words,
                     (int)(sizeof(delete_words) / sizeof(delete_words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = action.dsa_id;
    runner.state_index = action.state_index;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              ((raw[122] >> 5) & 3u) == 0u &&
              (raw[122] & 15u) == 5u &&
              profile.csbwin_random_seed == 0x8a01ea5cu &&
              profile.csbwin_item16[0].ubyte5 == 30u &&
              profile.csbwin_runtime_item16[0].delay_or_flee_timer == 30u &&
              raw[113] == 0 &&
              profile.csbwin_item16[0].positions == 10u &&
              profile.csbwin_item16[0].facings == 10u &&
              profile.csbwin_runtime_item16[0].positions == 10u &&
              profile.csbwin_runtime_item16[0].facings == 10u &&
              profile.csbwin_num_timer == 1u &&
              profile.timeline_queue.eventCount == 1 &&
              profile.csbwin_timers[1].function == 33u &&
              profile.csbwin_item16[0].single_monster_status[0] == 0x72u &&
              profile.csbwin_runtime_item16[0].single_monster_status[0] ==
                  0x72u &&
              csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
                  &profile, &receipt) == 1 &&
              receipt.monster_group_mutation_count == 1u &&
              receipt.last_monster_group_location == 0u &&
              !receipt.last_monster_group_insert &&
              receipt.last_monster_group_thing == group &&
              receipt.last_monster_group_record_fnv1a != 0u,
          "DELMON compacts C04, A/B timer ownership, and ITEM16 together");

    configure_action(&action, insert_words,
                     (int)(sizeof(insert_words) / sizeof(insert_words[0])));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              ((raw[122] >> 5) & 3u) == 1u &&
              raw[113] == 0 &&
              profile.csbwin_item16[0].positions == 2u &&
              profile.csbwin_item16[0].facings == 10u &&
              profile.csbwin_runtime_item16[0].positions == 2u &&
              profile.csbwin_runtime_item16[0].facings == 10u &&
              profile.csbwin_num_timer == 2u &&
              profile.timeline_queue.eventCount == 2 &&
              profile.csbwin_item16[0].single_monster_status[1] == 0x72u &&
              profile.csbwin_runtime_item16[0].single_monster_status[1] ==
                  0x72u &&
              csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
                  &profile, &receipt) == 1 &&
              receipt.monster_group_mutation_count == 1u &&
              receipt.last_monster_group_insert &&
              receipt.last_monster_group_thing == group &&
              receipt.last_monster_group_record_fnv1a != 0u,
          "INSMON clones source A0/B0 and ITEM16 state for the appended creature");

    /* Monster.cpp DeleteMonsterInGroup only edits individual TIMERs in
     * StateOfFear6. A second deletion while fleeing leaves them alone. */
    configure_action(&action, delete_words,
                     (int)(sizeof(delete_words) / sizeof(delete_words[0])));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              (raw[122] & 15u) == 5u && ((raw[122] >> 5) & 3u) == 0u &&
              profile.csbwin_random_seed == 0x8a01ea5cu &&
              profile.csbwin_num_timer == 2u &&
              profile.timeline_queue.eventCount == 2 &&
              profile.csbwin_timers[0].function == 34u &&
              profile.csbwin_timers[1].function == 33u,
          "DELMON outside fear6 leaves individual TIMERs and RNG untouched");
}

/* CSBWin DSA.cpp STKOP_Sound calls void PlayCustomSound.
 * Sound.cpp accepts negative built-in IDs and zero volume. A custom ID
 * is not bounded by the built-in sound table. The DSA must continue. */
static void test_sound_request_source_values(void)
{
    uint8_t raw[2] = {0, 0};
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    uint16_t builtin[] = {0x0786u, 0xffffu, 0xffffu, 0x0686u, 0u,
                          0x0686u, 3u, 0x114bu};
    uint16_t custom[] = {0x0686u, 123u, 0x0686u, 0u,
                         0x0686u, 5u, 0x114bu};
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    profile.game_time = 42u;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = 19;
    runner.state_index = 2u;
    configure_action(&action, builtin, sizeof(builtin) / sizeof(builtin[0]));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.csbwin_dsa_sound_receipt.valid &&
              profile.csbwin_dsa_sound_receipt.sound_number == -1 &&
              profile.csbwin_dsa_sound_receipt.volume == 0 &&
              profile.csbwin_dsa_sound_receipt.flags == 3 &&
              profile.csbwin_dsa_sound_receipt.source_game_time == 42u,
          "SOUND accepts built-in negative ID and zero volume");
    configure_action(&action, custom, sizeof(custom) / sizeof(custom[0]));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              profile.csbwin_dsa_sound_receipt.valid &&
              profile.csbwin_dsa_sound_receipt.sound_number == 123 &&
              profile.csbwin_dsa_sound_receipt.volume == 0 &&
              profile.csbwin_dsa_sound_receipt.flags == 5,
          "SOUND accepts custom ID outside built-in table");
    {
        uint16_t rejected[] = {0x0686u, 7u, 0x0686u, 1u,
                               0x0686u, 2u, 0x114bu, 0x0000u};
        configure_action(&action, rejected, sizeof(rejected) / sizeof(rejected[0]));
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, NULL, 0, NULL) == 0 &&
                  profile.csbwin_dsa_sound_receipt.sound_number == 123 &&
                  profile.csbwin_dsa_sound_receipt.volume == 0 &&
                  profile.csbwin_dsa_sound_receipt.flags == 5,
              "Rejected DSA does not publish its pending sound");
    }
}

int main(void)
{
    test_sound_request_source_values();
    test_delete_transaction();
    test_move_transaction();
    test_move_runtime_cell_owner();
    test_move_runtime_cell_sensors();
    test_move_runtime_same_square_sensor();
    test_delete_runtime_cell_owner();
    const uint16_t source = (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10);
    const uint16_t destination = (uint16_t)(source | 1u);
    uint16_t copy_words[] = {
        0x0686u, source, 0x0686u, destination, 0x130bu
    };
    uint16_t copy_then_unknown_words[] = {
        0x0686u, source, 0x0686u, destination, 0x130bu, 0x0000u
    };
    uint16_t indirect_copy_words[] = { 0x168bu };
    uint32_t indirect_copy_parameters[] = {
        87u, 2u, destination, source, 0u, 0u
    };
    uint16_t modify_message_words[] = {
        0x0686u, 2u, 0x0686u, 9u, 0x0686u, 7u, 0x0295u
    };
    uint8_t raw[16] = {
        0x00u, 0x00u, 'A', 'B', 'C', 'D', 'E', 'F',
        0x00u, 0x00u, 'g', 'h', 'i', 'j', 'k', 'l'
    };
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinDSAFilterStackRunnerContext runner;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWinDSARuntimeExecutionReceipt_PC34 receipt;

    test_add_transaction();
    test_throw_transaction();
    test_cast_transaction();
    test_add_runtime_cell_owner();
    test_throw_runtime_magic_owner();
    test_indirect_throw_runtime_magic_owner();
    test_copyteleporter_runtime_receipt();
    test_teleport_party_floor_sensor();
    test_teleport_party_empty_group();
    test_teleport_party_crossmap_sensors();
    test_teleport_party_crossmap_group();
    test_teleport_party_crossmap_carried();
    test_teleport_party_crossmap_fixed_carried();
    test_teleport_party_crossmap_fixed_golem();
    test_teleport_party_samemap_saved_timer();
    test_teleport_party_crossmap_saved_timer();
    test_teleport_party_crossmap_saved_sensor_timer();
    test_teleport_party_crossmap_direction_sensor();
    test_teleport_party_crossmap_possession_sensor();
    test_teleport_party_crossmap_version_sensor();
    test_teleport_party_crossmap_carried_object_sensor();
    test_teleport_party_crossmap_floor_object_sensor();
    test_teleport_party_crossmap_multi_group_sensor();
    test_teleport_party_crossmap_party_object_sensor();
    test_teleport_party_crossmap_empty_group_sensor();
    test_teleport_party_crossmap_carried_party_sensor();
    test_teleport_party_crossmap_carried_group_sensor();
    test_teleport_party_crossmap_group_sensor();
    test_teleport_party_crossmap_fixed_sensor();
    test_teleport_party_crossmap_object_sensor();
    test_teleport_party_runtime_receipt();
    test_textfetch_textsay_runtime_binding();
    test_say_resolves_first_db2();
    test_parameter_message_runtime_binding();
    test_indirect_local_variable_char_store();
    test_create_cloud_transaction();
    test_monster_group_timer_and_item16_runtime_binding();

    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.thing_data_bases[CSB_V1_THING_TYPE_ACTUATOR] = 0;
    dungeon.thing_type_counts[CSB_V1_THING_TYPE_ACTUATOR] = 2;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_extended_features_valid = 1;
    configure_action(&action, copy_words,
                     (int)(sizeof(copy_words) / sizeof(copy_words[0])));
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    memset(&runner, 0, sizeof(runner));
    runner.programs = &profile.csbwin_extended_dsa_state;
    runner.dsa_id = 19;
    runner.state_index = 2u;

    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              memcmp(raw + 2, raw + 10, 6u) == 0 &&
              runner.last_execution.actuator_copy_count == 1u &&
              runner.last_execution.last_actuator_copy_source_thing == source &&
              runner.last_execution.last_actuator_copy_destination_thing ==
                  destination,
          "STKOP_Copy commits a source-owned DB3 pair through the runtime candidate");

    memcpy(raw + 2, "ABCDEF", 6u);
    memcpy(raw + 10, "ghijkl", 6u);
    configure_action(&action, indirect_copy_words,
                     (int)(sizeof(indirect_copy_words) /
                           sizeof(indirect_copy_words[0])));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, (int *)indirect_copy_parameters,
              (int)(sizeof(indirect_copy_parameters) /
                    sizeof(indirect_copy_parameters[0])), NULL) == 1 &&
              memcmp(raw + 2, raw + 10, 6u) == 0 &&
              runner.last_execution.actuator_copy_count == 1u,
          "STKOP_I_Indirect expands I_Copy through the same DB3 transaction");

    memcpy(raw + 2, "ABCDEF", 6u);
    memcpy(raw + 10, "ghijkl", 6u);
    configure_action(&action, copy_then_unknown_words,
                     (int)(sizeof(copy_then_unknown_words) /
                           sizeof(copy_then_unknown_words[0])));
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 0 &&
              memcmp(raw + 2, "ABCDEF", 6u) == 0 &&
              memcmp(raw + 10, "ghijkl", 6u) == 0,
          "unknown DSA action leaves source and destination DB3 bytes unmodified");

    configure_action(&action, modify_message_words,
                     (int)(sizeof(modify_message_words) /
                           sizeof(modify_message_words[0])));
    runner.timer_type_modifiers_valid = 1;
    runner.timer_type_modifiers[0] = 0u;
    runner.timer_type_modifiers[1] = 1u;
    runner.timer_type_modifiers[2] = 2u;
    check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
              &profile, &runner, &action, NULL, 0, NULL) == 1 &&
              csb_v1_runtime_get_last_csbwin_dsa_execution_receipt_pc34(
                  &profile, &receipt) == 1 &&
              receipt.timer_type_modifiers_valid &&
              receipt.timer_type_modifiers[0] == 3u &&
              receipt.timer_type_modifiers[1] == 3u &&
              receipt.timer_type_modifiers[2] == 2u,
          "STKOP_ModifyMessage publishes only its authenticated timer-scope receipt");

    {
        uint16_t abort_cast_words[] = { 0x0acbu };
        uint16_t filtered_abort_cast_words[] = { 0x1dcbu };
        int abort_cast_parameters[14] = {
            1, 0, -1, -1, -1, -1, -1,
            -1, -1, -1, -1, -1, -1, -1
        };

        configure_action(&action, abort_cast_words, 1);
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, abort_cast_parameters, 14,
                  NULL) == 1 &&
                  runner.last_execution.cast_spell_count == 1u &&
                  runner.last_execution.last_cast_spell_parameters[0] == 1 &&
                  !runner.last_execution.last_cast_spell_filtered,
              "STKOP_Cast publishes Magic.cpp action-1 silent abort without a synthetic spell");

        configure_action(&action, filtered_abort_cast_words, 1);
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, abort_cast_parameters, 14,
                  NULL) == 1 && runner.last_execution.cast_spell_count == 1u &&
                  runner.last_execution.last_cast_spell_filtered,
              "STKOP_FilteredCast follows Magic.cpp's no-filter path when bit 31 is clear");

        profile.csbwin_extended_spell_filter_location = 0x80000012u;
        configure_action(&action, filtered_abort_cast_words, 1);
        check(csb_v1_runtime_run_csbwin_dsa_filter_stack_action(
                  &profile, &runner, &action, abort_cast_parameters, 14,
                  NULL) == 0,
              "STKOP_FilteredCast remains closed while an enabled filter traversal lacks an atomic owner");
        profile.csbwin_extended_spell_filter_location = 0u;
    }

    /* The dungeon is caller-owned stack storage; the process exits after this
     * focused receipt check, so do not hand it to the owning cleanup path. */
    return failures == 0 ? 0 : 1;
}
