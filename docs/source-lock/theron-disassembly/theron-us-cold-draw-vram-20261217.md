# US cold draw VRAM comparison

The native US cold draw test observes unique CPU VWR addresses during
its bounded first draw. It hashes each address and final little-endian
word in ascending address order with FNV-1a 64. The expected 960 words
and digest `1c63f14c168c2570` were obtained from the authentic US
reference capture described below. BIN and ISO produce the same result.

The private Mednafen PCE Fast capture used the US full-disc CUE, System
Card 3, a fresh save directory, and the existing scripted input route:

    run@120:240,i@600:240,i@960:240,i@1320:60,i@1440:60,i@1560:60,i@1680:60,i@1800:60,i@1920:60,i@2040:60,i@2160:60,i@2280:60,i@2400:60,i@2520:60,i@2640:60,up@4320:60,right@4500:60,up@4620:60

The frame snapshot boundary was after VDC RunFrame at rendered and
input-script frame 5135. The word-owner instrumentation records the
last CPU or DMA writer per VRAM word. The 960 compared words were last
written by CPU at frames 2953–2955. The largest writer groups were
$70:BA7F (632) and $71:A26E (288), followed by stage-band writers.
The snapshot also contains other VRAM state outside this comparison.
The later snapshot establishes equality of these final words at frame
5135. It does not establish a complete frame match, an ordered-write
match, or an exact live scheduling handoff.

Private reference SHA-256 values

| Artifact | SHA-256 |
| --- | --- |
| VRAM | 0c979e0a5f2262f0d015241775adfcca43a46a6349a8f31451535756433f5c7e |
| VCE | ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875 |
| SAT | 6b4de261bda7304f4f8e4669931412561a8be0d8bec9385199062bcdc83f2e36 |
| VDC state | 2390ae5ddbd036b47bfbb5b64d497327169ab9528e2f9207232b68aaaf69e1f8 |
| Frame receipt | cbf19e54909df36f078d83e1a23af6e40ef2c0b7bcfdd5daf52b591fdf949833 |
| Word owners | 40d1956ffb39eb193e060d4bf589aeca2a9e34ca6b4dd5a3d2be069dadc2608e |
| VCE owners | b1ebb5da28693e0a2d750d8f7e7a53c2c5a56182616fdefe28446b0f3cc8d9dc |
| CPU ground window | 20ac5d83a2332f63ade55d3cbff3c5a775d2609d7cc5f1574b544eca3565d3dc |

The instrumented emulator binary SHA-256 was
`92dab5eb2ff5228b542be83685b3e6a950b7fc87c7a1165d7570061495fdbaa3`.
The System Card SHA-256 was
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.
The native test requires the authenticated US BIN and ISO through
the existing environment variables. No reference media or capture
is bundled. The digest covers final values only.

## Repeating the comparison

Set `FIRESTAFF_THERON_US_COLD_FRAME_OWNER_DIR` to the private capture
directory and run `python3 tests/test_theron_v1_us_cold_draw_reference.py`.
The verifier checks every pinned artifact, selects the 960 CPU-owned
words last written at frames 2953–2955 and recomputes the digest.
It returns 77 when the directory is unset.

Run the existing `test_theron_v1_boot_scene_present_us` with
`FIRESTAFF_THERON_TRACK02_RAW` and
`FIRESTAFF_THERON_TRACK02_US_ISO` pointing to the authenticated
US media. Its VWR observer computes the same digest from the native
draw. The reference verifier and native test share only the digest
and word-selection contract. The private capture is required to
recheck the reference side.
