/* Place six original carried weights through normal inventory/floor input,
 * using CLIKVIEW.C F0374:131-240 rather than depending on F0375's
 * strength/RNG throw range. The 120,133 input is also verified by the
 * original-media Room Of The Gem and floor-object-sensor routes. */
#ifndef DM1_PC34_NATURAL_SIX_PLATE_PLACEMENT_REAL_H
#define DM1_PC34_NATURAL_SIX_PLATE_PLACEMENT_REAL_H

#define DM1_NATIVE_PLATE_REQUIRE(s, condition, message) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL native plate: %s tick%u pose%d:%d,%d,d%d\n", \
                    (message), (s)->world.gameTick, \
                    (s)->world.party.mapIndex, (s)->world.party.mapX, \
                    (s)->world.party.mapY, (s)->world.party.direction); \
            return 0; \
        } \
    } while (0)

/* A plate at 18..20,3 or 4 fires a fireball west along its own row, from the
 * wall at 22. Without help the party steps to the other row at once. */
static int dm1fd_leave_fireball_row(M11_GameViewState *s, int y)
{
    const int x = s->world.party.mapX;
    return dm1fd_input_with_test_refill(s, y == 3 ? M12_MENU_INPUT_STRAFE_RIGHT
                                                 : M12_MENU_INPUT_STRAFE_LEFT) &&
        pose(s, 8, x, 7 - y, 1);
}
static int dm1fd_plate_fireballs(const M11_GameViewState *s)
{
    int slot, count = 0;
    for (slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot)
        count += s->world.projectiles.entries[slot].reserved3 &&
            s->world.projectiles.entries[slot].projectileSubtype ==
                PROJECTILE_SUBTYPE_FIREBALL;
    return count;
}

