# Cold scene VWR comparison

The optional integration test compares the native initial scene draw to the
authenticated JP cold capture. It checks the complete ordered sequence of
3,392 scene VWR words and all 65,536 bytes of final VRAM. It also checks
that replaying the source writes reproduces the captured final VRAM, and
that replaying the native observer writes reproduces the native device VRAM.

## Capture provenance

The capture was obtained with Mednafen 1.32.1 PCE Fast and the JP Track 02
identity `62a39bbf43415c9739c41c2481080a49` (full ISO). The corresponding
raw BIN identity `b7afb338ad31be1025b53f9aff12d73a` is also accepted
for reading native source assets. The captured scene spans frame 4233
$6B:C7DE to frame 4235 $6A:CE16. The capture-only emulator hook records
each committed CPU VWR word after its VRAM store and before MAWR advances.
Records are little-endian 16-bit word address followed by 16-bit value.
The before and after snapshots contain the complete VRAM, and the before
snapshot contains the CPU's 8 KB main RAM.

The source trace contains 3,664 writes. Exactly these zero-based ranges
are excluded from the scene comparison.

| Source indices | Addresses | Source |
| --- | --- | --- |
| 1872–2127 | $7F00–$7FFF | Full SAT staging upload |
| 2560–2567 | $7F00–$7F07 | SAT staging update |
| 2584–2591 | $7F00–$7F07 | SAT staging update |

A separate PC-instrumented replay identifies these writes as $6D:D6AE,
$6D:D6C1, $6D:D6D0 and $6D:D6E9. The corresponding PC trace SHA-256 is
`ac5adfe95abcd539a1f1f2b8e1ac85f1b8e79af91921771b6a5b1b253e5b2f5e`.
The native scene draw does not schedule those SAT updates. The test verifies
the exact addresses at these indices and still compares the complete final
VRAM, including the SAT staging area.

The test pins SHA-256 for each required external capture file. The
`before.ram`, `before.vram`, `after.vram`, `before.regs` and `vwr`
files share a prefix such as `vdc`. Their hashes are in the test script.
No game media or capture files are distributed in the repository.

## Running

Build `tests/theron_v1_cold_scene_runner.c` as an executable linked with
`firestaff_theron`, then run

```sh
python3 tests/test_theron_v1_cold_scene_trace.py \
  --runner /path/to/theron_v1_cold_scene_runner \
  --track /path/to/JP/Track02.iso \
  --capture /path/to/vdc
```

Alternatively set `FIRESTAFF_THERON_TRACK02_JP_RAW` or
`FIRESTAFF_THERON_TRACK02_JP_ISO` and
`FIRESTAFF_THERON_COLD_CAPTURE_PREFIX` and pass only `--runner`.
Missing configuration returns 77 for CTest skipping. A supplied invalid
path, changed capture, or failed comparison returns 1.

The source capture is private and must be obtained separately. Its replay
used PCE Fast with the source snapshot and VWR hooks described above,
a fresh emulator home, the System Card 3 BIOS and input script
`run@120:240,i@600:240,i@960:240,i@1320:60,i@1440:60,i@1560:60,i@1680:60,i@1800:60,i@1920:60,i@2040:60,i@2160:60,i@2280:60,i@2400:60,i@2520:60,i@2640:60`.
The hook stops at the stated source boundaries. The test checks a single
JP cold scene with its captured RAM and VDC state. It does not validate
timing, SAT scheduling, palette evolution, other stages, US execution,
or interactive gameplay.

The native trace for this run has SHA-256
`073ee3af2f9e0590930a023e5be70921974fc73260fa8cc2d80f31a27cc2f53a`.
The test compares values and order directly, so a change in the native
trace cannot pass merely by preserving the final image.
