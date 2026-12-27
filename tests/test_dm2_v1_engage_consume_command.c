/* SKULLWIN/c_engage.cpp:421-425 and c_hero.cpp:2998.
 * A source no-op is distinct from an unavailable runtime owner. */
#include "dm2_v1_engage_command_pc34_compat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int result, calls;
} ConsumeFixture;

static int consume(void *context, int hero, uint16_t item, int hand)
{
    ConsumeFixture *fixture = context;
    assert(hero == 2 && item == 0x2878u && hand == 1);
    ++fixture->calls;
    return fixture->result;
}

int main(void)
{
    DM2_V1_EngageCommandRequest request;
    DM2_V1_EngageCommandReceipt receipt;
    ConsumeFixture fixture = {1, 0};
    memset(&request, 0, sizeof(request));
    request.hero_alive = 1;
    request.hero_hp = 10;
    request.hero_index = 2;
    request.item_handle = 0x2878;
    request.hand = 1;
    request.cmd.action_id = 16;
    request.cmd.power_base = 12;
    request.cmd.power_random = 3;
    request.cmd.skill_exp = 8;
    request.consume_cb = consume;
    request.consume_ctx = &fixture;
    assert(dm2_v1_engage_command(&request, &receipt));
    assert(receipt.consumed && fixture.calls == 1);
    assert(receipt.hand_cooldown_delay == 12 && receipt.stamina_cost == 3 &&
           receipt.skill_exp_gained == 8);

    fixture.result = 0;
    assert(dm2_v1_engage_command(&request, &receipt));
    assert(!receipt.consumed && !receipt.fail_closed && fixture.calls == 2);
    assert(receipt.hand_cooldown_delay == 12 && receipt.stamina_cost == 3 &&
           receipt.skill_exp_gained == 8);

    fixture.result = -1;
    assert(!dm2_v1_engage_command(&request, &receipt));
    assert(receipt.fail_closed && !receipt.consumed &&
           !receipt.hand_cooldown_delay && !receipt.stamina_cost &&
           !receipt.skill_exp_gained);
    request.consume_cb = NULL;
    assert(!dm2_v1_engage_command(&request, &receipt));
    assert(receipt.fail_closed && !receipt.hand_cooldown_delay);
    puts("PASS: consume effect, source no-op and unavailable owner");
    return 0;
}
