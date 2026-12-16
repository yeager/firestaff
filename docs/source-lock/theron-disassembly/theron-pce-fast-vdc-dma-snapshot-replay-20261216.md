# PCE Fast VDC DMA snapshot replay

The optional DMA observer records writes to VRAM in Mednafen 1.32.1
PCE Fast's DoDMA routine. It records the source address at the preceding
DMA read and the actual value at the destination write. SAT DMA is outside
this stream. The observer uses the same event counter as CPU VWR commits.

Apply scripts/instrument_mednafen_theron_pce_fast_vdc_dma_snapshot.py to
the isolated production-patched PCE Fast source after the frame snapshot
hook is installed and before building. The observer supports a single VDC.

Set FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_TRACE to a new private file and
FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_START_FRAME to a positive decimal
input frame. Set FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_FRAME and
FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_PREFIX for the same run. Configure
the existing CPU VWR trace for the same window. The observer stops at the
snapshot boundary and permits at most 2,097,152 writes. Overflow, missing
read provenance, or multiple VDCs prevent a valid boundary.

The header identifies FIRESTAFF_THERON_PCE_FAST_VDC_DMA_WRITE_TRACE_V1
and source=mednafen-1.32.1-pce-fast-vdc-dma-write. Each vdc_dma_write
contains sequence, event_sequence, address, value and source_address.
Addresses are VRAM word addresses. The final vdc_dma_boundary records the
write count and next_event_sequence, which must equal the snapshot receipt's
event_sequence.

~~~sh
python3 scripts/verify_theron_pce_fast_vdc_dma_snapshot.py \
  "$private/vram.tsv" "$private/vdc-dma.tsv" \
  "$private/frame.vram" "$private/frame.receipt"
~~~

The verifier merges CPU VWR and DMA writes in event order and compares
touched words with the same-frame VRAM snapshot. It does not validate
untouched words, SAT DMA, map semantics or native rendering.

An isolated cold JP replay using input frames 4230–4300 and snapshot frame
4300 recorded 62,568 CPU VWR commits and 7,160 DMA writes. The merged replay
matched all 20,112 touched words with zero mismatches. The earlier CPU-only
comparison had 1,290 mismatches. Raw captures, media and firmware remain
private on TRV2.
