# JP map-locator cold capture (run 1, 2026-12-03)

## Capture setup

The capture used authentic Japanese Rev. 1 Track 02 raw BIN
`TQJP02.bin` (8,102,640 bytes, MD5
`b7afb338ad31be1025b53f9aff12d73a`, SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`)
and the verified MODE1/2048 projection from the same raw source. The capture
wrapper passed its source identity and projection check. Mednafen 1.32.1 was
built from the isolated pristine source with PCE Fast enabled and
`FIRESTAFF_THERON_PCE_FAST_MAIN_RAM_SNAPSHOT_SUPPORT=1`; the rendered source
contains the new `$6A99` hook. Three isolated patch-application loops passed.
The instrumented binary SHA-256 is
`03aa74e7c5d36bede1c7293c4c647773ecf48e443ebbe1cf898c7aab51231824`.

The cold scripted route scheduled nine inputs from frame 480 through frame
2880 and ran under a 300-second timeout. The wrapper logged 1,509,818 input
trace rows. Those rows are not proof that all scheduled inputs affected game
state.

## Movement-context result

The v4 movement-context sidecar contains 554 lines and SHA-256
`cef81ea40ad16eb2bb19189f27d57c389cf670012a14e123b6b1735840c8ca95`. It
contains:

- 256 map-array instruction contexts, followed by the explicit sample-limit
  marker for `$50FE`;
- 20 map-index reader contexts;
- one map-reader scratch-consumer context;
- zero `$6A99` map-locator rows and no `$6A99` quota marker.

This is bounded negative evidence for this cold route: the active observer did
not record execution at `$6A99` before capture shutdown. It does not show that
the routine is absent from the game or unused on an accepted gameplay route.
The `$50FE` map-array cap is independent of the `$6A99` quota and did not
suppress locator rows. The trace therefore records no `$6A99` execution in the
observed route before shutdown.

The trace is retained outside Git at
`.codex-scratch/theron-map-locator-capture-run1-20261203/movement-context.trace`.

## Handoff boundary and next step

The full wrapper rejected the capture: BIOS `$E11D` was absent, CD IRQ count
was zero, only 256 authenticated CD-to-RAM receipts were available, and the
wrapper reported `exit=124`. Therefore the capture does not establish a
retail game handoff, gameplay, active-map selection, locator behavior, party
pose, tile semantics, or native parity.

The next capture needs an accepted cold handoff and a route that reaches the
active-map/pose consumers. Keep `$6A99` on its independent quota. A later capture can narrow the `$50FE`
site to reduce unrelated output, but its cap does not gate locator observation. Analyze any locator
rows against authentic JP Rev. 1 media, then require a same-route join to the
loaded source copy and active-map/pose/tile consumers.
