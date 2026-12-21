# Live scene placements

The title renderer uses the verified high work-RAM grid and S1F row links
when `live_grid_required` is set. Flat placements use the live cell flags,
rotation and heights, including the adjacent cell for directional steps.
The supported two-part Structure1E placements also use live cell heights.
Their model records and resource identities still come from the DGN.

The work-RAM graph entry point validates the level, row and grid spans before
building nodes. The source-only entry point remains available for callers
without a live scene. Both use the same fixed-point transform pipeline.

The retail title regression checks the captured graph and mutates real
placement cells to verify that heights follow work RAM. The platform handoff
regression exercises the rendered title with authenticated retail assets.
These checks do not establish gameplay or pixel parity for every level.
