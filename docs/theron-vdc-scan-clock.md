# Theron VDC scan clock

The scan clock connects explicit host frame and scanline boundaries to the
existing VDC SAT DMA device. Call frame begin at physical counter zero, line
begin at each line start after applicable VRAM DMA, and line end after CPU
work with the current VCE control byte. Do not separately call the device's
VBlank or scanline-end methods for the same boundaries.

Timing registers are sampled at physical counter zero, matching Mednafen PCE
Fast's VDS, VSW, VDW and VCR handling. The VBlank display-counter target is
min(VDS + VSW + VDW + 1, 261). The display counter wraps at
VDS + VSW + VDW + VCR + 3 or resets at physical counter zero. Unusually
short display periods can produce multiple VBlank events per physical frame.
The VCE control bit 2 is sampled at every line end for the physical counter's
modulus of 263 or 262. Changing it at physical line 262 can advance to 1,
skipping zero and retaining the previously latched timing until the next zero.

SATB and DCR are read by the device at VBlank. SAT data is copied then, and
completion is reported after two scanline ends including the VBlank line.
The underlying device rejects SAT source ranges that cross the mapped VRAM
boundary. SAT IRQ is reported separately from VBlank. The caller owns IRQ
delivery and acknowledgement. VBlank is a boundary event, not an IRQ
assertion. In Mednafen, CR bit 3 is sampled after line lead-in CPU work to set
the VBlank status bit, and IRQ assertion follows two CPU cycles later. The
caller owns that timing and any sticky status bits.

An authentic JP cold capture with VSR 2302, VDR 00C7, VCR 00E2, DCR 0010
and SATB 7F00 recorded 69 consecutive frames (4232–4300). All 207 events
show VBlank and DMA at display line 237 and completion at line 239. The
instrumentation logs the incremented display counter at completion, which is
why the native line-end event occurs on line 238. Frame 4233 copies
the old staging area. CPU writes change the staging area after that VBlank,
and frame 4234 copies the new data. The captured before and after SAT differ
and the after SAT equals the intermediate VRAM staging area. The source verifier checks
the capture SHA256 values and the word hashes before invoking the native test.

Build the C test with the existing VDC device sources and the scan clock.
Run it without arguments for boundary tests. For the optional private capture:

```sh
FIRESTAFF_THERON_SAT_CAPTURE=/path/to/capture \
  python3 tests/test_theron_v1_vdc_scan_clock_source.py --native-test /path/to/test_binary
```

The capture directory contains vdc.sat-schedule, vdc.before.sat,
vdc.before.vram and vdc.after.sat. No capture is distributed. The source
test exits 77 when the environment variable is absent and fails on an
invalid supplied capture. The native test checks the captured SAT copy only.
The clock does not implement CPU cycle timing, raster IRQ, full VDC status
registers or a host scheduler. The caller must supply actual boundaries.
