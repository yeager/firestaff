# Theron native start-pose source audit (2026-12-03)

## Finding

The current native level loader does not derive Theron's retail start pose
from the authenticated Track 02 level bytes. In
`theron_v1_level_load()` (`src/theron/theron_v1_world.c`), the generic parser
defaults direction to north and selects the first cell classified as floor.
The Track 02 production loader follows the same first-floor candidate policy.
Both mark the result `THERON_START_POSE_PROVENANCE_FIRST_FLOOR_FALLBACK`.
These values are parser candidates, not a source-verified retail spawn.

The public provenance contract in `include/theron_v1_world.h` explicitly says
the authenticated map bytes do not currently bind a party-start coordinate or
direction consumer. Native startup runtime admission checks for
`THERON_START_POSE_PROVENANCE_RUNTIME_CAPTURE`
(`theron_v1_startup_runtime_level_pose_is_source_bound()` in
`src/theron/theron_v1_startup_runtime_entry.c`); the first-floor fallback does
not satisfy that gate.

## Evidence boundary

The JP Rev. 1 Track 02 startup candidate is hash-authenticated, but its source
lock does not establish that the candidate is the active first map or assign
party-spawn semantics to its cells. The 2026-12-01 cold JP capture did not
reach the `$E11D` game handoff, an active-map selection, or a pose-bound tile
consumer. Its screenshots and end-of-run video-memory snapshots are not
paired with a party pose. Available save-state observations do not provide
that missing same-run cold-start join either.

Do not replace the fallback with an inferred coordinate or direction. The
next acceptable evidence must join a fresh retail start's active map,
party coordinates, and heading in one original-runtime capture, or establish
the equivalent consumer contract from disassembly. See the [JP cold active-map
capture](theron-jp-active-map-cold-capture-20261201.md), [map-reader
analysis](theron-jp-akutuba-map-index-reader-20261101.md), [capture
readiness](../../theron/THERON_CAPTURE_READINESS.md), and [Theron TODO](../../../TODO-theron.md#2026-12-03--bind-the-native-start-pose-to-retail-evidence).

This audit changes documentation only; it does not change the native fallback
or claim gameplay parity.
