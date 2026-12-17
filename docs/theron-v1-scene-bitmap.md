# Theron scene bitmap execution

The $C515 entry runs $C4AB, which adjusts the clipping cursor, skips encoded
records using $C567/$C597 and installs the eight lookup operands. The
begin helper executes that setup and saves the first row destination.

Each tile executes $C618, including shared-stream MPR3 selection, $C5E1 block
resolution, the source operand patches, partial-row preparation and the
existing plain or masked VDC transfer. It then decrements $C4. The row action
identifies the $C529 trampoline. The caller must execute that source-owned
callback before calling row_resume. The resume helper restores the row
destination, skips the next source records, decrements $8E and either starts
the next row or finishes $C515.

Source code and tables must be mapped, including writable code for the
source's operand patches. Bus accesses must be ordinary and non-failing,
with source data separate from scratch. MPR callbacks must immediately apply
their changes. The implementation accepts binary arithmetic, $92/$24 in
0..7, and VDC destinations below $7FF8. It rejects unsupported tile inputs
before writes. CPU flags, stack, IRQ timing, the $C529 callback and the
surrounding $C1DF call remain caller-owned.

The optional FIRESTAFF_THERON_DRAW_FLOW_TRACE test uses a private cold JP
PCE Fast trace with SHA-256
f2fe8b00d02c6f8a52bdde2ab33d862fe2c7a8bb2bd4b5b6247a93d7c3c63825.
It compares complete captured zero-page and bound bytes, MPR3/5 and the
eight $C4AB patch bytes across $C515 to $C522, $C618 to the next
column or row boundary, and $C530 to the next row or return. Source banks
are reconstructed from authenticated media. The trace does not compare
VRAM contents or establish the row callback's effects. The VDC transfer
uses the existing bitmap flow implementations.
