# UI SCALE and in-game text

UI SCALE (100, 150 or 200) enlarges text that Firestaff draws itself. The
bitmap fonts have no sub-pixel grid, so in-game text uses whole steps on the
320x200 canvas: 100 is size 1, 150 is size 2 and 200 is size 3
(`include/ui_scale_m11.h`). FONT SCALE is a separate setting; dialogs that
honour both use the larger one.

Original mode ignores UI SCALE. `m11_host_text_scale()` in
`src/engine/m11_game_view.c` is the single gate.

## Scaled: host-owned

| Text | Notes |
| --- | --- |
| Session timer reminder and forced-pause dialog | Shorter wording at larger sizes |
| Return to menu confirmation | Shorter wording at larger sizes |
| Host plaque and its choices | V2 HUD only; choices stack when they do not fit side by side and may be a size smaller than the message |
| Rest and death notices | DM1 and catalog routes |
| F10 graphics panel | Uses the whole canvas; rows are paged when they do not fit |
| FPS counter | Takes the place of the F10 title while that panel is open |
| Achievement notifications | Wrapped |
| Combat log | Shows fewer entries at larger sizes |
| Host map title and key hint | Not reachable in DM1 with the original HUD |

Text that does not fit wraps where the panel allows it and otherwise steps
down to the largest size that fits. Only at size 1 can it be cut.

## Host-owned, still at 100%

- Champion names, "DEAD" and damage numbers in the V2.2 party slots, the
  Theron mouse pad, and the non-source inventory and spell workbenches. Their
  artwork or cells are too small for a larger glyph.
- Debug HUD text and the start-up failure pages.

## Never scaled: source-owned

- The TEXT.C message area, champion names and statistics, action and spell
  menus, inventory, scrolls and object descriptions.
- Wall inscriptions, source dialogs, frozen, rest and end-game pages.
- All CSB, DM2, Nexus and Theron pages drawn from original data.

## Checks

`m11_host_text_ui_scale`, `m11_runtime_graphics_popup`,
`m11_dm1_player_text_l10n` and the font-scale fit probes need no original
media. The frames in the first test come from synthetic states, so they do
not show that an authenticated game page is unchanged.

Not run on 2026-12-29, because original media was not available:

- The authentic-media source capture and startup tests for DM1, CSB and DM2
  at 100, 150 and 200.
- The DM1 dialog, map, inventory and utility panel font-scale runtime probes.
- A real window check of the enlarged panels over V2.2 scenes.
