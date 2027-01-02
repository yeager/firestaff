/*
 * dm2_v1_runtime_viewport_click.inc - tables, throwing and launching.
 *
 * Included once by dm2_v1_runtime.c.  Follows SKWINSPX/src/v4/
 * skuievnt.cpp:444 CLICK_VWPT (DOS: SKULLWIN/c_events.cpp:1297),
 * skcore.cpp:3556 _121e_013a (take), skcrture.cpp:5633 CREATURE_121e_0222
 * (put down), skchamp.cpp:1232 CHAMPION_2c1d_1de2_SHOOT (throw), :990
 * SHOOT_CHAMPION_MISSILE and :251 LOAD_PROJECTILE_TO_HAND.
 */

static uint16_t dm2_runtime_item_word(DM2_V1_RuntimeState *rt, uint16_t item,
                                      uint8_t field)
{
    uint16_t value = 0u;
    if (item == 0xffffu || item == 0xfffeu ||
        !dm2_v1_record_pool_address(&rt->record_pools, (int16_t)item) ||
        !dm2_v1_query_gdat_entry_data_index(
            dm2_v1_boot_asset_loader(rt->boot),
            dm2_runtime_attack_cls1(rt, (int16_t)item),
            dm2_runtime_attack_cls2(rt, (int16_t)item),
            DM2_GDAT_ENTRY_TYPE_WORD_VALUE, field, &value)) return 0u;
    return value;
}

static int dm2_runtime_item_weight(DM2_V1_RuntimeState *rt, uint16_t item)
{
    DM2_V1_SourceItemWeightReceipt weight;
    memset(&weight, 0, sizeof(weight));
    return dm2_v1_query_source_item_weight(item, &rt->record_pools,
               dm2_v1_boot_asset_loader(rt->boot), &weight) && weight.valid &&
        !weight.blocked && weight.final_weight > 0 ? weight.final_weight : 0;
}

static void dm2_runtime_hero_stamina(DM2_V1_RuntimeState *rt, int index,
                                     int delta)
{
    DM2_V1_Hero *hero = &rt->source_party.hero[index];
    DM2_RuntimeStaminaContext stamina;
    DM2_V1_StaminaCallbacks callbacks;
    memset(&stamina, 0, sizeof(stamina));
    stamina.runtime = rt;
    stamina.hero_index = index;
    stamina.hero_state.cur_stamina = hero->curStamina;
    stamina.hero_state.max_stamina = hero->maxStamina;
    stamina.hero_state.hero_flag = (uint16_t)hero->heroflag;
    callbacks.get_hero = dm2_runtime_stamina_get_hero;
    callbacks.wound_player = dm2_runtime_stamina_wound_player;
    (void)dm2_v1_adjust_stamina(index, (int16_t)delta, &callbacks, &stamina);
    hero->curStamina = stamina.hero_state.cur_stamina;
    hero->heroflag = (int16_t)stamina.hero_state.hero_flag;
}

/* Climbing down a rope tires every living champion by what they carry and
 * hurts nobody (SKULLWIN/c_move.cpp:2489-2519).  get_player_weight counts the
 * thing on the pointer for the leader. */
static void dm2_runtime_party_climb_down(DM2_V1_RuntimeState *rt)
{
    const uint32_t held = (uint32_t)rt->leader_hand_object;
    for (int i = 0; i < rt->source_party.heros_in_party &&
                    i < DM2_MAX_HEROES; ++i) {
        DM2_V1_Hero *hero = &rt->source_party.hero[i];
        int weight = hero->weight;
        int16_t max_load;
        if (hero->curHP == 0) continue;
        if (i == rt->source_event_hero_index && held != 0u && held < 0xfffeu)
            weight += dm2_runtime_item_weight(rt, (uint16_t)held);
        if (!dm2_runtime_source_hero_max_load(rt, hero, &max_load)) continue;
        dm2_runtime_hero_stamina(rt, i, weight * 25 / max_load + 1);
    }
}

/* GET_PLAYER_ABILITY for the current value, skchamp.cpp:568. */
static int dm2_runtime_hero_ability(DM2_V1_RuntimeState *rt,
                                    const DM2_V1_Hero *hero, int ability)
{
    int16_t roll = 0;
    /* c_hero.cpp:81-98: an aura adds a roll, worn things add their part. */
    if (hero->ench_power != 0 && hero->ench_aura >= 3 && hero->ench_aura <= 6 &&
        hero->ench_aura - 2 == ability) {
        const int power = hero->ench_power > 100 ? 100 : hero->ench_power;
        roll = (int16_t)dm2_v1_drops_rand16(&rt->session_rng, (uint16_t)(
            ((hero->ability[ability][DM2_CUR] * power) >> 7) + 1));
    }
    return dm2_v1_hero_get_adj_ability1_raw(
        (DM2_V1_Hero *)hero, (DM2_Ability)ability, DM2_CUR, roll);
}

/* CHAMPION_COMPUTE_ATTACK_OR_THROW_STRENGTH (SKULLWIN/c_querydb.cpp:2237)
 * for an item that is held in `hand`. */
static int dm2_runtime_hero_strength(DM2_V1_RuntimeState *rt, int index,
                                     uint16_t item, int hand, int skill)
{
    DM2_V1_Hero *hero = &rt->source_party.hero[index];
    /* c_querydb.cpp:2257-2262: 0 to 15 points of luck, drawn before the
     * ability query, which may draw as well. */
    const int luck = (int)(dm2_v1_drops_rand24(&rt->session_rng) & 15u);
    const uint8_t ability = (uint8_t)(luck + dm2_runtime_hero_ability(
        rt, hero, DM2_ABILITY_STRENGTH));
    const uint16_t load = (uint16_t)dm2_runtime_hero_max_load(rt, hero);
    const uint16_t weight = (uint16_t)dm2_runtime_item_weight(rt, item);
    const uint8_t level =
        (uint8_t)dm2_runtime_spell_skill_level(rt, hero, skill);
    const uint16_t w5 = dm2_runtime_item_word(rt, item, 5);
    const uint16_t w8 = dm2_runtime_item_word(rt, item, 8);
    const uint16_t w9 = dm2_runtime_item_word(rt, item, 9);
    DM2_V1_SkprojectComputePlayerAttackOrThrowStrengthReceipt receipt;
    int16_t strength = 0;
    /* The first pass gives the value that the stamina adjustment needs. */
    (void)dm2_v1_skproject_compute_player_attack_or_throw_strength(ability,
        load, weight, level, (int16_t)skill, w5, w8, w9,
        (uint8_t)hero->bodyflag, (uint8_t)hand, 0, &strength, &receipt);
    (void)dm2_v1_skproject_compute_player_attack_or_throw_strength(ability,
        load, weight, level, (int16_t)skill, w5, w8, w9,
        (uint8_t)hero->bodyflag, (uint8_t)hand,
        dm2_v1_hero_get_stamina_adj_raw(hero, (int16_t)receipt.pre_strength),
        &strength, &receipt);
    return strength;
}

