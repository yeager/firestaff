# Native System Card IRQ1 handoff

The native handoff starts at $E870 after CPU IRQ entry. It reuses the
existing source projections for the System Card prefix, the direct
$2202 game dispatch and the game VDC status read. The live mapped bus
owns stack, RAM, VDC and timing. A direct game dispatch acknowledges
the VDC once and returns the existing live IRQ route.

When $20F5 bit 1 is clear, the handoff stops after the $E876 prefix
at $E87E or $E8B9. The caller owns the subsequent System Card work.
An interrupted result can leave partial CPU/device progress. The
caller must recover or discard that state.

The native handoff selects the source-projected BIOS prefix. It does
not require a BIOS ROM in the runtime bus. The normal source reader
continues to require mapped ROM checks when used in reference mode.
The authenticated System Card v3 bytes are checked in the optional
test only. The caller must own native IRQ vector delivery and the
live mapping shadow. Code and dispatch pointers must remain stable
during the bounded fragment.

Set FIRESTAFF_THERON_SYSCARD_RAW to the original 512-byte-headered
System Card v3 image and FIRESTAFF_THERON_TRACK02_JP_RAW and/or
FIRESTAFF_THERON_TRACK02_RAW to original Track 02 BINs. The test
checks the BIOS identities and source instructions, then runs the
native handoff with no BIOS mapped. It also checks the System Card
work boundaries and invalid mappings. It returns 77 without media.
