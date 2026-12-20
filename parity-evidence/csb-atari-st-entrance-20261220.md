# CSB Atari ST entrance composition

An isolated probe compiled the current `m11_csb_present_atari_st_entrance`
function with the native ST21 C002, C003 and C004 images already in its asset
cache. It used the production ST RGB3-to-RGB8 conversion. The live dungeon
renderer was stubbed, so the aperture at x=232..271, y=33..168 was excluded.

Against a stable Hatari ST21 entrance capture, sampled at the active-screen
origin, all 58,560 pixels outside the aperture matched. A separate source-image
composition comparison matched 63,917 of 64,000 pixels. The remaining 83 pixels
were in the Hatari pointer region. Neither comparison establishes live
micro-dungeon raster parity. That region still needs a paired runtime capture.

Original media and captures were kept outside Git.
