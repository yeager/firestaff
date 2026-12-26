# PC34 map 2 guard: current-main normal-resource trace

On source commit `29666254b6`, the exact
`tests/profiles/dm1_pc34_normal_map8_nw_west.json` flags with the original
PC34 archive reach the Creature Cavern generator. Its authentic event at tick
10045 creates group 0, two type-16 creatures with HP 25/22. Immediately after
the event, the party is at `(20,17,S)`, HP 62/64/40, mana 8/6/17, with one
ready Vi potion in WUUF's inventory. The route has one original flask; the
ready dose is consumed on IAIDO at tick 10205 (HP 35 to 51) during the
earlier guard sequence.

At tick 10223, group 0 blocks the route to `(14,13,E)`. Fireball validation
rejects the attempted Fire1 cast. At tick 10326, group 0 is at `(23,24)` with
first HP 25; the party is `(22,25,E)`, HP 62/55/40, mana 11/8/7, and has no
ready Vi. The group remains at `(23,24)` while the party advances to `(23,25)`
and retreats to `(22,25)` repeatedly. `dm1cavern_try_recover` returns without
an input at ticks 10326, 10332, 10340, 10348 and 10356. Retreat moves the
party from `(23,25)` to `(22,25)` at ticks 10333, 10341 and 10349, then the
outer planner reapproaches. HP falls to 43/55/40, 19/55/40, 19/39/40,
19/15/40 and finally 19/0/40 at tick 10358. Group 0's first HP remains 25.

Two bounded public-input route trials failed. Disengaging at tick 10326
preserved HP 43/55/40, but the outer path planner repeatedly selected the
same live blocker at tick 10328 without advancing input or time. Bypassing
the automatic disengage and slow Vi preparation let the existing action menu
try melee at ticks 10336 and 10345. Group 0 remained two creatures with first
HP 25, and IAIDO died by tick 10351, HP 43/0/4. These trials did not establish
a source-paid continuation. No trial source change was retained.

The focused replay remains blocked at map 2 on current main. A later map 8
checkpoint from a different worktree is not an end-to-end current-main pass.

## Earlier worktree comparison

The older `dm1-work` replay that reached map 8 first diverges from current
main after identical Screamer153 deaths and an identical Vi receipt at tick
8467. The next original food inputs occur at tick 8659 in that worktree and
8653 on current main. The later Vi differs (tick 9214, power 89 versus tick
9208, power 80); the first generator then creates one creature at tick 9294
in the older replay versus two at tick 10045 on current main. Replacing only
the current Cavern route header or Time route header with the older version
does not restore the earlier food tick or generator result.

The older worktree omits the post-move timing recalculation in
`src/engine/m11_game_view.c` that current main performs after stamina and
load changes. ReDMCSB `CLIKMENU.C` lines 237–255 spends movement stamina;
lines 330–346 then computes the cooldown from each living champion's
`F0310_CHAMPION_GetMovementTicks` and assigns `G0310` from the maximum. Thus
the current post-stamina timing step follows the PC34 ordering. The old map 8
checkpoint is useful route evidence, but its clock and RNG trajectory do not
validate the current-main campaign or justify removing that timing step.

A bounded timing trial added six ordinary native idle ticks at the cleared
Screamer food stop `(22,29,N)` before the first meal. It matched the older
food tick 8659 and next Vi tick 9214, but the Vi power was 90 rather than
the older 89. Group 0 spawned later at tick 9806 with two creatures, HP
24/22, and IAIDO died at tick 10516, party `(13,11,S)`, HP 62/0/26. The
extra source-paid wait did not reproduce the old RNG path or solve map 2;
its trial code was reverted.

## Verified one-tick route decision

A single ordinary idle tick at that same cleared Screamer food stop before
eating moves the food receipt to tick 8654. Two independent original-media
runs with the exact northwest flag profile passed the authentic map 2 second
Gold endpoint at `(24,30,E)`, tick 12544, HP 62/71/40. The later generator
receipt was group 0, one type-16 creature with HP 25 at tick 12456. The
normal-resource route spends one native tick without changing resources,
party state, RNG or dungeon state directly.

The full northwest profile still exits 1 later at the map 2 Time Is Of The
Essence SET7 window, tick 23446, pose `(15,3,E)`, HP 10/71/24: the native
zero-delay timeline closes pit `(15,3)` before both ordinary backsteps finish.
It has not reached map 8 on current main.

## Time Is Of The Essence next frontier

The second backstep failure is live occupancy. The first SET7 input moves
`(16,3,E)` to `(15,3,E)` at tick 23445. At tick 23446, movement gates are
zero and F0702 projects the next backward step to `(14,3)` as passable, but
the public input leaves the party at `(15,3)`. Native group 68 had moved to
`(14,3)` at tick 23138. A bounded wait on the safe `(16,3,E)` side of the
open pit keeps party HP 10/71/24 and moves group 68 off `(14,3)` after 25
actual idle ticks. Both backsteps then succeed, at ticks 23470 and 23472.
The required reset corridor still fails: IAIDO dies at tick 23517,
`(14,3,W)`, HP 10/0/24.

Waiting another 32 genuine ticks before clicking moves group 68 to `(12,3)`
by tick 23485. Both backsteps again succeed by tick 23504, but the live
reset route fails at tick 23552, pose `(20,4,E)`, HP 0/71/21. These public
waits clear the first occupancy but do not prove a survivable reset route.
Their trial code was reverted. The next route needs a live-group-aware path
from `(14,3)` to the reset button or source-paid recovery before facing
group 68; the existing HP 10/71/24 is too fragile for this observed detour.

A genuine 256-tick REST at `(16,3,E)` while the original pit remains open
solves this Time frontier in an original-media replay. From tick 23443 to
23699, group 68 leaves `(14,3)`; HP changes 10/71/24 to 9/71/28, mana
12/12/17 to 20/18/23, and food -522/382/-554 to -650/256/-682. Both
actual backsteps then succeed at ticks 23701 and 23703. The continuous run
passes Time Is Of The Essence, fourth Gold, the fourth Gold exit and original
map 3 arrival. It stops at map 3 first play, tick 23977 `(30,31,N)`, because
the required original Apple is unavailable. The same Apple was already
source-consumed by the Time route at tick 23329, before this REST. Therefore
the rest solves the observed map 2 guard and pit timing but does not restore
the later Apple resource chain.

## Original spare ration and map 3 Apple

A read-only floor census at the actual late map 1 return found seven original
Screamer Slices at `(8,26)`, each 550 nutrition and each with one owner. A
public-input trial walks to that square, picks up uniquely owned Thing6817,
stores it through the ordinary inventory UI, and returns to the proven
`(14,28)` feeding square. The normal-resource meal chooses that Slice for
WUUF rather than the uniquely carried original Apple28ea. The Slice gives
WUUF 550 nutrition at tick 22811; the Apple remains carried with exactly one
owner at tick 23254. The full original-media route passes the Time puzzle,
fourth Gold and map 3 arrival, including the Apple availability requirement.
It then stops at the live map 3 Rockpile frontier, tick 24439, pose
`(28,30,W)`, HP 0/71/30. The Apple resource gap is resolved; the combat
continuation is not yet a full map 3 pass.

## Map 3 stamina recovery

The first live Rockpile29 fight spends 249 ordinary Katana kite decisions.
With the earlier Apple rest stopping when WUUF reaches 100 stamina, CHANI
has only 24 stamina at decision 160, reaches zero by decision 224, and
loses the last of her HP through source movement underflow by tick 24439;
Rockpile29 still has 22 HP. Extending the same genuine REST after the
original Apple meal until CHANI also has at least 200 stamina resolves that
frontier without a resource or state write. Two exact original-media replays
passed Rockpile29, first Gold, Wasp25 and the original Teowand endpoint
`(20,18,N)` at tick 25491, HP 68/71/40, with both original Worms alive and
Ghost32 dead through native C25. The continuous northwest profile still
exits 1 at the map 3 west-food rest, tick 25868 `(18,13,S)`: WUUF reaches
zero HP while CHANI/IAIDO remain 68/71. The later maps are not a passing
current-main regression yet.

## West-food Axe rest

At Door59, the original REST begins at tick 25636, pose `(18,13,S)`, HP
68/71/40, stamina 288/357/8 and food -403/-59/-873. Poison dose is zero
for all champions. IAIDO reaches 501 of 748 stamina at tick 25844, more
than two thirds of maximum; WUUF still has 37 HP. The previous three-quarter
target keeps the party asleep until WUUF abruptly reaches 0 HP at tick
25868. The trace establishes the timing and zero poison dose, not the exact
last damage owner. Waking at two thirds and paying the genuine Axe actions
passes Door59 and the original map 3 west-food checkpoint in two full
original-media replays: `(6,18,N)`, tick 26366, HP 68/26/37, original
food2828 consumed by IAIDO, two Worm deaths and three source-owned Rounds.
The next continuous frontier is the prisoner east corridor at tick 27420,
pose `(3,3)`, HP 32/40/32 after the source star-impact prisoner death. Map 4
handoff and map 8 remain unverified on current main.
## Prisoner east corridor bounded original-media Vi trial

