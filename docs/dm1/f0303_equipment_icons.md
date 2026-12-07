# F0303 equipment icons

The active skill query treated decoded weapon/junk subtypes as icon indices.
The archive loader preserves the seven-bit subtype; the original F0303
compares the result of F0033, which resolves ObjectInfo.Type through F0141.
Both M11 and the orchestrator used the incorrect shared helper.

The helper now uses the existing raw-pool F0033 resolver. It adds no icon
table or decoded-only fallback. A missing raw record cannot authorize an
item bonus.

| Item | Pool subtype | Icon | Skill bonus |
|---|---:|---:|---|
| Firestaff | weapon 7 | 27 | +1 |
| Complete Firestaff | weapon 45 | 28 | +2 |
| Sceptre of Lyf | weapon 42 | 66 | Heal +1 |
| Gem of Ages | junk 37 | 120 | Heal +1 |
| Ekkhard Cross | junk 38 | 121 | Defend +1 |
| Moonstone | junk 39 | 122 | Influence +1 |
| Pendant Feral | junk 41 | 124 | Wizard +1 |

Weapon subtypes 27 and 28 resolve to icons 51 and 52. They must not receive
Firestaff bonuses. The regression matrix includes these negative controls.

## Source and verification scope

ReDMCSB `DUNGEON.C:F0141` (1136–1163) selects ObjectInfo rows using weapon
offset 23 and junk offset 127. Its ObjectInfo rows 30/65/68 and 164–168
provide the icons above. `OBJECT.C:F0032/F0033` (121–215) resolves the icon
and applies payload variants; `CHAMPION.C:F0303` (770–819) applies the
skill modifiers. These seven modifier objects do not use a payload variant.
Firestaff's existing resolver implements that lookup.

Tests provision matching raw and decoded subtype records and exercise the
shared helper, F0888 and M11. These are source-bound synthetic integration
checks. They do not prove authentic item acquisition, XP provenance, complete
combat parity or campaign completion. The original I34E getter was separately
executed in bounded local RAM for 950 admitted skill cases and 516 integrated
F0312 cases; that proof also uses synthetic state and does not replace these
product integration checks. No missing ReDMCSB implementation is established:
the defect was in Firestaff's query adapter.

The broader orchestrator regression contained an unrelated stale assertion
that a native spell projectile's `reserved1` was NONE. The unchanged baseline
fails that assertion too. F0327 supplies the encoded magical Thing and the
native C14 projection retains Slot in `reserved1`; the test now checks exact
Slot equality. The independent legacy kinetic NONE case is unchanged.

Validation passes in Release and ASan/UBSan for the skill accumulator,
skill experience, level-up formula, M11 skill query, orchestrator skill query
and native melee binding suites. The new equipment regression fails on the
unchanged helper in both modes. CMake configuration also verifies both
standalone skill targets link the existing resolver dependency.
