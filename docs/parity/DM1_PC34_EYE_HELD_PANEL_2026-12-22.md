# PC34 Eye hold panel comparison, 2026-12-22

A fresh English DOS PC 3.4 session in DOSBox-X 2026.08.02 reached the first
Chani mirror, resurrected her, opened the C007 FOOD/WATER inventory panel,
then held and released the Eye at source coordinate `(20,53)`. The held frame
showed the champion skills and statistics panel; release restored FOOD/WATER.
The original 640×400 raw frames were reduced to 320×200 by taking the top-left
pixel of each 2×2 block. Original media and captures remain private.

The current native SDL application was driven through the same route with
authentic PC34 files and real mouse events. A boot-probe `leftdown` script did
not exercise this hold: `PANEL.C F0352` samples the current mouse button via
`IO.C F0706`, while scripted pointer events do not change SDL's current mouse
state. The live application did show the correct hold and release transition.

The pre-fix held frame differed from the original in 1,770 pixels in the
champion panel. Both skill lines and all six statistic rows were exactly four
source pixels too low. `PANEL.C F0351` obtains the text origins from zones
`C557` and `C559`. Correcting the skill origin from `panelY + 6` to
`panelY + 2`, and the first statistic origin from 34 to 30, made the whole
champion panel rectangle `(104,84)`–`(218,157)` pixel identical: **0 differing
pixels**. The full held frames still differ in 211 footer pixels because the
original message had expired before its capture while the native message had
not. The pre-fix and corrected panel results came from live SDL captures,
not a constructed or boot-probe frame.

The corrected release returned to FOOD/WATER. Its 308 remaining differing
pixels are 171 cursor pixels, 104 food/water bar pixels, 25 changing
health/stamina digits, and eight changing top-row bar pixels. These values
depend on pointer position, random initial food/water, and elapsed game time;
no fixed released-panel geometry difference remains in this pair.

The original held/released normalized RGB SHA-256 values are
`edf97285fb15c6ea74b06c6d5578ccbf9b9ffa885fcdae0e60836266d229e93d`
and `9695e46d944bfea648a5b7201d99887188895cbc996c4b52f393a13cfe9d77da`.
The corrected native held/released normalized RGB SHA-256 values are
`9b6dda5abff3371a5fdb5b2cf9f2454f568bf876b759a93662b158eed1256979`
and `24477a4c8ac8697b635e090762c4b06ef70d949fe91e473e06803f5c6407ff42`.

An incremental `-j1` application build and the focused champion panel HUD and
full inventory panel tests passed; the latter reported 717 passing assertions.
This verifies the first resurrected champion's empty-hand Eye panel in this
one PC34 state. Other champions, objects in hand, and other editions remain
separate parity work.
