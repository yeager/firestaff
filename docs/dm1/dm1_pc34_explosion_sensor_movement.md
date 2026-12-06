# Moved explosions and F0276 sensors

## Source rule

ReDMCSB `MOVESENS.C` F0267:799 uses F0264 levitation to select the
source departure path. F0267:893 excludes **C14 only** at the destination.
The latter is documented as BUG0_29: moving a C15 explosion can trigger a
sensor even in later editions where the explosion levitates. Replacing
both conditions with a common levitation check changes the original rule.
The existing authenticated edition policy still governs departure and pits.

F0276:1603 calls F0032; C15 has no pickup-object Type. Its census at
1626–1652 distinguishes existing floor objects/groups from wall-cell objects.
C001 retains existing party/group/object weight; C002 and C007 exclude C15.
Wall C001/C002/C003 use their separate matching-cell rules, before
Revert/HOLD, OnceOnly and F0272 dispatch.

## Implementation

`F0276_SENSOR_EvaluateExplosionChangeWithParty_Compat` shares the existing
pure object evaluator but explicitly admits an allocated, congruent raw and
decoded C15. The object API continues to exclude C15. The explosion census
uses the native list-present bit, complete bounded 14-bit traversal,
cycle detection and raw/decoded Next agreement. Invalid owners, cycles and
receipt overflow fail admission. F0267 preflights this census before source
unlinking or sensor publication, then uses the existing F0272 consumer.

The runtime and save layouts do not change. Physical C15, its separate
runtime projection and C25 lifetime retain the existing movement/expiry
ownership boundary.

## Verification

The permanent source-shaped test has 16 cases: early/later departure and
arrival, retained object/group/party weight, matching/mismatched wall cells,
C14 exclusion, 65 text records before the destination sensor, empty compact
list admission, cycle rejection without any fixture mutation, floor
C002/C004/C007 exclusion and wall C002/C003 object-Type rules. It creates
real C15/C25 or C14 records through the existing constructors and checks
movement, delayed target events, unchanged RNG and C25 retirement.

Against frozen pre-change engine archives, the new test fails the later C15
arrival cases. The candidate passes all 16 cases in Release and ASan/UBSan.
All 39 additional registered regression cases pass in both builds without
skips. They cover C14/C25 insertion, F0249,
F0267 long chains and ordinary object sensors. All original frozen source
inputs and engine archives are checked unchanged after these overlay runs.
These are controlled engine tests, not emulator captures or original-media
campaign completion evidence.

Expanded regression selection also exposed stale CSB fixtures: raw Arrow
subtype27 selects G0237 row50, whose F0032 object Type is51. Three old tests
used sensor Type27 as if it were the raw subtype. Their matching sensor data
now uses51; delay, OnceOnly, rejection and event assertions remain intact.
The wall test's two failures were reproduced against both baseline and
candidate before correcting its fixture. CSB runtime code is unchanged.

## Remaining boundaries

This does not prove complete campaign playability, native C4/ACTIVE/C15
provider adoption, full event-capacity transactions, all movement chain
families, every edition's resident C15 route or the FUSE/ending handoff.
The separate source-owner admission and legacy object adapters still have
other traversal limits. No original media or BIOS is included in this work.
