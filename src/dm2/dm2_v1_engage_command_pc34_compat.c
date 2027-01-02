/*
 * dm2_v1_engage_command_pc34_compat.c — DM2 hand action dispatcher.
 *
 * Source: skproject/SKWINSPX/src/v5/skengage.cpp:23-869
 *
 * The 53-case switch maps action_id (from CMDSTR entry 2) to:
 *
 *   1       ATTACK:  queue timer type 0x47 with weapon delay
 *   2       CAST:    DM2_CAST_CHAMPION_MISSILE_SPELL
 *   3,7     WIELD:   DM2_WIELD_WEAPON -> attack creature or door
 *   4       CONFUSE: DM2_CONFUSE_CREATURE at target tile
 *   5,37,38 LIGHT:   DM2_PROCEED_LIGHT
 *   6       CLOUD:   DM2_CREATE_CLOUD at party position
 *   8       HEAL:    savegames1.b_04 += delay (party heal power)
 *   9       STEP:    DM2_MOVE_RECORD_TO into creature tile
 *   10      MANA:    savegames1.b_03 += delay (mana charge)
 *   11-14   ABILITY: DM2_hero_2c1d_0186 (type 3/4/5/6)
 *   15      CONSUME: DM2_PLAYER_CONSUME_OBJECT
 *   16      EQUIP:   FIND_POUCH -> REMOVE_POSSESSION -> EQUIP_ITEM
 *   31      SHOOT:   DM2_SHOOT_CHAMPION_MISSILE from launcher
 *   32-34   ACT:     DM2_hero_2c1d_0186 (type 0/1/2)
 *   35      HEAL_HP: convert MP to HP (loop)
 *   41      THROW:   DM2_hero_2c1d_1de2 from the active hand
 *   43      MINION:  DM2_SET_DESTINATION_OF_MINION_MAP
 *   44,45   MINION:  set minion missile ref action
 *   46      MINION:  DM2_CREATE_MINION (type 0x30)
 *   47      RELEASE: DM2_RELEASE_MINION
 *   48-50   MINION:  DM2_CREATE_MINION (types 0x31/0x34/0x35)
 *   53      IFACE:   DM2_LOAD_GDAT_INTERFACE_00_0A
 *
 * Epilogue (L_fin):
 *   - Queue noise gen for sound effect
 *   - Adjust hand cooldown by power
 *   - Drain stamina by vw_40
 *   - Award skill experience by vo_68
 *   - Record cooldown/item state in hand action table
 */

#include "dm2_v1_engage_command_pc34_compat.h"
#include "dm2_v1_hero_ops_pc34_compat.h"
#include "dm2_v1_light_ops_pc34_compat.h"
#include "dm2_v1_creature_ops_pc34_compat.h"

#include <string.h>

typedef struct {
    int (*get_creature_at)(void *ctx, int16_t x, int16_t y);
    int (*get_player_at_position)(void *ctx, int position);
    int (*creature_ai_throw_only)(void *ctx, int creature_idx);
    int16_t (*calc_attack_damage)(void *ctx, int hero_idx, int creature_idx,
                                  int16_t action_strength, int32_t skill_id);
    void (*set_pending_combat_damage)(void *ctx, int16_t damage);
} DM2_RuntimeWieldCallbacks;