static void dm2_runtime_item_noise(DM2_V1_RuntimeState *rt, uint16_t item,
                                   int sound, int priority, int volume)
{
    const DM2_V1_GameState *game = (const DM2_V1_GameState *)rt->boot->dm2_state;
    DM2_V1_SoundQueueEnv env = rt->sound_env;
    DM2_V1_SoundQueueReceipt receipt;
    if (!rt->sound_queue_ready) return;
    env.current_map = (int16_t)rt->dungeon_level;
    env.facing = (uint16_t)rt->view_dir;
    env.party_x = (int16_t)game->party_x;
    env.party_y = (int16_t)game->party_y;
    env.gametick = rt->tick_count;
    memset(&receipt, 0, sizeof(receipt));
    (void)dm2_runtime_noise_gen2(&rt->sound_queue,
        (int8_t)dm2_runtime_attack_cls1(rt, (int16_t)item), (int8_t)sound,
        (int8_t)0xfe, (int8_t)dm2_runtime_attack_cls2(rt, (int16_t)item),
        env.party_x, env.party_y, 1, (int16_t)priority, (int16_t)volume, &env,
        &receipt);
}

/* Put an item on a tile, following pits and teleporters like MOVE_RECORD_TO. */
static int dm2_runtime_item_to_tile(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, uint16_t item, int map, int x, int y)
{
    DM2_V1_MoveRecordToReceipt move;
    int dir = item >> 14, sound = 0;
    (void)dm2_runtime_record_tile_destination(rt, dungeon, (int16_t)item, dir,
                                              &map, &x, &y, &dir, &sound);
    item = (uint16_t)((item & 0x3fffu) | ((uint16_t)(dir & 3) << 14));
    return dm2_v1_move_record_to(&rt->record_pools, dungeon, &rt->timer_queue,
        (int16_t)item, -1, 0, (int16_t)x, (int16_t)y, (int16_t)(dir & 3), map,
        rt->tick_count, &move) && !move.fail_closed;
}

