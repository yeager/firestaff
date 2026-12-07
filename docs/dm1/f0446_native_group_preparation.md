# PC34 F0446 native group preparation

For admitted I34E/I34M, F0446 now prepares Chaos once and publishes each
later Type change to the same raw C04, decoded group and active group.

ReDMCSB ENDGAME.C:829-831 sets Health[0] to 10000, calls F0146 with centered
Cells 0xff and F0148 with the direction opposite the party. DUNGEON.C
F0146:1291-1295 and F0148:1325-1329 write ACTIVE_GROUP on the party map;
they preserve C04's active-slot storage and dormant direction bits.
Subsequent ENDGAME.C:890,901,910 writes change only Type: Order25,
alternating Chaos23/Order25, then Grey Lord26. They do not heal, recenter
or turn the group again.

The previous M11 consumer only changed decoded Type and repeatedly applied
its setup writes at each morph. Its raw C04 still named Chaos after the
sequence. The native branch now synchronizes Health[0], uses the existing
F0146/F0148 overlay writers once, and makes later morphs Type-only writes.
Unadmitted editions retain their existing route.

## Verification

The public FUSE fixture starts Chaos at HP321 with inactive health words
41/42/43. C04 Cells3/direction1 differ from active Cells5/directions0xe4,
with additional C04 storage bits set and matching decoded flags. After the
trapped action it requires raw/decoded/active Type26, raw/decoded HP10000,
untouched inactive health and C04 storage, and active Cells0xff/direction2.
The existing F0189 possession, owner, source-slot and timer checks still run.

| Build | Escape I34E/I34M | Trapped cleanup I34E/I34M |
|---|---|---|
| Protected preceding PC34 binding | both pass | both fail the raw Type check |
| Fresh Release M11 | both pass | both pass |
| Fresh M11 with leak-enabled ASan/UBSan | both pass | both pass |

Task receipt `.codex-scratch/f0446-native-morph-v131/RESULT.json` records
all twelve outcomes and executable hashes. Build receipts verify source,
prelinked object and archive hashes before and after compilation/linking.
The first exploratory fixture was rejected by native admission because its
decoded do-not-discard flag did not match the deliberately set raw bit; the
corrected fixture matches that flag before invoking FUSE.

This is synthetic native-owner evidence. It does not prove original-media
ending playback. The immediate 43-step mutation plan, F0445 timeline/draw/
sound/PIT/GameTime ordering, legacy final600/F0444 and F0666/F0750 -> END
presentation still need correction. See the [runtime ending gap](f0446_runtime_ending_gap.md).
The relevant functions already exist in ReDMCSB; no Christophe patch is
justified by this Firestaff defect.
