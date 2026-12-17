# Theron US cold frame 5135 scanout evidence

An isolated Mednafen 1.32.1 PCE Fast replay used the same authenticated
US Track 02, BIOS and input schedule as the cold frame-owner reference.
The snapshot at the first active draw boundary was compared with the
existing after-`VDC_RunFrame` snapshot. VRAM, SAT, VCE and the recorded
VDC registers were byte-identical. Their SHA-256 values were

| Data | SHA-256 |
| --- | --- |
| VRAM | 0c979e0a5f2262f0d015241775adfcca43a46a6349a8f31451535756433f5c7e |
| SAT | 6b4de261bda7304f4f8e4669931412561a8be0d8bec9385199062bcdc83f2e36 |
| VCE | ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875 |
| VDC state | 2390ae5ddbd036b47bfbb5b64d497327169ab9528e2f9207232b68aaaf69e1f8 |

The capture sampled all 200 active draw boundaries, surface rows
23 through 222, immediately after the line lead-in CPU work and before
drawing. BXR, BYR, CR, MWR, HSR, HDR, VSR, VDR, VCR, VCE control and
dot clock stayed constant. VRAM, SAT and VCE FNV-1a hashes also
stayed constant. The internal background Y offset advances as the
renderer processes successive lines. The line log SHA-256 was
`a364a1e232fccacbbc479eddc39174f9deec4eb71ac24468ba79c6c0232b00cc`.
The native cold-surface test rendered the first-active snapshot and
matched all 64,000 active pixels of the actual captured surface.

This evidence applies to this replay and frame only. Sampling at
draw boundaries cannot exclude changes between boundaries that are
restored before the next draw. PCE Fast draws a line after its
lead-in and then runs the remaining CPU cycles. This experiment
does not establish sub-line hardware timing or snapshot validity for
other frames. The private captures and instrumentation remain outside
the repository.
