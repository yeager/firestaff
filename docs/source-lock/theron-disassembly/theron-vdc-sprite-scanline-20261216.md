# HuC6270 sprite scanline composition

The native scanline helper reads the 64 SAT entries and VRAM directly.
It selects up to sixteen sprite pieces per line, applies flips and
pattern selection, resolves SAT priority, and mixes the winning pixel
with the background index. The capture renderer uses the same helper.
Display enable, SAT transfer timing and background generation remain
the caller's responsibility.

The implementation follows PCE Fast's `src/pce_fast/vdc.cpp`
`FetchSpriteData` and `CheckFixSpriteTileCache` behavior as previously
used by the capture renderer. The original source is available through
the project's Mednafen trace build. Unit tests cover priority, clipping,
flips, two-plane selection and the scanline limit. The authenticated JP
frame 3800 regression compares all 64,000 active pixels against the
captured surface.

This establishes snapshot composition for the tested frame. It does not
establish how Theron constructs SAT entries or background bitmap data.
