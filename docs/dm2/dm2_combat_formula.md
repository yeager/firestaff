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
separate fallback: `RANDDIR() == 0` skips damage; otherwise the source starts
from `RANDDIR() + 1`, adds `RAND() & 0xf` to the low raw result, conditionally
checks `RANDBIT()`, and may add two more direction draws plus another four-bit
roll. The accepted damage path then halves its accumulator, adds
`RAND16(accumulator)` and `RANDDIR()`, adds another `RAND16(accumulator)`,
shifts right two, and adds `RANDDIR() + 1`. If the selected skill level exceeds
`RAND() & 0x3f`, the result becomes `2 * damage + 10`. Weapon poison and
resistance follow; skill experience is calculated from the post-poison result.
Even the skipped damage path still reaches the creature attack call with zero
damage and consumes the miss stamina adjustment. The success path consumes a
different stamina adjustment after experience is awarded. Firestaff now
applies both stamina costs after its source skill adjustment and before the
CAII creature event; stamina depletion wound parity remains dependent on the
shared wound owner. After stamina, the source conditionally shifts creature
damage right by one or two according to `RANDBIT() + 1`; this occurs when AI
`w24` bit 12 is set and CMDSTR `argw4` is not 1. Firestaff applies that shift
after the stamina epilogue, without changing the prior XP calculation.

`src/dm2/dm2_v1_runtime.c` supplies the source strength roll and both
pre-damage rolls in order. The source-owned combat bridge then performs the
low-damage fallback, final randomization and skill bonus using the session RNG.
Its bounded `RAND16` helper truncates the LCG output to the source's 16-bit
value before applying the modulus. The final creature-flag damage shift is
also implemented; helper tests do not establish full WIELD parity.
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