With the earlier verified route commits through `94d8eb482b`, the normal PC34
profile reached `(3,3,E)` at T27420 with HP32/40/32, but the live resident
was only three squares away and IAIDO had one mana. The finite Vi guard
requires four squares and four mana. A six-tick native rest at `(2,3,E)`
regenerated IAIDO only to two mana while the resident closed to three squares.

A bounded public-input trial brewed the earlier Lo Vi at power one instead of
power six, then stopped at `(2,3,E)` for the finite Vi phase. The original
flask and spell paid for a power-88 dose at T27419 (IAIDO mana 6 to 0); the
recipient drank it at T27958 and reached HP59. This cleared the T27420 gate,
but the full focused replay still failed at T29312, `(0,9)`, HP19/17/0.
The dropped original Round at `(8,9)` was eaten by WUUF at T28355. Group37
then occupied waypoint `(6,6)` at T28808. Its two active original creatures
had HP 142 and 143; the reported 828 HP is the total pool of all active
residents. Combat made no accepted damage through 145 decisions, and WUUF
died during a 22-tick recovery with food
-625 and water 1. This trial did not verify an east-corridor route, so its
test-header edits were discarded. Replay log:
`.codex-scratch/map3-prisoner-vi-safe/run-qlfx2e5j/run.log` in the upstream
Github checkout (local, untracked).

A read-only same-map source planner probe checked the other original down
stair `(7,12)` during the same finite-Vi continuation. It is an unoccupied
stair tile `0x60`. Its north, south, and east neighbors `(7,11)`, `(7,13)`,
and `(8,12)` are walls `0x00`. The west neighbor `(6,12)` is corridor `0x28`,
but no path to it was available at T27921, T27923, T27924, T28355, T28535,
or T28808. The stair tile itself is excluded by the same-map planner because
entering it changes maps; the neighbor probes establish the current topology
obstruction. Exact replay log: `.codex-scratch/map3-prisoner-alt-stair-neighbors/run-kk2985sq/run.log`
in the upstream Github checkout (local, untracked).

A bounded public-input timing/lure trial skipped the ten northern waypoints
after the paid finite Vi at `(2,3,E)` T27419 and immediately replanned for
the source stair frontier `(6,6)`. It first moved back to `(1,3)` T27421 and
`(0,3)` T27423 with the live resident closing from four to two squares.
The route then engaged group33 at `(0,9)`; IAIDO died during an observed
cooldown idle at T28389, party `(0,8,S)`, HP11/0/13. The full focused profile
returned 1. This shorter lure does not establish a safe group37 bypass and
was discarded. Local replay log:
`.codex-scratch/map3-prisoner-direct-stair-trial/run-hiivw6d4/run.log`.

A later bounded source-paid movement trial kept the northern waypoints and
delayed the resident-combat fallback from blocked attempt 3 to attempt 12.
Group37 vacated `(6,6)` for `(6,5)` at T27924, but the party stayed at
`(9,7,S)` through attempts 3–12, T27924–T27933: the source edge planner
found no safe progression. Subsequent public combat drew group37 as far as
`(0,0)` but did not open a usable stair path; IAIDO died on an attempted
Katana action at T28830, party `(1,0,W)`, HP14/0/7. This candidate also
returned 1 from the exact profile and was discarded. Local replay log:
`.codex-scratch/map3-prisoner-extended-lure/run-7r_v9ncq/run.log`.

At T27924 the read-only original-media neighbor census from `(9,7)` found
exactly two source-passable first moves toward the free `(6,6)` waypoint.
Input 1 goes to unoccupied corridor `(9,8)`, nearest live group distance 3,
terrain-only distance to goal 31. Input 2 goes to unoccupied corridor `(9,6)`,
nearest live group distance 1, terrain-only distance 29. Inputs 6 and 5
are blocked by source movement. The current safety rule excludes `(9,6)`
because it is adjacent to a live group, leaving the retreat `(9,8)` as
the only safe edge. The unchanged exact profile exits 1 at T29312,
`(0,9)`, HP19/17/0. Local receipt:
`.codex-scratch/map3-prisoner-neighbor-census/run-kat8lj3z/run.log`.

A bounded actual-input trial took the otherwise excluded source-passable
edge `(9,7,S)` to `(9,6,S)` at T27924–27925. The public input was accepted,
the party took no immediate damage (HP22/35/32), and group33 stood at
`(10,6)` while groups34/36/37 stood at `(0,6)`/`(7,5)`/`(6,5)`.
The next controller decision at T27926 had nearest distance 1 and could
not safely proceed toward `(6,6)`. Its subsequent group34 combat ended
with IAIDO dead at T28497, party `(4,3,W)`, HP15/0/20. The full focused
profile returned 1; the conditional step was discarded. Local receipt:
`.codex-scratch/map3-prisoner-contact-step/run-wqsuiwp6/run.log`.

That same exact replay supplies a source-paid local attack receipt after
the contact step. At T27926 group33 is original type15, count two, active
HP147+152 (299), adjacent at `(10,6)` to the party at `(9,6)`.
WUUF has one mana in the nearby inventory census. The existing combat
controller consumes the prepared Vi, faces east and executes an ordinary
Katana action at T27928. It accepts 15 damage, leaves group33 count two
with no lethal or repel event, and sets Katana cooldown 19. One such action
cannot clear the 299-HP occupant; the subsequent route remains unsafe.
## Pre-prisoner food allocation trial

The original-media allocation trial confirmed WUUF consumes Thing287e at
T27120, food -353 to 637. At T27360 pit-barrier REST the party food is
-243/343/389, versus -243/1333/-586 before the change. The finite Vi
phase still passes at T27419. The full focused profile advances beyond
WUUF's old T29312 death and stops at T30348, map3 `(0,4,N)`, HP30/37/48:
group34 recovery reports no affordable native Vi exit, with another group
two squares away and IAIDO stamina 71. The profile returns 1; map4 is not
verified. Local replay: `.codex-scratch/map3-prisoner-wuuf-food/run-rd0gw_e8/run.log`.

## T30310 native recovery timing trial

A bounded original-media trial shortened the next F0331 recovery phase from
26 to eight public idle ticks at `(3,3,N)`. At T30318 IAIDO still had
stamina 78/812, so the existing due-pulse receipt correctly rejected the
phase before any stair handoff; HP was 29/37/48 and the full profile returned
1. The source pulse is aligned to the next 64-tick boundary, so this shorter
wait did not fund recovery. The conditional timing change was discarded.
Local replay: `.codex-scratch/map3-prisoner-rest8/run-8dxein8o/run.log`.

## T30336 stair handoff edge trace

A read-only original-media replay recorded four public source edges after
the stair path opened: `(3,3,N)` to `(2,3,N)` at T30336–37 (nearest live group
3), `(2,3)` to `(1,3)` at T30339–40 (nearest 2), `(1,3)` to `(0,3)` at
T30342–43 (nearest 2), and `(0,3)` to `(0,4)` at T30345–46 (nearest 2).
Group36 remained `(0,1)` after each edge. At T30348 it moved to `(0,2)`
while the party at `(0,4,N)` had HP30/37/48 and no safe recovery exit.
Source movement gates account for the two ticks between edges. No alternate
action was inferred from this trace alone. Local log:
`.codex-scratch/map3-prisoner-handoff-trace/run-o3bdoy3l/run.log`.

## Extra native pulse at the stair handoff

A bounded original-media trial stayed at `(3,3,N)` after the T30336 F0331
recovery and paid one public idle tick at a time toward another pulse.
 The party kept HP30/37/48 and IAIDO stamina79/812 through 48 ticks, but
nearest live group distance fell to two at T30384. The per-tick safety gate
stopped before the next pulse, so the party could not safely finance more
recovery at this square. The conditional wait was discarded; profile exit 1
at T30384. Local replay: `.codex-scratch/map3-prisoner-extra-pulse/run-l4zuok9b/run.log`.

## Reproduced normal-resource prisoner recovery and east-wall obstruction

