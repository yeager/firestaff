# DM1 Modern: approved visual direction and implementation plan

Status: visual direction approved by the user on 2026-12-11. Implementation
and complete DM1 verification remain open. The three approved mockups are
design illustrations, not runtime captures or parity evidence. They were
generated from text without uploading original game data or BIOS files and
are retained in local task storage.

DM1 playability and source parity remain the first implementation priority,
followed by CSB and DM2. This plan records the Modern target without replacing
those requirements with a presentation prototype.

## The target

Use the approved mockups as the visual target: textured stone surroundings,
warm torchlight, dark readable panels, restrained brass borders, ivory text
and muted teal magic. Keep the four-hero party visible along the bottom.
Modern should feel like a deliberate first-person dungeon expedition.

The target includes the detailed dungeon viewport as well as the interface.
An original low-resolution viewport inside a new panel is a useful first
prototype, but does not complete the approved Modern appearance.

| Player choice | Intended meaning |
| --- | --- |
| Original | Authenticated edition presentation and source-owned gameplay. |
| Modern | The approved presentation, accessible controls and the same underlying DM1 rules. |
| Custom | Explicit presentation preferences and separately identified gameplay/navigation variants. |

Keep the old V2.1/V2.2 configuration values as internal compatibility profiles;
they are presentation tiers, not new package release versions. Do not equate
a requested profile with an activated, complete Modern renderer.

## Three screens

### 01: exploration and combat

- Large first-person viewport, with legible alcoves, door buttons, floor
  objects, pressure plates, monsters and spell effects.
- Four permanent hero cards: actual portrait, name, health, mana and stamina,
  with numbers and symbols as well as color. Active hero and formation have
  distinct indicators. Skill descriptions do not impose new fixed classes.
- Right panel: the selected hero's two source hand slots, currently offered
  weapon actions and their real recovery state, followed by rune preparation
  and casting. Action availability comes from the real weapon and skills.
- Direct interaction through the viewport and an equivalent focused keyboard
  or controller action. Preserve separate examine, use, take, drop and throw
  intentions rather than turning a generic interaction key into an oracle.
- Scale text and hit targets independently. Preserve scene geometry and
  picture proportions; a wider monitor must not reveal otherwise hidden cells.

### 02: inventory and containers

- Hero equipment on the left, backpack in the center, selected-item detail on
  the right. Persistent party cards permit explicit transfers between heroes.
- Drag/drop and focused keyboard/controller operations use the actual item,
  slot, hand, load and container owners. No automatic equip, consumption or
  rearrangement occurs merely because the panel opens.
- Preserve the original slot identities: the current source model has 17
  backpack slots within its 30-slot champion inventory. The mockup's sample
  5-by-4 grid is illustrative; it does not authorize extra carrying capacity.
- Show a chest's contents only when that actual container is being accessed.
  Food, water, weight and action values come from the live game, not mockup
  numbers. Undiscovered properties remain undisclosed.
- Opening inventory keeps the original game clock running. A pause-in-menus
  variant belongs in Custom and requires separate rule implementation/testing.

### 03: optional map and journal

- Match the approved split panel: map on the left, player notes and discovered
  information on the right, with party status still visible.
- Default journal content is player-entered notes and already exposed text.
  It does not manufacture quest instructions, key locations or spell recipes.
- The map is an explicit navigation aid. A visited-cell map using true engine
  coordinates/facing can solve spinner or teleporter puzzles even when it
  hides unexplored tiles. Keep that assistance separately selectable in Custom.
- A later observation-only map must retain uncertainty: unobserved fake walls
  look like walls, unknown transfers stay unlinked, and absolute facing is not
  revealed without the corresponding source knowledge. No hidden-monster radar.

## What exists and what needs building

