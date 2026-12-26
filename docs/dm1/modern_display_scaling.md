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
world-space visibility and HUD composition.

On larger fitted drawables, the partial Modern presenter selects a source
scale of 6, 8, 10 or 12. The largest canvas is 3840 × 2400, with a
2688 × 1632 dungeon viewport. A 3840 × 2160 drawable fits and downsamples
that canvas. The high-resolution path requires the GPU; allocation or
presentation failure restores the established presenter. The full-scene
presenter retains its 896 × 544 viewport and can use GPU supersampling.
The CPU fallback shades independent columns with up to eight SDL workers.
Set `FIRESTAFF_DM1_CPU_WORKERS` to 1–8 to tune this limit.

These are bounded render sizes. Actual frame rates depend on the GPU,
readback and composition costs. Physical 4K performance has not yet been
measured.
