# Theron source plane mask

The JP and US Track 02 projections repeat the four-plane write at `$BA18–$BA43`.
Each plane loads its old byte, ANDs `$A8`, and conditionally ORs `$A9` when
the corresponding bit of `$B7` is set. The preceding setup stores the mask
in `$A9` and its complement in `$A8`. The native helper models those four
byte operations for one row and a complete 32-byte, 8×8 tile. Tile bytes
are arranged as eight plane-0/1 pairs followed by eight plane-2/3 pairs.

The source verifier checks all fourteen copies per edition against the
authenticated BIN identity and the SHA-256 of the 44-byte write sequence.
CTest also executes the original instruction block on varied inputs and
compares its output with the native helper. The C test independently checks
every old byte, mask and four-bit color combination.
The tile helper is also compared with complete traced VRAM groups.
The optional reference capture observed VRAM read/modify/write at this
boundary. Its map and pose ownership remains unresolved. The helper does
not choose the mask, color, destination, or VDC transfer. See the
[causal transport probe](theron-pce-fast-causal-tia-vwr-probe-20261216.md).
