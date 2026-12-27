# F31 resume dialog raster verification

ReDMCSB DIALOG.C F0427 selects C469 for a one-choice dialog and C471
for a two-choice dialog. The original FM Towns C696 layout records give
C469 a 188x73 zone at y=12 and C471 a 188x36 zone at y=14.
The renderer previously used these dimensions in reverse.

The focused test checks both baselines with solid synthetic glyphs and
checks the Japanese damaged-game notice using the original CHTWJ text.
It also runs the English and Japanese original executable resource checks.
The baseline test fails against the previous renderer.

For a separate visual check, the local Tsugaru Japanese damaged-game
capture was compared with the rendered 224x136 viewport, using original
CJDATA/GRAPHICS.DAT items 0 and 695, CHTWJ.EXP text and the local FM Towns
font ROM. The capture was 640x480 with the viewport at (96,104), scaled
2x in each direction. All 121,856 physical pixels matched after mapping
the source palette indices to the capture RGB colors. Before the fix,
the Japanese text was 17 native pixels too high. No game media, ROM or
capture is included in the repository.

The same crop and palette also matched the English damaged-game notice
and English two-choice missing-save prompt. A separate Japanese Tsugaru
run used a private copy of the save disk with its CSBGAME.DAT directory
entry removed. It displayed the missing-save notice, then the insert/load
prompt after acknowledgement, then the same notice after retry.
Both Japanese frames matched all 121,856 viewport pixels against the
source renderer with the original CJDATA graphics, CHTWJ text and font ROM.

The live retry path now returns to the Japanese missing notice when the
file is still absent. Damaged saves retain their separate terminal notice.
The focused test checks the failure-to-presentation mapping. The complete
live handoff and other media/drive configurations require separate testing.
