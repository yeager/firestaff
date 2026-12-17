# Theron US cold frame 2951 scanout transition

The authenticated US replay at rendered frame 2951 exposes a limit of
static frame publication. PCE Fast sampled 200 active draw boundaries
at surface rows 23 through 222. VRAM had 89 distinct FNV-1a hashes.
SAT, VCE, BXR, BYR, CR, MWR, HSR, HDR, VSR, VDR, VCR and dot clock
were constant at those boundaries. First-active and final VRAM differed
at 250 words in the range $5BDB..$603F.

The native cold-surface comparison against the actual captured surface
reported 697 mismatches of 64,000 active pixels using first-active
state and 66 using final state. The remaining 66 are not attributed to
a specific cause by this experiment. The first-active VRAM SHA-256 was
`63392b179228552008669c51a538c0b8807f240880a6c495234ddc7d3b186aa2`
and final VRAM SHA-256 was
`4d2d83bbde9f2611d1ff389e4d8c8e2f1692849b78558750db65ddc16847ba58`.
The private line log SHA-256 was
`e6f6beca12d5aa94ce2f179b3bea39de60bb4588b590c281cf62423689cdf05e`.

PCE Fast draws after the line lead-in and then runs the remaining CPU
cycles. The samples establish state at its draw boundaries. They do
not establish sub-line hardware timing or the exact writer of each
changed word. The scanline API accepts live native state at each
caller-owned draw boundary and stages RGBA pixels. It does not derive
the timing of source writes, run the CPU, or publish a complete host
viewport. RGBA avoids a single indexed palette's inability to represent
a source color that changes between lines. The caller must discard
incomplete staging output. The publish helper copies only complete frames
to a separate RGBA destination, leaving it untouched on validation failure.
The caller synchronizes readers during the copy and exposes the destination
after success. The native viewport can compact exact PCE colors into the indexed host
palette when the complete frame uses at most 256 distinct colors. It rejects
invalid colors and excess colors without changing the prior viewport. Palette
indices in this route identify BGR333 colors. The caller still owns timing
and must supply a completed scanout.

An additional replay captured VRAM at every active draw boundary in
private memory. The native scanline publisher reproduced all 64,000
active pixels of the captured surface. The pinned line stream SHA-256
is `3938bbadb15c5d330f73732a3ba282f12d3b571c355c9d8c7cf3c5d45ba02e52`
and the surface SHA-256 is
`0230b6d3b9028d7978af6abb6af1d390ca9e380c79f286a16f42905b3c9a84a7`.
The optional reference driver requires the private capture prefix and
surface path through `FIRESTAFF_THERON_US_SCANOUT_2951_PREFIX` and
`FIRESTAFF_THERON_US_SCANOUT_2951_SURFACE`. It verifies the pinned
capture before running the native comparison. Captures are excluded
from the repository.