static int dm1fd_place_native_six_plate_items(
    M11_GameViewState *s, unsigned char *fb, unsigned short outItems[6])
{
    static const unsigned short sourceCandidates[] = {
        0x2802u, 0x1827u, 0x287bu, 0x1810u, 0x1441u, 0x5455u,
        0x6802u, 0x6405u, 0x688eu, 0x5827u, 0x687bu, 0x144au
    };
    unsigned short sourceItems[6];
    static const int target[6][2] = {
        {18, 3}, {19, 3}, {20, 3},
        {18, 4}, {19, 4}, {20, 4}
    };

    if (!s || !fb || !outItems || s->world.party.mapIndex != 8 ||
        s->world.party.mapX != 16 || s->world.party.mapY != 3)
        return 0;
    /* The route arrives with the Green Gem still on the cursor. */
    DM1_NATIVE_PLATE_REQUIRE(s,
        DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE ||
            dm1gem_store(s, fb),
        "ordinary inventory input stows the cursor object before the plates");

    int selected = 0;
    for (size_t candidate = 0;
         candidate < sizeof(sourceCandidates) / sizeof(sourceCandidates[0]) &&
             selected < 6; ++candidate) {
        unsigned short item = sourceCandidates[candidate];
        int onAnotherPlate = 0;
        int px = -1, py = -1;
        if (find_floor_thing(s, 8, item, &px, &py) &&
            px >= 18 && px <= 20 && py >= 3 && py <= 4)
            onAnotherPlate = 1;
        int alreadySelected = 0;
        for (int i = 0; i < selected; ++i)
            alreadySelected |= (sourceItems[i] & 0x3fffu) == (item & 0x3fffu);
        if (!alreadySelected && !onAnotherPlate &&
            dm1cavern_owners(s, item) == 1 &&
            dm1fd_inventory_has_thing(s, item))
            sourceItems[selected++] = item;
    }
    DM1_NATIVE_PLATE_REQUIRE(s, selected == 6,
        "six distinct original carried weights remain available for the native plates");

    /* Column by column, so that the square beside the party is never an
     * empty plate. */
    static const int byColumn[6] = {0, 3, 1, 4, 2, 5};
    const int careful = getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") != NULL;
    for (int turn = 0; turn < 6; ++turn) {
        const int i = careful ? byColumn[turn] : turn;
        const int x = target[i][0];
        const int y = target[i][1];
        unsigned short item;
        int frontX = -1, frontY = -1, frontElement = -1;
        int frontItems = -1, frontSummary = -1;
        int approached;
        uint32_t dropTick;
        int newLauncher = 0;
        M11_Dm1FloorItemHostPresentationReceipt receipt;

        if (!careful && i == 5 && !dm1fd_inventory_has_thing(s, sourceItems[i])) {
            int floorX = -1, floorY = -1;
            DM1_NATIVE_PLATE_REQUIRE(s,
                find_floor_thing(s, 8, sourceItems[i], &floorX, &floorY) &&
                floorX == 19 && floorY == 3 &&
                dm1cavern_owners(s, sourceItems[i]) == 1 &&
                dm1fd_recover_floor_item(s, fb, 8, sourceItems[i]) &&
                dm1fd_inventory_has_thing(s, sourceItems[i]),
                "ordinary UI recovers the original sixth weight from the prior plate square");
            if (!chain_has(s, 8, 20, 3, sourceItems[2])) {
                DM1_NATIVE_PLATE_REQUIRE(s,
                    dm1fd_inventory_has_thing(s, sourceItems[2]) &&
                    dm1fd_walk_with_native_route_combat(s, fb, 8, 19, 3) &&
                    dm1fd_face_with_test_refill(s, 1) &&
                    dm1gem_retrieve(s, fb, sourceItems[2]),
                    "ordinary UI retrieves the third plate weight displaced during recovery");
                M11_GameView_Draw(s, fb, 320, 200);
                DM1_NATIVE_PLATE_REQUIRE(s,
                    dm1heal_click(s, fb, 120, 133) &&
                    chain_has(s, 8, 20, 3, sourceItems[2]) &&
                    dm1cavern_owners(s, sourceItems[2]) == 1,
                    "ordinary floor input restores the original third plate weight");
            }
        }

        DM1_NATIVE_PLATE_REQUIRE(s,
            dm1cavern_owners(s, sourceItems[i]) == 1 &&
            dm1fd_inventory_has_thing(s, sourceItems[i]),
            "the exact original plate weight is carried uniquely before placement");

        approached = dm1fd_walk_with_native_route_combat(s, fb, 8, x - 1, y) &&
            dm1fd_face_with_test_refill(s, 1) &&
            M11_GameView_ProbeViewportFloorItemCounts(
                s, 1, 0, &frontX, &frontY, &frontElement,
                &frontItems, &frontSummary) &&
            frontX == x && frontY == y && frontItems == 0;
        DM1_NATIVE_PLATE_REQUIRE(s, approached,
            "native route reaches the west approach with the empty target as the rendered front floor square");

        DM1_NATIVE_PLATE_REQUIRE(s, dm1gem_retrieve(s, fb, sourceItems[i]),
            "ordinary inventory input retrieves the original weight after reaching its approach");
        item = DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
        DM1_NATIVE_PLATE_REQUIRE(s,
            (item & 0x3fffu) == (sourceItems[i] & 0x3fffu) &&
            dm1cavern_owners(s, item) == 1,
            "the cursor owns the same unique source object after retrieval");
        M11_GameView_Draw(s, fb, 320, 200);
        while (careful && (s->dm1V1MovementPipeline.disabledMovementTicks > 0 ||
                           s->dm1V1MovementPipeline.projectileDisabledMovementTicks > 0))
            DM1_NATIVE_PLATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                "the party gets ready to step aside before it drops the weight");
        dropTick = s->world.gameTick;
        DM1_NATIVE_PLATE_REQUIRE(s,
            dm1heal_click(s, fb, 120, 133) &&
            s->world.gameTick == dropTick + 1u &&
            DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s) == THING_NONE &&
            chain_has(s, 8, x, y, item) &&
            dm1cavern_owners(s, item) == 1,
            "ordinary rendered F0374 front-floor drop links this original item to its exact empty plate square");

        M11_GameView_Draw(s, fb, 320, 200);
        M11_GameView_GetDm1FloorItemHostPresentationReceipt(&receipt);
        DM1_NATIVE_PLATE_REQUIRE(s,
            M11_GameView_ProbeViewportFloorItemCounts(
                s, 1, 0, &frontX, &frontY, &frontElement,
                &frontItems, &frontSummary) &&
            frontX == x && frontY == y && frontItems > 0 &&
            receipt.valid && receipt.floorItemLane &&
            receipt.destinationW > 0 && receipt.destinationH > 0 &&
            receipt.destinationPixelsChanged && chain_has(s, 8, x, y, item),
            "the exact front floor retains the item and the current viewport has visible F0115 floor material");

        if (careful)
            DM1_NATIVE_PLATE_REQUIRE(s, dm1fd_leave_fireball_row(s, y),
                "the party steps out of the fireball's row");
        for (int tick = 0; tick < 32 && !newLauncher; ++tick) {
            for (int slot = 0; slot < PROJECTILE_LIST_CAPACITY; ++slot) {
                const struct ProjectileInstance_Compat *projectile =
                    &s->world.projectiles.entries[slot];
                newLauncher |= projectile->reserved3 &&
                    projectile->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                    projectile->launchedAtTick >= (int)dropTick;
            }
            if (!newLauncher)
                DM1_NATIVE_PLATE_REQUIRE(s,
                    dm1fd_test_refill_idle_tick(s),
                    "native plate/launcher time advances while the authentic item remains on its tile");
        }
        DM1_NATIVE_PLATE_REQUIRE(s, newLauncher &&
                chain_has(s, 8, x, y, item) &&
                dm1cavern_owners(s, item) == 1,
            "the newly activated plate produces a native fireball while retaining one real item owner");

        for (int tick = 0; careful && tick < 64 && dm1fd_plate_fireballs(s); ++tick)
            DM1_NATIVE_PLATE_REQUIRE(s, dm1fd_test_refill_idle_tick(s),
                "the fireball passes beside the party");
        outItems[i] = item;
        fprintf(stderr,
            "NATURAL_PLATE item%04x target%d,%d tick%u launcher%d floor%d,%d count%d receipt%dx%d\n",
            item, x, y, s->world.gameTick, newLauncher,
            frontX, frontY, frontItems, receipt.destinationW,
            receipt.destinationH);
    }

    for (int i = 0; i < 6; ++i) {
        int x = -1, y = -1;
        DM1_NATIVE_PLATE_REQUIRE(s,
            find_floor_thing(s, 8, outItems[i], &x, &y) &&
            x == target[i][0] && y == target[i][1] &&
            dm1cavern_owners(s, outItems[i]) == 1,
            "the final source census finds each unique original on its distinct native fireball plate");
    }
    return 1;
}

#undef DM1_NATIVE_PLATE_REQUIRE
#endif
