# Japanese Nexus warning layout

DM.BIN routine `0x060409e0` loads WARNING.BIN and selects a DGT2
resource with its argument. At `0x06040a3a` through `0x06040a58`
it reads the packed coordinate table at `0x0604bcf4` and passes
the position to `0x06023108`. The four entries are (40, 56), (40, 56),
(60, 70) and (24, 42).

The native layout API binds the table to the Japanese DM.BIN identity
and presents the selected canonical DGT2 resource at those coordinates
on the existing indexed M11 surface. Pixels outside the resource remain
unchanged. The caller supplies the selector. The game-state conditions
that select and display the warning remain partly understood. The caller
at `0x06021dd0` selects 0 when the status dword at `0x0607952c` is zero.
The path at `0x06021e2c` selects 1 when the status at offset 0x40 is
nonzero and the indirect service returns 2. At `0x06022062`, a zero
stack result selects 2 and can lead to selector 3. The semantics of
these status values and the complete live display path remain open.

## Verification

Run `nexus_v1_warning_layout_real` with `FIRESTAFF_NEXUS_DATA_DIR`
pointing to the local directory containing DM.BIN and WARNING.BIN.
The test checks all four positions, every surface pixel and palette
entry, and rejection of changed sources. Missing files skip the test.
This verifies source layout and indexed presentation. Saturn display
timing and an independently captured warning screen remain unverified.
