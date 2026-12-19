# DM2 V1 combat damage

## Player attacks on creatures

The source implementation is `SKULLWIN/c_hero.cpp::DM2_CALC_PLAYER_ATTACK_DAMAGE`
in SKProject (lines 219–440). It is not a d20 roll and it has no generic range
penalty. The active WIELD route supplies the hit roll, current map difficulty,
party power, selected command, weapon data and creature AI row.

### Hit admission

After rejecting an undestroyable creature and checking nonmaterial eligibility,
the source draws `RAND() & 0x1f` before calculating dexterity. It compares the
adjusted dexterity result with:

```text
(2 * map_difficulty + creature_Defense + (RAND() & 0x1f)
 + 2 * party_power - 16) / 2
```

Dexterity above the threshold admits the attack. At or below it, `RANDDIR() ==
0` admits directly; otherwise `c_hero::use_luck(0x4b - argl1)` decides. A normal
luck check changes current luck by two, while its `RANDBIT`/`RAND16(100)` early
return does not.

### Damage and random order

For an admitted attack, the source computes player attack strength, then draws
`RAND16(strength / 2 + 1)` and adds it to strength. It multiplies that result
by CMDSTR `argw2` (WIELD field 11) and shifts right five bits. It then draws
two `RAND() & 0x1f` values in order: subtract `ArmorClass + 2 * map_difficulty
+ first_roll`, then add the second roll. A raw result of one or less enters a
separate low-damage fallback branch. Otherwise the source applies a further
random damage reduction, a skill-level check against `RAND() & 0x3f`, optional
weapon poison and resistance, then computes skill experience from the resulting
damage.

`src/dm2/dm2_v1_runtime.c` now supplies the source strength roll and both
damage rolls in that order. `src/dm2/dm2_v1_combat_damage_pc34_compat.c`
calculates the matching pre-fallback result. Its low-damage fallback, final
random reduction, random skill bonus, and source stamina branches are still
incomplete; receipt and helper tests do not establish full WIELD parity.
The available DOS SKSave1 runtime fixture continues to verify a genuine miss
only. A successful original-media hit, creature HP change and XP mutation
remain unverified.

## Creature attacks on the party

Creature attacks use separate SKProject owners (`DM2_ATTACK_PARTY` and
`DM2_WOUND_PLAYER` in `SKULLWIN/c_hero.cpp`). The AI definition supplies
attack strength, poison and resistance fields, but a summary of those fields
alone is not evidence that attack timing, armor absorption, poison, or hero
death matches the original runtime. Keep those claims tied to the relevant
runtime path and tests.

## Evidence

- SKProject source: `SKULLWIN/c_hero.cpp::DM2_CALC_PLAYER_ATTACK_DAMAGE`,
  `c_hero::use_luck`, `DM2_ATTACK_PARTY`, and `DM2_WOUND_PLAYER`.
- Firestaff source: `src/dm2/dm2_v1_runtime.c` and
  `src/dm2/dm2_v1_combat_damage_pc34_compat.c`.
- Real-media boundary: `docs/parity/DM2_V1_REAL_MEDIA_RUNTIME_AUDIT.md`.
