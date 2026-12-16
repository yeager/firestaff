# Theron V1 native VDC device

The native device combines the VDC write transport, VRAM, buffered VRR
reads, incremental VRAM DMA, SAT DMA and indexed scanline rendering.
The host supplies scanline scroll offsets and schedules DMA cycles, VBlank
and scanline ends. The device does not schedule CPU instructions or
interrupt acknowledgement.

The frame API renders a stable device snapshot to a caller-owned buffer of
16-bit VCE indices. It checks dimensions, stride and capacity before writing.
The caller supplies display dimensions and scroll. Palette conversion and
changes during a frame remain outside this API.

Writing the high byte of MARR loads the VRR buffer. Reading the high
VRR port advances MARR by the configured increment and prefetches the next
word when register 2 is selected. The initial address must be in VRAM.
The subsequent prefetch masks the address to 15 bits, following the
PCE Fast reference behavior. Invalid initial addresses produce a failed
read instead of accessing outside the native buffer.

The rectangle bridge writes its tile results through the native VWR
transport. It requires the one-word VDC increment and validates the
destination range before writing. It does not reproduce the original
CPU's VRR read sequence or its register side effects. The rectangle
transform and its source evidence are described in
[Theron V1 rectangle drawing](THERON_V1_RECT_DRAW.md).

The masked-plane bridge projects the $B9B9–$BA03 transfer using the same
word address for MARR and MAWR. It reads 32 VRR bytes, applies the
bounded $BA05 plane transform and writes 32 bytes through VWR. It
requires a one-word increment and rejects addresses that would wrap
the 16-word transfer. The caller supplies the source lookup mask,
control byte and row parameters. CPU interrupt timing remains outside
the bridge. Its test accepts the existing causal verifier's
`--native-helper` option for comparison with captured tiles.

The device tests cover buffered reads, address limits, DMA and
background/sprite composition. The optional authentic frame tests
compare all 64,000 active pixels for the pinned JP frames. They validate
composition from captured device state. World-to-drawing command
generation and complete native frame scheduling remain separate work.

An optional VWR observer reports each mapped CPU word commit after the
write. It supports native debug traces and comparison with original
VWR address order. DMA writes remain visible through the DMA cycle API.
