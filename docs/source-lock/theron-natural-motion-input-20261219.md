# Theron natural motion input receipt

This optional PCE Fast observer extension records the current host gamepad word
and the last guest port read for each SEL value at each existing motion receipt.
It requires the motion receipt patch first. It preserves the original receipt
header and fields. The extra fields are frame, host, read0_frame, read0_host,
read0_nibble and corresponding read1 fields. Frame counts INPUT_Frame calls.
The read nibble is the actual active-low return from INPUT_Read. A zero read
frame means no read has yet been observed. The check assumes a basic two-button
gamepad. The observer never writes guest memory or changes pad values.

Source archive is Mednafen 1.32.1, SHA-256
`de7eb94ab66212ae7758376524368a8ab208234b33796625ca630547dbc83832`.
Pristine PCE Fast input.cpp SHA-256
`ec8d3f5e8f8ddc7198c62f43df6c817e09cfdb7232e3852ccb848dcc608e3f09`.
Extension patch SHA-256 `feb3bfbab6f4f68dc873bf02afbfb2774e827622d978375a59187434a61a6321`. The observer modifies GPL-2.0-or-later
Mednafen sources; retain the upstream notices and observe its license when
redistributing binaries or modifications.

A private natural JP run used the same host key schedule as the motion receipt
capture. Binary SHA-256 `4a991d74a297fa4ef011041b017b2cb66aea05bd017dd71d5de7e2ef5e774357`.
Trace SHA-256 `fed6692b309920442ac3005eb8d9208cc9e4be4e0fed8f19c88e5f535f3cdff3`.
At frame 3924 the changed TII destination was (02,03) to (01,03).
The host word was 0042, II+Left, and both selected port reads occurred in
frame 3924 with active-low nibbles d and b. This establishes temporal
compatibility with the input, without proving the exact guest branch or
excluding earlier input. One run cannot establish general gameplay parity.
The trace and original media remain private.

Use a pristine configured Mednafen 1.32.1 source tree. Apply
`scripts/mednafen_1.32.1_theron_motion_receipt.patch` and then
`scripts/mednafen_1.32.1_theron_motion_input.patch` with `patch -p1`
from its root. Rebuild using the upstream build system and use the isolated
capture script described in the motion receipt document. The source
verifier takes the configured source root, upstream archive and a private scratch
directory. Run `sh scripts/verify_theron_motion_input_source.sh "$SOURCE" "$ARCHIVE" "$SCRATCH"`.
The optional verification commands are

```sh
python3 scripts/verify_theron_motion_receipt.py "$TRACE" --require-move --require-bram-change
python3 scripts/verify_theron_motion_input.py "$TRACE" --require-same-frame
FIRESTAFF_THERON_MOTION_TRACE="$TRACE" python3 tests/test_theron_motion_input.py
```

The optional `theron_v1_native_motion_receipt` CTest compares the captured
host and port values with the native pad adapter and executes the native
$C1FC transfer using the original JP code and observed coordinates. Set
`FIRESTAFF_THERON_TRACK02_JP_ISO` and `FIRESTAFF_THERON_MOTION_TRACE` when
running the test. The test checks the two bounded adapters independently.
It does not establish the intervening guest input-to-coordinate branches.
