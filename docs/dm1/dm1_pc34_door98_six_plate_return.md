# PC34 Door98 return and six plates

The assisted original-media campaign can return from the second Vexirk73 stair
refuge to Door98 through public input. The test waits ten native ticks on map9,
crosses the reciprocal stair to map8, and follows a live route while group71
is still south of the corridor. The Green Gem had already been stored before
the Vexirk fight, so the return check accepts its unique party inventory owner
when the leader hand is empty.

A local English DOS PC3.4 replay reached map8 `(9,9)` at game tick 44762 with
Door98 open, HP `100/120/4`, and one owner each for the original chest and Gem.
Ordinary movement then reached the original plate field. All six original
plate activations and their native fireball launches completed, followed by
the public movement across the spent firing rows at tick 44911. The party
remained alive at HP `102/122/5`; the chest and Gem still had one owner each.

This checkpoint stops after the fireball-field exit. A further isolated trial
found the NW route blocked by live groups at that tick, including group71 at
`(12,6)` and group75 at `(10,2)`. The NW Skeleton Key pickup remains unverified
in this current-source campaign path. Earlier campaign combat assistance is
part of this profile; this witness does not establish a normal-resource route.

## NW terrain blocker

A read-only boot of the same original PC3.4 map shows a 20-step map8 terrain
path from the fireball exit `(21,3)` to the NW approach `(8,0)`. In the full
31-by-32 tile grid, removing any one of `(10,2)`, `(10,1)`, `(10,0)`, or
`(9,0)` disconnects that route. Removing group71's `(12,6)` square does not.
Those four cut squares are exactly group75's observed patrol in a separate
bounded 128-tick original-media probe. The live route stayed closed throughout
while all three heroes survived. Further idle waiting at the exit therefore
does not provide a terrain bypass for this group; advancing toward the NW
chamber requires a different public combat or lure tactic.

The replay uses the flags in the [Vexirk stair refuge witness](dm1_pc34_door98_vexirk_stair_refuge.md),
plus `FIRESTAFF_TEST_DM1_LEVEL9_CHEST_RETURN_EARLY=1`,
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_PLATES_ENTRY=1`,
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_FIRST_PLATE=1` through
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_SIXTH_PLATE=1`, and
`FIRESTAFF_TEST_DM1_LEVEL9_CHEST_FIREBALL_EXIT=1`.
