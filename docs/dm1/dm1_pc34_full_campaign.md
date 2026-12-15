# DM1 PC34 full campaign verification

The continuous real-media controller reaches the original END handoff via
the Firestaff exchange, Chaos, Fluxcage and Fuse. This is an assisted run:
the test refills stamina and grants extra HP at combat boundaries. Mana,
movement cooldowns, wounds, item ownership and puzzle state remain live.
It does not establish an unassisted playthrough or complete visual parity.

## Reproduce locally

Use the local English DOS PC34 archive in the configured DM1 data directory.
Configure the build with `FIRESTAFF_DM1_WORKSPACE_DATA_DIR` pointing to that
directory if it is not at the default location. Then:

```sh
cmake --build build --target test_m11_dm1_pc34_campaign_first_key_real -j4
ctest --test-dir build -V -R '^m11_dm1_pc34_natural_chaos_fuse_end_real$'
```

The test configuration enables the full route and audio. A missing archive
can cause a skip; check for `Passed` rather than `Skipped`. The successful
2026-12-15 run reported `PASS CHAOS_FUSE native no-escape, F0446 and full
authenticated END phase4`. Keep the original archive and generated logs local.

## What the route covers

The controller uses movement, combat, inventory and rendered interactions to
recruit the party, solve the route through the dungeon, retrieve the original
Firestaff, exchange it for the complete Firestaff, and finish the encounter.
At the moving-pit bridge it drops surplus equipment on safe floor to meet the
native movement cadence. The test checks original object ownership and puzzle
events along the route. Separate tests cover source behavior and regressions;
this run alone does not cover every optional route, save state or display mode.

## Normal-resource probe

The normal-resource controller uses the equipped Katana in the first
Mummy corridor. The casters there can lack the Fire skill required for
reliable Fireballs, and paid failed casts consume time and mana.

On 2026-12-15, running the full route with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and all DM1 assistance flags unset
passed the first descent and the map2 central chest and Matrix Gold gates.
The run stopped in Creature Cavern at map2 (24,28), tick 11303, after
CHANI died. The unassisted ending remains unverified. The next investigation
is surviving the group18 encounter without relying on assisted HP.