int dm2_v1_engage_command(
    const DM2_V1_EngageCommandRequest *request,
    DM2_V1_EngageCommandReceipt *receipt)
{
    int action_case;
    int enchant_partial = 0;

    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));

    if (!request) {
        receipt->fail_closed = 1;
        return 0;
    }

    receipt->valid = 1;

    if (!request->hero_alive || request->hero_hp <= 0) {
        receipt->hero_dead = 1;
        return 0;
    }

    action_case = request->cmd.action_id - 1;
    if (action_case < 0 || action_case > 53) {
        receipt->fail_closed = 1;
        return 0;
    }

    receipt->action_type = (DM2_V1_EngageCommandType)action_case;
    receipt->action_dispatched = 1;
    receipt->success = 1;
    /* skproject initializes vol_20 from CMDSTR field 3 and sends it to
     * ADJUST_HAND_COOLDOWN in the common epilogue (skengage.cpp:154, 841-847).
     * Keep this separate from field 5, which supplies action/timer delay. */
    receipt->hand_cooldown_delay = request->cmd.power_base;

    switch (action_case) {
    /* No-op cases (0, 17-30, 36, 39-40, 42, 51-52) */
    case 0:
    case 17: case 18: case 19: case 20: case 21:
    case 22: case 23: case 24: case 25: case 26:
    case 27: case 28: case 29: case 30:
    case 36: case 39: case 40: case 42:
    case 51: case 52:
        receipt->success = 0;
        break;

    case 1: /* ATTACK: queue timer 0x47 — skengage.cpp:203-222 */
        receipt->attack_queued = 1;
        receipt->cooldown_applied = request->cmd.delay;
        if (receipt->cooldown_applied < 32)
            receipt->cooldown_applied = 32;
        if (request->queue_timer_cb) {
            if (request->attack_counter == 0 && request->attack_hero_flag != 0)
                receipt->hero_flag_set = 1;
            request->queue_timer_cb(request->queue_timer_ctx, 0x47,
                                    receipt->cooldown_applied,
                                    request->game_tick, request->party_map);
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 2: /* CAST_CHAMPION_MISSILE_SPELL — skengage.cpp:224-256 */
        if (request->hero && request->shoot_cb) {
            DM2_V1_ShootMissileState ms;
            ms.abs_dir = (uint8_t)(request->hero_abs_dir & 0x3);
            ms.party_pos = (uint8_t)request->hero_party_pos;
            ms.party_x = request->party_x;
            ms.party_y = request->party_y;
            int r2 = dm2_v1_cast_champion_missile_spell(
                (DM2_V1_HeroState *)request->hero, &ms,
                request->shoot_item, request->shoot_spell_power,
                request->shoot_mp_cost,
                (const DM2_V1_ShootMissileCallbacks *)request->shoot_cb,
                request->shoot_ctx);
            receipt->spell_cast = 1;
            if (!r2) receipt->skill_exp_gained >>= 1;
        } else {
            receipt->spell_cast = 1;
            receipt->fail_closed = 1;
        }
        break;

    case 3: /* WIELD_WEAPON — skengage.cpp:258-312 */
    case 7: /* WIELD_WEAPON (variant) */
        receipt->weapon_wielded = 1;
        if (request->wield_cb) {
            const DM2_RuntimeWieldCallbacks *wield_cb =
                (const DM2_RuntimeWieldCallbacks *)request->wield_cb;
            int tile_type = (request->tile_value >> 5) & 0xff;
            int tile_sub = request->tile_value & 0x7;
            if (tile_type == 4 && tile_sub == 4) {
                receipt->door_attacked = 1;
                /* Source wield-on-door path replaces vol_20 with 6. */
                receipt->hand_cooldown_delay = 6;
            } else if (request->creature_at_target != -1 &&
                       request->target_is_fixture) {
                /* SKULLWIN/c_engage.cpp:290-311 */
                receipt->creature_attacked = 1;
            } else if (request->creature_at_target != -1) {
                int dir = request->hero_abs_dir & 3;
                static const int dx[4] = { 0, 1, 0, -1 };
                static const int dy[4] = { -1, 0, 1, 0 };
                int target_x = request->party_x + dx[dir];
                int target_y = request->party_y + dy[dir];
                int wielded = wield_cb->get_creature_at &&
                    wield_cb->get_creature_at(request->wield_ctx,
                                              (int16_t)target_x,
                                              (int16_t)target_y) ==
                        request->creature_at_target;
                if (wielded && action_case == 7 &&
                    wield_cb->creature_ai_throw_only &&
                    wield_cb->creature_ai_throw_only(
                        request->wield_ctx, request->creature_at_target))
                    wielded = 0;
                if (wielded && wield_cb->calc_attack_damage) {
                    int16_t damage = wield_cb->calc_attack_damage(
                        request->wield_ctx, request->hero_index,
                        request->creature_at_target, request->wield_strength, 0);
                    if (wield_cb->set_pending_combat_damage)
                        wield_cb->set_pending_combat_damage(
                            request->wield_ctx, damage);
                    if (damage == 0) wielded = 0;
                }
                receipt->creature_attacked = wielded != 0;
                if (!wielded) receipt->success = 0;
            } else {
                receipt->success = 0;
            }
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 4: /* CONFUSE_CREATURE — SKULLWIN/c_engage.cpp:315-328 */
        if (request->confuse_cb && request->confuse_cb->get_record_address &&
            request->confuse_cb->get_creature_type &&
            request->confuse_cb->query_ai_spec_resistance &&
            request->confuse_cb->rand16 &&
            request->confuse_cb->attack_creature) {
            int16_t power = (int16_t)(request->cmd.delay +
                                      request->confuse_skill_level);
            int conf_r = dm2_v1_confuse_creature_simple(
                power, request->party_x, request->party_y, 0,
                request->confuse_cb, request->confuse_ctx);
            receipt->creature_confused = conf_r != 0;
            receipt->success = conf_r != 0;
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 5:  /* PROCEED_LIGHT — skengage.cpp:330-335 */
    case 37: /* PROCEED_LIGHT (variant) */
    case 38: /* PROCEED_LIGHT (variant) */
        if (request->light_cb) {
            /* PROCEED_LIGHT receives the original command code (6, 0x26,
             * or 0x27); only ENGAGE_COMMAND's switch uses code - 1. */
            dm2_v1_proceed_light(
                (uint16_t)request->cmd.action_id,
                request->cmd.delay,
                request->light_cb, request->light_ctx);
            receipt->light_toggled = 1;
        } else {
            receipt->light_toggled = 1;
            receipt->fail_closed = 1;
        }
        break;

    case 6: /* CREATE_CLOUD — skengage.cpp:336-343 */
        receipt->cloud_created = 1;
        if (request->create_cloud_cb) {
            int16_t power = request->cmd.delay;
            if (power < 2) power = 2;
            if (!request->create_cloud_cb(request->create_cloud_ctx,
                                          (int16_t)0xff8e, power,
                                          request->party_x, request->party_y,
                                          0xff)) {
                receipt->cloud_created = 0;
                receipt->fail_closed = 1;
            }
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 8: /* HEAL_PARTY: savegames1.b_04 += delay, capped at 255 */
        receipt->healed_party = 1;
        receipt->cooldown_applied = request->cmd.delay;
        if (receipt->cooldown_applied < 32)
            receipt->cooldown_applied = 32;
        break;

    case 9: /* STEP_FORWARD — SKULLWIN/c_engage.cpp:354-384 */
        /* A blocked source step returns success without moving and clears
         * vol_20, suppressing the hand cooldown. Stamina and XP still run. */
        if (request->step_tile_type != 2 ||
            (request->step_creature_flags >= 0 &&
             (request->step_creature_flags & 0x8000) == 0)) {
            receipt->hand_cooldown_delay = 0;
        } else if (!request->move_record_cb ||
                   !request->move_record_cb(request->move_record_ctx,
                       request->party_x, request->party_y,
                       request->step_target_x, request->step_target_y)) {
            /* The runtime movement owner could not commit the source step. */
            receipt->fail_closed = 1;
        } else {
            receipt->stepped_forward = 1;
        }
        break;

    case 10: /* MANA_GAIN: savegames1.b_03 += delay, capped at 200 */
        receipt->mana_gained = 1;
        break;

    case 11: /* ABILITY type 5 — skengage.cpp:397 */
    case 12: /* ABILITY type 4 — skengage.cpp:403 */
    case 13: /* ABILITY type 6 — skengage.cpp:409 */
    case 14: /* ABILITY type 3 — skengage.cpp:415 */
    {
        static const uint8_t ability_type_map[] = {5, 4, 6, 3};
        uint8_t ench_type = ability_type_map[action_case - 11];
        int16_t delay = request->cmd.delay;
        if (delay < 32) delay = 32;
        delay <<= 2;
        if (request->hero && request->enchant_cb) {
            int r = dm2_v1_hero_cast_enchantment(
                (DM2_V1_HeroState *)request->hero, ench_type, delay, 0,
                (const DM2_V1_CastEnchantCallbacks *)request->enchant_cb,
                request->enchant_ctx);
            receipt->enchantment_cast = 1;
            if (!r) receipt->skill_exp_gained >>= 2;
        } else {
            receipt->fail_closed = 1;
        }
        break;
    }

    case 15: /* CONSUME — SKULLWIN/c_engage.cpp:421-425 */
        if (request->consume_cb) {
            int effect = request->consume_cb(request->consume_ctx,
                                             request->hero_index,
                                             (uint16_t)request->item_handle,
                                             request->hand);
            if (effect < 0) {
                receipt->fail_closed = 1;
                receipt->hand_cooldown_delay = 0;
            } else {
                /* PLAYER_CONSUME_OBJECT is void. An unsupported object
                 * can return without effect and the command still finishes. */
                receipt->consumed = effect > 0;
            }
        } else {
            receipt->fail_closed = 1;
            receipt->hand_cooldown_delay = 0;
        }
        break;

    case 16: /* EQUIP — skengage.cpp:426-439 */
        if (request->equip_cb) {
            int result = request->equip_cb(request->equip_ctx,
                                           request->hero_index, request->hand);
            if (result < 0) receipt->fail_closed = 1;
            else receipt->equipped = result > 0;
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 31: /* SHOOT_CHAMPION_MISSILE — skengage.cpp:441-485 */
        receipt->missile_shot = 1;
        if (request->shoot_cb) {
            DM2_V1_ShootMissileState ms;
            ms.abs_dir = (uint8_t)(request->hero_abs_dir & 0x3);
            ms.party_pos = (uint8_t)request->hero_party_pos;
            ms.party_x = request->party_x;
            ms.party_y = request->party_y;
            dm2_v1_shoot_champion_missile(
                &ms, request->shoot_item,
                request->shoot_damage, request->shoot_kinetic,
                request->shoot_spell_power,
                (const DM2_V1_ShootMissileCallbacks *)request->shoot_cb,
                request->shoot_ctx);
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 32: /* HERO_ACT — skengage.cpp:487-510 */
    case 33:
    case 34:
    {
        uint8_t ench_type;
        int16_t delay = request->cmd.delay;
        if (delay < 32) delay = 32;
        delay = (int16_t)(delay * 3);
        if (request->timer_type == 0x21)
            ench_type = 1;
        else if (request->timer_type == 0x22)
            ench_type = 0;
        else
            ench_type = 2;
        if (request->hero && request->enchant_cb) {
            int had_mp = ((DM2_V1_HeroState *)request->hero)->cur_mp != 0;
            int r = request->spx_v4_enchantment_mp_semantics
                ? dm2_v1_hero_cast_enchantment_spx_v4(
                    (DM2_V1_HeroState *)request->hero, ench_type, delay, 1,
                    (const DM2_V1_CastEnchantCallbacks *)request->enchant_cb,
                    request->enchant_ctx)
                : dm2_v1_hero_cast_enchantment(
                    (DM2_V1_HeroState *)request->hero, ench_type, delay, 1,
                    (const DM2_V1_CastEnchantCallbacks *)request->enchant_cb,
                    request->enchant_ctx);
            receipt->enchantment_cast = had_mp;
            enchant_partial = !r;
            /* Too little mana for the whole shield also halves the wait
             * (c_engage.cpp:761-773, vol_20.shr16). */
            if (enchant_partial)
                receipt->hand_cooldown_delay =
                    (int16_t)((uint16_t)receipt->hand_cooldown_delay >> 1);
        } else {
            receipt->fail_closed = 1;
        }
        break;
    }

    case 35: /* SKWINDOS/dm2bye.cpp:4398-4418: heal in skill-sized
              * chunks, spending two mana and adding two skill XP per chunk. */
    {
        int16_t hp_deficit = request->hero_max_hp - request->hero_hp;
        int16_t mp_avail = request->hero_mp;
        int16_t amount = request->heal_skill_level;
        int healed = 0, chunks = 0;
        if (hp_deficit <= 0 || mp_avail == 0) break;
        if (amount > 10) amount = 10;
        if (amount < 1) {
            receipt->fail_closed = 1;
            break;
        }
        do {
            int16_t part = hp_deficit < amount ? hp_deficit : amount;
            healed += part;
            hp_deficit -= part;
            mp_avail -= 2;
            ++chunks;
        } while (mp_avail > 0 && hp_deficit > 0);
        receipt->healed_self = 1;
        receipt->healed_hp = (int16_t)healed;
        receipt->heal_mp_spent = (int16_t)(request->hero_mp -
                                          (mp_avail < 0 ? 0 : mp_avail));
        /* This action replaces CMDSTR's skill XP with 2 + 2 per chunk. */
        receipt->skill_exp_gained = (int16_t)(2 + 2 * chunks);
        break;
    }

    case 41: /* THROW — skengage.cpp:546-565 */
        if (request->throw_item_cb) {
            int throw_direction = 0;
            int hero_pos = request->hero_party_pos & 0x3;
            int clockwise = ((request->party_dir & 0x3) + 1) & 0x3;
            int opposite = ((request->party_dir & 0x3) + 2) & 0x3;

            /* Source calls DM2_hero_2c1d_1de2 with direction 0 unless the
             * active champion occupies party-facing +1 or +2, when the
             * deferred path calls it with direction 1. */
            if (hero_pos == clockwise || hero_pos == opposite)
                throw_direction = 1;
            receipt->item_thrown = request->throw_item_cb(
                request->throw_item_ctx, request->hero_index, request->hand,
                request->party_x, request->party_y, throw_direction);
            receipt->success = receipt->item_thrown;
        } else {
            receipt->success = 0;
            receipt->fail_closed = 1;
        }
        break;

    case 43: /* SET_MINION_DESTINATION — skengage.cpp:567-576 */
        receipt->minion_dest_set = 1;
        if (request->set_minion_dest_cb) {
            int r = request->set_minion_dest_cb(
                request->set_minion_dest_ctx,
                request->item_handle,
                request->party_x, request->party_y,
                request->party_map);
            if (r < 0) {
                receipt->minion_dest_set = 0;
                receipt->fail_closed = 1;
            } else if (!r) {
                receipt->minion_dest_set = 0;
                /* c_engage.cpp:570–576 clears skill XP and sets
                 * vol_20 to one on an out-of-bounds destination. */
                receipt->success = 0;
                receipt->hand_cooldown_delay = 1;
                receipt->skill_exp_gained = 0;
            }
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 44: /* MINION missile type 0x33 — skengage.cpp:578-613 */
    case 45: /* MINION attack type 0x32 */
        if (request->minion_missile_cb) {
            int created = 0;
            int r;
            r = request->minion_missile_cb(
                request->minion_missile_ctx, &created, action_case,
                request->minion_record, request->item_handle,
                request->minion_power,
                request->party_x, request->party_y, request->party_map,
                (int16_t)((request->party_dir + 2) & 3),
                (int8_t)(request->hero_abs_dir & 0xff));
            if (!r) receipt->success = 0;
            else receipt->minion_created = created;
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 46: /* CREATE_MINION type 0x30 — skengage.cpp:616-686 */
    case 48: /* CREATE_MINION type 0x31 */
    case 49: /* CREATE_MINION type 0x34 */
    case 50: /* CREATE_MINION type 0x35 */
    {
        static const uint8_t minion_type_map[] = {
            [46] = 0x30, [48] = 0x31, [49] = 0x34, [50] = 0x35
        };
        if (request->create_minion_cb) {
            int16_t dir = (int16_t)((request->party_dir + 2) & 0x3);
            /* The skill level counts for the first only; the others take an
             * eighth of CMDSTR field 5 (c_engage.cpp:663-683, 771-790). */
            int16_t power = action_case == 46 ? request->minion_power
                : (int16_t)(request->cmd.delay >> 3);
            int r = request->create_minion_cb(
                request->create_minion_ctx,
                minion_type_map[action_case], power, dir,
                request->party_x, request->party_y,
                request->party_map, request->item_handle,
                (int8_t)((action_case == 46 ? request->hero_abs_dir
                                            : request->party_dir) & 0xff));
            if (!r) {
                receipt->success = 0;
            } else {
                receipt->minion_created = 1;
            }
        } else {
            receipt->fail_closed = 1;
        }
        break;
    }

    case 47: /* RELEASE_MINION — skengage.cpp:622-625 */
        receipt->minion_released = 1;
        if (request->release_minion_cb) {
            if (!request->release_minion_cb(request->release_minion_ctx,
                                            request->minion_record))
                receipt->fail_closed = 1;
        } else {
            receipt->fail_closed = 1;
        }
        break;

    case 53: /* LOAD_GDAT_INTERFACE — skengage.cpp:645-655 */
        if (request->load_interface_cb) {
            int r = request->load_interface_cb(request->load_interface_ctx);
            if (r < 0) receipt->fail_closed = 1;
            else receipt->interface_loaded = r > 0;
            /* A missing interface is an ordinary source failure with
             * feedback, and RG61l remains set. */
        } else {
            receipt->fail_closed = 1;
        }
        break;

    default:
        receipt->success = 0;
        break;
    }

    /* Epilogue: stamina, skill experience, cooldown.
     * skengage.cpp:824-868 */
    if (receipt->fail_closed)
        receipt->success = 0;
    /* L_fin applies cooldown/stamina/skill adjustment after a source action
     * reports either success or an ordinary game failure.  Missing owners
     * and other fail-closed paths are adapter gaps, not source failures, so
     * they must not acquire gameplay side effects here. */
    if (!receipt->fail_closed && !request->cmd_flag_8000) {
        receipt->stamina_cost = request->cmd.power_random;
        if (!receipt->healed_self) {
            receipt->skill_exp_gained = request->cmd.skill_exp;
            /* CONFUSE_CREATURE quarters field 9 on an ordinary miss. */
            if (action_case == 43 && !receipt->minion_dest_set)
                receipt->skill_exp_gained = 0;
            if ((action_case == 4 && !receipt->creature_confused) ||
                enchant_partial)
                receipt->skill_exp_gained >>= 2;
        }
    }

    return receipt->success ? 1 : 0;
}