/* SHOOT_ITEM (SKULLWIN/c_item.cpp:1043) from the party tile. */
static void dm2_runtime_shoot_item(DM2_V1_RuntimeState *rt, uint16_t item,
    int quarter, int dir, int energy, int second, int step)
{
    DM2_V1_DungeonData *dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    const DM2_V1_GameState *game = (const DM2_V1_GameState *)rt->boot->dm2_state;
    const int map = game->current_level, x = game->party_x, y = game->party_y;
    DM2_V1_MoveRecordToReceipt move;
    DM2_V1_SourceTimer timer;
    const int16_t missile = rt->timer_queue.count < DM2_V1_SOURCE_TIMER_MAX
        ? dm2_v1_record_pool_alloc_new_record(&rt->record_pools, 14u)
        : DM2_V1_RECORD_HANDLE_NULL;
    uint8_t *record = missile < 0 ? NULL
        : dm2_v1_record_pool_address_mut(&rt->record_pools, missile);
    const uint16_t tile_record =
        (uint16_t)(((uint16_t)missile & 0x3fffu) | ((uint16_t)quarter << 14));
    if (!record) {
        if (item < 0xff80u) (void)dm2_runtime_item_to_tile(rt, dungeon, (uint16_t)(
            (item & 0x3fffu) | ((uint16_t)quarter << 14)), map, x, y);
        return;
    }
    dm2_runtime_record_wr16(rt, record, 0xfffeu);
    /* 0xff80 and up are the spell missiles, which have no record. */
    dm2_runtime_record_wr16(rt, record + 2,
                            item >= 0xff80u ? item : (uint16_t)(item & 0x3fffu));
    record[4] = (uint8_t)(energy > 255 ? 255 : energy);
    record[5] = (uint8_t)(second > 255 ? 255 : second);
    dm2_runtime_record_wr16(rt, record + 6, 0u);
    g_dm2_move_trigger_off = 1;
    (void)dm2_v1_move_record_to(&rt->record_pools, dungeon, &rt->timer_queue,
        (int16_t)tile_record, -1, 0, (int16_t)x, (int16_t)y, (int16_t)quarter,
        map, rt->tick_count, &move);
    g_dm2_move_trigger_off = 0;
    memset(&timer, 0, sizeof(timer));
    timer.ticks_and_map = ((uint32_t)(map & 0xff) << 24) |
        ((rt->tick_count + 1u) & DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = 0x1du;
    timer.value_a = (int16_t)tile_record;
    timer.value_b = (int16_t)((x & 0x1f) | ((y & 0x1f) << 5) |
                              ((dir & 3) << 10) | ((step & 0xf) << 12));
    record = dm2_v1_record_pool_address_mut(&rt->record_pools, missile);
    (void)dm2_runtime_publish_missile_timer(rt, dungeon, record,
                                            (uint16_t)missile, &timer, NULL);
}

/* REMOVE_POSSESSION and EQUIP_ITEM_TO_INVENTORY with their bonuses. */
static uint16_t dm2_runtime_hero_slot_swap(DM2_V1_RuntimeState *rt, int index,
                                           int slot, uint16_t item)
{
    DM2_V1_Hero *hero = &rt->source_party.hero[index];
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(rt->boot);
    const uint16_t before = (uint16_t)hero->item[slot];
    for (int put = 0; put < 2; ++put) {
        const uint16_t handle = put ? item : before;
        DM2_V1_ProcessItemBonusReceipt bonus;
        if (handle == 0xffffu) continue;
        memset(&bonus, 0, sizeof(bonus));
        hero->item[slot] = put ? (int16_t)item : -1;
        if (dm2_v1_process_source_item_bonus_for_timer_deferred_light(hero,
                (int16_t)index, handle, (int16_t)slot, put ? 1 : -1,
                &rt->record_pools, loader, &bonus)) {
            dm2_runtime_set_source_light(rt, (int16_t)(
                rt->source_light_level + bonus.light_w00_delta));
            if (bonus.light_recalc_count) rt->light_check_pending |= 2;
        }
    }
    (void)dm2_runtime_consume_weight(rt, hero, loader);
    rt->champion_inventory_objects[index][slot] =
        (uint16_t)hero->item[slot];
    dm2_runtime_copy_source_hero_to_snapshot(&rt->session_snapshot, index,
                                             hero);
    return before;
}

static void dm2_runtime_party_threw(DM2_V1_RuntimeState *rt, int dir)
{
    rt->source_movement.move_event = 4;
    rt->source_movement.move_event_direction = (int16_t)(dir & 3);
}

/* Throw what a hand (slot 0 or 1) or the pointer (slot -1) holds. */
static int dm2_runtime_hero_throw(DM2_V1_RuntimeState *rt, int index, int slot,
                                  int side)
{
    DM2_V1_Hero *hero;
    const int dir = rt->view_dir & 3;
    int hand = slot < 0 ? 1 : slot, strength, experience = 8, base = 1, level;
    int second, step, load, stamina;
    uint16_t item, word;
    if (index < 0 || index >= rt->source_party.heros_in_party) return 0;
    hero = &rt->source_party.hero[index];
    if (hero->curHP <= 0) return 0;
    item = slot < 0 ? (uint16_t)rt->leader_hand_object
                    : (uint16_t)hero->item[slot];
    if (item == 0u || item == 0xffffu) return 0;
    strength = dm2_runtime_hero_strength(rt, index, item, hand, 10);
    if (slot < 0) {
        if (dm2_runtime_set_cursor_hand_object(rt, 0xffffu) != 0) return 0;
        rt->session_snapshot.original_leader_hand_object = 0xffffu;
    } else {
        (void)dm2_runtime_hero_slot_swap(rt, index, slot, 0xffffu);
    }
    dm2_runtime_item_noise(rt, item, 0x86, 0x6e, 0x80);
    /* skcore.cpp:2853 SOMETHING_ITEM_WEIGHT_2c1d_0e23 */
    load = dm2_runtime_item_weight(rt, item) >> 1;
    stamina = load < 1 ? 1 : load > 10 ? 10 : load;
    while ((load -= 10) > 0) stamina += load >> 1;
    dm2_runtime_hero_stamina(rt, index, stamina);
    dm2_runtime_apply_hand_cooldown(rt, hero, 4, hand);
    word = dm2_runtime_item_word(rt, item, 9);
    if (word != 0u) {
        experience = (word >> 2) + 12;
        base = word;
    }
    (void)dm2_v1_adjust_skills(index, 10, experience,
                               &dm2_runtime_adjust_skills_callbacks, rt);
    strength += base;
    level = dm2_runtime_spell_skill_level(rt, hero, 10);
    strength += level + dm2_v1_drops_rand16(&rt->session_rng,
        (uint16_t)((strength >> 2) + 8));
    if (strength > 255) strength = 255;
    if (strength < 0) strength = 0;
    second = (int)(dm2_v1_drops_rand24(&rt->session_rng) & 31u) + (level << 3);
    second = second < 40 ? 40 : second > 200 ? 200 : second;
    /* SKULLWIN/c_hero.cpp:4001-4017: the item's own word 12 is the loss per
     * step, otherwise the skill decides. */
    word = dm2_runtime_item_word(rt, item, 12);
    step = word ? word : 11 - level < 5 ? 5 : 11 - level;
    dm2_runtime_shoot_item(rt, item, (dir + side) & 3, dir, strength, second,
                           step);
    dm2_runtime_party_threw(rt, dir);
    return 1;
}

static int dm2_runtime_projectile_fits(DM2_V1_RuntimeState *rt,
                                       uint16_t launcher, uint16_t projectile)
{
    const uint16_t a = dm2_runtime_item_word(rt, launcher, 5);
    const uint16_t b = dm2_runtime_item_word(rt, projectile, 5);
    return launcher != 0xffffu && projectile != 0xffffu && (a & 0x8000u) &&
        !(b & 0x8000u) && (a & b & 0x7fffu) != 0u;
}

/* SHOOT_CHAMPION_MISSILE, SKULLWIN/c_hero.cpp:688. */
static void dm2_runtime_hero_missile(DM2_V1_RuntimeState *rt,
    const DM2_V1_Hero *hero, uint16_t item, int energy, int second, int step)
{
    const int dir = hero->absdir & 3;
    dm2_runtime_shoot_item(rt, item,
        ((((hero->partypos - dir + 1) & 2) >> 1) + dir) & 3, dir, energy,
        second, step);
    dm2_runtime_party_threw(rt, dir);
}

/* Command 32 (SKULLWIN/c_engage.cpp:442-486): shoot what the other hand
 * holds.  Without a fitting projectile the panel shows which hand lacks one. */
static int dm2_runtime_hero_launch(DM2_V1_RuntimeState *rt, int index, int hand)
{
    DM2_V1_Hero *hero = &rt->source_party.hero[index];
    const uint16_t launcher = (uint16_t)hero->item[hand];
    const uint16_t projectile = (uint16_t)hero->item[hand ^ 1];
    int level;
    if (!dm2_runtime_projectile_fits(rt, launcher, projectile)) return 0;
    (void)dm2_runtime_hero_slot_swap(rt, index, hand ^ 1, 0xffffu);
    level = dm2_runtime_spell_skill_level(rt, hero, 11);
    dm2_runtime_hero_missile(rt, hero, projectile,
        dm2_runtime_item_word(rt, launcher, 9) +
            dm2_runtime_item_word(rt, projectile, 9) + level,
        dm2_runtime_item_word(rt, launcher, 10) + 2 * level,
        dm2_runtime_item_word(rt, projectile, 12));
    return 1;
}

/* Command 3 (SKULLWIN/c_engage.cpp:225-257 and CAST_CHAMPION_MISSILE_SPELL,
 * c_hero.cpp:3840): an item that shoots a spell missile. */
static int dm2_runtime_hero_item_spell(DM2_V1_RuntimeState *rt, int index,
                                       int skill, int power, int effect)
{
    DM2_V1_Hero *hero = &rt->source_party.hero[index];
    int cost = dm2_runtime_spell_skill_level(rt, hero, skill), step;
    cost = 7 - (cost > 6 ? 6 : cost);
    if (cost > hero->curMP) {
        power = power * hero->curMP / cost;
        if (power < 2) power = 2;
        cost = hero->curMP;
    }
    hero->curMP = (int16_t)(hero->curMP - cost);
    hero->heroflag |= 0x0800;
    /* Maximum mana, as SKULL.EXE reads it at 0x1ca84a. */
    step = 10 - (hero->maxMP >> 5 > 6 ? 6 : hero->maxMP >> 5);
    if (power < step << 2) {
        power += 4;
        step = power / 4;
    }
    dm2_runtime_hero_missile(rt, hero, (uint16_t)(0xff80u + (effect & 0x7f)),
                             power, 0x5a, step);
    return 1;
}

/* The hand commands of ENGAGE_COMMAND that need the thrown or shot item, plus
 * the ones that do nothing but cost time and stamina.  Returns 0 for the
 * commands that dm2_v1_runtime_engage_command() owns. */
static int dm2_runtime_engage_weapon(DM2_V1_RuntimeState *rt,
    const DM2_V1_EngageCommandRequest *request, int effect,
    DM2_V1_EngageCommandReceipt *receipt, int *result)
{
    const int action = request->cmd.action_id;
    const int index = request->hero_index, hand = request->hand;
    int exp = request->cmd.skill_exp;
    if (action != 1 && action != 3 && action != 32 && action != 42 &&
        !(action >= 18 && action <= 31) && action != 37 && action != 40 &&
        action != 41 && action != 43 && action != 52 && action != 53) return 0;
    memset(receipt, 0, sizeof(*receipt));
    receipt->valid = 1;
    receipt->hand_cooldown_delay = request->cmd.power_base;
    *result = 1;
    if (action == 3) {
        receipt->spell_cast = dm2_runtime_hero_item_spell(rt, index,
            request->cmd.skill_type, request->cmd.delay, effect);
    } else if (action == 32) {
        *result = dm2_runtime_hero_launch(rt, index, hand);
        receipt->missile_shot = *result;
        if (!*result && !request->cmd_flag_8000) {
            DM2_V1_GameState *game = (DM2_V1_GameState *)rt->boot->dm2_state;
            const int seen = dm2_v1_update_glob_var_direct(
                (DM2_V1_GlobVarState *)&game->glob_vars, 0x43, 3, 1);
            rt->source_v1e0b6c = (int16_t)(8 - seen < 1 ? 1 : 8 - seen);
            rt->source_v1e0b7c = -2;
            rt->source_v1e0b78 = (int16_t)dm2_runtime_item_word(
                rt, (uint16_t)rt->source_party.hero[index].item[hand], 5);
            rt->source_v1e0b72 = (int16_t)hand;
            exp = 0;
        }
    } else if (action == 42) {
        const int position = request->hero_party_pos & 3;
        const int dir = rt->view_dir & 3;
        *result = dm2_runtime_hero_throw(rt, index, hand,
            position == ((dir + 1) & 3) || position == ((dir + 2) & 3));
        receipt->item_thrown = *result;
    }
    receipt->success = *result;
    if (request->cmd_flag_8000) {
        receipt->hand_cooldown_delay = 0;
    } else {
        receipt->stamina_cost = request->cmd.power_random;
        receipt->skill_exp_gained = (int16_t)exp;
    }
    return 1;
}

/* The three sounds of a hand command, SKULLWIN/c_engage.cpp:286, 760, 836. */
static void dm2_runtime_command_noise(DM2_V1_RuntimeState *rt, int at_creature,
    int cls1, int cls2, int sound, int x, int y, int delay, int volume)
{
    DM2_V1_SoundQueueEnv env;
    DM2_V1_SoundQueueReceipt receipt;
    if (!rt->sound_queue_ready) return;
    env = rt->sound_env;
    env.current_map = (int16_t)rt->dungeon_level;
    env.facing = (uint16_t)rt->view_dir;
    env.party_x = (int16_t)dm2_v1_runtime_get_party_x();
    env.party_y = (int16_t)dm2_v1_runtime_get_party_y();
    env.gametick = (int32_t)rt->tick_count;
    if (at_creature)
        (void)dm2_runtime_noise_gen1(&rt->sound_queue, (int8_t)cls1,
            (int8_t)cls2, (int8_t)sound, (int16_t)volume, 0xc8, (int16_t)x,
            (int16_t)y, (int16_t)delay, &env, &receipt);
    else
        (void)dm2_runtime_noise_gen2(&rt->sound_queue, (int8_t)cls1,
            (int8_t)sound, (int8_t)0xfe, (int8_t)cls2, (int16_t)x, (int16_t)y,
            (int16_t)delay, (int16_t)volume, 0xc8, &env, &receipt);
}

/* A blow with a weapon at a closed door, SKULLWIN/c_engage.cpp:261-287. */
static void dm2_runtime_hero_hits_door(DM2_V1_RuntimeState *rt, int index,
                                       int hand, uint16_t item, int skill,
                                       int x, int y)
{
    DM2_V1_DungeonData *dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    const int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(
        dungeon, rt->dungeon_level, x, y);
    const uint8_t *door = dm2_v1_record_handle_pool(link) == 0
        ? dm2_v1_record_pool_address(&rt->record_pools, link) : NULL;
    DM2_V1_SkprojectRebirthAltarReceipt graphics;
    (void)dm2_runtime_attack_door(rt, dungeon, rt->dungeon_level, x, y,
        dm2_runtime_hero_strength(rt, index, item, hand, skill), 0);
    memset(&graphics, 0, sizeof(graphics));
    if (door && dm2_v1_skproject_is_rebirth_altar(door[2],
            dungeon->map_header_byte2[rt->dungeon_level],
            dungeon->map_header_byte3[rt->dungeon_level],
            dungeon->map_header_word_e[rt->dungeon_level], &graphics) &&
        graphics.valid)
        dm2_runtime_command_noise(rt, 0, 14, graphics.altar_value & 0xff,
                                  0x8d, x, y, 1, 0x3c);
}

/* CHECK_SOME_HAND_READY for the throw command: can this item be thrown? */
static int dm2_runtime_item_has_command(DM2_V1_RuntimeState *rt, int index,
                                        uint16_t item, int command)
{
    const DM2_V1_AssetLoader *loader = dm2_v1_boot_asset_loader(rt->boot);
    (void)index;
    if (item == 0xffffu ||
        !dm2_v1_record_pool_address(&rt->record_pools, (int16_t)item)) return 0;
    for (int entry = 8; entry < 12; ++entry) {
        int16_t value = 0;
        if (dm2_runtime_query_cmd_field(loader,
                dm2_runtime_attack_cls1(rt, (int16_t)item),
                dm2_runtime_attack_cls2(rt, (int16_t)item), entry, 2, &value) &&
            value == command) return 1;
    }
    return 0;
}

/* LOAD_PROJECTILE_TO_HAND: a hand that is ready again after launching or
 * throwing takes the next item out of the quiver and pouches. */
static void dm2_runtime_reload_hand(DM2_V1_RuntimeState *rt, int index, int hand)
{
    static const uint8_t slots[4] = { 12, 7, 8, 9 };
    DM2_V1_Hero *hero = &rt->source_party.hero[index];
    const int command = hero->handcmd[hand];
    const int target = command == 32 ? hand ^ 1 : hand;
    if (hero->curHP == 0) return;
    hero->handcmd[hand] = -1;
    hero->handdefenseclass[hand] = 0;
    if ((command != 32 && command != 42) ||
        (uint16_t)hero->item[target] != 0xffffu) return;
    for (int n = 0; n < 4; ++n) {
        uint16_t item = (uint16_t)hero->item[slots[n]];
        if (command == 32
                ? dm2_runtime_projectile_fits(rt, (uint16_t)hero->item[hand],
                                              item)
                : dm2_runtime_item_has_command(rt, index, item, command)) {
            (void)dm2_runtime_hero_slot_swap(rt, index, slots[n], 0xffffu);
            (void)dm2_runtime_hero_slot_swap(rt, index, target,
                                             item & 0x3fffu);
            return;
        }
        if (n == 0 && item != 0xffffu &&
            dm2_v1_runtime_floor_object_is_chest(item)) {
            uint8_t *chest = dm2_v1_record_pool_address_mut(&rt->record_pools,
                                                            (int16_t)item);
            int16_t head = chest ? (int16_t)dm2_runtime_record_rd16(
                rt, chest + 2) : DM2_V1_RECORD_HANDLE_END, link = head;
            for (int steps = 0; steps < 64 && link != DM2_V1_RECORD_HANDLE_END;
                 ++steps) {
                if (command == 32
                        ? dm2_runtime_projectile_fits(rt,
                              (uint16_t)hero->item[hand], (uint16_t)link)
                        : dm2_runtime_item_has_command(rt, index,
                              (uint16_t)link, command)) {
                    if (dm2_v1_record_pool_cut_from_list(&rt->record_pools,
                                                         &head, link)) {
                        dm2_runtime_record_wr16(rt, chest + 2, (uint16_t)head);
                        dm2_runtime_record_wr16(rt,
                            dm2_v1_record_pool_address_mut(&rt->record_pools,
                                                           link), 0xfffeu);
                        dm2_runtime_pools_to_image(rt, (DM2_V1_DungeonData *)
                                                       rt->boot->dungeon_data);
                        (void)dm2_runtime_hero_slot_swap(rt, index, target,
                            (uint16_t)link & 0x3fffu);
                    }
                    return;
                }
                if (!dm2_v1_record_pool_next_link(&rt->record_pools, link,
                                                  &link)) break;
            }
        }
    }
    if (command == 42 && (uint16_t)hero->item[12] != 0xffffu) {
        const uint16_t item =
            dm2_runtime_hero_slot_swap(rt, index, 12, 0xffffu);
        (void)dm2_runtime_hero_slot_swap(rt, index, target, item & 0x3fffu);
    }
}

/* UPDATE_RIGHT_PANEL(1), skguidrw.cpp:6821-6830. The third counter is the
 * delay after a spell: the original loop runs one step past the two hands. */
static void dm2_runtime_tick_hand_cooldowns(DM2_V1_RuntimeState *rt)
{
    if (!rt->source_party_valid) return;
    for (int i = 0; i < rt->source_party.heros_in_party && i < DM2_MAX_HEROES;
         ++i) {
        DM2_V1_Hero *hero = &rt->source_party.hero[i];
        for (int hand = 0; hand < 3; ++hand) {
            uint8_t left = (uint8_t)hero->handcooldown[hand];
            if (left == 0u) continue;
            hero->handcooldown[hand] = (int8_t)(uint8_t)(left - 1u);
            if (left == 1u && hand < 2) dm2_runtime_reload_hand(rt, i, hand);
        }
    }
}

/* The static creature with a table top in front of the party, or 0xffff. */
static uint16_t dm2_runtime_front_table(DM2_V1_RuntimeState *rt,
    const DM2_V1_DungeonData *dungeon, int *x, int *y,
    const DM2_AIDefinition **ai)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    const DM2_V1_GameState *game = (const DM2_V1_GameState *)rt->boot->dm2_state;
    const uint8_t *record;
    int16_t creature;
    *x = game->party_x + dx[game->party_dir & 3];
    *y = game->party_y + dy[game->party_dir & 3];
    if (*x < 0 || *y < 0 || *x >= dungeon->level_widths[rt->dungeon_level] ||
        *y >= dungeon->level_heights[rt->dungeon_level]) return 0xffffu;
    creature = dm2_v1_get_creature_at(&rt->record_pools, dungeon,
                                      rt->dungeon_level, *x, *y);
    if (creature == DM2_V1_RECORD_HANDLE_NULL ||
        !(record = dm2_v1_record_pool_address(&rt->record_pools, creature)) ||
        !(*ai = dm2_v1_creature_ai_spec(record[4])) ||
        !((*ai)->w0AIFlags & DM2_AIFLAG_STATIC)) return 0xffffu;
    return (uint16_t)creature;
}

