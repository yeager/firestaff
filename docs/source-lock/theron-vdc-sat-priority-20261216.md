# Theron VDC SAT priority composition

The authenticated capture compositor resolves overlapping SAT sprites in
reverse SAT order into a scanline, then mixes the winning sprite with the
background. A lower-numbered sprite can therefore hide a higher-numbered
sprite even when the background subsequently hides the winning sprite.

[Beetle PCE Fast DrawSprites and MixBGSPR](https://github.com/libretro/beetle-pce-fast-libretro/blob/2e08e70fdb558ad865b738d48ffab5b03c4716e7/mednafen/pce_fast/vdc.c#L586-L723)
provide the reference for this ordering. The focused synthetic overlap test
checks both background occlusion and a transparent background pixel. Existing
authenticated capture routes retain their admission checks. This change covers
screen-space SAT composition and does not establish dungeon square-to-tile
mapping or raster-timed VDC effects.
