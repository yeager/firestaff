# Sensor diagnostics must not stop creature movement

A full `pendingSensorEffects` list incorrectly set `sensorDispatchOverflow`.
The ordinary F0267 group-movement path treats that flag as a failed sensor
transaction. It returned before unlinking the group, and F0209 consumed the
current C37 without publishing its continuation.

The list contains at most eight host diagnostic receipts. Original F0276
and F0272 queue the authoritative F0268 events independently of that list
(`MOVESENS.C:1771–1785` and `1194–1206`). The fix caps diagnostic recording
without setting the gameplay failure flag. Required sensor/sound receipt
limits, invalid sound ownership and real timeline insertion failures retain
their existing handling. There is no replacement timer or retry fallback.

## Observed failure

A bounded read-only original-media replay captured group 37 at map 3 `(7,5)`
at tick 25483. Its AI returned a valid westward move and a C37 continuation
plan. Source-square F0276 evaluated six sensors. The diagnostic list already
held eight entries; the first sensor, index 133, executed the exact native
store that changed the overflow flag from zero to one. All six stores used
this diagnostic-capacity branch. All six F0268 insertions and switch-sound
requests succeeded. The physical movement then returned failure before
unlinking the group. At published tick 25484 the healthy group retained its
physical and ACTIVE owners but had no timeline event.

The capture closed the handler and the following source End before the next
player input. Its inputs stayed unchanged. Earlier incomplete observer
attempts are separate evidence and are not counted as successful captures.
This identifies a Firestaff adapter defect; ReDMCSB has no missing function
or host diagnostic-list prerequisite here.

## Regression scope

The new test uses an active same-map C37, raw and decoded C04, compact floor
lists, a real C007/HOLD sensor, F0276 and native F0268 scheduling. With seven
or eight existing diagnostic entries it requires a real one-square move,
one physical owner, one C37 continuation at the destination and the remote
event. Existing nonzero receipt entries must remain byte-identical.

The eight-entry case fails on the unchanged baseline while the seven-entry
control passes. Both cases pass with the fix in Release and ASan/UBSan,
including a leak-enabled rerun. Existing native sensor, full-timeline,
invalid-sound-owner and C14-ownership controls also pass. The sound callback
is a synchronous test adapter; this is synthetic integration coverage, not
proof of complete audio or campaign parity. The sanitizer libraries are the
recorded prior coherent cohort, not a new full sanitizer build.

A controlled source-level audit also replays the same original archive with
identical callers against the old and corrected libraries. After the same
REST at tick 25648, the old engine has no group-37 reaction event; the fixed
engine retains one C37 at the group's actual location. Both retain its
healthy C04 and ACTIVE state. The queued event is due at the published time,
ready for the next source dispatch. Removing only the audit's output lines
leaves each variant's ordinary trace byte-identical to its unaudited run.
No debugger or live state modification is used by this comparison.

The corrected automated route later stops at a blocked prisoner-return path
at tick 25746. Bow/Mirror, complete campaign and ending verification remain
open; this fix is not a campaign-completion claim.
