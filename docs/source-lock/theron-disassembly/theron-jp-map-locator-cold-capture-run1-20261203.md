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
contains an instruction-PC observer at logical `$6A99`. This was the wrong
observation point: `$6A99` is a data-table address, not a routine PC. The build
and three isolated patch-application loops therefore validate the observer
installation, not locator-list read capture.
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
- 20 map-index reader instruction contexts at `$50D2/$50D6`; the cold-route
  rows had MPR2 `$80` and Page1 `$2A/$2B=0`, so they are not bound to the
  authentic locator table;
- one map-reader scratch-consumer context;
- zero instruction-PC hits at `$6A99` and no quota marker for that PC observer.

The zero `$6A99` PC hits do not indicate whether the table was read. The run
did not include a data-read observer for the `$6A91-$6B02` source span, and
therefore collected no locator-list read receipts. The 20 cold `$50D2/$50D6`
contexts are not associated with the authentic table because their Page1
pointer is zero and MPR2 is `$80`. The `$50FE` map-array cap is independent;
its quota did not record or suppress locator-list data reads. A separate
autoloaded state-only trace records `$50D2/$50D6` reads from `$6A9D/$6A9E`
through MPR3 `$74`, but that trace is not a cold handoff or gameplay capture.

The trace is retained outside Git at
`.codex-scratch/theron-map-locator-capture-run1-20261203/movement-context.trace`.

## Handoff boundary and next step

The full wrapper rejected the capture: BIOS `$E11D` was absent, CD IRQ count
was zero, only 256 authenticated CD-to-RAM receipts were available, and the
wrapper reported `exit=124`. Therefore the capture does not establish a
retail game handoff, gameplay, active-map selection, locator behavior, party
pose, tile semantics, or native parity.

The next capture needs a bounded memory-read observer for the mapped source
span, joined by event sequence and instruction PC to `$50D2/$50D6` contexts.
The [read analyzer](theron-jp-map-locator-read-analyzer-20261203.md) validates
logical/physical addresses, pointer-plus-Y, and values against authentic JP
Rev. 1 Track 02 bytes, but the capture instrumenter still needs to emit its
schema. Then join candidate reads to the loaded source copy and
active-map/pose/tile consumers. The cold handoff remains independently
unaccepted, so no gameplay or native-parity claim follows from this report.