The [project guide](../PROJECT_GUIDE.md#graphics-modes-v1v2) describes the
current presentation profiles. Inspection of the actual code establishes:

| Area | Current basis | Required work for the approved target |
| --- | --- | --- |
| Presentation profiles | Existing Original/V2.x selection and fallback paths | Unambiguous resolved-mode reporting and consistent Modern/Custom behavior. |
| Scaling | Shared V2.1 EPX presentation of source pixels | Separate high-resolution UI composition; later a true-color dungeon viewport. |
| Modern materials | Pack gates/cache and limited in-place material routes | Full scene-specific artwork, coverage tracking and correct runtime consumers. |
| Camera | Current controller mirrors the logical pose immediately | Optional interpolation with no additional command lock, tick, RNG or gameplay mutation. |
| Lighting | Named dynamic-light interfaces include inert implementations | Real presentation lighting that preserves source visibility and puzzle clues. |
| Journal/inventory helpers | Several V2-named helpers are no-op compatibility APIs | Actual widgets, ownership-safe commands, focus/navigation and live state binding. |
| Accessibility | Preferences and an optional interaction-zone JSON manifest | Complete keyboard/controller paths, scalable text, semantic focus and verified spoken output. |

Relevant code: [phase boundary](../../src/dm1v2/dm1_v2_phase_gate_pc34.c),
[camera](../../src/dm1v2/dm1_v2_camera_controller_pc34.c),
[lighting](../../src/dm1v2/dm1_v2_lighting_dynamic_pc34.c), and
[in-place renderer](../../src/dm1v2/m11_v22_inplace_draw_pc34.c).
The in-place renderer currently maps cached color art back into an indexed
framebuffer; enabling it does not supply the mockups' high-resolution color
rendering. The corrected [art-pack contract](../dm1/V2_2_FINISHED_ART_PACK.md)
documents another required change: the current material gate only accepts a
source-derived generator label, while the preparation script emits PBR/AI
labels that cannot pass that gate. The approved Modern artwork needs a
separate, explicit provenance/admission contract and correctly bound pixel
cache. Relabeling generated art as source-derived, or writing a review receipt
automatically, does not complete that work or establish original parity.

## Build sequence and acceptance

1. **Finish and verify the DM1 gameplay foundation.** Keep the source command
   owners and current parity work authoritative. A new menu cannot close a
   missing event family, capacity limit or incomplete campaign replay.
2. **Build the interface prototype.** Compose a high-resolution UI around the
   authenticated scene, then implement the three screens and input translation.
   Prove real pickup, equip, transfer, container access, rune preparation and
   weapon actions. This validates layout and controls, not final scene art.
3. **Build the Modern viewport and a complete small slice.** Use a true-color
   render target and exact cell/perspective/material identities. Complete one
   slice containing doors, alcove/button, pit/stair, creature, pickup, combat
   and magic. Match the approved visual target in actual runtime captures.
4. **Cover the whole DM1 material/state matrix.** Walls and ornaments at all
   used depths; door types and open states; floors, stairs and pits; all
   creatures with views/attacks/death; item and container states; portraits,
   runes, projectiles, explosions, teleporters and Fluxcages. Seven approved
   sample materials are not a complete art set. Track every missing route.
5. **Add motion, sound and accessibility polish.** Optional short camera
   transitions, restrained light effects and positional audio remain separate
   from simulation. Provide reduced motion/flashing, readable contrast and
   complete input alternatives. Do not promise performance before profiling.
6. **Verify the final Modern campaign.** Replay actual production commands,
   compare canonical game state to Original at equivalent accepted inputs and
   source ticks, and complete the campaign. Exercise different render rates,
   input devices, UI scales and motion settings. Real runtime captures must
   demonstrate the new visuals; mockups never satisfy this gate.

The compositor reads game state and renders it. UI intents flow through the
existing production input owners; widgets do not directly change HP, items,
pose, creatures, events or RNG. Presentation time must neither enqueue extra
attacks nor postpone the next source-valid command. Displayed cooldowns reflect
the source's actual restrictions rather than introducing per-button timers.

New artwork can use authored 2D assets or 3D-rendered sprites. A live 3D renderer
is also possible, but is a larger, separately validated renderer project: it
must still represent the original grid, occlusion, interactions and timing.

Initial static DM1 Skeleton, Stone Golem and Mummy studies are indexed in
[Modern DM1 creature studies](../../assets-v2/creatures/modern3d/README.md).
They are concept assets: they are not rigged, animated, wired into the
runtime, or evidence of original creature parity.
Free movement, new combat rules or altered level topology require an explicitly
separate Custom ruleset; they are not prerequisites for this Modern design.

Custom variants such as slower game speed, inventory pause, reduced resource
pressure or richer mapping require separate scope and clear run settings.
Saved rune preparations must retain real costs, skill requirements and failure
behavior. Save-feature work, including autosave, remains deferred.

Use the [campaign test procedure](../testing/campaign_parity_procedure.md) for
evidence records. Record the actual resolved presentation and ruleset in each
run. Keep generated concepts separate from original media, finished gameplay
assets, real runtime captures and parity evidence. No release is authorized by
this design approval.
