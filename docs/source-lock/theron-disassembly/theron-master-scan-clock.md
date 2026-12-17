# Master clock and scanline boundaries

The bounded accumulator uses the fixed 1365-master-tick horizontal
period in [Mednafen VCE](https://github.com/libretro/beetle-pce-libretro/blob/974fe085a9842be2069afc95beaf469a90e9ae44/mednafen/pce/vce.cpp)
(237 and 1128 ticks). The [HuC6280 implementation](https://github.com/libretro/beetle-pce-libretro/blob/974fe085a9842be2069afc95beaf469a90e9ae44/mednafen/pce/huc6280.cpp)
describes the CSH/CSL speed transition at the last CPU cycle. The caller must split
advances at speed changes and supply the actual initial horizontal phase.

The callback reports each completed line at its exact master offset from
the supplied starting phase. The accumulator does not determine the
vertical frame origin, VCE dot clock, VDC register latching, CPU bus
stalls, subline IRQ assertion or interrupt acceptance. It can drive the
existing scanline owner when the caller provides the required phase
relationship. The caller chooses a per-call boundary budget and receives
no callbacks or state changes when preflight rejects an advance.
