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

The instrumenter was applied to an isolated Mednafen 1.32.1 source copy on
TRV2 and the PCE Fast build completed. The source archive SHA-256 was
`de7eb94ab66212ae7758376524368a8ab208234b33796625ca630547dbc83832`; the
installed binary contains the 100,000-row truncation marker, and the patched
source contains the `$D220-$D25F` range. The build directory is
`/home/trv2/.codex-scratch/theron-pointer-window-build-20261202a`.

The subsequent [state-only `$D220` capture](theron-jp-state-only-d220-pointer-capture-20261202.md)
exercises the expanded window in three bounded loops. It does not provide a
cold source-bound runtime capture: all loops use an emulator-generated state,
stop during neutral mouse input, and lack a CD/RAM handoff. Continue with
controlled movement and instruction/source joins. No native gameplay or
parity claim follows from this tooling change.
