# Native HuC6270 device composition

The native device combines the CPU port transport, VRAM DMA cycles,
SAT transfer and indexed scanline rendering. CPU writes to SATB
schedule a transfer. The host supplies DMA cycles, VBlank and
scanline completion boundaries, current background scroll offsets
and display width. The device exposes pending interrupts for host
acknowledgement.

The indexed renderer uses MWR's BAT dimensions and CR's background
and sprite enable bits. The authenticated JP frame 3800 regression
compares its output with the capture renderer and the original
64,000 active pixels. Unit tests cover port-driven writes, transfer
scheduling and layer composition.

This device does not schedule the video clock, emulate the CPU or
generate Theron's world geometry. Native gameplay still needs the
source-derived world drawing and input paths connected to it.

The cold JP gameplay frame 4300 also matches all 64,000 active
pixels. The optional regression verifies the private capture's
hashes using FIRESTAFF_THERON_FRAME4300_PREFIX.

PCE Fast's VWR path skips writes when MAWR is outside the mapped
32K-word VRAM range and still advances the 16-bit address. The native
transport follows this behavior, including wrap at $FFFF.
