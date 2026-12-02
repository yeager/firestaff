# Theron JP pointer trace window extension — 2026-12-02

## Change

The state-only pointer follow-up recorded a branch at `$D1E0` whose observed
`BEQ` destination is `$D220`, outside the previous instrumented pointer-PC
ranges. The same pointer sidecar stopped at its 20,000-row cap. The optional
Mednafen pointer instrumenter now includes `$D220-$D25F` and allows at most
100,000 rows before reporting truncation. This remains a hard bound; the
change does not increase scripted mouse input updates or the separate mouse
device/read/write trace quotas.

The addition is observation-only. It does not interpret `$D220` behavior,
change game input, or establish mouse coordinates or actions. The originating
state-only observations remain limited as described in the
[pointer follow-up report](theron-jp-state-only-pointer-input-follow-up-20261202.md).

## Verification and limits

The mouse instrumenter regression passed three local loops. Its regression
checks the `$D220-$D25F` target window and the matching 100,000-row truncation
bound, in addition to the existing parser and opt-in gate checks. Python
syntax validation and `git diff --check` passed.

The updated instrumenter has not yet been applied to a fresh Mednafen source
tree or rebuilt on TRV2, and no new authentic runtime capture has exercised
the expanded window. Rebuild the reference emulator, then repeat bounded
controlled-input captures and retain the result only with the required media,
source-byte, and instruction-context provenance. No native gameplay or parity
claim follows from this tooling change.
