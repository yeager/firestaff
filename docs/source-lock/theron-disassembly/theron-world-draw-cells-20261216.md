# Theron world drawing inputs

The native Track 02 dungeon draw admission now exports five cells in the
same order used by its existing geometry hash: the party cell, forward,
left, right, and two squares forward. Coordinates use the native party
direction convention. This is the host sampling contract, not a reconstruction
of the original renderer's projection.

For verified levels, each in-bounds descriptor includes the runtime source
tile from `theron_v1_world_track02_runtime_tile`. That accessor checks
permitted changes to source pit and fake-wall bytes. Out-of-bounds cells
represent walls and have no source byte. The strict descriptor API rejects
levels without a verified source header. The existing draw admission can
still accept legacy fixtures, with `source_cells_bound` clear.

The authentic JP motion test checks the five coordinates and source bytes
against the loaded map for every non-wall, non-secret pose on map 0 in all
four directions. It also checks map boundaries and rejects an unverified
header and invalid direction. Run the existing
`scripts/verify_theron_jp_native_motion_route.py` wrapper with the JP
Track 02 file and compiled test executable.

These descriptors do not establish original graphics, palette, pixel
coordinates, sprite ordering, or complete dungeon rendering.
