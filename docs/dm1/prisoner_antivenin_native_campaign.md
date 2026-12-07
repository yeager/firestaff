# PC34 prisoner contact and antivenin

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
antivenin through the inventory mouth. Native F0323 cancels both of his C75
chains. HP33 is unchanged; other recipients' poison counts, tick and RNG
are preserved. The same original flask becomes empty type20 and returns to
WUUF with one owner. The existing poison-event census checks the result.
This verifies an existing engine feature on original data; it adds no engine
code or missing-function claim against ReDMCSB.

Source: MENU.C:44-49,72 and F0399/F0411/F0412 own the rune costs and spell;
PANEL.C F0349:1872-1873 calls CHAMPION.C F0323:1970-1988 for native unpoison.

## Remaining frontier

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
