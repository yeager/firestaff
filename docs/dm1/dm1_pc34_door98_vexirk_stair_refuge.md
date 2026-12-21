# PC34 Door98 Vexirk stair refuge

The opt-in assisted chest-route test now retires the original Vexirk73 on the
map8 side of Door98 using public spell, formation, movement, and stair input.
It does not install a creature, item, party pose, timer, or resource refill in
this encounter. Earlier campaign combat assistance remains part of this test
profile; this witness does not establish a normal-resource route.

The local English DOS PC3.4 original-media replay exited 0 after these checks:

- At map8 `(10,4)`, a paid Pal Ful Ir reduced Vexirk73 from 133 to 29 HP.
  The party crossed the actual stair to map9 `(12,0)` before the next missile
  reached it, retaining all three heroes and the unique chest and Green Gem.
- After 35 native ticks in the map9 stair refuge, the caster cooldown cleared.
  Ordinary reciprocal stair input returned the party to the original corridor.
- A paid Lo Ful Ir reduced the same original carrier from 29 to 0 HP at
  game tick 44705. A second public stair input returned the party to map9 at
  tick 44706 with HP `100/120/4` and one owner each for the chest and Gem.

The bounded test stops at that refuge. A separate continuation probe returned
to map8 and found Door98 initially reachable, but moving group71 occupied
`(8,12)` during the walk. The live route then closed at party `(5,12)` while
the terrain route remained open. The NW Skeleton Key pickup in this campaign
path remains unverified.

Reproduce the bounded witness with the original PC3.4 archive and
`FIRESTAFF_TEST_DM1_NATIVE_BOOT=1`,
`FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST=1`,
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_ROUTE=1`,
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN=1`,
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73=1`,
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73_PAL=1`,
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73_STAIRS=1`, and
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_VEXIRK73_STAIRS_FINISH=1`.
