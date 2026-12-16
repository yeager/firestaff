# Theron JP cold movement reference

The optional reference check verifies a single private PCE Fast capture.
At frame 4400 the guest polls II+UP (mask $12). At frame 4408 the source
instruction $6E:C1FC copies $20B4/$20B5 to $2040/$2041 using TII.
The sampled active position changes from (2,3) to (3,3), with direction 1
unchanged. The later $C490–$C4A0 stores copy the position to the separate
$27EE–$27F1 pose fields. This is one successful movement observation.
It does not establish collision behavior generally or native parity.

## Run the optional check

Provide the following environment variables with paths to private artifacts.
All six must be configured together. With no variables set, CTest reports a
skip. Partial configuration and identity or evidence mismatches fail.

- `FIRESTAFF_THERON_V1_GAMEPLAY_IIUP_CAPTURE` points to the capture directory
  containing `input.tsv`, `pose.tsv`, `writers.tsv`, `run.sh` and the
  pinned `screen-*.png` files.
- `FIRESTAFF_THERON_V1_GAMEPLAY_IIUP_ISO` points to the authentic JP Track 02 ISO.
- `FIRESTAFF_THERON_V1_GAMEPLAY_IIUP_TRACK` points to its raw Track 02 BIN.
- `FIRESTAFF_THERON_V1_GAMEPLAY_IIUP_CUE` points to the capture CUE.
- `FIRESTAFF_THERON_V1_GAMEPLAY_IIUP_BINARY` points to the instrumented PCE Fast
  executable used for the capture.
- `FIRESTAFF_THERON_V1_GAMEPLAY_IIUP_BIOS` points to the System Card 3.0 image.

Run `python3 scripts/verify_theron_v1_gameplay_iiup_jp.py` or
`ctest --test-dir <build> -R '^theron_v1_gameplay_iiup_jp$' --output-on-failure`.
The script also accepts the corresponding six lowercase command-line options.
The check pins artifact identities, reads source instructions from the ISO,
and verifies ordered input and position writes plus the subsequent pose copy.
Window screenshots were sampled asynchronously and do not establish exact
frame timing. The CUE hash does not authenticate its referenced audio files.

## Evidence handling

Keep media, firmware, executable, captures and launch scripts outside Git.
The capture used a cold start with isolated empty save and state directories,
no autosave, and a scripted input sequence. The startup sequence and exact
launch command are recorded in the private `run.sh`. The PCE Fast
instrumentation adds a scripted II+UP mask and logs guest pad reads, bounded
main-RAM writes and IRQ pose snapshots. The reference executable is a
verification dependency only. Firestaff runs natively.

A new capture must be reviewed independently before updating any identity
pins. Confirm the full media hashes, the instrumented executable and source
provenance, input sequence, shared event order, source opcode bytes and the
before/after snapshots. Never replace a missing capture with generated data.
The pinned source mapping applies to the recorded bank copies.
