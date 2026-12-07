# DM1 PC 3.4 HoC matched-pose comparison — 2026-12-07

## Result

One original DOS PC 3.4 Hall of Champions viewport frame was compared with
Firestaff's real-media PC 3.4 render at map 0 position `(14,3)`, facing north
(`d0`), with champion portrait ordinal 5 visible. The match was identified by
comparing the original frame against 548 Firestaff HoC corridor-pose captures.
It also agrees with the C127 route target reported by
`test_m11_dm1_hoc_c127_resurrect_reincarnate_full_pc34`.

For the 224x136 viewport, all 30,464 pixels now match exactly. This is evidence
for this one PC34 pose only, not for other DM1 views or platforms.

## Source palette finding

ReDMCSB `DUNVIEW.C:F0128` restores VGA colors 9 and 10 from replacement sets 8
and 12, then walks the current map's allowed creature types in order. Each
nonzero replacement nibble updates its color independently. `VIDEODRV.C:F8160`
copies six RGB rows from `G8175_CREAT_PAL` into the six light palettes.
Firestaff's prior PC34 indexed palette left the two colors at the base
`G9010` values instead. The live DM1 PC34 renderer now builds its indexed
viewport bank with the current map's ordered replacement sets and selected
light row. The real-media capture helper uses that same builder and expands
its RGB6 result to the screenshot's RGB8 palette. Against the original
DOSBox-X capture, the regenerated Firestaff pose has zero differing viewport
pixels. This closes the palette mismatch for this captured pose; it does not
establish parity for other states, assets, or platforms.

## Capture and comparison

The original PC 3.4 executable and data were run in DOSBox-X from a disposable
local extraction. A source-based 28-key movement route reached the visible
portrait. The original raw frame was captured before clicking the portrait.
Firestaff's HoC real-media test captured map-0 corridor positions and
directions from the same PC 3.4 media. The changed palette path was exercised
by the test's capture helper, then the matching pose was compared as RGB
pixels at `(0,33)` with size `224x136`.

The local raw captures and the generated difference images are kept in the
ignored `.codex-scratch` directory and are not game assets or Git inputs. The
comparison images are:

- `matched-x14-y03-d0-triptych.png` — original, Firestaff, and amplified diff.
- `matched-x14-y03-d0-portrait-zoom.png` — 8x nearest-neighbour portrait crop.

Both files are in the operator-local
`dm1-original-hoc-champion-route-20261207` scratch directory.

## Route limitation

The original portrait click did not open the C040 candidate panel. The captures
after that click and after the C160 attempt are duplicate frames, so the raw
multi-state route health gate correctly failed. No champion recruitment,
party-HUD, or post-selection parity is claimed. The successful movement to the
portrait wall is useful for this viewport comparison but does not establish
that the DOSBox mouse event reached the original game's C127 sensor.

## Source anchors

- ReDMCSB `DUNVIEW.C:F0128` rebuilds the viewport and `F0107` draws the front
  wall portrait; PC 3.4 uses `G0109={96,127,35,63}` and graphic C026.
- ReDMCSB `DUNVIEW.C:F0128` applies map-ordered creature palette replacements;
  `VIDEODRV.C:F8160` copies `G8175_CREAT_PAL` RGB into the active light rows.
- ReDMCSB `CLIKVIEW.C:F0377` routes a viewport click to the front-wall sensor.
- ReDMCSB `MOVESENS.C:F0275` permits C127 when no leader exists and dispatches
  `F0280_CHAMPION_AddCandidateChampionToParty`.
- Firestaff's source-based movement and C127/C160 behavior are covered by
  `test_m11_dm1_hoc_c127_resurrect_reincarnate_full_pc34` and the matching
  native CLI route in `test_dm1_v1_pc34_native_cli_boot.sh`.

This evidence does not close the reported DM1 viewport regressions across all
poses or platforms. Continue with matched original captures for other HoC wall
materials, alcoves, door buttons, floor objects, and trapdoors before changing
their renderer paths.
