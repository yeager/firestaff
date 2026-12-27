/* SKULLWIN/c_engage.cpp:315-328 and c_creature.cpp:1308-1339.
 * The callback fixture isolates command dispatch and source roll boundaries. */
#include "dm2_v1_engage_command_pc34_compat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t record[8];
    uint16_t resistance;
    int16_t roll, power;
    int attacks;
} ConfuseFixture;

static uint8_t *fixture_record(void *context, uint16_t handle)
{
    ConfuseFixture *f = context;
    return handle == 0x1000u ? f->record : NULL;
}
static uint8_t fixture_type(void *context, uint16_t handle)
{
    (void)context; (void)handle;
    return 3;
}
static uint16_t fixture_resistance(void *context, uint8_t type)
{
    assert(type == 3);
    return ((ConfuseFixture *)context)->resistance;
}
static int16_t fixture_roll(void *context, int16_t power)
{
    ConfuseFixture *f = context;
    f->power = power;
    return f->roll;
}
static void fixture_attack(void *context, uint16_t target, int16_t x,
    int16_t y, int16_t type, int16_t sound, int32_t damage)
{
    ConfuseFixture *f = context;
    assert(target == 0x1000u && x == 4 && y == 7);
    assert(type == 0x2005 && sound == 0x64 && damage == 0);
    ++f->attacks;
}

int main(void)
{
    ConfuseFixture f;
    DM2_V1_ConfuseCreatureSimpleCallbacks cb;
    DM2_V1_EngageCommandRequest request;
    DM2_V1_EngageCommandReceipt receipt;
    memset(&f, 0, sizeof(f));
    memset(&cb, 0, sizeof(cb));
    memset(&request, 0, sizeof(request));
    cb.confuser_record = 0x1000u;
    cb.get_record_address = fixture_record;
    cb.get_creature_type = fixture_type;
    cb.query_ai_spec_resistance = fixture_resistance;
    cb.rand16 = fixture_roll;
    cb.attack_creature = fixture_attack;
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.party_x = 4;
    request.party_y = 7;
    request.cmd.action_id = 5;
    request.cmd.delay = 12;
    request.cmd.skill_exp = 45;
    request.cmd.power_random = 2;
    request.confuse_skill_level = 4;
    request.confuse_cb = &cb;
    request.confuse_ctx = &f;

    f.resistance = 0x30;
    f.roll = 3;
    assert(dm2_v1_engage_command(&request, &receipt));
    assert(f.power == 16 && f.attacks == 1 && receipt.creature_confused);
    assert(receipt.skill_exp_gained == 45 && receipt.stamina_cost == 2);

    f.roll = 2;
    assert(!dm2_v1_engage_command(&request, &receipt));
    assert(!receipt.fail_closed && !receipt.creature_confused);
    assert(receipt.skill_exp_gained == 11 && receipt.stamina_cost == 2);
    assert(f.attacks == 1);

    f.resistance = 0xf0;
    f.roll = 15;
    assert(!dm2_v1_engage_command(&request, &receipt));
    assert(!receipt.fail_closed && receipt.skill_exp_gained == 11);
    assert(f.attacks == 1);

    cb.confuser_record = 0xffffu;
    assert(!dm2_v1_engage_command(&request, &receipt));
    assert(!receipt.fail_closed && receipt.skill_exp_gained == 11);

    cb.rand16 = NULL;
    assert(!dm2_v1_engage_command(&request, &receipt));
    assert(receipt.fail_closed && !receipt.skill_exp_gained &&
           !receipt.stamina_cost);
    puts("PASS: confusion power, resistance, failure and experience");
    return 0;
}
