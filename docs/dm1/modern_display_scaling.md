# Modern DM1 display scaling

The Modern DM1 canvas retains its authored proportions when the 32:9
preference is selected. Rendering and pointer mapping use the same fitted
destination rectangle, including on high-density displays. The saved display
preference remains unchanged. Original mode and other games retain their
existing presentation policy.

The 4K and 32:9 tests exercise drawable dimensions up to 7680 × 2160 and
logical-to-drawable pointer mapping. The current scene and HUD remain a
central 16:10 composition with pillarboxes on ultrawide displays. Filling
the side bands with a genuine wider dungeon view requires independent
world-space visibility and HUD composition. The display transform does not
increase the scene render resolution.