/* 48ae:01af, SKULLWIN/c_querydb.cpp:3892: can something be taken from this
 * side (0 far left, 1 far right, 2 near right, 3 near left)? */
static int dm2_runtime_table_side_open(uint16_t w30, int side)
{
    static const uint8_t reach[16] = {
        0x04, 0x08, 0x01, 0x02, 0x0c, 0x09, 0x03, 0x06,
        0x0e, 0x0d, 0x0b, 0x07, 0x0f, 0x0f, 0x0f, 0x0f
    };
    unsigned mask = 0x0fu;
    if ((w30 & 0x400u) && !(w30 & 0x200u)) {
        const int row = w30 & 15;
        mask = row == 0 || row > 4 ? 0u : reach[(row - 1) * 4];
    }
    return (mask >> side) & 1u;
}

/* Does the point hit an opaque pixel of a picture placed in the view? */
static int dm2_runtime_picture_hit(DM2_V1_RuntimeState *rt,
    const DM2_V1_SourceImageRender *image, int x, int y)
{
    int width = 0, height = 0, sx, sy, hit = 0;
    DM2_ImageFormat format = (DM2_ImageFormat)0;
    uint8_t *pixels;
    if (!image->valid || image->dst_rect.w <= 0 || image->dst_rect.h <= 0 ||
        x < image->dst_rect.x || y < image->dst_rect.y ||
        x >= image->dst_rect.x + image->dst_rect.w ||
        y >= image->dst_rect.y + image->dst_rect.h) return 0;
    pixels = dm2_v1_asset_load_image_field(dm2_v1_boot_asset_loader(rt->boot),
        image->category, image->index, image->field, &width, &height, &format);
    if (!pixels) return 0;
    /* The same point of the picture that was drawn there. */
    sx = dm2_v1_stretch_clipped(x - image->dst_rect.x, image->stretch.x,
        width, image->stretch.w, (image->mirror_flip & 1u) != 0u);
    sy = dm2_v1_stretch_clipped(y - image->dst_rect.y, image->stretch.y,
        height, image->stretch.h, (image->mirror_flip & 2u) != 0u);
    if (sx >= 0 && sy >= 0 && sx < width && sy < height)
        hit = pixels[sy * width + sx] != 10u;
    free(pixels);
    return hit;
}

