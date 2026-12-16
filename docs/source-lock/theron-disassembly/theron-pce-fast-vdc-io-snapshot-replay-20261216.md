# PCE Fast VDC I/O snapshot replay

The optional observer records CPU VDC port writes from a selected input frame
until the exact-frame snapshot boundary. It observes mapped writes to physical
$1FE000–$1FE3FF and dedicated ST0/ST1/ST2 writes. The latter use bit 31 as a
bus marker. It excludes VDC-internal DMA and does not change the emulated VDC.
The write record's register values are diagnostic CPU fields.

Build the production patched Mednafen source with PCE Fast enabled and
FIRESTAFF_MEDNAFEN_PATCH_ONLY=1, then apply the observer before configuring
and compiling that source. The production builder supplies the instruction-PC
and frame snapshot hooks.

~~~sh
FIRESTAFF_MEDNAFEN_BUILD_ROOT="$private/build" \
FIRESTAFF_MEDNAFEN_ENABLE_PCE_FAST=1 FIRESTAFF_MEDNAFEN_PATCH_ONLY=1 \
  scripts/build_mednafen_theron_irq2_trace.sh "$mednafen_source"
python3 scripts/instrument_mednafen_theron_pce_fast_vdc_io_snapshot.py \
  "$private/build/source"
~~~

Set FIRESTAFF_THERON_FAST_VDC_IO_TRACE to a new private file and
FIRESTAFF_THERON_FAST_VDC_IO_START_FRAME to a positive decimal frame.
Set FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_FRAME and
FIRESTAFF_THERON_PCE_FAST_FRAME_SNAPSHOT_PREFIX for the same run. Use the
existing scripted-input replay and fresh private profile. The observer stops
at the snapshot, with at most 2,097,152 writes. A missing boundary, incomplete
record, or exceeded limit causes verification to fail.

The trace starts with FIRESTAFF_THERON_VDC_IO_TRACE_V1 and
source=mednafen-pce-fast-instrumented-vdc-io. Each
vdc_io_write contains sequence, timestamp, logical and physical address,
value, writer PC and physical PC, and A/X/Y. The final
vdc_snapshot_boundary contains the write count and snapshot timestamp.

~~~sh
cc -std=c99 -O2 -Wall -Wextra -Werror -Iinclude \
  scripts/verify_theron_pce_fast_vdc_io_snapshot.c \
  src/theron/theron_v1_vdc_write_transport.c -o "$private/verify-vdc"
"$private/verify-vdc" "$private/vdc-io.tsv" "$private/frame.vram" \
  "$private/frame.receipt"
~~~

The verifier replays the native write transport from cleared registers and
compares only touched VRAM words with the 65,536-byte snapshot. It requires
the receipt's rendered and input frames to agree and its timestamp to match
the boundary. It does not validate untouched words, DMA, rendering semantics,
or a map-to-pixel relationship. A start frame after register initialization
can also leave unknown initial register state.

In the private JP cold replay at frame 4300, the frame 4230–4300 I/O stream
contained 62,568 CPU VWR commits. Their address, value and order matched the
separately captured VWR stream. Of 20,112 touched words, 18,822 matched the
snapshot and 1,290 differed. The snapshot verifier correctly rejected this
window. Internal VDC writes can change VRAM after CPU commits, and the
observer excludes them. The 512-byte SAT snapshot matched the unique VRAM
block at word address $7F00. The raw captures and media remain private.

A second private gameplay capture narrowed the interval to frames
4230–4235. The native replay matched all 4,112 touched words from
19,736 writes and 8,008 commits. This result applies only to the
recorded interval and touched words.
