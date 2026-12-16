# Theron VDC two-plane sprite decoding

[PCE Fast RebuildSATCache, CheckFixSpriteTileCache and DrawSprites](https://github.com/libretro/beetle-pce-fast-libretro/blob/2e08e70fdb558ad865b738d48ffab5b03c4716e7/mednafen/pce_fast/vdc.c) define the captured sprite pattern interpretation. The corresponding Mednafen 1.32.1 PCE Fast source was also inspected on TRV2.

The SAT pattern word's low bit selects the plane pair when MWR bits 2–3 equal binary 01. The resulting mode 4 reads words at pattern offsets 0 and 16. Mode 5 reads offsets 32 and 48. Both pairs produce two-bit pixel values. Other modes use all four planes at offsets 0, 16, 32 and 48. All offsets are in 16-bit VRAM words.

The focused test exercises both pairs and the four-plane case. The captured direction-probe frames use MWR 0x005a, so those frames verify the four-plane route only. They do not establish that Theron uses the alternate mode. Screen-space composition remains subject to the existing atomic capture admission checks.