static int dm2_runtime_click_ready(DM2_V1_RuntimeState *rt)
{
    return dm2_runtime_dos_wall_clicks(rt) && g_dm2_last_m11_frame.valid &&
        rt->boot->source_game_load_session_ready && rt->boot->dungeon_data &&
        rt->boot->dm2_state && rt->source_party_valid &&
        rt->session_snapshot_valid && rt->record_pools_valid &&
        rt->source_event_hero_index >= 0 &&
        rt->source_event_hero_index < rt->source_party.heros_in_party &&
        rt->source_party.hero[rt->source_event_hero_index].curHP > 0;
}

static void dm2_runtime_table_changed(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, uint16_t item, int x, int y, int added)
{
    dm2_runtime_pools_to_image(rt, dungeon);
    dm2_v1_move_record_notify(&rt->record_pools, dungeon, &rt->timer_queue,
        added ? DM2_V1_MOVE_TRIGGER_ADDED : DM2_V1_MOVE_TRIGGER_REMOVED, item,
        rt->dungeon_level, x, y, rt->tick_count);
    rt->source_click_target_count = 0u;
    rt->source_floor_click_target_count = 0u;
    rt->source_floor_click_selection_valid = 0;
}

/* DM2_MAKE_PUT_DOWN_ITEM_CLICKABLE_ZONE, c_gui_vp.cpp:3816: one rectangle
 * around all the items of one quarter of the table. A first item that is very
 * small gets at least 14 x 11 points. */
