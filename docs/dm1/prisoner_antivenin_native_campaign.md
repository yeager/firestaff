# PC34 prisoner contact and antivenin

Historical 2026-12-07 original-media route evidence using ordinary compact
M11. References to original source functions and native object ownership
below do not establish physical EVENT/C4 backend coverage. Physical native
F0323 cancellation and a fresh current-source campaign remain open; see
[TODO-dm1](../../TODO-dm1.md).

The original-data continuation passes the native prisoner release and takes
real sight contact from `(0,4,S)` without trying to walk through the Worm at
`(0,5)`. An empty floor beyond that occupied neck is visited only when the
read-only planner finds a real route. The existing ATTACK/APPROACH contact
predicate and all physical creature blockers remain active.

Ordinary Vi mouth input restores IAIDO from HP11 to34 at T26097. WUUF has
12 mana, Healing skill3 and the original empty flask in inventory slot11.
Actual inventory swaps equip that flask. Real Lo/Vi/Bro pointer inputs pay
1+3+7 mana and produce native potion10, power52, at T26098. Original action
hand and flask owners are restored through inventory input; no cooldown or
resource state is supplied by the test.

After actual Worm34 ATTACK sight contact at T26128, IAIDO drinks the prepared
antivenin through the inventory mouth. The existing compact-queue F0323 path
cancels both of his C75 chains. HP33 is unchanged; other recipients' poison
counts, tick and RNG are preserved. The same original flask becomes empty
type20 and returns to WUUF with one owner. The existing poison-event census
checks the result.
This verifies an existing engine feature on original data; it adds no engine
code or missing-function claim against ReDMCSB.

Source: MENU.C:44-49,72 and F0399/F0411/F0412 own the rune costs and spell;
PANEL.C F0349:1872-1873 calls CHAMPION.C F0323:1970-1988 for source-defined
unpoisoning.

## Preceding ring frontier

The living-Worm lure reaches the northern six-cell ring. The run exits1 at
T26689, map3 `(10,8,S)`, HP53/37/40, with all three poison counts zero.
Worm33 occupies `(9,8)` and Worm34 `(10,9)`, blocking both adjacent ring
choices. The controller rejects passage rather than crossing either live
group. Worm36 is at `(6,6)`. Continue bounded real movement/wait/replanning
from this observed frontier, preserving the four released groups and native
owners. Map4, the complete campaign and ending remain unverified.

The Release run took 84.24 seconds, with unchanged hashed inputs and no
timeout. Gameplay log SHA-256:
5858c1afb2f62d551dd3781817b7a667cb0436de78140d92eea6b21fbd0124ce.

Local evidence: `.codex-scratch/public-map4-prisoner-antivenin-v125`, including
tested caller, engine bindings, input manifests and complete run. The earlier
read-only v124 probe identifies IAIDO's poison death in the ring at T26858;
it does not establish a movement or waypoint-budget failure. No new sanitizer
campaign is claimed. Original media remains local.

## Current-engine route probes (2026-12-07)

The current M11 binding, including the timed F0446 fields and concurrent wall
material diagnostics, reproduces the same T26689 frontier with unchanged
inputs. The proposed northern retreat is not reachable from `(10,8)`: the
original tiles at `(10,7)` and `(11,8)` are walls, while living groups33/34
occupy `(9,8)` and `(10,9)`. Read-only F0702 planning rejects all proposed
northern destinations; no movement or actor state is installed.

A separate run starts the ring counterclockwise through real input. It
retains HP53/37/40 and no poison but stops earlier, T26673 at `(10,9,S)`,
with group33 at `(10,8)` and group34 at `(9,9)`. Both exits are occupied;
all four released two-Worm groups retain their live native owners. This is
another failed navigation candidate, not an engine failure or map4 pass.
Avoid choosing an empty corner whose onward exit is occupied, and consider
all nearby chasers when deciding whether to wait. Simply reversing the ring
or trying to retreat after entering the pocket does not establish a bypass.

