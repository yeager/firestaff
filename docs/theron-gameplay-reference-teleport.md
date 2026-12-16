# Theron JP open-teleporter reference

This optional check verifies one private cold PCE Fast capture. II+DOWN
is polled at frame 4550 and the position copy writes (2,3). At frame
4647 the guest enters $C23F, passes the open $A0 tile check, reaches
$C27A and passes the $BA/$BB copy gate. $6E:C2AF copies $B4/$B5 =
(6,0) to $2040/$2041. At frame 4659 $6E:C1FC recopies (6,0).
The quiet input interval covers frames 4568–4647. The trace establishes
the source branch and copy, including the absence of a fresh pad input
in that interval. It does not prove a general teleport scheduler, the
exact underlying descriptor identity, or a native implementation.

## Optional verification

Set all six private paths together.

- `FIRESTAFF_THERON_V1_GAMEPLAY_TELEPORT_CAPTURE` is the directory containing
  `branch.tsv`, `destination.tsv`, `input.tsv`, `pose.tsv`, `writers.tsv`
  and `run.sh`.
- `FIRESTAFF_THERON_V1_GAMEPLAY_TELEPORT_ISO` is the authentic JP Track 02 ISO.
- `FIRESTAFF_THERON_V1_GAMEPLAY_TELEPORT_TRACK` is the raw Track 02 BIN.
- `FIRESTAFF_THERON_V1_GAMEPLAY_TELEPORT_CUE` is the capture CUE.
- `FIRESTAFF_THERON_V1_GAMEPLAY_TELEPORT_BINARY` is the instrumented PCE Fast
  executable used for this capture.
- `FIRESTAFF_THERON_V1_GAMEPLAY_TELEPORT_BIOS` is the System Card 3.0 image.

Run `python3 scripts/verify_theron_v1_gameplay_teleport_jp.py` or
`ctest --test-dir <build> -R '^theron_v1_gameplay_teleport_jp$' --output-on-failure`.
The corresponding six lowercase CLI options are also supported. No paths
configured yields a skip. Partial configuration or mismatched identities
fails. The verifier checks the source bytes, guest polls, ordered branch
trace, TII writes and IRQ snapshots.

Keep all media, firmware, executables and captures outside Git. The private
launch script records the input sequence and launch options. The CUE hash
does not authenticate its referenced audio. Review a new capture's source,
instrumentation, event order and live state before changing any pins.
Emulation is for verification only. Native Firestaff has no emulator or BIOS
runtime dependency.
