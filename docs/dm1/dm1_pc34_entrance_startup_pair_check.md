# PC34 entrance startup image pair

The existing local original DOSBox-X and Firestaff captures under
`~/.firestaff/screenshots/dm1/pc34-entrance-startup-2026-12-14/` are both
320×200 RGB images. A pixel comparison found zero differences in the
`(0,0)`–`(223,135)` viewport crop. Across the complete image, 96 pixels
differ, all inside bounding box x=250–260, y=52–67, outside that viewport.
The difference is confined to a small UI region; its cause has not been
verified. The private images remain outside Git.

This matched entrance frame supports viewport parity at startup. It does
not resolve the TODO's multi-sensor wall case: no matching original-media
multi-sensor wall capture was found in the local screenshot inventory.
