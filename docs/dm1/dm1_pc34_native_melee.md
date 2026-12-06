# PC34 native champion melee

## Source scope

The source-specific path is admitted only for the known EN PC34 graphics
identity `fa6b1aa29e191418713bf2cda93d962e`. Its arithmetic and random-call
order are based on ReDMCSB CHAMPION.C F0308–F0312 and PROJEXPL.C F0231,
checked against the corresponding original PC34 FIRES program. This policy
does not extend the PC34 compiler-order evidence to Amiga or other editions.
The existing context-free APIs retain their compatibility behavior.

The command context is ephemeral. It adds no World, save, runtime-context or
fixed combat-snapshot layout fields. M11 supplies it at the actual source
frame command boundary; callers of the legacy boundary do not opt in.

## Ordered calculation and mutation

F0231 first authenticates the native C04/physical/active owner and rejects
ineligible targets. It then evaluates F0311 before the threshold RANDOM32.
F0311 uses the real F0309 capacity, carried load, resting state and original
PC34 upper/lower random-bound order. The hit comparison uses the original
unsigned word semantics and dungeon palette contribution. Failed hit gates
use the source F0308 signed-byte Luck behavior.

Only a successful hit gate evaluates F0312. The strength calculation uses
the actual F0140 held-object weight, F0033 icon, current statistics, class
skills, native stamina expression order and action-hand wound bit `0x0002`.
The generic combat compatibility mask is not the native wound encoding.
F0309 independently accounts for any wounds and the special leg bit `0x0010`.

F0190 commits death, held-object drops, group compaction and fear before
F0304 awards experience. A level-up can change the maxima before the hit/miss
stamina roll and decrement. The partial-death fear delay uses the same
count-adjusted resistance as its gate. Surviving groups still receive the
source C31 reaction after a fear transition, subject to Freeze Life's
non-Archenemy guard. Full deaths do not receive that reaction.

References: CHAMPION.C F0308:1120–1143, F0309:1157–1177,
F0311:1217–1235, F0312:1264–1306; PROJEXPL.C F0231:1465–1550;
GROUP.C F0190:883–889 and F0209:1960–1980.

## Evidence and remaining work

The focused tests distinguish arithmetic instruction vectors, synthetic
native ownership/integration fixtures and actual M11 action-menu calls.
Synthetic startup metadata is not an original-media campaign. Independent
fixed arithmetic vectors check final RNG state as well as damage; detached
tail checks cover mutation, XP and stamina ordering. Edition controls must
retain the legacy path for unbound and Amiga metadata.

Historical `BUG0_81` reaches an uninitialized damage value when strength is
zero. Firestaff retains its defined-zero compatibility policy for that
branch. It does not claim to reproduce arbitrary historical stack contents.

Full natural campaign completion, off-party AI integration and the native
FUSE/ending pipeline remain separate requirements. A passing melee fixture
does not establish any of them.

The integrated development snapshot based on `f2b09e968` passed 181 selected
Release and 159 ASan/UBSan checks without skips. All 9207 retained code/test
input hashes and the selected executable hashes were unchanged before and
after verification. Original EN PC34 media separately passed first-monster
combat and END's 900-frame/43-sound component trace. Neither check establishes
complete presentation or campaign parity.

AUTO group lookup and C31 admission traverse the complete bounded physical
chain. An empty compact square cannot borrow its insertion neighbour's group.
Actual AUTO commands agree across short and 65-text-prefix controls in damage,
RNG, stamina and C31; empty/cyclic lists reject without attacking another owner.

The runtime C04 pool currently retains a host/wire Cells facade, with native
active slots tracked separately. The bridge obtains effective cells through
the active owner. These controls do not establish native-memory C04/ACTIVE
adoption for the ending's full source provider.

## Effect movement and timer ownership

An independent movement policy binds directly to authenticated graphics MD5:
20 DM1 and eight CSB identities distinguish early C15 falls from later C15
levitation. Unknown admitted data rejects the source-sensitive move. The
shared legacy CSB policy is explicit; native CSB_BOOT uses another runtime
whose resident C15 transport remains separately unverified.

Actual moving-death smoke controls cover free/full C15 pools, early/later
pit behavior and complete timer/raw/typed/runtime retirement. C25 relocation
uses physical C15 identity, not its independent runtime projection slot, and
retains updated packed cells. A physical-slot-0/runtime-slot-5 control verifies
movement and expiry. Destination-sensor BUG0_29 remains separate work.

Delayed F0230 hurt sounds use the same validated non-merge insertion boundary
as C25, preserving live C14 EventIndex in raw and decoded records. Actual
F0212/F0219 creation precedes a C20@T102 insertion ahead of C14@T104; the
projectile remains valid through the next T107 flight. A malformed affected
owner rejects before queue/raw/RNG mutation. Both controls fail on the prior
bare C20 scheduler and pass after correction. This compact-queue repair is
not a substitute for the original physical EVENT pool and non-strict C4 heap.

## Natural campaign boundary

The permanent Copper route replans each input edge. A genuinely floor-owned
four-Screamer blocker that arrives after initial planning is defeated through
normal combat and exact death/food ownership checks. The integration snapshot `c25ece781` passes
Copper/fountain, descent, the central chest and Matrix Gold/first exit lock.
It then fails at T7990, map 1 (5,30,W), when CHANI dies during the fountain
resource trip's surviving Mummy encounter. The separate C20 correction does
not change that observed result. Survival policy and the remaining campaign
stay open; no statistics, positions or random seeds are patched to pass.

The map-5 result at `893516026` belongs to that historical source/executable
snapshot and must not be reused as evidence that the changed campaign passes.


## Miss receipt initialization (2026-12-06)

F0231 misses do not populate the F0190 damage-apply plan, but the attack
journal still consulted that local plan. Reused stack contents could therefore
report HP2→0 for a real miss while both raw and decoded health remained2.
Initialize the plan before either path. This changes the diagnostic receipt,
not the hit, damage, source RNG or actual creature health.

A hit fixture followed by two independent miss fixtures reproduces the bad
receipt on the prior Release build and passes after initialization. The
sanitizer baseline happened to pass with its different stack storage; the
fixed ASan/UBSan build also passes. Exact source RNG and raw/decoded health
are asserted, and existing native death/partial-death ownership and auto-target
regressions pass in both cohorts. These are source-shaped engine controls;
full campaign and presentation parity remain separate. The later off-party
integration's Ra-key boundary is documented in
[its evidence](dm1_offparty_movement_and_session.md).
