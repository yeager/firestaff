# Theron JP System Card exchange operands v2 — authentic capture — 2026-12-02

## Result

An authentic JP cold capture exercised the corrected v2 exchange-operand
observer. The source and branch verifier passed three consecutive runs over
1,311 operand rows: 1,237 `$E1C2` comparisons and 74 `$E1E8` scan reads. This
recaptures the previously invalid `$E1E8` evidence with the HuC6280 indirect
addressing implemented by v2.

The full capture package remains rejected. The emulator emitted only 8 of 11
planned input events, the `$E11D` BIOS carry branch was not observed, and no
CD IRQ callback, game-main-RAM `$E009` dispatch, or loader TII transfer was
recorded. The operand result is accepted only for its source- and
branch-joined operand claim; it proves no launch handoff or gameplay.

## Authentic media and execution

- Raw Japanese Track 02 MD5: `b7afb338ad31be1025b53f9aff12d73a`.
- MODE1/2048 ISO projection MD5: `62a39bbf43415c9739c41c2481080a49`.
- Raw-to-ISO binding passed for all 3,221 payload sectors projected from raw
  sectors 224–3,444.
- Original System Card input MD5: `ff1a674273fe3540ccef576376407d1d`.
- Instrumented runtime System Card copy MD5:
  `38179df8f4ac870017db21ebcbf53114`.
- Mednafen module: `pce_fast`; binary MD5:
  `9ed175cc16f2cf7fe94d774184eab1a1`.
- Capture ID: `f1ae9ba6fec7484c820f43e21a26466a`.
- Input plan: `run@120:240,i@420:240,i@720,i@960:8,i@1200,i@1440:11,i@1680,i@1920,i@2160,i@2400,i@2640:240`.

The replay used the authentic retail CUE, authentic raw Track 02 source, and
original System Card image. Media were kept on TRV2 and were not added to Git.

## v2 operand evidence

The v2 trace header identifies `mednafen-pce-fast-theron-syscard-exchange-operands-v2`.
At `$E1E8`, opcode `B2 EC` loads through the zero-page pointer at `$EC`, without
Y indexing. A representative captured row is:

```text
exchange_scan index=1237 event_sequence=121201 logical_pc=e1e8 a=00 pointer_mpr=f8 pointer=2cd5 pointer_bytes=d5,2c y=ff logical=2cd5 physical=1f0cd5 data_mpr=f8 data_value=00 remaining=004a valid_mask=5
```

The logical and physical read addresses correspond to `$2CD5`, the pointer
value. The verifier rejects using `$2CD5 + Y` and also joins each operand row
to a source-checked decision and its subsequent branch successor. Results:

| Check | Result |
| --- | ---: |
| Operand rows | 1,311 |
| `$E1C2` source- and branch-joined comparisons | 1,237 |
| `$E1E8` pointer reads | 74 |
| Truncation | None |
| Repeated verifier loops | 3 passes |

## Capture boundary

The run ended with 8 scripted events emitted from the 11-event plan.
`transition=missing`; `cd_irq_callbacks=0`,
`game_main_ram_e009_dispatches=0`, and `main_ram_loader_tii_transfers=0`.
The return-follow trace again recorded the BIOS helper's `$2CD1 → $4000`
indirect target, but did not observe `$E11D`. This is a BIOS return target,
not evidence that the game received input or entered gameplay.

## Evidence location and hashes

The private capture remains on TRV2 at:

`/home/trv2/.cache/firestaff-theron-v2-recapture-20261202/capture/operand-v2-run1/`

| Artifact | SHA-256 |
| --- | --- |
| `theron.trace.system-card-exchange-operands` | `1b1e41397c19040502021b4025e8818bd3cb83cfa0b74aa007dd7a9c9f7e4aae` |
| `theron.trace.system-card-decision` | `b4f7c3753717e3ccf5997256784ded59c8c69ad48ff8e1682b99a1d1b1cc0b38` |
| `theron.trace.system-card-branch-successor` | `6ed7da4c2c47e712749d01e4c1a4736d405df1166a29e96a5972396c925d74e2` |
| `theron.trace.system-card-return-follow` | `eb337b53463a952c1e58f62bcfc268c62bc435905a6856bd5561d76698cad8de` |
| `theron.trace.transition` | `6cc51a72d8fd1b845860add5855824de67e9bf1e45715e2edd7c37be00c564ab` |

## Next step

Keep this authentic v2 operand result and the earlier `$E1C2` comparisons
separate from the rejected full-package status. Adjust the cold input schedule
so all planned events can be emitted under the bounded trace load, then require
the existing game-owned poll and `$E209`/`$E11D` handoff gates before claiming
launch or gameplay.