static void dm2_runtime_table_zone_add(DM2_V1_InterfaceRect *zone,
                                       const DM2_V1_ViewportRect *rect)
{
    int right, bottom;
    if (zone->w <= 0 || zone->h <= 0) {
        zone->x = (int16_t)(rect->x + (rect->w < 14 ? rect->w / 2 - 7 : 0));
        zone->y = (int16_t)(rect->y + (rect->h < 15 ? rect->h / 2 - 7 : 0));
        zone->w = (int16_t)(rect->w < 14 ? 14 : rect->w);
        zone->h = (int16_t)(rect->h < 11 ? 11 : rect->h);
        return;
    }
    right = zone->x + zone->w;
    bottom = zone->y + zone->h;
    if (rect->x + rect->w > right) right = rect->x + rect->w;
    if (rect->y + rect->h > bottom) bottom = rect->y + rect->h;
    if (rect->x < zone->x) zone->x = (int16_t)rect->x;
    if (rect->y < zone->y) zone->y = (int16_t)rect->y;
    zone->w = (int16_t)(right - zone->x);
    zone->h = (int16_t)(bottom - zone->y);
}

/* DM2_CLICK_VWPT, c_events.cpp:1478-1513, _121e_013a and _32cb_03a6
 * (c_events.cpp:736-960): take something off the table ahead, or out of the
 * fountain. The first quarter whose rectangle holds the point counts. In it
 * the last item with a solid point there is taken. When no item has one it
 * is the item that made the rectangle: the last one on a table, the first one
 * in a fountain. The lid of a chest opens it, its inside gives what was put
 * there last and the rest of an open chest closes it. */
static int dm2_runtime_table_take(DM2_V1_RuntimeState *rt, int x, int y)
{
    DM2_V1_DungeonData *dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    const DM2_AIDefinition *ai = NULL;
    uint16_t creature, item = 0xffffu;
    uint8_t *record, *taken, *holder;
    int16_t head;
    int tx, ty, hidden, part = 0, side = 0;
    creature = dm2_runtime_front_table(rt, dungeon, &tx, &ty, &ai);
    if (creature == 0xffffu || rt->view_dir != rt->table_click_dir ||
        (ai->w30 & 15u) == 0u) return 0;
    record = dm2_v1_record_pool_address_mut(&rt->record_pools,
                                            (int16_t)creature);
    if (!record) return 0;
    hidden = (ai->w30 & 0x4f0u) == 0u;
    /* Every fountain has the same rectangle, near or far, and the far ones
     * come first. A click that finds one of them does nothing
     * (c_events.cpp:1003-1006). */
    for (int i = 0; hidden && i < rt->table_click_count; ++i) {
        DM2_V1_InterfaceRect zone;
        if (rt->table_clicks[i].hold_rect_id == 0u ||
            (rt->table_clicks[i].map_x == tx && rt->table_clicks[i].map_y == ty)
            || !dm2_v1_boot_query_scale_rect(rt->boot,
                rt->table_clicks[i].hold_rect_id, 10000, 10000, &zone) ||
            x < zone.x || y < zone.y || x >= zone.x + zone.w ||
            y >= zone.y + zone.h) continue;
        return 1;
    }
    /* What lies on the floor has the lower zone numbers and comes first. */
    for (int i = 0; i < (int)rt->source_floor_click_target_count; ++i) {
        const DM2_V1_ViewportClickTarget *floor =
            &rt->source_floor_click_targets[i];
        if (x >= floor->x && y >= floor->y && x < floor->x + floor->w &&
            y < floor->y + floor->h) return 0;
    }
    for (int n = 0; n < 4; ++n) {
        /* A table has a fixed zone for each quarter (4 to 7); a fountain's
         * zones come in the order things are drawn. */
        static const uint8_t drawn[4] = { 0, 1, 3, 2 };
        DM2_V1_InterfaceRect zone;
        uint16_t maker = 0xffffu;
        side = hidden ? drawn[n] : n;
        memset(&zone, 0, sizeof(zone));
        if (!hidden && !dm2_runtime_table_side_open(ai->w30, side)) continue;
        for (int i = 0; i < rt->table_click_count; ++i) {
            if (rt->table_clicks[i].map_x != tx ||
                rt->table_clicks[i].map_y != ty ||
                (((rt->table_clicks[i].object_id >> 14) - rt->view_dir) & 3) !=
                    side) continue;
            if (!hidden || maker == 0xffffu)
                maker = rt->table_clicks[i].object_id;
            if (!hidden)
                dm2_runtime_table_zone_add(&zone,
                    &rt->table_clicks[i].image.dst_rect);
        }
        if (maker == 0xffffu || (hidden && !dm2_v1_boot_query_scale_rect(
                rt->boot, ai->w32, 10000, 10000, &zone)) ||
            x < zone.x || y < zone.y || x >= zone.x + zone.w ||
            y >= zone.y + zone.h) continue;
        item = maker;
        break;
    }
    if (item == 0xffffu) return 0;
    for (int i = 0; i < rt->table_click_count; ++i) {
        int hit;
        if (rt->table_clicks[i].map_x != tx || rt->table_clicks[i].map_y != ty ||
            (((rt->table_clicks[i].object_id >> 14) - rt->view_dir) & 3) != side)
            continue;
        hit = dm2_runtime_picture_hit(rt, &rt->table_clicks[i].chest_part, x, y)
            ? 2 : dm2_runtime_picture_hit(rt, &rt->table_clicks[i].image, x, y);
        if (!hit) continue;
        item = rt->table_clicks[i].object_id;
        part = hit == 2 ? 2 : rt->table_clicks[i].chest_part.valid ? 1 : 0;
    }
    holder = record;
    if (part) {
        holder = dm2_v1_record_pool_address_mut(&rt->record_pools,
                                                (int16_t)item);
        if (!holder) return 0;
        if (part == 1 ? (holder[4] & 1u) != 0u : (holder[4] & 1u) == 0u) {
            holder[4] ^= 1u;
            dm2_runtime_pools_to_image(rt, dungeon);
            return 1;
        }
    }
    if (part == 1) {
        part = 0;
        holder = record;
    } else if (part) {
        int16_t link, next;
        link = (int16_t)dm2_runtime_record_rd16(rt, holder + 2);
        if (link == DM2_V1_RECORD_HANDLE_END) return 1;
        for (int guard = 0; guard < 1024 &&
                 dm2_v1_record_pool_next_link(&rt->record_pools, link, &next) &&
                 next != DM2_V1_RECORD_HANDLE_END; ++guard)
            link = next;
        item = (uint16_t)link;
    }
    head = (int16_t)dm2_runtime_record_rd16(rt, holder + 2);
    if (!dm2_v1_record_pool_cut_from_list(&rt->record_pools, &head,
                                          (int16_t)item) ||
        !(taken = dm2_v1_record_pool_address_mut(&rt->record_pools,
                                                 (int16_t)item))) return 0;
    dm2_runtime_record_wr16(rt, holder + 2, (uint16_t)head);
    dm2_runtime_record_wr16(rt, taken, 0xfffeu);
    if (!part && dm2_runtime_floor_moneybox(rt, item))
        taken[7] &= (uint8_t)~0x04u;
    (void)dm2_runtime_set_cursor_hand_object(rt, item & 0x3fffu);
    rt->session_snapshot.original_leader_hand_object = item & 0x3fffu;
    if (part) {
        dm2_runtime_pools_to_image(rt, dungeon);
        return 1;
    }
    dm2_runtime_table_changed(rt, dungeon, item, tx, ty, 0);
    return 1;
}

