# Theron JP state-only `$D220` pointer capture — 2026-12-02

## Scope and provenance

Three bounded PCE Fast replays used the same emulator-generated state with the
authentic JP Rev. 1 Track 02 CUE and raw BIN. The capture wrapper accepted the
state autoload and authenticated the raw-to-MODE1/2048 projection. Track 02 raw
MD5 was `b7afb338ad31be1025b53f9aff12d73a`; the projected image MD5 was
`62a39bbf43415c9739c41c2481080a49`. System Card 3.0 MD5 was
`ff1a674273fe3540ccef576376407d1d`. The generated state MD5 was
`90888568a0f5dda080751efa5ba352e0` in each run.

Each replay requested one second and enabled the optional pointer trace. The
three independent sidecars recorded 54,486, 75,184, and 62,696 pointer trace
rows in their receipts. They contained 1,342, 1,769, and 1,342
`pointer_regs` rows at logical `$D220`, respectively. None contained the
`trace_truncated` marker. The observed `$D220` rows consistently reported
physical PC `$0D7220`, opcode `$60`, following bytes `$A9 $80`, `A=$00`,
`X=$01`, `Y=$00`, and `S=$F5`; the status register varied. These are recorded
register/byte observations only. No routine meaning is assigned.

The scripted sequence began with twenty zero-delta, no-button updates. Only
12, 17, and 14 updates were emitted in the three runs, so none reached the
scripted positive or negative mouse deltas or the final button sample. The
watched pointer-RAM write count was zero in every capture. This therefore
records a repeatable state-only `$D220` observation under the initial neutral
input samples; it does not demonstrate mouse movement, pointer coordinates,
click behavior, or a game action.

## Reproducibility receipts

| Run | `$D220` register rows | Pointer trace rows | Neutral input updates | Truncation | Pointer-RAM writes |
| --- | ---: | ---: | ---: | --- | ---: |
| 1 | 1,342 | 54,486 | 12 | No | 0 |
| 2 | 1,769 | 75,184 | 17 | No | 0 |
| 3 | 1,342 | 62,696 | 14 | No | 0 |

The retained `$D220` sidecar from run 1 has SHA-256
`c083952fd3f67c9b2e0434eecdc4ace5bd299f0e5bdf59664cbc414142e06af7`;
its transition receipt has SHA-256
`fb9d54c2bff81443c0955647266c2b1049f66f9841a69cda982d582f318d60be`.
Run 2's pointer sidecar SHA-256 is
`b3907748a1edd537a941fe7f9d34e7350e600120b10f574c135b21441b1fb576`;
run 3's is
`0bafa59bbccba7f788c96c05eeb293093c779e9897ac52a67771d605e66f7cb5`.
Raw traces, state, game media, firmware, and emulator binary remain outside
Git.

## Limits and next step

All three receipts report `transition=missing`, zero CD data-port reads, zero
authenticated CD-to-RAM receipts, and zero scripted game-input events. They
autoloadded the emulator-generated state and are not cold-load captures. The
state's guest instruction bytes have not been joined to a uniquely selected
loaded Track 02 occurrence. The neutral samples did not exercise the requested
mouse deltas. Do not infer input, pointer, gameplay, rendering, or native
parity semantics from this result.

Next, produce a cold source-bound capture or a state trace with completed
controlled mouse deltas, bind the executing `$D220` bytes through the authentic
loader to a specific Track 02 occurrence, and join any resulting RAM changes
to the relevant game consumer. See the [pointer-window tooling report](theron-jp-pointer-trace-window-extension-20261202.md),
[prior state-only input report](theron-jp-state-only-pointer-input-follow-up-20261202.md),
and [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
