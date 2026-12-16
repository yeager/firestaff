# HuC6270 VRAM DMA cycles

PCE Fast `src/pce_fast/vdc.cpp` implements VRAM-to-VRAM transfers in
`DoDMA` and starts them on the high-byte write to LENR ($12).
DCR ($0F) bits 2 and 3 select source and destination decrement.
The source alternates reads and writes, advances both addresses after
each write and finishes when LENR decrements to $FFFF. DCR bit 1
requests the completion interrupt.

The native helper models individual cycles using the same register
shadow as the CPU write transport. The caller schedules available
cycles and handles the interrupt. Unmapped source reads are rejected
because their hardware value is undefined. Unmapped destination
writes consume a cycle without changing VRAM. SAT DMA and cache
invalidation are outside this helper.

The optional PCE Fast observer records internal VRAM DMA writes and
their source addresses. The merged verifier orders these writes with
CPU VWR commits using the shared event sequence and compares touched
words against the exact-frame snapshot. It requires a matching frame
receipt and DMA boundary. It checks recorded writes, not the native
DMA cycle scheduler or the values of untouched words.

```sh
python3 scripts/instrument_mednafen_theron_pce_fast_vdc_dma_snapshot.py "$private/source"
python3 scripts/verify_theron_pce_fast_vdc_dma_snapshot.py \
  "$private/vram.tsv" "$private/dma.tsv" "$private/frame.vram" "$private/frame.receipt"
```

The observer requires the production patched PCE Fast source with
the exact-frame snapshot and CPU VWR trace hooks. Set
FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_TRACE to a new private path
and FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_START_FRAME to the same
start frame as the VWR capture. Keep all media and captures private.

The private JP frame 4300 replay over frames 4230–4300 matched
20,112 touched words with 62,568 CPU commits and 7,160 DMA writes.
This closes the earlier CPU-only snapshot discrepancy for this window.
The verifier replays observed values and does not establish a native
DMA timing schedule or a map-to-pixel relationship.

## Sprite attribute transfer

PCE Fast's `DoSATDMA` copies 256 VRAM words from SATB ($13) at the
VBlank boundary when SATB is pending or DCR bit 4 is set. The source
sets a two-scanline completion counter and requests an interrupt on
completion if DCR bit 0 is enabled. The native SAT helper models the
copy and counter with caller-supplied boundaries. It rejects unmapped
source ranges. The private JP frame 4300 SAT matches the 512-byte
VRAM region starting at word address $7F00.