On integration HEAD `68406f6ba4`, the original PC34 archive (SHA-256
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`)
and the exact 20-key `dm1_pc34_normal_map8_nw_west.json` profile (SHA-256
`96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`)
first diverged from the older T30348 receipt at T27393. The highest-affordable
Vi selection spent IAIDO mana 9 to 1 and made potion power 123. Choosing the
ordinary Lo rune at the observed map3 `(7,3)` square made power 43 and spent
mana 9 to 6. The original source spell and inventory gates remained active.

The next source-safe preparation square is `(2,3,E)` at T27418, four squares
from the nearest live group. The third ordinary east step reaches `(3,3,E)`
at T27420 with nearest distance three, so the existing finite Vi safety gate
correctly rejects brewing there. The normal-resource controller now stops
at `(2,3)`, uses the original flask and public rune/inventory inputs, and
produces power 88 with mana 6 to 0 at T27419. The unchanged assisted branch
keeps its existing checkpoint. The full unmodified 20-key profile then
reproduces T30348 `(0,4,N)`, HP30/37/48, with group36 `(0,2)` and group37
`(1,5)`; map4 remains unverified. Local baseline result:
`.codex-scratch/map3-prisoner-east-replay/run-ut7ro05w/result.json`, exit 1,
log SHA-256 `d4dd8a11b094461f125cce45c78bb445e11db7a9301199dc3650018ea6898fd7`.

A bounded diagnostic attempted one public strafe-right at T30348, then four
public idle ticks. `F0702_MOVEMENT_TryMove_Compat` rejected the edge from
`(0,4,N)` with `MOVE_BLOCKED_WALL=1`; the original map3 `(1,4)` square byte
is 10, whose `>>5` element is zero (`DUNGEON_ELEMENT_WALL`). The strafe
returned an input receipt but did not change pose or game tick, spending
IAIDO stamina 71 to 69. Through T30352, HP stayed 30/37/48, queue count and
lock stayed zero, group36 remained `(0,2)`, and group37 moved `(1,5)` to
`(1,6)`. This is a terrain obstruction, not a pending input. The public
Greatstone HTTP map page labels a coordinate `(1,4)` as Floor, but its map
number/coordinate basis has not been reconciled with the loaded original
PC34 map. The original archive, live source square byte, and F0702 projection
own this conclusion. Local diagnostic result:
`.codex-scratch/map3-prisoner-east-replay/run-ckv2z1j4/result.json`, exit 1,
log SHA-256 `0a42ebd0c313a2eaf70541bd87ce2eda61e25adb9ff37f965fc2acc50a674358`.

ReDMCSB `CLIKMENU.C` F0366 owns the public relative movement attempt;
`CHAMPION.C` F0331 owns native recovery and mana/food effects. The route
uses the corresponding Firestaff `F0702` source topology projection and
ordinary pointer, rune, mouth, movement, and idle inputs. No creature,
resource, tile, timer, or RNG state was installed by the replay.

## Source-paid south edge after the handoff

The normal-resource controller remained at the T30348 `(0,4,N)` frontier.
Two public idle ticks retained HP30/37/48 and IAIDO stamina71, while live
group37 moved from `(1,5)` to `(1,6)` at T30350; group36 remained `(0,2)`.
Original map3 `(0,5)` then had square byte32 (corridor), no group occupant,
nearest live group distance two, and no resident-contact safety rejection.
`F0702` projected `MOVE_OK` to `(0,5)`. One public backward input moved there
at T30351 with HP30/37/48 and stamina69; both resident groups retained their
source owners. The bounded diagnostic intentionally stopped after this edge,
so neither an onward route nor map4 is established. Its controller edit was
not retained. Local original-media receipt:
`.codex-scratch/map3-prisoner-south-replay/run-qudtp7r8/result.json`, exit 1,
profile SHA-256 `2c8e4798351a76c2b6dc6f94dc1a8c240ab4308c92eae9776805d345bd9f005b`,
log SHA-256 `1a76e789cd1e11acc9a1f1cde483739bb88f5e84fdead8799eeee094f9bb8f28`.

## Bounded onward lure from `(0,5)`

A second original-media diagnostic repeated the safe T30350 south edge and
observed the next original tile `(0,6)` byte40, a corridor. `F0702` projected
`MOVE_OK` and the tile was unoccupied, but live group37 at `(1,6)` made the
next destination adjacent and the resident-contact check rejected it at
IAIDO HP37. The controller spent twelve public idle ticks through T30363,
stopping without the unsafe second step. Group37 remained `(1,6)` throughout;
HP stayed 30/37/48 and no native owner was removed. At this observed state,
north returns to `(0,4)`, west is out of bounds, and the south/east frontier
remains adjacent to group37. A further route needs a source-paid lure or
recovery that actually moves that group before either edge. No test route
change was retained. Local result:
`.codex-scratch/map3-prisoner-south-replay/run-3ma1yp0a/result.json`, exit 1,
log SHA-256 `ee57526db0413bae2cad269e17d284200c8ce4a4252debf0684901180a62cf23`.

## Group37 queued reaction opens the second south edge

The original-media replay repeated the safe `(0,5,N)` step at T30351. Its
source timeline had group36 reaction due T30364 and group37 reaction due
T30366. Public idle ticks left HP30/37/48 and IAIDO stamina69 unchanged.
At T30367 group37 moved from `(1,6)` to `(2,6)`, while group36 moved from
`(0,2)` to `(0,3)`. Original `(0,6)` remained unoccupied; `F0702` projected
`MOVE_OK` and the live resident-contact guard cleared. A public backward
input reached `(0,6,N)` at T30368 with HP30/37/48. The diagnostic then
stopped intentionally; the stair and map4 are not yet established. Local
result `.codex-scratch/map3-prisoner-group37-replay/run-5r78pobb/result.json`,
exit 1, exact 20-key original profile plus one diagnostic flag, log SHA-256
`407eaa2f3f6cf94474b9d7b08cd45535f1b73f1254f036113426284f8230457a`.
The original archive SHA-256 remained
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.

The retained normal-resource controller uses the same bounded idle and
movement gates, then stops at `(0,6,N)` instead of handing the party to the
older generic combat fallback. Exact unmodified 20-key profile replay
reached T30368 with HP30/37/48 and nearest resident distance two; the
original archive checksum was unchanged. This test still exits 1 because
the authenticated map4 handoff is not reached. Local result:
`.codex-scratch/map3-prisoner-group37-final/run-8mt8dn3o/result.json`,
profile SHA-256 `96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
log SHA-256 `b339c8a27a413b6cc5fff62e941a14c44bbd5884b6c15545dfd569029e706494`.
A separate diagnostic that allowed the generic fallback showed why the safe
stop matters: it retreated to `(0,5)`, waited until group36 closed, spent a
Katana attack with zero accepted damage, and eventually stopped at T30392
`(1,6)` with IAIDO stamina31 and no affordable Vi. This was not retained.

## Bounded next-edge census from `(0,6,N)`

A separate original-media diagnostic reached the committed T30368 safe stop
and projected all four relative movements through `F0702`. North to `(0,5)`
was `MOVE_OK` with nearest resident distance two. East to `(1,6)` was
`MOVE_OK` and unoccupied but adjacent to group37, so the existing
source-profile contact guard rejected it with IAIDO HP37. South toward
`(0,7)` returned `MOVE_BLOCKED_WALL`, and west returned the out-of-bounds
code. Four public idle ticks through T30372 left HP30/37/48 unchanged;
south remained blocked at each check. The diagnostic did not take the unsafe
east edge and was reverted. There is no source-safe onward movement from
this measured phase without changing group37 position or preserving more
fighter HP. Local result:
`.codex-scratch/map3-prisoner-next-south-replay/run-_vxbldgy/result.json`,
exit 1, exact 20-key original profile plus one diagnostic flag, log SHA-256
`f79dc19af1e788a7f424b67961d6fbe1e8d2c03674fb575e35cb6abfe52bdef2`.
The original archive checksum was unchanged.

## Queued east-lure reaction at the safe stop

At T30368 `(0,6,N)`, the original source timeline had both group36 and
37 reactions due T30383. The east tile `(1,6)` was `F0702 MOVE_OK` and
unoccupied but adjacent to group37 `(2,6)`, so the fighter-HP contact
check rejected entry. Fifteen bounded public idle ticks through T30383
held HP30/37/48 and both group positions. On the next tick, group37 moved
onto `(1,6)` itself and group36 moved from `(0,3)` to `(0,4)`. The party
stayed at `(0,6)` with HP unchanged, but nearest distance became one; the
trial stopped without entering the occupied east tile. Waiting for this
queued reaction does not open the route. The temporary controller was
reverted. Local original-media result:
`.codex-scratch/map3-prisoner-east-wait-replay/run-rxfvou9i/result.json`,
exit 1, exact 20-key original profile plus one diagnostic flag, log SHA-256
`085732ff522269837ffff24422ce37a17372d236a05e8f097480ac01a6a62c9d`.
The original archive checksum was unchanged.

## Finite combat preparation frontier

The original PC34 creature table in `src/memory/memory_creature_ai_pc34_compat.c`
identifies resident group37 as two C15 Magenta Worms. Its source attack is 45
with poison-on-bite. The live T29898 group37 active HP was 142+143. The
current fighter IAIDO reached T30368 at HP37/97, below the conservative
one-hit source attack threshold. WUUF's only four mana at T29898 paid for a
public Lo Vi using the original empty flask `0x6015`; it made potion power46,
healed IAIDO HP21 to37, and left WUUF at zero mana. The later route held
IAIDO HP37 but did not find another safe potion during the close pursuit.
At the T30348 checkpoint the party had CHANI/IAIDO/WUUF mana27/17/4 and
HP30/37/48. Mana alone does not establish a safe ranged kill against two
worms with 285 active HP, and the previous authenticated Katana contact did
not retire a worm. The promising untested preparation is a higher-power
IAIDO Vi at a genuinely separated earlier square using the same single
flask, public inventory/rune inputs, and source mana/Healing checks. Its
casting time and resulting group position must be measured before it can
replace the current route.

## Earlier paid IAIDO Vi preparation trial

At T30336 `(3,3,N)`, the original-media party had HP30/37/48,
mana27/17/4, IAIDO Healing skill four, empty flask `0x6015` with one
source owner, and nearest group distance four. The existing public
inventory/rune/mouth helper paid nine IAIDO mana for a power-three Lo Vi.
The original flask became a power-120 potion and returned to WUUF; drinking
it raised IAIDO HP37 to61 at T30337 while the nearest group stayed four
squares away. The cast cost one native tick and left IAIDO mana eight.
A separate bounded continuation reached `(0,4,N)` at T30349, HP30/61/48,
mana27/8/4, group36 `(0,2)` and group37 `(1,5)`. This is the same resident
arrangement as the unprepared T30348 handoff, shifted one tick, with IAIDO
above C15's source attack45. The trial stopped before contact. This local
heal and handoff do not yet prove survival against two active worms or
poison. Temporary trial code was not retained. Original archive SHA-256
stayed `6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.
Local results:
`.codex-scratch/map3-prisoner-vi-prep-replay/run-7ywdg34x/result.json`
(log SHA-256 `6d91a57895129ed4f3be47fe4c97e79fdadae1e675e66f0846679743c14d9673`),
`.codex-scratch/map3-prisoner-vi-prep-handoff/run-dv3qwycs/result.json`
(log SHA-256 `e6f270a091a599bb6efa2e33e82f9c45de4f330ab3454b61718408ffa006304c`).

A bounded continuation with the paid IAIDO Vi kept an additional
nearest-resident-distance-two gate for the second south step, regardless of
fighter HP. The first version lacked that distance check: it reached
`(0,6,N)` at T30355, HP30/61/48, but group37 still occupied `(1,6)` and
nearest distance was one. That premature route was rejected. With the
explicit distance gate, the public-input replay waited for the native
reaction and reached `(0,6,N)` at T30368 with HP30/61/48, IAIDO mana eight,
nearest distance two, group36 `(0,3)` and group37 `(1,5)` (two active worms,
HP142+143). The stronger Vi altered the group phase from the unprepared
T30368 receipt, where group37 was `(2,6)`. No HP was lost, but no east
entry or map4 handoff was proven. Two live worms each have source attack45
and poison-on-bite, so IAIDO HP61 alone does not certify contact survival.
The paid-Vi and timing trial controller was reverted pending a proven safe
onward action. Local original-media results:
`.codex-scratch/map3-prisoner-vi-prep-south/run-b3t31oaz/result.json`
(log SHA-256 `67f692c264ff67976424a3aaaad239a3016de1da33c5bb51bcbd654eccdc1c13`),
`.codex-scratch/map3-prisoner-vi-prep-south-safe/run-xnxoxb1h/result.json`
(log SHA-256 `34263582fcce47ece67f721fd65406b73113611ca5499a921991adeab45dfbf7`).

## Ranged line and resource audit

The observed separated T30336 square `(3,3,N)` is diagonal to group37
`(1,5)`. At T30343 the party is `(1,3)` and group37 remains `(1,5)`, but
the original `(1,4)` wall byte10 interrupts that straight line. The later
safe stop `(0,6)` is diagonal to group37 `(1,5)` in the paid-Vi branch; the
unprepared branch puts group37 `(2,6)` in the same row, but `(1,6)` is
adjacent to that worm and the party has only IAIDO HP37. The replay has not
established a source-open, separated straight projectile lane to group37.
ReDMCSB `MENU.C` F0327 and `PROJEXPL.C` F0219 own projectile creation and
advance; Firestaff's PC34 mirrors are
`src/memory/memory_magic_pc34_compat.c` and
`src/memory/memory_projectile_pc34_compat.c`. F0327's initial attack is
bounded by `(power+2)*(4+2*skill)` before native impact and defense. This
initial value is not a guaranteed worm HP loss, and no public-input
projectile hit on group37 was measured. Group37 retains 142+143 active HP,
while the paid Vi leaves IAIDO mana eight and changes its position to
`(1,5)` at the safe stop. A ranged combat plan still needs a measured
straight lane, exact caster skill/mana cost, hit receipt, and safe enemy
reaction; there is no justified projectile trial from the current stop.

## Bounded public adjacent-contact diagnostic

An isolated original-media trial repeated the paid IAIDO power-three Vi at
T30337 and the distance-gated south route to T30368 `(0,6,N)`, HP30/61/48.
Group37 was at `(1,5)`, two active worms HP142/143, with no poison events.
After two native ticks for the movement gate, one public strafe-right moved
the party to source-open `(1,6,N)` at T30371, adjacent to group37. The next
two public idle ticks through T30373 produced no attack, poison, HP loss, or
group HP change; party HP remained 30/61/48 and group37 remained `(1,5)`.
The diagnostic stopped there. It proves the public edge and the short
attack-timing window, not sustained contact survival or a worm kill. Its
temporary controller was restored. Exact original-media result:
`.codex-scratch/map3-prisoner-contact-replay/run-v92de966/result.json`,
exit 1, exact 20-key original profile plus one diagnostic flag, log SHA-256
`c3b4331404f562b004782b6f4f9c1b694b4994825e399214caec9f4c619523a9`.
The original archive checksum was unchanged.

The secondary [DMWeb Ian Clark walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/)
describes point-blank fireballs or poison spells after the prisoner release.
The [Greatstone PC 3.4 map3 page](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_3.html)
provides map context, but its displayed coordinate basis has not been
reconciled with the loaded original runtime. Neither page certifies an
available rune, projectile hit, or safe retreat in this exact party state.

## Bounded public exit from the adjacent worm square

A second isolated original-media trial repeated the paid Vi and T30371
`(1,6,N)` contact edge. Both group36 and group37 source reactions were queued
for T30384. Two public idle ticks through T30373 left HP30/61/48, poison
counts zero, group37 HP142/143, and the movement gate clear. `F0702`
projected east `(2,6)` as `MOVE_OK`, unoccupied, and two squares from the
nearest live group37 at `(1,5)`. One public strafe-right reached `(2,6,N)`
at T30374 with HP30/61/48 and no poison. The diagnostic stopped there; it
does not establish survival after the queued reactions or an onward stair
route. The temporary trial controller was restored. Exact original-media
result `.codex-scratch/map3-prisoner-contact-exit-replay/run-2xobij3y/result.json`,
exit 1, exact 20-key original profile plus one diagnostic flag, log SHA-256
`9bbe537a06e6e939716ac1e655b2dd7de24a11d1e7511c85504726faba8369e3`.
The original archive checksum was unchanged.

## Paid Vi corridor bypass survives the queued worm reaction

The next bounded original-media trial used public IAIDO power-three Vi at
T30337, then the distance-gated south lure to `(0,6,N)` T30368. Live
`F0702` projections and occupancy checks admitted four public east strafes:
`(1,6)` T30371 (one square from group37, HP61), `(2,6)` T30374 (nearest
two), `(3,6)` T30377 (nearest three), and `(4,6)` T30380 (nearest four).
Each destination was source-open and unoccupied. HP remained 30/61/48 and
poison counts remained zero. The queued reactions processed by T30385:
group36 moved `(0,3)` to `(0,4)`, group37 moved `(1,5)` to `(1,6)`, while
the party stayed `(4,6,N)` with HP and poison unchanged through T30386.
This verifies a short public-input bypass that survives the immediate worm
reaction; it does not yet verify the stair or map4. The trial controller
remains uncommitted pending replay of a narrow permanent route. Local
original-media result:
`.codex-scratch/map3-prisoner-two-edge-replay/run-e9kv_ab7/result.json`,
exit 1, exact 20-key original profile plus one diagnostic flag, log SHA-256
`9af9b015c297f0eabea2772b7423daa381e4494bb8b651b4eca4826e14dfde84`.
The original archive checksum was unchanged.

The retained normal-resource controller now pays the same original-flask
IAIDO Vi at the separated T30336 checkpoint and follows only the verified
south/east inputs, checking F0702, occupancy, HP, poison, movement cooldown,
and live group distance before every step. It stops at `(4,6,N)` after the
T30384 queued reaction rather than entering the unverified stair corridor.
Exact replay with the unmodified 20-key original profile reached T30386,
HP30/61/48, IAIDO mana eight, poison counts zero, group36 `(0,4)` and
group37 `(1,6)`. The test exits 1 because the map4 handoff remains open.
Local result `.codex-scratch/map3-prisoner-bypass-final/run-pgsau4ld/result.json`,
profile SHA-256 `96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
log SHA-256 `86c7d9aab9e74188a9a7f1e779fd3e368d7daf0eaa5d03a84e9330974f5bd709`.
The original archive SHA-256 remained
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.

## Original map4 stair handoff

The retained normal-resource controller follows the two source-open east
edges after T30386: public strafe-right reaches `(5,6,N)` T30387 and
`(6,6,N)` T30390, both unoccupied and at least four squares from a live
group. An ordinary right turn reaches `(6,6,E)` T30391. The existing
public route then walks to `(6,7,S)` and its F0702/F0705 source projections
verify the original down stair. The actual forward command at T30396
transitions to map4 `(1,8,W)` at T30397, HP30/61/48, mana27/8/4,
poison zero. The map4 creature census found 12 native groups and all 24
retained original item owners, including Gold, Ra, Teowand, flask and Stars,
passed their assertions. The bounded entry-only diagnostic exited zero.
Exact replay with the unmodified 20-key original profile also passed this
map4 receipt; it stopped later in the map4 riddle prerequisites at T30399
after a source-paid IAIDO Vi raised his HP61 to77. The map5 route remains
unverified. Local final result:
`.codex-scratch/map3-prisoner-map4-final/run-3qdjrz4j/result.json`, exit 1,
profile SHA-256 `96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
log SHA-256 `9b8828d58c692bf33076d56041685a2da95b047a4713da2e7b9bf2dee6bc0bd7`.
The original archive SHA-256 remained
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.

## First normal-resource map4 riddle prerequisite

The new map4 entry carries IAIDO mana eight. At T30398 the existing
public WUUF Lo Vi pays mana four to zero and heals IAIDO HP61 to77.
The next public IAIDO spell chooses power two under F0399's learned
Healing and rune-cost gate, paying six mana (eight to two), and the
original flask potion heals IAIDO HP77 to97 at T30399. The older map4
test expected a fixed four-mana spend and stopped before the second
drink. Its assertion now computes the source power and rune debit, with
the flask ownership and HP checks unchanged. Exact unmodified 20-key
original-media replay passes both potions and counts 25 carried item
lifetimes. The next frontier is a source C07 T+1 shortcut assertion at
T30432, party map3 `(6,12,N)`, HP30/97/48; Bow/Mirror and map5 remain
unverified. Local result:
`.codex-scratch/map4-riddle-first-retry/run-3ivyybg_/result.json`, exit 1,
profile SHA-256 `96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
log SHA-256 `6f7884adf8d704ac70d4caa849784fec9b54b75b9a8b95128003aeb5929e3010`.
The original archive checksum was unchanged. Plain-HTTP
[DMWeb Level 5 context](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/)
mentions the stair button shortcut and subsequent Treasure Stores;
[Greatstone PC 3.4 map4](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_4.html)
provides secondary map context. The live original source sensor and
movement receipt remain authoritative for this failure.

## Map4 button540 native ornament click

The T30431 shortcut assertion was a test pointer-coordinate defect. The
controller clicked the Hall mirror's fixed D1C box, global ornament 43,
while the wall at map3 `(6,11)` has ordinal 11, global ornament 7. Original
PC34 F0791 layout resolves that ornament to viewport `(105,63)`, size
`12x28`. The public click uses its center plus the viewport Y offset 33.
ReDMCSB DUNVIEW.C F0107/F0791 provides the material rectangle;
CLIKVIEW.C F0377 uses its C05 hit bounds before F0372/F0275 process the
empty-hand wall sensor. The first diagnostic click at the Hall-mirror
center advanced T30431 to T30432 but queued no event. The native center
click queued exactly one C07 square-state event for map3 `(5,12)`, cell 0,
aux `7/0`, due T30432; the existing T+1 assertion then passed with the
original sensor and fake-wall bytes unchanged.

The corrected test-only pointer calculation passed an exact replay with
the unmodified 20-key original-media profile. The campaign continued
through the map4 Bow/Mirror and riddle route into map5. Its next frontier
is the northern grave Coin127/second Iron176 step at T31580, map5
`(17,18,S)`, HP `44/72/48`: that test also uses the fixed Hall-mirror
box for a different ornament, and its click assertion fails. This is not
a map6 receipt. The completed private result is
`.codex-scratch/map4-button540-clean/run-fg_7pb0b/result.json`, exit 1,
profile SHA-256 `96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
log SHA-256 `a7741f2bb49a009dd6d2e83898f8ecfb3efe1ebbfa1fbf0a5cd4990961d608d5`.
The archive SHA-256 stayed
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.

## Map5 north grave crack and second Iron key

The next source-owned click at T31580 was likewise aimed at the fixed
Hall-mirror box by the test controller. At original map5 `(17,18,S)`, the
front crack is map5 `(17,19)`, ornament ordinal 3, global ornament 11.
Its PC34 F0791 layout zone is viewport `(101,92)`, size `22x28`.
The authentic GoldCoin127 Thing282D, already carried from the map4 riddle,
was submitted by public pointer input at that native zone. Original
OnceOnly sensor164 consumed it, its C07 event opened fakewall `(20,16)`,
and the party picked up and stowed the unique second Iron176 Thing282F.
The unchanged source owner checks passed at T31603. This changes only
controller pointer coordinates; no engine or record state is written.

The completed exact 20-key original-media replay next stopped in the
southern grave at T31677, map5 `(15,22,E)`, HP `44/88/48`: the existing
ordinary REST prerequisite rejected its closed Door72 state. This is not
a map6 claim. Private result:
`.codex-scratch/map5-crack-native/run-pyps2juf/result.json`, exit 1,
profile SHA-256 `96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
log SHA-256 `28955623b79322ff74c458e21f27d3f93ab35b0b9074281ab6179592ce7021b6`.
The archive SHA-256 remained
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.

## Southern grave REST resource frontier

The exact normal-resource profile reaches map5 Door72's west approach
`(15,22,E)` at T31677 with one ordinary movement command still queued.
A direct REST command is therefore ignored. A reversible public-input
trial settled that command and reached T31683 with HP `44/88/48`, mana
`9/10/3` (22 total), nearest live group three tiles away, and no living
caster able to pay the 11-mana Des Ven. The existing safety gate correctly
stopped before REST or Eye contact. The completed trial log SHA-256 is
`8276dfb662c577a034f33e4c87a43f99ecaa53fd12b7add9969b5d198443d35f`.

A second reversible allocation trial omitted IAIDO's earlier public Vi
at T31631, preserving his 14 mana and leaving HP72. The route bypassed
REST, opened Door72, but reached the first AND button at T31675 with HP
`30/56/3`; the fixed Hall-mirror click there did not produce its C06
bit event. This resource allocation was unsafe and was reverted. Its log
SHA-256 is
`8aa45c5d7ab83f54433c7f2ebc7b916b1b01cd67a33ed9e26d2e19e086b9327e`.

A third public-input trial tested the earlier separated square `(21,16)`
at T31603, six tiles from Skeleton44. With genuine REST and original
food `-859/-794/-644`, 16 native ticks restored only one total mana
(`8/14/2` to `9/14/2`) while the Skeleton closed to four tiles. It did
not fund a 42-mana recovery. The trial stopped at T31619 and was
reverted; log SHA-256
`16422480dec6c8a96c0807fc93a9df45099f976365a6fc6d03f4a4cec315ae72`.
All three runs used the unmodified 20-key original profile and archive;
none changed a source record or became a campaign controller path.

## Original floor-food census and blocked diversions

A read-only original-media census at T31603, map5 `(21,16)`, found ten
single-owner edible floor Things across map4 and map5. The nearest
promising earlier rations were map5 `(13,12)` ThingE8F4, Drumstick
icon174/nutrition990; map5 `(22,23)` ThingE842, Drumstick 990 near the
southern Eye room; and map4 `(11,8)` ThingE880, Drumstick 990. The
Greatstone plain-HTTP map5 food coordinates match runtime map4, one
level above its page index, so live source coordinates are used here.
The private census log SHA-256 is
`3dae01b5a7263f3fe9be8e005ae31a8242b6abdb8b067791fcd7dd59351f6696`.

Two reversible public-input diversions were rejected before moving.
From map5 `(14,20,E)` at T31548, F0702/group-aware `dm1rr_one` found no
route to E8F4 `(13,12)` before Door73; source item ownership/nutrition
were confirmed. Log SHA-256:
`4a997b5331d357b111d842ab845c21d4bed43bec4a25807ebc309f52a017feec`.
From map4 `(12,12,S)` at T30637, the same source planner found no route
to E880 `(11,8)` from the Treasure Stores corridor; the ration again
had one original owner and nutrition990. Log SHA-256:
`d5215ff4ff534b4f839912a83690c8a911ff736fe42ef31625eebdd7ff5d19c5`.
No ration was picked up or fed in either trial, and both controller
branches were reverted. The original archive and unmodified 20-key
profile were used throughout. The southern grave resource frontier
therefore remains open.

A focused authenticated PC34 native-boot regression now checks the nearby
E842 Drumstick (icon174, nutrition990) without campaign movement. The
original map5 tiles `(21,22)`, `(21,23)`, and `(21,24)` form a wall
column, so the Eye corridor has no direct western approach. A northward
static route reaches Iron lock sensor202 at `(15,14)`; the first two
owned Iron keys can open buttonless Doors75 and 76 through sensors202
and 172. The eastern food entrance at `(23,23)` is **fake wall** `0xc0`,
closed under source CLIKMENU.C collision (OPEN and IMAGINARY bits
are both clear). The earlier description of this tile as a teleporter
and the resulting two-door food-route inference were incorrect.

Static graph cases leave every other initial door and fake wall shut:
none of the seven cases with Door75, Door76, or fake wall `(23,23)`
closed reaches E842. Only the hypothetical case with all three open
reaches the food. Original sensor196 at `(24,20)` has type2/HOLD and
targets that fake wall; sensor376 on `(22,22)` also targets it. This
regression proves the initial topology and actuator ownership, not a
public-input method to open the wall, eat the food, return to Door72,
or survive the Eye. The pre-Eye food detour remains unverified.
Local original-media log SHA-256:
`54acc6e71b7b93bfa6fc0a06b915c8bbd28e8b8985dc37f29f3c2f38c11f3319`.

A separate short original-media fixture recruited one original Hall
champion, then placed a test-only party approach at `(24,21)`. Ordinary
UP onto sensor196 `(24,20)` changed fake wall `(23,23)` from `0xc0` to
`0xc4`; ordinary DOWN off the sensor returned it to `0xc0`. The loaded
sensor's source F0276 C002 rule ignores an added object or projectile,
so dropping or throwing a weight cannot hold it. The same rule accepts
a creature entering and clears on departure. From a second test-only
pose **inside** the food chamber `(22,23)`, an ordinary rendered click
on wall sensor376 changed the wall `0xc0→0xc4`; ordinary eastward
movement crossed it and left it open. Sensor376 is a SET exit reachable
from the chamber side. These fixture poses do not establish a legal
campaign ingress, creature lure, food pickup, or Eye survival.
Fixture log SHA-256:
`c83f84de685a1389432d19c4a1a7121f29b35d203504cfbfec9792a49cdcc30b`.

A read-only native-boot group census located live Eye43 at `(18,22)`
and Skeleton44 at `(18,17)`; no group began in the eastern pad corridor.
On the initial map5 tile graph, Skeleton44 can connect to pad `(24,20)`
only with Doors73, 75, and 76 open; Eye43 needs Doors72, 75, and 76.
These are geometric possibilities, not observed full AI paths. ReDMCSB
MOVESENS.C F0276 C002 permits a creature to hold sensor196, so a native
creature lure is the remaining plausible public-input ingress. Its
full traversal, combat cost, and timing have not been verified. Sensor376's
Thing handle `0x8d78` places the clickable ornament on the south face
of wall `(22,22)`, accessible from the food square inside the chamber.
It is a wall-click SET actuator, not a throwable or persistent weight
trigger. Census log SHA-256:
`e93ea8f2f51fa0d60f5aacb4c0d2dbbb2b8172b55924335219963bca28d7e3c1`.
The bounded pinned-PCRECOMP original FIRES decode of the map-backed
F0275 wall-click candidate and its type-1 HOLD rejection is recorded in
`docs/reference/pcrecomp_dm1_pc34_original_probe.md`; it does not bind
F0276 or demonstrate a live creature lure.

A bounded original-media Skeleton44 fixture now verifies two separate
native AI effects. It recruits one original Hall champion, places the
party at a test-only map4 stair approach, then uses ordinary stair input
to enter map5 and initialize active creature AI. After a second
test-only local approach pose, ordinary movement and the visible Door73
button opened that door; Skeleton44 moved from its original chamber
onto the door square `(16,17)` at T216 with the champion at HP47. For a
sensor-specific check, the fixture explicitly relocates the **same
original** C04 group to `(24,21)` through test-only F0267 and restarts
its AI through F0180. An ordinary party step to `(24,19)` then led its
native AI onto sensor196 `(24,20)` at T226; the due source tick T227
opened fake wall `(23,23)` from `0xc0` to `0xc4`. This proves the live
creature sensor path and a short public lure to the chamber door threshold.
The long traversal between these positions was **not** played, and no
Iron keys, food, HP, or RNG were installed. A continuous source-paid
route and safe food pickup remain unverified. Fixture log SHA-256:
`cd1c67ebfe346d07bc345f82b24ff24cfb21db59248f90e847908e2ef09f8b9e`.

A stricter fixture used only one test-only starting pose at the map4
stair `(5,25,E)`. Public input descended to map5 `(6,20,E)` and walked
east to `(12,20,E)`. Original Door68 at `(13,20)` remained closed,
buttonless, and nondestructible; an ordinary forward input could not
cross it. The party remained at HP47 at T219. Source counter135 needs
the recovered Riddle Room items before it can SET this door, so this
short one-champion setup cannot reach Door73 or Skeleton44 without
playing that prerequisite. This is a route prerequisite, not a proof
that the full campaign cannot lure the Skeleton. Log SHA-256:
`7386c5d01af23f315c307ba2fb014d02b3579b4e4cb28bc226f5e1f338d5a4dc`.

In a separate Door73 fixture with a second test-only local pose,
Skeleton44 entered the door square `(16,17)` at T216. The party then
used an ordinary immediate north sidestep from `(15,17)` to `(15,16)`;
over the next 64 native ticks, Skeleton44 returned inside the room and
never occupied western corridor `(15,17)`. This bounds that specific
lure timing and direction only. Its temporary assertion was removed;
diagnostic log SHA-256:
`20bc119641dc1f5737bf706371a5fb119e5b2de37b1477bb3f23acbaff2257b3`.

## Earlier map3 food and mandatory Iron locks

Greatstone's plain-HTTP map4 listing suggests a further Drumstick at
runtime map3 `(12,21)`. Original-media read-only checks identify it as
Thing6877, icon174, nutrition990, with exactly one floor owner; the other
floor Thing68AE is nonfood. From the verified west-food checkpoint
`(6,18,N)` at T26366, F0702/group-aware `dm1m3_walk_one` returns no
source-open path. The earlier east-side waypoint `(10,18,N)` at T26333
likewise returns no path, nearest live group distance four. Both
controller probes were reverted without moving or touching Thing6877.
Their private log SHA-256 values are respectively
`d93ac8fdf7026b1f8cadb76d2be996307d63e7e934e1e86c93f84d229af1bed5`
and `e0f45a142051ad0d1ece5b04102541e0b7f2b91af2290c6e90b7362be575b649`.

The southern grave third Iron282E is required by the current source
route. Original map5 once-only Iron176 sensors202, 172 and 264 each
consume one different key lifetime: Iron2911, Iron282F and Iron282E.
The last owns Door99 toward `(25,12)`. Skipping the southern key would
leave that original door locked; no alternate source-open passage has
been demonstrated. All quoted replays used the exact 20-key normal
profile, which does not set `FIRESTAFF_TEST_DM1_MANA_ASSIST` or any
resource-assist flag. The helper is inert under this profile; no
assisted current-mana write occurred.

A bounded original-media route audit opened Door72 through its ordinary
visible button, then stopped at T31687 with HP `44/88/48`. With
live groups ignored, the source F0702/F0704 planner found no path from
`(15,22,E)` to either the third Iron floor square `(21,21)` or the far
side of Door99 `(25,12)` while the C07 gate at `(20,21)` remained closed
(`c0`). This rules out a currently source-open terrain detour around the
southern AND gate from that entry state; it does not prove a safe Eye
fight or third-key acquisition. The audit-only controller branch was
reverted. The exact normal-resource profile plus one audit selector
(profile SHA-256 `aa1603aad5ce3a4c0d26bf38652a686254556d9707f3898ee7ed1eecc9c6768f`)
exited 0, and the original archive SHA-256 remained
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.
Local log SHA-256:
`8e1d212263d9aaad50d65148c9527e556c031f137a9483d6b716f26cbda10852`.

## Bounded unassisted southern Eye movement

A reversible exact-profile trial settled the one pending source movement
before Door72 and retained the already paid IAIDO Vi. At T31683 the
party stood at map5 `(15,22,E)` with HP `44/88/48`, mana `9/10/3` and
no caster able to pay Des Ven 11. The ordinary no-REST branch opened
Door72 by T31687. Subsequent public, F0702/group-aware movement toward
first wall button170 reached `(19,20,W)` at T31708, but live Eye and
projectile phases reduced HP to `34/82/11`. WUUF fell below the trial's
24 HP safety threshold before a sustainable button route could be
established. The existing fixed Hall-mirror click at button170 also
failed its C06 bit-event assertion; a native button hitbox is a separate
future controller issue and cannot solve the measured health loss.
The trial was reverted without an Iron282E claim. Original profile and
media hashes were unchanged; private log SHA-256:
`ff8556810fccb38c24806470090af2db7e7e0bb974d1adfa8cdce5dc88b52239`.

## Southern Eye formation and paid Vi trials

Two reversible F0070/public-input formation trials used the original
normal-resource profile and retained the 24 HP safety stop. Moving WUUF
to the rear and CHANI to exposed relative cell0 shifted the Eye's heavy
response from WUUF to CHANI. The native F0791 layout for button170's
front wall `(18,20)` was viewport `(105,63)`, size `12x28`, ordinal13,
global ornament7. Its public click produced the real first C06 AND bit,
but CHANI fell to HP6 at T31709. Log SHA-256:
`1078b3a35ab33d00f6899f04b156552d73b745a5af0ed450552929024173678e`.

Putting the 88-HP IAIDO in exposed cell0 and both other champions behind
him allowed both genuine wall buttons170 and169 to register C06 bits;
button169 had the same F0791 layout zone at wall `(20,22)`. Their AND
C07 opened the passage, but the public route toward Iron282E stopped at
T31762 with HP `20/42/38`, CHANI below the 24 HP gate. Log SHA-256:
`4227a49922b49ed5ed6969ec6fd5f90da3411598c675e433ff11bcfaddd6c603`.

A third trial added an authentic IAIDO Vi preparation at the separated
Door72 approach T31683. Although mana was 10, the helper's actual
learned-spell gate selected Lo Vi power1, paying four mana to six and
healing CHANI HP44 to55 at T31716. Original flask ownership and public
rune/mouth inputs passed the helper's checks. Both AND buttons and C07
again passed, but WUUF dropped to HP13 during the key approach at
T31843; log SHA-256:
`5a782eb204cd2bca2f4031c64153826e5d6129a3ca4f3b96593ce2b28c6cd46a`.
The power3 healing hypothesis was disproved. All trial controller edits
were reverted. The native button hitboxes are proven, but neither a safe
third-key pickup nor a sustainable Eye bypass has been demonstrated.

## Early paid Des Ven trial

An exact-profile early Des Ven trial withheld IAIDO's four-mana Lo Vi
recovery, leaving 14 mana before the south door. At T31657 `(16,22,E)`,
ordinary rune input paid 11 mana (14 to 3) against the aligned live
Eye43. Source F0412 predicted and observed `Water1 accepted0 failure0`:
the learned-spell gate rejected the cast, no C14 projectile was created,
and Eye43 remained at 81 HP. The existing safety gate stopped the route
at T31663 `(18,22,E)` with HP `24/54/0`. Thus IAIDO's extra mana cannot
turn this low-skill Des Ven attempt into a safe attack. The exact
unmodified 20-key profile SHA-256 was
`96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`;
original archive SHA-256 remained
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.
The trial exited 1, all trial code was reverted, and the local log
SHA-256 is
`88a311b4f8ec6291042f21a179e46a4b7f0848e4cfce270914528728d505d023`.

## Southern exit topology

A final bounded CALM diagnostic checked the target owner and subsequent
behavior. At T31696, the champion-facing front square `(19,22)` held
Eye43 as its source group owner. IAIDO had Influence3, giving CALM a fright
range of 10. Its cloned pre-click RNG draw was 0, but that projection did
not account for RNG consumed by the public action UI and cannot identify
the native F0401 roll. The public click was accepted, but behavior
remained 7 (APPROACH), party HP was `44/88/48`, and no flee was claimed.
The later native F0401 instrumentation below established resistance 10,
correcting the earlier projection's resistance 1. The
diagnostic-only REST skip and trace code were reverted. Profile SHA-256
`96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
unchanged original archive SHA-256
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`,
local log SHA-256
`1485731b0df96ce11c1c1a98d67adce4f9dd83062cc81e4f6d83f971bd85840b`.


A follow-up exact-profile CALM diagnostic checked the original Eye43's
native behavior field after the public Teowand action. At T31696, CALM
input succeeded without advancing the tick, but the Eye's behavior stayed
7 (APPROACH), not 5 (FLEE). Through eight bounded native ticks, it
remained at `(19,22)` with 81 HP; behavior stayed 7 through T31702 and
changed to 6 (ATTACK) at T31703. Party HP remained `44/88/48`. This
confirms that the observed CALM did not induce a fleeing phase; the
read-only diagnostic does not identify whether the fear RNG resisted or
the target handoff failed. The trial skipped the REST prerequisite only
to reach this bounded observation; its controller edits were reverted.
Exact-profile SHA-256 `96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
unchanged archive SHA-256
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`,
local log SHA-256
`4e8803e44316182f2bb63c54cf4eb27515feaec0c7c0aedbf37a9b672971e744`.


An original-media Teowand CALM diagnostic used public inventory input to
equip IAIDO's genuinely owned Thing143D and the exact normal-resource
20-key profile. At T31696, party `(18,22,E)` and HP `44/88/48`, the
adjacent Eye43 occupied `(19,22)` with 81 HP. The real action menu exposed
G0489 action37 CALM. Its public click succeeded and set IAIDO's action
cooldown to nine, but did not advance `gameTick`. Eight bounded native idle
ticks through T31704 left Eye43 at `(19,22)` with 81 HP and party HP
`44/88/48`; no flee or passage was observed. This diagnostic skipped the
existing REST prerequisite and stopped before the first AND button, so it
does not establish a safe campaign route. Trial code was reverted. Profile
SHA-256 `96416752be2ec49db607053a763b912f354d174987e9cf28433c7f4b0a041599`,
unchanged original archive SHA-256
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`,
local log SHA-256
`4dfb0d73c5ef96bb5ad49e0df8f108cdcc0fe26b9cc0905f437912b37802d0e7`.



The original PC34 normal-resource profile's map5 checkpoint at T31603 was
used for a read-only F0702 projection from the southern button alcove
`(20,23,W)`. Forward alone was admitted, to `(19,23,W)`. Right, backward,
and left each returned the wall result. Source tile bytes are `20` at
`(19,23)` and `(20,23)`, `10` at `(20,22)` and `(20,24)`, and `00` at
`(21,23)`. Thus an Eye occupying `(19,23)` blocks the only ordinary exit;
the route must change the live Eye position or defeat it. This topology
observation did not move the party or advance the campaign. The completed
local receipt is `.codex-scratch/map5-exit-topology`, with the original
20-key profile and unchanged original archive hash.

## Reverse southern button order trial

A reversible controller trial selected button169 before button170 with
IAIDO in the exposed front cell and the same original 20-key resource
profile. Door72 opened through public input. The first button's F0791
rectangle was `(105,63)`, size `12x28`; its C06 bit registered at T31748.
Two subsequent public Katana actions reduced Eye43 from 81 to 55 HP.
At T31786 the party was still at `(20,23,W)` with HP `34/13/38`.
The 24/40/24 safety gate stopped the route before button170 or the third
Iron key. Reversing the button order therefore did not establish a safe
Eye bypass. The run exited 1, preserved the original archive hash, and
has local log SHA-256
`5d3117c5f3b6953bca1980c862ebc5645999cf823e1aa117c790de013cd1ab69`
in `.codex-scratch/map5-eye-reverse-buttons-resumed`. Trial controller
changes were reverted.

## Second native CALM attempt at the southern Eye

A bounded original-media replay equipped IAIDO's owned Teowand in the right
hand through public inventory input at `(18,22,E)`. The trial skipped the
normal REST prerequisite solely to observe the live adjacent Eye43 and used
one extra diagnostic profile flag. Native F0401 logged the actual fear rolls:
at T31694, draw 9 against resistance 10; after the native action cooldown,
at T31704, draw 6 against resistance 10. Both public CALM clicks were
accepted and each set cooldown to nine, but both rolls were resisted. Eye43
remained at `(19,22)` with 81 HP. Its behavior changed from APPROACH (7) to
ATTACK (6) by T31704, without a fleeing phase. At T31710 party HP reached
`32/72/1`, breaching the `24/40/24` safety gate. No safe passage or third
Iron key pickup resulted. The earlier cloned pre-click RNG draws did not
represent the native F0401 rolls, so the actual rolls above govern this
conclusion. All trial controller and read-only engine instrumentation was
reverted. The run exited 1; the original archive remained unchanged. Local
receipt: `.codex-scratch/map5-eye-second-calm/run-v72q5du4`, profile SHA-256
`ac25a3937468dafc7c4d45899659f6f5a46803bd69c42433f124a19e2488b411`,
archive SHA-256
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`,
log SHA-256
`eb9d1df1981fb9e6a97c1db1965fe23bc6d61a5ce865c4287b814e6ae20d78f2`.
With IAIDO's Influence3, CALM's F0401 range is exactly 10; its possible
draws are 0 through 9. Native resistance 10 therefore makes this Teowand
CALM action incapable of frightening Eye43 in the observed state.

A read-only original-media ownership scan at the verified northern grave
checkpoint located the sole Staff of Claws (weapon subtype 4, index 83,
base Thing `0x1453`) on the floor at map4 `(28,3)`, with exactly one
owner. None of the three champions carried it. G0489 action set 8 is the
only PC34 set exposing CONFUSE (action 22); G0237 maps that set to Staff
of Claws. CONFUSE has a higher F0401 base range than CALM, but this scan
does not establish a safe public route back to that map4 floor square or
a successful native CONFUSE against Eye43. The diagnostic exited before
the southern Eye route, and its temporary code was reverted. Original
archive hash remained
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.
Receipt `.codex-scratch/claws-owner/run-skp2c3qi`, log SHA-256
`c4fe0e03e27aa93eac95f6228c65153d3c3be9e34608e5af70340748047fc2c0`.

A separate original-media route projection stopped at the map4 Door60 exit
before descending to map5. From the actual party position `(3,25,E)` at
T31428, the current source F0702 geometry and live group occupancy did not
admit a route to Staff of Claws at `(28,3,N)`. Party HP was `44/72/48`.
No movement toward the staff, pickup, or CONFUSE was attempted. This rules
out a direct return through the currently open route at that checkpoint;
it does not rule out an earlier detour or a changed door state. Diagnostic
code was reverted, and the original archive remained unchanged. Receipt
`.codex-scratch/claws-route/run-bi1g5cjm`, log SHA-256
`d66120cb2ce5e546ebb04ca3d6c2ba48117fe1a9b870db541cd89faea0aa643e`.

Earlier read-only source F0702 projections also found no admitted path to
the Staff of Claws floor `(28,3,N)` at four original-media map4 checkpoints:
entry `(1,8,W)` T30397 HP `30/61/48`; after Bow/Mirror `(4,22,E)` T30722
HP `30/65/48`; after Door44/Couatl `(4,22,E)` T31242 HP `44/71/48`;
and after BlueGem `(3,27,N)` T31291 HP `44/71/48`. These checks include
the live groups and current doors, and did not move the party. They do not
prove the staff inaccessible through other maps or newly opened sensors.
The normal replay proceeded to its existing southern REST stop at T31677;
no CONFUSE attempt was made. Temporary probes were reverted; original
archive hash remained unchanged. Receipt `.codex-scratch/claws-early/run-_bhhsdo6`,
log SHA-256
`6b01d0fb80aa48d1d9750effc77ac2a17b8a0bbea3c5dec42cebacdf0e8ca783`.

A corrected bounded replay waited for the existing source queue drain at
Door72 before the inventory action. At `(15,22,E)` T31683, queue count was
zero, IAIDO owned Teowand `0x543d` in slot 25, Katana `0x9406` in the
action hand, mana 10, and Teowand charges 15. Public inventory input
equipped the Teowand; its genuine G0489 action menu exposed SPELLSHIELD.
The public action at T31684 paid four mana and one charge, adding eight
native party spell-defense points. The Katana was restored through public
inventory input. Party HP remained `44/88/48` through T31709. The route
reached the first wall170 button, but its C06TOGGLE assertion failed at
T31709 with Eye43 at `(19,23)`; no second button or third Iron key was
claimed. This establishes that the shield is usable from the settled
pre-door state, while its protective value against an Eye attack remains
unmeasured. As before, only this diagnostic skipped the normal REST
prerequisite. Trial code was reverted, and the original archive remained
unchanged. Receipt `.codex-scratch/eye-shield/run-dbmrtxn2`, log SHA-256
`a495ff79824fab4f20c49fa9dc1ca724040cbd7d611cfdd30f490c636dd25d4d`.

The first-button failure was a route-controller click-box error. Its
generic D1C mirror-ornament rectangle accepted input but queued no C06
event: at T31709 sensor166 stayed 3, raw `0x0185`, with expected mask 2.
Using the rendered original F0791 layout for wall170 selected viewport
`(105,63)` size `12x28`, ordinal 13, global ornament 7. The public click
then queued exactly one source C06 event, and the next native phase changed
sensor166 from 3 to 2 with raw `0x0105`. This source-zone correction is
retained in the test controller. In the paid SPELLSHIELD diagnostic, the
party then continued toward button169 but stopped at T31809 with HP
`21/0/27`; no second button or third Iron key was claimed. Eight shield
defense points did not make that particular Eye route safe. The shield
diagnostic and event trace were reverted, and the original archive remained
unchanged. Receipt `.codex-scratch/eye-shield/run-um_qx5wc`, log SHA-256
`a2b5020aa96cc20e8a43a73460732d265370ffff6e45498cc84b9b8781cd2f5e`.

A follow-up bounded replay traced the next native obstruction with the
same paid SPELLSHIELD. After wall170 registered, the party sought the
second button stand `(20,23,N)`. Eye43 alternated between `(19,23)` and
the required `(20,23)` stand, while the route controller repeatedly walked
its eight-square western lure ring. At T31783 the party was `(19,23,W)`,
Eye43 held `(20,23)`, and HP was `43/81/48`. The next native movement-gate
wait took party HP to `31/25/31` at T31785, below the `24/40/24` safety
floor. The diagnostic stopped there, before the later death observed in
the unbounded shield trial. No second button registered. This identifies
nonprogress in the live Eye lure as the immediate route failure: circling
west does not free the southern stand long enough to reach it. The exact
damage source within that gate was not isolated. Diagnostic trace and
shield controller changes were reverted. Original archive unchanged.
Receipt `.codex-scratch/eye-shield/run-xw2_49d0`, log SHA-256
`3ac4c770704541f611b2676e712ba68edfa2a2bf6a9b458a053161413d7cb98c`.

A genuinely different public-input lure advanced the original-media
route. After wall170's verified C06 toggle, the party retreated to
`(17,21,W)` while Eye43 occupied the southern `(19,23)/(20,23)` choke.
By T31717 the Eye had moved to `(19,22)` with party HP still `44/88/48`.
The fresh source route then reached the second stand `(20,23,W)` at
T31732 with Eye43 at `(18,22)`. Wall169's rendered F0791 button click
at T31735 registered its C06 bit, and AND166 opened the passage.
The retained controller change applies this westward retreat only when
the live Eye occupies the two southern choke squares after the first
button. The subsequent ordinary route toward Iron282E still failed at
T31783 with HP `22/48/0`. Two real Katana actions had damaged Eye43
from 81 to 71 to 66 HP; no third key pickup is claimed. This trial also
used the paid Teowand SPELLSHIELD diagnostic and skipped the existing
REST prerequisite. Those temporary trial controls were reverted. The
original archive remained unchanged. Receipt
`.codex-scratch/eye-far-lure/run-4xf6r8sw`, log SHA-256
`e188f7c7b5e56bfeac0029311cb2790738fa8a61ded1420e9a205a08fbd5d85c`.

Native receipt and C14 inspection identified the fatal post-AND attack.
Eye43 launched a creature-owned Lightning Bolt (projectile subtype
`0x82`, runtime C14 slot 0) west from `(19,21)` at T31780. It occupied
`(19,21)` before T31781 and `(18,21)` before T31782 while the party
stood `(18,21)`. The T31782 impact reduced party HP from `44/68/48` to
`22/48/0` by T31783. WUUF's native damage receipt recorded 32 terminal
damage from HP26 to 0; its generic damage receipt does not itself retain
the projectile owner. The preceding C14 and Eye launch receipt identify
that owner. This run stopped at the original HP floor. Receipt
`.codex-scratch/eye-damage/run-3206c9xi`, log SHA-256
`3b9ad16a608077907ebcfedacf9c9b607ca26a004586e03a3fd9b3ef0bed07cb`.

A bounded public dodge trial used F0702 to strafe out of that westward
lightning lane from `(18,21,E)` to `(18,22,E)` at T31781, preserving party
HP `44/67/48` at T31782. A second Eye Lightning Bolt was launched south
at T31805; the same source-projected perpendicular rule strafed from
`(19,22,N)` to `(18,22,N)` at T31806 and again avoided its impact.
Eye43 fell to 43 HP through genuine Katana actions, but IAIDO's HP later
fell to 37 at T31837, below the 40 HP gate. No third Iron key was picked
up. The retained controller change checks only a live Eye-owned Lightning
Bolt already traveling toward the party, requires a free F0702-approved
perpendicular square, and stops when the HP floor fails. Temporary shield
and receipt instrumentation was reverted. Original archive unchanged.
Receipt `.codex-scratch/eye-dodge/run-7kkwjatx`, log SHA-256
`1273ad65f4addb8155f5eb888ceb4c95bc2ba0bed0639cf9b3b1ba07806a2f08`.

Read-only action snapshots identified IAIDO's later HP loss as source F0325
stamina underflow on the Katana action, rather than a cooldown attack.
Pre-southern-door stamina was only 57/812, with food at -802. In the paid
shield replay, action25 at T31751 spent stamina 30→0 and HP84→83; at
T31772 it began at stamina0 and HP83→68; at T31835 it began at stamina2
and HP50→37. F0325 clamps stamina at zero and subtracts half the deficit
from HP. The diagnostic confirmed each loss on its public action tick.
Temporary tracing was reverted. Original archive unchanged. Receipt
`.codex-scratch/eye-stamina/run-9eevie6v`, log SHA-256
`a5ec3a7ab654749df56b13ff0a27f3bb6dce39e73a10407ca8fad4161b1910e3`.

A bounded source-paid recovery trial waited through ordinary native ticks
before further Eye43 Katana actions, while keeping live projectile dodges
and the 24/40/24 HP floor. With the stamina gate at 32 and 512 bounded
key-route decisions, subsequent Katana actions began at stamina 44, 36,
36, 33 and 33 and caused no immediate self-damage. One genuine Des Ven
reduced Eye43 from 70 to 39 HP; Katana strikes eventually reduced it to
7 HP. IAIDO later fell to HP34 at T32123 and the route stopped before a
third-key pickup. The cause of that later HP decline was not isolated by
this trial. The retained controller waits for at least 33 stamina before
an Eye Katana action and gives the post-AND key approach a 512-decision
bound; it does not modify stamina or HP. Shield/REST diagnostic controls
were reverted. Original archive unchanged. Receipt
`.codex-scratch/eye-stamina-recover/run-lw3p96om`, log SHA-256
`21b14c3c8a9e7f776c5b8740e6467952e1fe0284f54b2a0c25a60844a5e6eee6`.

Later native combat receipts isolated the T32123 IAIDO loss: Eye43 moved
from `(19,21)` to `(19,22)` and dealt 12 melee damage, taking IAIDO from
HP46 to HP34. Thus the previous trial's final decline was a real Eye
attack. Receipt `.codex-scratch/eye-late/run-mbkpz53x`, log SHA-256
`98dffb935e7e5b908892585571f2e1e9ba112a064aa82f7ddce57f700a9bd027`.

A separate diagnostic used ordinary movement to retreat west to `(17,23)`
when Eye43 had 7 HP. IAIDO had zero stamina at T32095. Through 33 native
idle ticks, the Eye moved from `(19,21)` to `(19,23)`, while IAIDO still
had zero stamina and the party remained at HP44/44/48 through T32127.
The next tick failed the live-party gate at T32128 with CHANI at HP0;
the damage producer for that last tick was not isolated. The third key
was not obtained. This does not establish a safe waiting route. The
diagnostic controller changes were reverted. Original archive unchanged.
Receipt `.codex-scratch/eye-retreat/run-cinwivy8`, log SHA-256
`1ad094c38304a4138e5b0faa0274d851bf74ab19dc109a6a6910a52f2cb4c5f9`.
