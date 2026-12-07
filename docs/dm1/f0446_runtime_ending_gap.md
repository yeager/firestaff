# I34 trapped-FUSE runtime policy gap — historical reproduction

The following records the preceding runtime defect. The working correction
now connects source-ordered updates and native END playback; see
[current evidence and remaining limits](f0446_native_runtime_updates.md).
The attached policy-only patch is historical and does not verify playback.

A protected PC34-compatible M11 build reproduces the wrong ending policy
through the public FUSE dispatcher for both admitted graphics revisions,
I34E and I34M. The current source uses the same legacy policy in
`m11_perform_fuse_action_at` / `DM1_Endgame_BuildFuseMutationPlan` /
`m11_apply_fuse_final_endgame_params_f0446`.

## Reproduction

The synthetic compact-owner fixture from
`test_m11_dm1_f0225_native_owner_pc34_compat.c` starts with three authentic-shaped
C15 cages and a sole east escape. Add a fourth cage at `(3,1)` to close it,
then invoke the same public FUSE dispatcher. No game media is used.
The [regression patch](patches/f0446_i34_ending_regression.patch) adds mode
`trap`; it is deliberately not applied to the passing test until the runtime
is corrected.

| Mode | I34E | I34M |
|---|---|---|
| `both` (existing HNM/escape control) | exit0 | exit0 |
| `trap` (native ending policy requirement) | exit1 | exit1 |

Both trapped cases reach `gameWon=1`, world `gameWon=1`, at tick41. They
record43 pending replay updates, final delay600, remaining fuse delay600,
`endgameCalledWithTrue=1` and final handoff not ready. These are actual
runtime fields, not just a comparison of the standalone plan builder.

ReDMCSB ENDGAME.C:925-961 places the text/780-tick waits, final600 delay and
F0444 under MEDIA130, which excludes I34E/I34M. Lines962-965 instead set
GameWon and call F0666 under MEDIA707_I34E_I34M, continuing through F0750 to
native ANIM END. Firestaff's unconditional `kEndingParams` and its M11
consumer currently retain the older final600/F0444 policy.

## Required runtime work

Correct the edition-owned F0446 continuation, including the actual F0445
sequence: timeline processing, drawing, pending sound, PC34 PIT wait and
GameTime increment in source order. Then connect the authenticated END
stream's frame, palette, timing and PCM operations to runtime presentation.
Simply changing delay600 to zero or hiding F0444 controls would leave the
native continuation and END playback missing.

The action owner must also preserve the native non-returning handoff.
MENU.C:1504 calls F0225 before its common C11/stamina/XP tail at:1620-1630.
I34 F0446 -> F0666 -> F0750 leaves that stack through native execution/longjmp
(ENDGAME.C:984-1021). Both M11 action entry points currently run their common
completion and XP tail after trapped FUSE returns, even though they skip the
ordinary input-phase tick when gameWon is set. The native continuation must
suspend that tail rather than treat victory as an ordinary completed action.

The END control/resource decoder still has test callers only. Its successful
900-frame/43-sound decoding is not runtime playback or completed ending
proof. Natural campaign verification remains separate and incomplete.
ReDMCSB contains the relevant functions and edition guards; this finding
requires a Firestaff correction, not a missing-function patch to ReDMCSB.

## Evidence scope

Local receipt `.codex-scratch/native-f0446-admission-v128/PROBE_RESULT.json`
records the four cases, fixed executable hash and unchanged protected input
hashes. The build reuses the bounded current-PC34 engine binding; this is a
synthetic runtime probe, not original-media full-ending evidence or a new
sanitizer run. Both positive controls pass in the same executable.

## Native group retirement prerequisite

The admitted runtime now calls F0189 for other-group cleanup rather than
only unlinking the floor record. GROUP.C F0189:759-766 clears all four health
words, removes the physical owner through F0267/F0276, frees Next, retires the
current-map active group and invokes F0181 coordinate reaction cleanup.
F0188 is not called: held possessions are preserved and no combat loot is
created. Raw C04 health is synchronized before sensor inspection.

The expanded native-owner fixture checks both graphics revisions, a held
weapon, stale inactive health, active source-slot retirement, coordinate
C32/C37 removal, unrelated C01 preservation and malformed-input rejection.
Eight action/cleanup controls pass Release and leak-enabled ASan/UBSan.
Four shared startup/movement/owner tests also pass in each build, including
all 23 native F0266 cases. Task receipts are `FINAL_RESULTS.json` and
`BROADER_RESULT.json` under `.codex-scratch/f0189-native-cleanup-v129/`.
The legacy immediate mutation plan and ending handoff described above remain
open; this prerequisite is not complete F0446/F0445 parity.

The local original-archive campaign rerun completed in 86.81 seconds with
unchanged inputs. Its log SHA256 is
`5858c1afb2f62d551dd3781817b7a667cb0436de78140d92eea6b21fbd0124ce`,
identical to the preceding campaign: the known T26689 northern-ring block
remains. This is a regression comparison, not a passing full campaign.
No original media was sent to the build host.

The [native preparation and morph correction](f0446_native_group_preparation.md)
now synchronizes raw C04 Type/Health and uses F0146/F0148 once. This removes
another native-owner prerequisite; it leaves the required timed continuation
and END backend above open.
