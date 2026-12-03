# Theron JP pointer trace window extension — 2026-12-02

## Change

The state-only pointer follow-up recorded a branch at `$D1E0` whose observed
`BEQ` destination is `$D220`, outside the previous instrumented pointer-PC
ranges. The same pointer sidecar stopped at its 20,000-row cap. The optional
Mednafen pointer instrumenter now includes `$D220-$D25F` and allows at most
100,000 rows before reporting truncation. An additional opt-in D220-only mode
(`THERON_CAPTURE_POINTER_TRACE_D220_ONLY=1`) restricts pointer rows to
`$D220-$D25F` and samples every 64th instruction entry in that window. It
requires `THERON_CAPTURE_POINTER_C1DF_TRACE=1` and the PCE Fast module. The
default broad trace behavior and other input/device/read/write quotas are
unchanged.

The addition is observation-only. It does not interpret `$D220` behavior,
change game input, or establish mouse coordinates or actions. The originating
state-only observations remain limited as described in the
[pointer follow-up report](theron-jp-state-only-pointer-input-follow-up-20261202.md).

## Verification and limits

The mouse instrumenter regression passed three local loops. Its regression
checks the `$D220-$D25F` target window, exact one-in-64 sampling cadence, opt-in
gate semantics, and the 100,000-row truncation bound. The live-capture contract
suite and shell syntax checks passed. TRV2 rebuilt the PCE Fast reference
emulator from the isolated Mednafen 1.32.1 source copy with the sampler hook.
The rebuilt binary was subsequently exercised in the retained sampled capture described below.

The instrumenter was applied to an isolated Mednafen 1.32.1 source copy on
TRV2 and the PCE Fast build completed. The source archive SHA-256 was
`de7eb94ab66212ae7758376524368a8ab208234b33796625ca630547dbc83832`; the
installed binary contains the 100,000-row truncation marker, and the patched
source contains the `$D220-$D25F` range. The build directory is
`/home/trv2/.codex-scratch/theron-pointer-window-capture-20261202a/build`.

The [three-run `$D220` capture](theron-jp-state-only-d220-pointer-capture-20261202.md)
records the earlier neutral-only observations. A later [sampled mouse replay](theron-jp-state-only-d220-sampled-mouse-capture-20261202.md)
completed all 41 scripted device updates and retained 2,472 D220-only rows
without truncation. It still uses an emulator-generated state, has no CD/RAM
handoff, and its watched pointer-RAM writes match earlier replays. Continue with
a cold source-bound run or join controlled input to a game-owned consumer. No
native gameplay or parity claim follows from this tooling change.
