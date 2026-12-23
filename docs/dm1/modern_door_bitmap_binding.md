# Read-only PC34 door bitmap binding

`dm1_modern_door_bitmap_capture` copies a single source square's D1, D2, and
D3 front-door indexed GRAPHICS.DAT bitmaps, optional ordinary ornament bitmap,
and the selected 16-color dungeon RGB palette. Its source IDs come from
`Dm1ModernSourceDoor`, populated from DoorThing.Type and Map.DoorSet0/1.
The caller supplies the current map's F0173 local-to-global door ornament
table; absent or invalid translation rejects the entire capture. The snapshot
owns its bytes and survives asset-loader shutdown. Each capture is atomic and
bounded to 262144 pixels per bitmap.

The original-media oracle test loads the installed PC34 GRAPHICS.DAT and
compares every captured D1 panel byte and the first ordinary G0196 ornament
byte to the decoder's original indexed slots. It also checks the active VGA
palette and lifetime after loader shutdown. The test's ornament table entry
uses known global ornament zero to exercise the translation path; it is not
an assertion about map0's actual ornament table entry. Runtime must pass the
map's authenticated F0173 table and source palette level before binding.

This module does not compose ornaments onto panels, apply F0111 flips,
F0109 scaling, door masks, or two thing passes. It does not install source
art into Modern CPU/GPU rendering. Closed source doors therefore remain on
the existing CPU gate. ReDMCSB DUNVIEW.C F0111 and DUNGEON.C F0173/F0174
own those source decisions; `src/engine/m11_game_view.c` uses the same helpers
in `m11_dm1_door_panel_graphic` and `m11_dm1_door_ornament_info`.
