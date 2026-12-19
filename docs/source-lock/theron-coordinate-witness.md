# Selected coordinate changes in a private JP witness

The native source reference is commit `08946aef7efde50831993f6ea3644f1a6eb7d783`.
The witness is a sparse observation of selected RAM changes at instruction
boundaries. It reports the previous instruction as a candidate writer.
Unchanged writes, omitted addresses and control flow are not recorded.
IRQ entry is sampled separately. The bank field is MPR6 and identifies code
only for PCs in the MPR6 window. Host and pad observations do not establish an
atomic controller read or a complete dependency chain.

In the retained JP run at frame 3900, host 0042 and active-low pad nibbles d/b
were observed. The selected changes were $28B8 to $42 at $6D:44DC,
$2045/$2046 to $01/$03 at $6D:CEA6/CEAA, $20B4/$20B5 to $01/$03
at $6E:C16F, and $2040 from $02 to $01 at $6E:C1FC. $2041 did not
change at that last instruction. The source at CEA4 and CEA8 loads zero-page
BA and B9 respectively. The witness alone does not establish how the pad
produced those values or whether every unchanged destination was written.

The native scene-main-init C16F path requires an active startup frame.
The gameplay game-command C1FC owner copies the staged pair. The collision
gate and continuation model separate collision-related operations, including
the intermediate CDEF/CDF3 changes. Do not equate these intermediate values
with the final coordinates or assume that the startup owner is available in
gameplay. General movement, collision and map parity remain unverified.

## Provenance and verification

The retained trace SHA-256 is
`bcd70d3d4a70b3aa747353d2908178a3db179b461dda464b967b4093a1d69de0`.
The JP Track02 ISO SHA-256 is
`9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5`.
The source hashes are checked by the verifier. Media and the raw trace are
private and are not included in the repository.

```sh
python3 scripts/verify_theron_coordinate_witness.py "$WITNESS" \
  --source "$NATIVE_CHECKOUT" --track "$TRACK02"
```

The verifier locks the exact retained receipt and rejects a different hash.
A fresh capture is timing dependent and will not reproduce that hash.
For a new observation, inspect the trace separately. The verifier does not
validate a new capture or prove causal ordering between every instruction.

## Optional observer

The incremental PCE Fast patch is
`scripts/mednafen_1.32.1_theron_coordinate_witness.patch`. It modifies
Mednafen 1.32.1, licensed GPL-2.0-or-later. Retain the upstream notices and
comply with that license when redistributing modified sources or binaries.
Start with pristine configured sources. Apply the motion receipt patch, then
the motion input patch, then this patch, using `patch -p1` from the source
root. The huc6280.cpp before/after SHA-256 values are
`82054f123f4d737561de8ef2e04b153195b21d93e8cde63d760188326fea564f` and
`1311a013236c668e44d445603f4183c0378ac3999ae4b81dab93d0c0df0713d2`.
Rebuild with the upstream build system.

The existing isolated capture launcher can inherit a witness path. Use a new
private path outside the capture directory, since the observer opens it
exclusively. The input schedule is timing dependent.

```sh
FIRESTAFF_THERON_MOTION_WITNESS="$WITNESS_NEW" \
  sh scripts/capture_theron_motion_receipt.sh "$MEDNAFEN" "$SYSCARD" "$CUE" "$CAPTURE_NEW"
```

The observer arms at the selected MPR6/PC pair and stops recording after
100,000 changes. It never writes guest memory. A missing or truncated trace
is inconclusive. The retained observer binary SHA-256 was
`0b289aad0134c9adb589dd7049bda0f7c8fc62b7246bcb9227d7358584a30d34`;
builds may differ by toolchain.
