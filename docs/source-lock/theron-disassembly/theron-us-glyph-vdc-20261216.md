# US glyph VDC transfers

At US $71:A1F6 the source selects MARR, loads the tile address,
selects VRR and reads 32 bytes through alternating VDC data ports.
After composing the tile it selects MAWR, loads the same address,
selects VWR and writes the 32 bytes through the data ports.

The adapter executes these transfers for each span from the source
tile plan in order. Later reads therefore see earlier writes when
tiles overlap. It requires the one-word VDC increment and mapped
physical tiles. Invalid arguments are rejected before device writes.
The caller owns glyph preparation, cursor advance, interrupts and
display timing. The adapter models port operations without CPU cycles.

The source sequence is covered by the US glyph compositor instruction
verifier. The VDC test checks port commits, address order, overlapping
tiles, boundary rejection and final register state.
