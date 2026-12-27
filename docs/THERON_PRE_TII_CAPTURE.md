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

## Tile lookup comparison

Apply the tile gate and tile lookup diagnostic patches after the post-TII
patch when building the private Mednafen diagnostic. The same
`FIRESTAFF_THERON_POST_TII` output variable writes a `TPST0002` capture
containing initial and final physical CD RAM and instruction records.

Set `FIRESTAFF_THERON_LOOKUP_CAPTURE_DIR` to a private directory containing
`lookup1.bin` and `lookup2.bin`, and set
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the original JP ISO. Run
`theron_v1_native_lookup` to compare the command, tile gate and tile lookup
owners through $50FD. Two authentic captures cover 79 transitions with CPU,
MPR and main RAM equality at each boundary and physical CD RAM equality at
the end. The PLP owner preserves the observed status byte. The test rejects
damaged captures and invalid media. Reference timing, interrupts and other
device state remain unverified. Keep captures and original media outside Git.

## Post-lookup comparison

Apply the post-lookup diagnostic patch after the tile lookup patch.
Set `FIRESTAFF_THERON_POSTLOOKUP_CAPTURE_DIR` to a private directory with
`postlookup1.bin` and `postlookup2.bin` and set
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the original JP ISO.
The `theron_v1_native_postlookup` test compares 87 transitions to $C332
on two authentic captures. CPU, MPR and main RAM match at each boundary,
and physical CD RAM matches at the end. Reference timing, interrupts and
other device state remain unverified.

## Main selection comparison

Apply the post-select diagnostic patch after the post-lookup patch.
Set `FIRESTAFF_THERON_POSTSELECT_CAPTURE_DIR` to a private directory with
`select1.bin` and `select2.bin` and set
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the original JP ISO.
The `theron_v1_native_postselect` test shares the post-lookup comparator.
Two authentic captures verify 93 transitions through $C446, including the
native main-selection owner. CPU, MPR and main RAM match at each boundary
and physical CD RAM matches at the end. Reference timing and devices remain
unverified.

## Main branch comparison

Apply the post-branch diagnostic patch after the post-select patch.
Set `FIRESTAFF_THERON_POSTBRANCH_CAPTURE_DIR` to a private directory with
`branch1.bin` and `branch2.bin` and set
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the original JP ISO.
The `theron_v1_native_postbranch` test shares the post-lookup comparator.
Two authentic captures verify 97 transitions through $C446 to $C14E,
including CPU, MPR, main RAM and final physical CD RAM.

## Main copy comparison

Apply the post-copy diagnostic patch after the post-branch patch.
Set `FIRESTAFF_THERON_POSTCOPY_CAPTURE_DIR` to a private directory with
`copy1.bin` and `copy2.bin` and set
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the original JP ISO.
The `theron_v1_native_postcopy` test shares the post-lookup comparator.
Two authentic captures verify 101 transitions through $C14E, including
the TII, PLP and return to $C48E. CPU, MPR and main RAM match at each
boundary and physical CD RAM matches at the end. The main-init PLP
preserves the pulled status byte. An optional
`THERON_UNFIXED_MAIN_COMPARE` executable checks the original regression.
Reference timing and devices remain unverified.

## Facing handoff comparison

Apply the post-facing diagnostic patch after the post-copy patch.
Set `FIRESTAFF_THERON_POSTFACING_CAPTURE_DIR` to a private directory with
`facing1.bin` and `facing2.bin` and set
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the original JP ISO.
The `theron_v1_native_postfacing` test shares the post-lookup comparator.
Two authentic captures verify 108 transitions through $C48E to $5104,
including CPU, MPR, main RAM and final physical CD RAM.

## Facing return comparison

Apply the post-return diagnostic patch after the post-facing patch.
Set `FIRESTAFF_THERON_POSTRETURN_CAPTURE_DIR` to a private directory with
`return1.bin` and `return2.bin` and set
`FIRESTAFF_THERON_TRACK02_JP_ISO` to the original JP ISO.
The `theron_v1_native_postreturn` test shares the post-lookup comparator.
Two authentic captures verify 115 transitions through $5104 to $C4A3,
including CPU, MPR, main RAM and final physical CD RAM.

## Facing selection and collision gate

