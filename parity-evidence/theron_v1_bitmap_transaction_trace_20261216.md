# Bitmap upload transaction trace comparison

The optional C trace test replays the native $B9A1–$B9F0 adapter against
a private Mednafen PCE Fast capture. It seeds the live bus from the
$B9A1 snapshot. For readback transactions, it seeds VRAM using the
$B9EE snapshot before the $BA05 buffer mutation. It compares the final
bus buffer and $A7/$A8/$A9 with the $B9F0 snapshot, then checks the
32 actual TIA port bytes, selected register, MAWR progression, and
native VWR observer commits.

The capture format starts with
`source=mednafen-pce-fast-theron-transaction-v1 frame=4231-4233`.
Each transaction contains a `snapshot` at $B9A1, an optional
`snapshot` at $B9EE, a `snapshot` at $B9F0, and 32 ordered
`upload` rows from the $B9FC TIA. Snapshots contain the frame, PC,
zero-page values, destination and 32-byte buffer in hexadecimal.
Upload rows contain the frame, source and destination addresses,
selected register, MAWR before and after the write, CR and byte value.
The private trace is not distributed.

The isolated cold JP capture yielded 60 complete transactions,
including five readbacks. All 1,920 uploaded bytes were zero.
The native synthetic transaction test independently covers nonzero
buffers and masks. The capture does not establish US runtime behavior,
other source states, timing or full scene rendering.

Build the test with the native bitmap transaction, selection, readback
and buffer mutation sources, plus the native VDC device, write transport,
DMA, SAT DMA, VRR, background and sprite sources. Add `-Iinclude`
and pass the private transaction TSV as the sole argument.
