# PC34 entrance startup image pair

The existing local original DOSBox-X and Firestaff captures under
`~/.firestaff/screenshots/dm1/pc34-entrance-startup-2026-12-14/` are both
320×200 RGB images. A pixel comparison found zero differences in the
`(0,0)`–`(223,135)` viewport crop. Across the complete image, 96 pixels
differ, all inside bounding box x=250–260, y=52–67, outside that viewport.
Visual inspection shows the original DOSBox-X capture includes the white
mouse pointer over the **Enter** button, while the Firestaff capture has no
pointer there. That pointer occupies the difference box. The game UI and
viewport pixels underneath otherwise match in this pair; this is a capture
cursor-position difference, not evidence of a UI renderer defect. The
private images remain outside Git.

This matched entrance frame supports viewport parity at startup. It does
not resolve the TODO's multi-sensor wall case: no matching original-media
multi-sensor wall capture was found in the local screenshot inventory.