Apply the facing-select and collision-gate diagnostic patches after the
post-return patch. Set `FIRESTAFF_THERON_FACING_SELECT_CAPTURE_DIR` to
the private directory containing `select1.bin` and `select2.bin`.
Set `FIRESTAFF_THERON_COLLISION_GATE_CAPTURE_DIR` to the directory
containing `gate1.bin` and `gate2.bin`. Both tests also require the
original JP ISO in `FIRESTAFF_THERON_TRACK02_JP_ISO`.

The facing selection comparison covers 121 transitions to $C4DC.
The collision gate covers 123 transitions to $C4E0. Both compare CPU,
MPR and main RAM at every boundary and physical CD RAM at the end.
The latter reaches the timed scene handoff.

## Timed scene far handoff

Apply the post-far diagnostic patch after the collision-gate diagnostic.
Set `FIRESTAFF_THERON_POSTFAR_CAPTURE_DIR` to a private directory containing
`probe2.bin` and `probe3.bin`. Set `FIRESTAFF_THERON_TRACK02_JP_ISO` to
the original JP ISO. The `theron_v1_native_postfar` comparison starts at
$C1FC with the live $CE07 stack and checks 181 boundaries through $6E:$D156.
It compares CPU, mapper and main RAM at each boundary, the live instruction
windows, and physical CD RAM at the final handoff.

## Timed far helper return

Apply the post-$D156 diagnostic patch after the post-far diagnostic.
Set `FIRESTAFF_THERON_POSTD156_CAPTURE_DIR` to the private directory
containing `probe3.bin`. The `theron_v1_native_postd156` comparison
checks 214 transitions through the inline helper and its return to $D15A.
The final live instruction window and physical CD RAM must also match.

## Timed transfer and scan prefix

Apply the post-$D15E and post-$D17E diagnostic patches in order after the
post-$D156 diagnostic. Set `FIRESTAFF_THERON_POSTD15E_CAPTURE_DIR` and
`FIRESTAFF_THERON_POSTD17E_CAPTURE_DIR` to their private directories.
Each contains `probe1.bin` and `probe2.bin`. The comparisons execute
the native TII owner with a bound clock and check the captured CPU, mapper,
main RAM, live instruction windows and final physical CD RAM. The scan
comparison ends before the next branch body.

## Collision scan return

Apply the post-$D1B7 diagnostic after the post-$D17E diagnostic.
Set `FIRESTAFF_THERON_POSTD1B7_CAPTURE_DIR` to the private directory
containing `probe1.bin`. The post-$D17E test also discovers the
collision scan return comparison when this directory is configured.
The comparison covers 256 transitions through $D1B7 to $4578.

## Timed helper after the collision scan

Apply the post-$4578 diagnostic after the post-$D1B7 diagnostic.
Set `FIRESTAFF_THERON_POST4578_CAPTURE_DIR` to the private directory
containing `probe1.bin`. The post-$D17E test discovers the comparison.
It checks 273 transitions through the mapper restore and timed transfer
to $4622 against the captured CPU, mapper and memory state.

## Far helper return

Apply the post-$4622 diagnostic after the post-$4578 diagnostic.
Set `FIRESTAFF_THERON_POST4622_CAPTURE_DIR` to the private directory
containing `probe3.bin`. The post-$D17E test discovers the comparison.
It checks 296 transitions through the timed transfer and far return to $C554.

## Second far call

Apply the post-$C554 diagnostic after the post-$4622 diagnostic.
Set `FIRESTAFF_THERON_POSTC554_CAPTURE_DIR` to the private directory
containing `probe1.bin`. The post-$D17E test discovers the comparison.
It checks 433 transitions through the second far call to $C559.

## Selected slot check

Set `FIRESTAFF_THERON_POSTC559_CAPTURE_DIR` to the private directory
containing `probe1.bin`. The post-$D17E comparison checks 446 transitions
through $C576 against the captured CPU, mapper and memory state.

## Selected slot copy setup

Set `FIRESTAFF_THERON_POSTC576_CAPTURE_DIR` to the private directory
containing `probe1.bin`. The comparison checks 452 transitions through
the $C160 branch to $C14E.

## Selected slot copy return

Set `FIRESTAFF_THERON_POST5D4A_CAPTURE_DIR` to the private directory
containing `probe1.bin`. The comparison checks 457 transitions through
the clocked $C14F copy and return to $5D4A.

## Selected slot gateway