/* DM2_events_32cb_03a6 with something in the hand, c_events.cpp:736-960: a
 * click on an open chest on the table puts it in there and returns 2. On the
 * rest of a chest, on a full one or with a thing that may not lie in one, it
 * goes beside the chest: 1. Anything else gives 0. */
static int dm2_runtime_table_chest_put(DM2_V1_RuntimeState *rt,
    DM2_V1_DungeonData *dungeon, int16_t held, int tx, int ty, int side,
    int x, int y)
{
    uint16_t chest = 0xffffu;
    int inside = 0, count = 0;
    int16_t head, link;
    uint8_t *record;
    if (rt->view_dir != rt->table_click_dir) return 0;
    for (int i = 0; i < rt->table_click_count; ++i) {
        int in;
        if (rt->table_clicks[i].map_x != tx || rt->table_clicks[i].map_y != ty ||
            (((rt->table_clicks[i].object_id >> 14) - rt->view_dir) & 3) != side
            || !(record = dm2_v1_record_pool_address_mut(&rt->record_pools,
                    (int16_t)rt->table_clicks[i].object_id))) continue;
        in = rt->table_clicks[i].chest_part.valid && (record[4] & 1u) != 0u &&
            dm2_runtime_picture_hit(rt, &rt->table_clicks[i].chest_part, x, y);
        if (!in && !dm2_runtime_picture_hit(rt, &rt->table_clicks[i].image,
                                            x, y)) continue;
        inside = in;
        chest = rt->table_clicks[i].chest_part.valid
            ? rt->table_clicks[i].object_id : 0xffffu;
    }
    if (chest == 0xffffu) return 0;
    if (!inside) return 1;
    record = dm2_v1_record_pool_address_mut(&rt->record_pools, (int16_t)chest);
    if (!record ||
        ((unsigned)dm2_runtime_projectile_query_word(held, 4, rt) & 0x8000u))
        return 1;
    head = link = (int16_t)dm2_runtime_record_rd16(rt, record + 2);
    while (count < 8 && !DM2_V1_RECORD_HANDLE_IS_NONE(link)) {
        ++count;
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, link, &link))
            return 1;
    }
    if (count >= 8 ||
        !dm2_v1_record_pool_append_to_list(&rt->record_pools, &head, held))
        return 1;
    dm2_runtime_record_wr16(rt, record + 2, (uint16_t)head);
    (void)dm2_runtime_set_cursor_hand_object(rt, 0xffffu);
    rt->session_snapshot.original_leader_hand_object = 0xffffu;
    dm2_runtime_pools_to_image(rt, dungeon);
    return 2;
}

/* The things in the alcove ahead share one rectangle around all their
 * pictures, at least 14 by 11 (c_gui_vp.cpp:3835-3890). A click in it takes
 * the last one drawn that has a solid point there, or else the last of them
 * (c_events.cpp:736-960). It counts before the wall itself. */
static int dm2_runtime_alcove_take(DM2_V1_RuntimeState *rt, int x, int y)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    DM2_V1_DungeonData *dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    const int dir = rt->view_dir & 3, side = (dir + 2) & 3;
    const int tx = dm2_v1_runtime_get_party_x() + dx[dir];
    const int ty = dm2_v1_runtime_get_party_y() + dy[dir];
    DM2_V1_InterfaceRect zone;
    uint16_t item;
    int lying = 0;
    int16_t cursor;
    if (rt->alcove_click_count <= 0 || rt->view_dir != rt->table_click_dir ||
        dm2_v1_runtime_get_party_dir() != dir) return 0;
    for (int i = 0; i < (int)rt->source_floor_click_target_count; ++i) {
        const DM2_V1_ViewportClickTarget *floor =
            &rt->source_floor_click_targets[i];
        if (x >= floor->x && y >= floor->y && x < floor->x + floor->w &&
            y < floor->y + floor->h) return 0;
    }
    memset(&zone, 0, sizeof(zone));
    for (int i = 0; i < rt->alcove_click_count; ++i)
        dm2_runtime_table_zone_add(&zone, &rt->alcove_clicks[i].dst_rect);
    if (x < zone.x || y < zone.y || x >= zone.x + zone.w ||
        y >= zone.y + zone.h) return 0;
    item = rt->alcove_clicks[rt->alcove_click_count - 1].object_id;
    for (int i = 0; i < rt->alcove_click_count; ++i)
        if (dm2_runtime_picture_hit(rt, &rt->alcove_clicks[i], x, y))
            item = rt->alcove_clicks[i].object_id;
    cursor = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon,
        rt->dungeon_level, tx, ty);
    for (int n = 0; n < 256 && !lying && !DM2_V1_RECORD_HANDLE_IS_NONE(cursor);
         ++n) {
        lying = (uint16_t)cursor == item;
        if (!dm2_v1_record_pool_next_link(&rt->record_pools, cursor, &cursor))
            break;
    }
    if (!lying || (item >> 14) != side || !dm2_runtime_wall_move_item(rt,
            dungeon, rt->dungeon_level, tx, ty, item, 0)) return 0;
    if (dm2_runtime_floor_moneybox(rt, item))
        dm2_v1_record_pool_address_mut(&rt->record_pools,
                                       (int16_t)item)[7] &= (uint8_t)~0x04u;
    (void)dm2_runtime_set_cursor_hand_object(rt, item & 0x3fffu);
    rt->session_snapshot.original_leader_hand_object = item & 0x3fffu;
    dm2_runtime_pools_to_image(rt, dungeon);
    rt->source_click_target_count = 0u;
    rt->source_floor_click_target_count = 0u;
    rt->source_floor_click_selection_valid = 0;
    rt->alcove_click_count = 0;
    return 1;
}

