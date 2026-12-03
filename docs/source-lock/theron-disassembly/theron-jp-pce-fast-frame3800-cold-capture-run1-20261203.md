# Theron JP PCE Fast exact-frame capture (run 1, 2026-12-03)

## Scope and media identity

This cold PCE Fast reference capture requested an exact rendered-frame
snapshot at frame 3800. It used the authentic Japanese Rev. 1 Track 02 source
and matching CUE with the verified System Card v3.0. The wrapper's raw/ISO
projection check passed:

| Input | Identity |
| --- | --- |
| Raw Track 02 BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| Normalized Track 02 ISO | MD5 `62a39bbf43415c9739c41c2481080a49` |
| System Card v3.0 | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Instrumented Mednafen binary | SHA-256 `f4f77a73bd70e2beef183293ebc38383c53ebb76c66aeb2ee5e49879c20c5733` |

Capture ID: `ae8d845e9f0b41d99a97ba908795fdd3`. The emulator module was
`pce_fast`; no save state was loaded. The instrumented binary included both
the required Theron trace producers and the exact-frame snapshot hook.

## Frame-aligned observation

The one-shot observer wrote its bundle immediately after `VDC_RunFrame`.
The receipt records `rendered_frame=3800`, `input_script_frame=3800`, shared
event sequence `3165143`, and CPU timestamp `119664`. The captured surface is
512×242 pixels at 4 bytes per pixel, with PCE display rectangle
`0,4,341,232`. The display rectangle visibly contains a stone corridor-like
scene and Theron status/control graphics. Pixels in the remaining surface
area, outside that rectangle, were black in this capture.

The wrapper recorded these bundle hashes:

| Artifact | SHA-256 |
| --- | --- |
| Receipt | `67d1afe5aa947c5b3b8b8b41f4513333f25cf2c566e0347e257798cde7b7e3eb` |
| Rendered surface | `2457ac29f017f16ce78c9d0dd5e05b10ba863e96dc2d5b90b49ced0580c89abb` |
| VDC VRAM | `33c7fc87e27cd0fa29f9f08878c840ce2fda86b4e9dbe236e542e8701c174a93` |
| VDC SAT | `fed997c3a2d1f2437f87c2d020db68769ed1fdfa25680f45d86fb89d28d6432a` |
| VCE palette RAM | `ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875` |
| VDC state | `ffd2a0bbc6610c3ba837fd095b1ba3ca64ae4b4c88d61710a465aa2853147dc3` |

The 24 scheduled controller events were applied. Each event frame was
followed by a controller read and a read carrying the scripted mask; 19 polls
were classified as System Card polls and five as non-System-Card polls. This
confirms delivery and polling during this replay, not an input-caused game
state change.

## Rejection and evidence limits

The capture wrapper did not accept a game handoff. It observed no BIOS
`$E11D` carry branch, no CD IRQ callbacks, and only 256 authenticated dynamic
CD-to-RAM receipts. The transition status is `missing`; the run ended at its
240-second timeout. The frame is therefore evidence of what this instrumented
PCE Fast session displayed from authentic media at the recorded boundary. It
does not identify the scene's retail gameplay state, establish complete
source-to-RAM ownership for its pixels, or prove native Firestaff parity.

Do not derive production tile mappings, movement semantics, or a native
renderer from this frame alone. Continue the cold handoff/source-transfer
join and correlate an accepted game-owned map/pose consumer with VDC/VRAM data
before assigning scene semantics. See the [exact-frame snapshot guide](../../theron/THERON_EXACT_FRAME_SNAPSHOT.md),
[capture runbook](../../theron/THERON_MAC_SDL_MEDNAFEN_LOCAL.md), and
[capture readiness record](../../theron/THERON_CAPTURE_READINESS.md).
