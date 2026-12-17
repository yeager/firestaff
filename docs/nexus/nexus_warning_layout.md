# Japanese Nexus warning layout

DM.BIN routine `0x060409e0` loads WARNING.BIN and selects a DGT2
resource with its argument. At `0x06040a3a` through `0x06040a58`
it reads the packed coordinate table at `0x0604bcf4` and passes
the position to `0x06023108`. The four entries are (40, 56), (40, 56),
(60, 70) and (24, 42).

The native layout API binds the table to the Japanese DM.BIN identity
and presents the selected canonical DGT2 resource at those coordinates
on the existing indexed M11 surface. Pixels outside the resource remain
unchanged. The host placement uses the raw coordinates as its origin.
The original calls `0x06022898` to map coordinates using runtime
base, offsets and pitch. Those values at warning time remain unverified.
The caller supplies the selector. The game-state conditions
that select and display the warning remain partly understood. The caller
at `0x06021dd0` selects 0 when the status dword at `0x0607952c` is zero.
The path at `0x06021e2c` selects 1 when the status at offset 0x40 is
nonzero and the indirect service returns 2. At `0x06022062`, a zero
stack result selects 2 and can lead to selector 3. The semantics of
these status values and the complete live display path remain open.

## Verification

Run `nexus_v1_warning_layout_real` with `FIRESTAFF_NEXUS_DATA_DIR`
pointing to the local directory containing DM.BIN and the Japanese
warning member. Set `FIRESTAFF_NEXUS_WARNING_JA` if needed.
The test checks all four positions, every surface pixel and palette
entry, and rejection of changed sources. Missing files skip the test.
This verifies source layout and indexed presentation. Saturn display
timing and an independently captured warning screen remain unverified.

## Warning decisions

The native decision helpers model the observed branches of
`FUN_06021cfc` using caller-supplied status and service results.
They request the directory scan or BUP status when needed and report
the warning selector, return value or continuation flag. The caller
must supply the actual scan, service and user response.

The captured configuration identifies the BIOS BUP initialization
service and status callback. Sega's backup library manual describes
the device identifiers and named status results. The numeric service
result 2 is established here by the retail branch comparison.
The helper does not establish a complete live startup path.

Run `nexus_v1_warning_decision_real` with the same data directory.
The test checks the retail instruction anchors and exercises the
observed branch outcomes.

The [Sega backup library manual](https://antime.kapsi.fi/sega/files/ST-162-R1-092994.pdf)
defines BupConfig and BUP_Stat status names.

## Destination mapping

The initializer at `0x0602273e` sets a descriptor with bus base
`0x25e00000`, pitch 512, dimensions 320×224 and zero signed origins.
The frame-8037 WRAM descriptor agrees. The helper reproduces the
32-bit arithmetic of `0x06022898` using a caller-supplied descriptor.
The resulting bus address still needs bounds checking by its consumer.
The descriptor's state at the actual warning time remains unverified.

Run `nexus_v1_warning_destination_real` with
`FIRESTAFF_NEXUS_DATA_DIR` and `FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE`
set to the retail and capture directories. The test checks the
initializer and mapping opcodes, the captured descriptor and signed
arithmetic.

## Indexed VRAM writes

The byte copier at `0x06023124` copies each index and advances the
destination by one. The outer loop adds pitch minus width after each row.
The bounded VRAM helper checks every destination row before writing the
selected Japanese DGT2 plane. It leaves the palette and display state to
the caller. The test uses an explicit descriptor and checks untouched
bytes and failure without partial writes.

Run `nexus_v1_warning_vram_real` with the Japanese warning member in
`WARNING-JA.BIN` under the data directory, or set
`FIRESTAFF_NEXUS_WARNING_JA` to its path. The layout regression uses the
same verified member.