/* CREATURE_121e_0222: put the item in the hand on the table ahead. */
static int dm2_runtime_table_put(DM2_V1_RuntimeState *rt, int x, int y)
{
    DM2_V1_DungeonData *dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    const DM2_AIDefinition *ai = NULL;
    const uint16_t creature_hand = (uint16_t)rt->leader_hand_object;
    uint16_t creature;
    uint8_t *record;
    int tx, ty;
    creature = dm2_runtime_front_table(rt, dungeon, &tx, &ty, &ai);
    if (creature == 0xffffu || !(ai->w30 & 0x800u) ||
        !(record = dm2_v1_record_pool_address_mut(&rt->record_pools,
                                                  (int16_t)creature)))
        return 0;
    for (int place = 0; place < (ai->w30 & 15); ++place) {
        DM2_V1_InterfaceRect zone;
        uint16_t item;
        int16_t head;
        const int chest = dm2_runtime_table_chest_put(rt, dungeon,
            (int16_t)(creature_hand & 0x3fffu), tx, ty, (place + 2) & 3, x, y);
        if (chest == 2) return 1;
        memset(&zone, 0, sizeof(zone));
        if (!chest && (!dm2_v1_boot_query_blit_rect_for_dimensions(rt->boot,
                (uint16_t)(ai->w32 + place), DM2_VP_WIDTH, DM2_VP_HEIGHT, &zone) ||
            x < zone.x || y < zone.y ||
            x >= zone.x + zone.w || y >= zone.y + zone.h))
            continue;
        item = (uint16_t)((creature_hand & 0x3fffu) |
            ((uint16_t)((place + 2 + rt->view_dir) & 3) << 14));
        head = (int16_t)dm2_runtime_record_rd16(rt, record + 2);
        dm2_v1_move_record_notify(&rt->record_pools, dungeon, &rt->timer_queue,
            DM2_V1_MOVE_TRIGGER_ADDING, item, rt->dungeon_level, tx, ty,
            rt->tick_count);
        if (!dm2_v1_record_pool_append_to_list(&rt->record_pools, &head,
                                               (int16_t)item)) return 0;
        dm2_runtime_record_wr16(rt, record + 2, (uint16_t)head);
        (void)dm2_runtime_set_cursor_hand_object(rt, 0xffffu);
        rt->session_snapshot.original_leader_hand_object = 0xffffu;
        dm2_runtime_table_changed(rt, dungeon, item, tx, ty, 1);
        return 1;
    }
    return 0;
}

/* DM2_PLAYER_TESTING_WALL (SKULLWIN/c_events.cpp:625): the empty hand knocks
 * on the wall ahead, inside rectangles 765 and 766. */
static int dm2_runtime_knock_wall(DM2_V1_RuntimeState *rt, int x, int y,
                                  int tx, int ty)
{
    DM2_V1_SoundQueueEnv env = rt->sound_env;
    DM2_V1_SoundQueueReceipt receipt;
    int inside = 0;
    for (int side = 0; side < 2; ++side) {
        DM2_V1_InterfaceRect zone;
        memset(&zone, 0, sizeof(zone));
        if (dm2_v1_boot_query_blit_rect_for_dimensions(rt->boot,
                (uint16_t)(765 + side), DM2_VP_WIDTH, DM2_VP_HEIGHT, &zone) &&
            x >= zone.x && y >= zone.y && x < zone.x + zone.w &&
            y < zone.y + zone.h)
            inside = 1;
    }
    if (!inside || rt->source_party.heros_in_party <= 0) return 0;
    if (!rt->sound_queue_ready) return 1;
    env.current_map = (int16_t)rt->dungeon_level;
    env.facing = (uint16_t)rt->view_dir;
    env.party_x = (int16_t)dm2_v1_runtime_get_party_x();
    env.party_y = (int16_t)dm2_v1_runtime_get_party_y();
    env.gametick = rt->tick_count;
    memset(&receipt, 0, sizeof(receipt));
    (void)dm2_runtime_noise_gen2(&rt->sound_queue, 8, (int8_t)0x84,
        (int8_t)0xfe, (int8_t)rt->map_graphics_style, (int16_t)tx, (int16_t)ty,
        0, 0x8c, 0xc8, &env, &receipt);
    return 1;
}

void dm2_v1_runtime_cry_of_dead_party(void)
{
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    DM2_V1_SoundQueueEnv env = rt->sound_env;
    DM2_V1_SoundQueueReceipt receipt;
    const int16_t x = (int16_t)dm2_v1_runtime_get_party_x();
    const int16_t y = (int16_t)dm2_v1_runtime_get_party_y();
    if (!rt->source_party_valid || !rt->sound_queue_ready) return;
    env.current_map = (int16_t)rt->dungeon_level;
    env.facing = (uint16_t)rt->view_dir;
    env.party_x = x;
    env.party_y = y;
    env.gametick = rt->tick_count;
    memset(&receipt, 0, sizeof(receipt));
    (void)dm2_runtime_noise_gen2(&rt->sound_queue, 22,
        rt->source_party.heros_in_party > 0
            ? (int8_t)rt->source_party.hero[0].herotype : (int8_t)-2,
        (int8_t)0x87, (int8_t)0xfe, x, y, 0, 0xff, 0xff, &env, &receipt);
}

/* The parts of CLICK_VWPT that come before (stage 0) and after (stage 1) the
 * floor items, buttons and wall ornaments. Returns 1 when the click is used. */
int dm2_v1_runtime_viewport_click_stage(int screen_x, int screen_y, int stage)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    DM2_V1_RuntimeState *rt = &g_dm2_runtime;
    const int x = screen_x - rt->source_click_scene_x;
    const int y = screen_y - rt->source_click_scene_y;
    const DM2_V1_GameState *game;
    DM2_V1_DungeonData *dungeon;
    int holding, tx, ty, raw, type;
    if (!dm2_runtime_click_ready(rt) || x < 0 || y < 0 || x >= DM2_VP_WIDTH ||
        y >= DM2_VP_HEIGHT) return 0;
    holding = rt->leader_hand_object != 0u && rt->leader_hand_object != 0xffffu;
    if (stage == 0) return !holding && (dm2_runtime_table_take(rt, x, y) ||
                                        dm2_runtime_alcove_take(rt, x, y));
    game = (const DM2_V1_GameState *)rt->boot->dm2_state;
    dungeon = (DM2_V1_DungeonData *)rt->boot->dungeon_data;
    tx = game->party_x + dx[game->party_dir & 3];
    ty = game->party_y + dy[game->party_dir & 3];
    raw = dm2_v1_dungeon_get_tile_raw(dungeon, rt->dungeon_level, tx, ty);
    if (raw < 0) return 0;
    type = raw >> 5;
    if (!holding) return type == 0 && dm2_runtime_knock_wall(rt, x, y, tx, ty);
    /* Nothing goes past a wall.  CLICK_VWPT looks at the tile type alone
     * (c_events.cpp:1471-1474, 1680), so a closed trick wall takes a throw. */
    if (type == 0) return 0;
    if (dm2_runtime_table_put(rt, x, y)) return 1;
    /* _121e_0351 keeps narrower rectangles, 768/769, for v1e0530 == 0x11,
     * but CLICK_VWPT stores the tile type there, 0 to 7, so SKULL.EXE throws
     * through 765/766 beside a door as well. */
    for (int side = 0; side < 2; ++side) {
        DM2_V1_InterfaceRect zone;
        memset(&zone, 0, sizeof(zone));
        if (!dm2_v1_boot_query_blit_rect_for_dimensions(rt->boot,
                (uint16_t)(765 + side), DM2_VP_WIDTH, DM2_VP_HEIGHT, &zone) ||
            x < zone.x || y < zone.y ||
            x >= zone.x + zone.w || y >= zone.y + zone.h)
            continue;
        return dm2_runtime_hero_throw(rt, rt->source_event_hero_index, -1,
                                      side);
    }
    return 0;
}