Local receipts are `map4-northern-retreat-v140/bundle-release/RESULT.json`
and `map4-ring-counterclockwise-v141/bundle-release/RESULT.json` under task
scratch. Both Release runs terminate without timeout and preserve hashed
inputs. Original media stays local. These probes are not sanitizer runs.

## Southern-floor continuation (2026-12-07)

The expanded read-only planner reaches the original floor `(6,10)` with
HP53/37/40 and no poison. The first candidate then exhausted its decisions
without advancing GameTime because its fallback goal was the current square;
that controller defect is not a successful wait or bypass.

The corrected candidate spends genuine idle phases when no move is accepted.
After the southern-floor wait, the western route becomes reachable. Actual
movement traverses the
northern entry, returns through Door58 and reaches `(1,6,E)` at T26788 with
HP53/38/40 and no poison. Groups37 at `(2,6)` and36 at `(3,6)` block further
passage; their native two-creature health, floor and AI owners remain intact.

A further candidate observes group37's actual ATTACK contact at T26790 and
retreats through real commands. Its second northern lure stops at T26933,
party `(2,3,E)`, HP53/39/40, no poison, while group37 remains at `(0,5)`.
The selected group's distance remains beyond the controller's two-square
leash limit. This is a new controller frontier, not a native-AI defect or a
map4 pass. Keep actual sight/smell contact through the corner rather than
spending a fixed wait at the disconnected pose.

At the observed orientation, original stairs resolve `(6,8)` downward to map4 `(1,8,W)` and `(7,12)`
downward to map4 `(2,12,S)`; the upward `(30,31)` returns to map2. Read-only
resolution does not prove a reachable approach or a second playable exit.
The direct inventory-slot scan reports no blue/green magical box; it does
not inspect carried chest contents.

Receipts: task `map4-south-live-wait-v145` (112.76 seconds) and
`map4-four-resident-lure-v147` (117.22 seconds). Both Release runs preserve
hashed inputs, finish without timeout and return1 at the remaining route
requirement. The permanent campaign still requires its full native stair,
map4 census and retained-item checks; none of those gates is removed.

## Native map4 entry and current Bow frontier (2026-12-07)

A one-square leash for the fresh group37 contact retains the real chaser
through the first western corner. The next fixed northern waypoint becomes
blocked by another living Worm at `(11,1)`. Checking the actual destination
before each lure step finds a valid stair-corridor route at T27110 from
`(9,1)`, before entering that pocket. Every edge is replanned and executed
through ordinary input; the controller does not complete an unnecessary
lure after a real route opens.

The full permanent stair/census gate passes at T27154, map4 `(1,8,W)`,
HP53/41/40, no poison. It checks all four released living Worms; 12 source
active groups on map4; complete physical/raw/typed links and original
source-slot mappings; exact C37 map-change events; and 26 retained original
items including Gold, Ra, Teowand, flask and Stars. The tested helper is now
copied byte-for-byte into the permanent campaign header.

The same run traverses the actual upper stair shortcut and activates the
original wall button, opening fakewall `(5,12)`. It stops at T27214, map3
`(5,10,E)`, HP53/41/40. Worm33 is physically on `(6,10)` and blocks the next
Bow approach. Original Bow pickup, Mirror, map5 and full campaign/ending are
not established by this result. The full test returns1 at the map4-riddle
requirement; no assertion is removed or skipped.

Task `map4-direct-stair-priority-v151/bundle-release/RESULT.json` records
114.89 seconds, no timeout and unchanged hashed inputs. This is Release
original-media evidence, not a sanitizer campaign or original-binary capture.

## Current main integration (2026-12-07)

After integrating the concurrent CSB query-snapshot correction, task
`dm1-current-main-v155` recompiles M11, the world initializer and dungeon
parser against the current public headers. All four compact native FUSE
controls pass. The local original-media campaign produces the exact same
complete log as v151, SHA256
`54432bc59979acc078519f39f405369d1188e44098f24c5728b00929e5aaf1ba`.
Map4 entry passes and the same Bow frontier returns1, with unchanged hashed
inputs. Wall time was 219.89 seconds under load. The registered campaign
budget is now 600 seconds, matching the verification wrapper; its assertions
and failure outcome remain intact. This is not a full campaign pass.
