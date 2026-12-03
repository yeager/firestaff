# Theron JP PCE Fast exact-frame cold capture, run 6

## Result

Authentic JP Rev. 1 cold run 6 recorded an exact PCE Fast display snapshot at
frame 5400. The declared 341×232 display rectangle visibly contains a
first-person dungeon-like view with Theron status and control graphics. This
is an emulator display observation; it does not by itself prove a retail game
handoff, gameplay, active-map identity, party pose, or native Firestaff parity.

All 15 scripted controller events were applied and followed by a matching
controller read exposing the scripted mask. Fourteen witnesses were in
System Card code and one was at non-System-Card PC `$44D2`. This verifies the
observed polling boundary only; it does not establish that the game acted on
the input.

## Capture binding

- Capture ID: `b81ee5f6757547c09112f476e931bebe`
- Media: JP Rev. 1 `TQJP02.bin`, MD5
  `b7afb338ad31be1025b53f9aff12d73a`
- Track 02 projection: MODE1/2048, MD5
  `62a39bbf43415c9739c41c2481080a49`; the wrapper's source binding passed.
- System Card: MD5 `ff1a674273fe3540ccef576376407d1d`
- Reference core: PCE Fast; binary MD5
  `d0ce9f589944776ccd8cabf1bfc81445`
- Snapshot receipt: rendered frame and input-script frame both `5400`, shared
  event sequence `4380256`, surface `512×242`, display rectangle
  `0,4,341,232`.
- Recorded surface SHA-256:
  `6a53a6a787782385d177c63048c6ad74877116ff79947d9d2ce10572245c9dd2`.
- Input timeline:
  `run@120:240,i@420:240,i@720:240,i@1020:240,i@1380:240,i@1740:240,i@2100:240,i@2460:240,i@2820:240,i@3180:240,i@3540:240,i@3900:240,i@4260:240,i@4620:240,i@4980:240`
- Poll verifier: 15/15 events applied, followed by a controller read and
  matching mask read; 2,356,232 total input reads; final witness PC `$44D2`.

## Handoff and provenance limits

The capture wrapper rejected the full handoff. BIOS `$E11D` and CD IRQ were
not observed; the trace has zero game `$E009` dispatches and reports
`transition=missing`. It retained 256 authenticated CD-to-RAM receipts while
the observed CD data-port and target-write streams reached their configured
caps. The complete dynamic source-to-RAM chain is therefore unavailable.
Consequently, do not claim that the displayed view is a verified retail
gameplay frame or infer the active map, start coordinates, heading, or tile
semantics from it. The native start-pose gate remains unresolved.

## Retained artifacts

Raw capture sidecars and the rendered PNG are retained outside Git. The PNG
`theron-frame-5400-display-full.png` has SHA-256
`0d408c7c0bfdf6a43c125e229665a468a16ce610c519b4dc4d1199c58df06964`.
The frame receipt has SHA-256
`a1ec6ea0c5acd0ebae8339d4d1dcf09fffabb241519102ba4ff040def5294007`, and the
wrapper transition receipt has SHA-256
`70fce57f6aa8ad948b9e594dbdc217f2d8d00605eb0630e02ac00d5b633583a9a`.

See the [exact-frame snapshot guide](../../theron/THERON_EXACT_FRAME_SNAPSHOT.md),
[capture readiness record](../../theron/THERON_CAPTURE_READINESS.md), and
[native start-pose audit](theron-runtime-start-pose-source-audit-20261203.md).
