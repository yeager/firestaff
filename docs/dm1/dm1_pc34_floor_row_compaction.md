# PC34 transactional floor-row compaction

Reviewed 2026-12-06. This fixes the public transactional creature unlink
helper; it does not integrate the separate private native event runtime or
establish full campaign parity.

## Source and failure

ReDMCSB `DUNGEON.C`, F0164 lines 1888–1903, removes the compact
SquareFirstThings row when the last Thing leaves a square, clears its
thing-list flag and decrements all following column offsets. F0163
lines 1801–1833 inserts a new row in coordinate order. The existing public
F0515/F0514 implementations already provide these operations.

The transactional M10 receipt helper instead retained an empty flagged row.
In a local original English DOS PC34 private campaign diagnostic at tick 31533,
map 5 `(15,22,E)`, all 1979 rows were flagged, including 709 empty rows. The
capacity already included the source new-game reserve of 300. A paid Fireball
passed F0412, reserved its native C14 and first event, then rolled back when
physical floor linking failed. Raising capacity would conceal the leak.

The helper now uses F0515 for a sole-owner compact row. Its internal receipt
retains source coordinates; rejected destinations restore through F0514,
without reusing a stale compact index. Both compact and shared-row receipts
preserve the complete physical Thing, including cell bits. No public ABI,
capacity, random stream or clock policy changes.

## Verification and limits

The new structural test exercises the actual core: sole-owner compaction,
shared head/tail removal, exact whole-fixture rollback, invalid-destination
rejection with an initially full table, and more than 32 moves with exactly
two owners and two rows. Unfixed-source controls fail deterministically;
fixed Release and strict ASan/UBSan pass without diagnostics. These fixtures
verify structure, not original-media campaign parity.

A broader current-public-source selection passes all 243 registered binary
cases across 99 targets in both Release and strict ASan/UBSan, with no skips
or sanitizer diagnostics. All 464 compiled source inputs and unchanged
library members are hashed. A stale C29 oracle now checks source flag removal,
NONE tail, shifted columns and destination ownership while retaining its RNG,
movement and deadline assertions. Positive generated-teleporter fixtures now
rebuild their derived cumulative columns after replacing one map with two or
three maps. Their prior failure also reproduces against the unmodified
library. No simulation guard or behavior assertion is removed.

The wider sanitizer selection also exposed pre-existing test teardown leaks:
SWING retained 70,556 bytes in five audio allocations, and the two flee cases
retained 141,112 bytes in ten allocations. Both reproduce against the
unchanged engine. SWING and flee now release M11-owned resources; the
projectile and native-melee fixtures likewise close each initialized state,
including before repeated initialization. Borrowed stack/static world data
is retained and every action, ownership and RNG assertion is preserved.
Only the changed tests' old successful receipts are invalidated before
resuming the otherwise unchanged test selection.

The configured ReDMCSB C006/F0267 source validator passes locally. It now
uses the shared source-root discovery helper, retaining its legacy fallback.

Fresh public Release and strict ASan/UBSan campaign drivers are linked against
the candidate M10 archive and unchanged public M11 libraries, then run locally
against original PC34 media with no party shield. Both produce identical
2,546-line logs without diagnostics or changed hashed inputs. They reach the
Ra key and still exit 1 at
tick 22157, map 2 `(16,0,E)`, HP 53/0/40, when IAIDO dies in the Trolin fight.
This establishes the boundary for the controller used when this engine fix
was published. A later [real-input public controller continuation](dm1_pc34_public_time_and_worm_food.md)
extends that prefix independently of the private native engine.

In the separate private v21 native-runtime experiment, the identical helper
delta leaves capacity 1979, flagged 1270, empty 0 and free 709 at the original
failing floor. Actual rune input pays mana 28→15 and creates native C14slot0
with its correct floor/event owner. The shot passes at tick 31539. Release and
strict ASan/UBSan produce identical 5,661-line logs without diagnostics. The
complete replay still exits 1 later at tick 31555, map 5 `(19,20,W)`, HP 53/93/49,
blocked by a live Eye. This is a private regression proof, not a passing public
campaign. Full campaign, southern key and ending remain open.

Local receipts: `.codex-scratch/f0164-compaction`,
`.codex-scratch/f0164-cohort`, and
`.codex-scratch/campaign-f0164-cast-regression-v21`. Original media stays local;
only own source/executables and verification metadata reach the build host.