Set `FIRESTAFF_THERON_POSTC23E_CAPTURE_DIR` and
`FIRESTAFF_THERON_POSTC24D_CAPTURE_DIR` to the private capture directories.
Set `FIRESTAFF_THERON_POSTC282_CAPTURE_DIR` for the tile-query branch.
Set `FIRESTAFF_THERON_POSTC28A_CAPTURE_DIR` for its selected $C282 continuation.
Set `FIRESTAFF_THERON_POST50F4_CAPTURE_DIR` for the nested $50F1 predicate.
Set `FIRESTAFF_THERON_POST4FBB_CAPTURE_DIR`,
`FIRESTAFF_THERON_POST50F9_CAPTURE_DIR` and
`FIRESTAFF_THERON_POST50FD_CAPTURE_DIR` for the subsequent predicate
and mapper calls. The 611-record $50FD capture has SHA-256
`fb0a635c7b6736c604da850d422cb28c91a74166ba2316c97c89a428b9f7c4bb`.
The $50FB relative call retains its return frame through both $44E7
mapper calls and the $4FA7 lookup.
Set `FIRESTAFF_THERON_POSTC28D_CAPTURE_DIR`,
`FIRESTAFF_THERON_POSTC2A6_CAPTURE_DIR` and
`FIRESTAFF_THERON_POST5034_CAPTURE_DIR` for the slot return and setup.
The 625-record $5034 capture has SHA-256
`8a7f60a39815ee3ef87b24ff8732f4025c9a4a98f626acdd3497677b358111b4`.
The comparison checks the JSR and its live return frame.
Set `FIRESTAFF_THERON_POST4FC2_CAPTURE_DIR` for the nested builder call.
The 627-record capture has SHA-256
`8a606da0d0304b6d1452c8dfb04b85cb16ba323b27241c03ca0d6952821d3b2a`.
The BSR and JSR retain both return words at the $4FC2 entry.
Set `FIRESTAFF_THERON_POST453A_CAPTURE_DIR` for the nested query entry.
The 628-record capture has SHA-256
`58eccbb2c244cb81ef55bb39614a78a41a5204b1bc94e89ec87affb5d6f8ed98`.
The 558-record JP capture has SHA-256
`2c9b8bd498b70ca1bd09b8bc027712e4a30503125ed7e64eef87064b99a16ef2`.
The native comparison follows the $C28A call, the $4FB2 comparison
and the return to $50F4 with the live mapper and stack.
The comparison checks the $5D4A mapper gateway, the inline helper and
the clocked $C246 copy with the live $C578 outer return frame.

Set `FIRESTAFF_THERON_POST4FC6_CAPTURE_DIR` and `FIRESTAFF_THERON_POST4FD0_CAPTURE_DIR` for the nested JP predicates.
The 660- and 673-record captures have SHA-256
`35d1ad2a8c7b77268fa43e9984d2d84f3ae4d6987a4cec050c16136f211717ab` and
`7e6d5425b6e4eebca98f193a344c6ec7d62cac0a6b944f9fd24110b0b167c43b`.

Set `FIRESTAFF_THERON_POST4FF1_CAPTURE_DIR` and `FIRESTAFF_THERON_POST4FF4_CAPTURE_DIR` for the nested square lookup.
The 742- and 788-record captures have SHA-256
`4939900b4421901a64a0f2a821fce7d967578c83458dc3a687fd4771ff2395bc` and
`4b67568c587eedc72984c50898e7a67e8ac86480413bf53fe7034e96928f93e2`.

Set `FIRESTAFF_THERON_POST5021_CAPTURE_DIR` for the JP square scan.
The 820-record capture has SHA-256
`9a5f7c1a35106a7d0a60799e1b817879b9cce58b99b99d080c710cb7aa8e396d`.

The JP startup path now owns the $4B8B mapper setup through the $BA4A call.
The US wait return restores the saved MPR5 bank after the row callback.
Native movement and persistent save and reload remain unverified.

The JP bitmap continuation reacquires its owner from the authenticated
$4B1C BSR frame. The US $5B62 path validates its distinct low-bank caller
frame. Native movement and persistent save and reload still require a
complete strict replay and interactive verification.

The JP low-bank bitmap now retains the $4B2C caller through the $BA4A
transfer and rectangle owner. The US $5BE6 lookup retains its $C67F
caller through the shared type routines. Native movement and persistent
save and reload still require end-to-end verification.
