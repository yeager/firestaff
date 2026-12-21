# Theron pre-TII diagnostic capture

The optional Mednafen observer records CPU registers, eight MPR values and
8 KiB of main RAM immediately before the JP $C1FC transfer. It also logs
the current host and guest pad observations. This is a targeted diagnostic
record. It cannot restore a machine or establish complete dungeon parity.

Start with a configured Mednafen 1.32.1 source tree. Apply the existing
`mednafen_1.32.1_theron_motion_receipt.patch` and
`mednafen_1.32.1_theron_motion_input.patch` in that order, then
`mednafen_1.32.1_theron_pretii_diagnostic.patch` from `scripts/` using
`patch -p1`. Rebuild Mednafen. The motion-input source verifier describes
the original source archive and prerequisite patch checks.
The diagnostic patch expects the motion-instrumented `huc6280.cpp` SHA-256
`82054f123f4d737561de8ef2e04b153195b21d93e8cde63d760188326fea564f`.
The resulting file has SHA-256
`31229fc2f1b3a1106a514ee06b4333ec6fe1d5b3597190f2e5ad24f168b88afe`.

Use the isolated motion capture script with an absolute, new private output
directory. Set the diagnostic path before starting it.

```sh
FIRESTAFF_THERON_PRE_TII="$OUT/pre.bin" \
  bash scripts/capture_theron_motion_receipt.sh "$MEDNAFEN" "$SYSCARD" "$CUE" "$OUT"
python3 scripts/verify_theron_pretii.py "$OUT/pre.bin" "$OUT/motion.trace" "$OUT/mednafen.log"
```

The verifier checks the source coordinates, staged coordinates, mapping,
transfer observations and matching input receipt. The record is 7 bytes of
PC, A, X, Y, P and SP, followed by 8 MPR bytes and 8192 RAM bytes. PC is
little-endian. The verifier returns the record's SHA-256 on success.

Set `FIRESTAFF_THERON_PRE_TII_CAPTURE_DIR` to a private directory containing
`pre2.bin`, `pre3.bin` and the corresponding `run2/` and `run3/` logs
to run the optional capture test. Each run must contain `motion.trace` and
`mednafen.log`. Two original JP runs agreed on the targeted fields while
18 other RAM bytes differed. The test deliberately does not require full
RAM equality. Keep all captures and original media outside the repository.

The `theron_v1_native_pretii` test also requires
`FIRESTAFF_THERON_TRACK02_JP_ISO`. It loads the captured RAM and CPU
registers, checks the native pad adapter, and executes the original
source-qualified two-byte transfer. It stops at $C203. The test does not
replay the preceding collision or input decisions.

## Post-transfer instruction comparison

After applying the pre-TII patch, apply
`mednafen_1.32.1_theron_posttii_diagnostic.patch` with `patch -p1` and
rebuild Mednafen. Set `FIRESTAFF_THERON_POST_TII` to a new private file
path when running the motion capture script. The observer writes twenty-two
instruction-boundary records beginning at $C1FC. A complete capture logs
`THERON_POST_TII records=22 complete=1`.

Place two captures named `next22a.bin` and `next22b.bin` in a private directory.
Set `FIRESTAFF_THERON_POST_TII_CAPTURE_DIR` to that directory and
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the original JP ISO when running
`theron_v1_native_posttii`. The test authenticates the ISO, checks the
captured instruction windows against it, and compares twenty-one native
transitions against the captured CPU registers, MPRs and all 8192 RAM bytes.
It also tests corrupted and truncated copies of each capture.

The comparison reports native cycle counts but does not compare reference
timing, interrupts or device state. It begins at the captured transfer
and does not establish the preceding input-to-position path.
