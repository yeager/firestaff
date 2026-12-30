# CSB Modern: platforms and editions

CSB's 3D view runs on Linux, Windows and macOS, and shows the FM Towns, Atari
ST (2.0, 2.1) and Amiga (3.1, 3.3, 3.5) editions. It needs OpenGL 3.3. Without
it Modern mode shows the original picture, as before.

## OpenGL on each platform

`csb_v22_gl_api.c` asks SDL for the OpenGL functions of the current context.
Nothing links against the system library, which stops at OpenGL 1.1 on
Windows. Only tests that call OpenGL themselves link it, on Linux.

SDL draws the window with Direct3D on Windows and Metal on macOS. Those share
no texture with OpenGL. The 3D view then draws in its own hidden context and
hands the finished pixels to SDL (`draw_private` in `m11_csb_v22_wide.c`).

HDRI light, PBR maps and creature skins are looked up in `../share/firestaff`
from the program, then `share/firestaff` beside it (a Windows folder or a
macOS bundle's `Resources`), then the source tree. Without them the view uses
the player's own pictures and the carved stone, which is made when it starts.

## Pictures of the other editions

The scene knows a picture by its FM Towns number (ReDMCSB MEDIA720).
`csb_v22_scene_source.c` repacks another edition's pictures into that order,
in memory and from the player's own files. Nothing is written to disk.

- **Amiga.** Same numbers, other byte order. Item 696 holds the same zones.
- **Atari ST.** `csb_v22_scene_source_atari.c` gives each picture its FM Towns
  number. Some ST pictures have wider margins, are cut in other places or hold
  the wall behind an ornament. `csb_v22_scene_source_atari_areas.inc` lists the
  part to use. The zones are made from item 558 and from G0205, G0207 and
  G0218 (DUNVIEW.C). The light levels are in item 562.

Texts use the picture alphabet of the English FM Towns edition. Only the
Japanese edition prints its own.

The Amiga and Atari ST change palette part way down the screen (EXEC.C F0508,
BASE.C timer B). The page stores the palette bank in the high four bits of a
pixel, and the 3D view uses the bank under its center.

## Capture tool

    csb_modern_dungeon_capture st=DIR OUTPUT 640 388 name:LEVEL:X:Y:DIR:LIGHT

Editions: `fmtowns-en`, `fmtowns-prison`, `fmtowns-ja`, `amiga31-en`,
`amiga31-multi`, `amiga35-en`, `amiga35-multi`, `st`. The Atari ST and Amiga
show the prison. With `FIRESTAFF_CSB_CAPTURE_CAMPAIGN=<FM Towns files>` they
show that campaign with their own pictures, to compare editions view by view.
The output holds original graphics. Keep it out of Git.
