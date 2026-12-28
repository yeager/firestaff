# Map 3 resident pursuit blocker

The normal-resource campaign remains incomplete after prisoner release.
The bounded original-media replay reached map 3 (1,0,W) at tick 26782.
IAIDO had 18 HP before resident C0436 dealt 24 damage during the
remaining 13 ticks of the Katana action cooldown. The party then had
67/0/48 HP. The controller rejected the death and did not claim a stair
handoff. This is a route failure, with no demonstrated engine discrepancy.

## Topology and bounded alternatives

A read-only dump of the original map showed the shortest cardinal approach
from (7,3) to (6,6) through (0,3), (0,4), (0,5), (0,6), then east along
row 6. Treating doors and fake walls as passable did not reveal a route
around (0,4) or (1,6). The existing route destroys Door58 at (0,4),
so it cannot be closed behind the party.

A diagnostic replay rushed the open Door58 without the northern lure.
At tick 24294 the party reached (0,6,S) with HP49/39/48. C0433 remained
at (1,6), C0434 at (4,6), C0436 at (6,6) and C0437 at (7,5).
The collision-aware planner could not advance to the next east tile.
No resources or creature state were installed.

A separate native-input probe equipped the original Teowand on IAIDO
and selected CALM at (0,6,E) at tick 24296. C0433 remained at (1,6)
with behavior 0; the action incurred a 9-tick cooldown and the wand
retained 15 charges. This single attempt did not establish a safe passage.
ReDMCSB MENU.C F0401 uses the action's fright amount, influence skill,
fear resistance and a random draw, so this result does not establish that
all CALM attempts fail.

The registered prisoner-release checkpoint remains the reproducible
passing boundary. From a configured build with authorized media, run
`ctest -R '^m11_dm1_pc34_normal_prisoner_release_real$' --output-on-failure`.
The later pursuit experiments used a focused native-input harness and
are diagnostic only. They are outside the registered passing checkpoint.
