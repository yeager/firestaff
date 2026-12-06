# DM1 map-edge ornament coordinate arithmetic

ReDMCSB `DUNGEON.C` F0170 (line 2395) forms the ornament coordinate term
`2000 + MapX * 32 + MapY`; F0171 supplies direction-adjusted wall coordinates.
Viewport sampling can legitimately reach negative X coordinates outside the
map. The M11 floor and wall implementations used a signed left shift for
this term, which is undefined in C when X is negative.

Both runtime expressions now multiply by 32. This keeps the mathematical
coordinate value for the bounded viewport coordinates, the existing casts,
seed mixing and ornament selection policy. It does not change game data or
claim new ornament/pixel parity.

## Verification on 2026-12-06

An original English DOS PC34 campaign on a frozen native-runtime overlay
reported `left shift of negative value -1` in the wall sampler under UBSan.
The baseline sanitizer recovered and continued; that run is not sanitizer
clean. The same two-expression patch was applied to an isolated copy of its
M11 module. Only that module was rebuilt, against the protected original
engine objects and C7 library archives. The controller source was identical
between Release and ASan/UBSan.

- Fixed Release: 89.11 seconds, all 4,748 log lines byte-identical to the
  Release baseline.
- Fixed ASan/UBSan: 117.26 seconds, the same byte-identical log, with
  `detect_leaks=1:halt_on_error=1` and UBSan `halt_on_error=1:print_stacktrace=1`;
  no sanitizer diagnostics.
- Both retain the actual map-4 stair handoff at command tick 28584/post tick
  28585, position `(1,8,W)`, party health `53/93/46`, and the existing raw/typed
  group, formation and retained-object ownership checks.
- Both overall replays still exit 1 at the later map-4 portal audio assertion,
  tick 28791. This patch does not complete that campaign or promote the
  unpublished controller into the public campaign route.

Original-media, source and executable hashes match before and after each
local replay. Protected engine objects, archives and source dependencies
also match before and after compilation. Local receipts are retained under
`.codex-scratch/ornament-coordinate-ub-v1/`; original media was not uploaded.
This is a focused arithmetic regression on the stated overlay cohort, not a
full-suite or all-platform gameplay result for the current public renderer.
