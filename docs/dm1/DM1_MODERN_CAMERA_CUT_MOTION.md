# Modern camera-cut motion reset

DM1 party moves and turns are discrete pose changes. The opt-in Modern presenter already classifies any changed party cell or yaw as a camera cut and resets temporal history. It previously passed the old pose to the velocity renderer on that same frame. With TAA disabled, the independent 0.20 motion-blur setting could then smear the new scene by up to eight pixels, despite there being no exposed intermediate camera motion.

The host now sets the previous camera position and yaw to the new pose on a cut, before CPU or GPU rendering. Jitter and temporal-history resets retain their existing handling. Ordinary no-cut velocity, including moving primitives, is unaffected. Classic presentation, gameplay, and source-art guards are unchanged.

The hidden 96×64 GL smoke fixture renders the same corridor with an artificial 90-degree previous yaw and then with the previous pose reset. It asserts the cut velocity exceeds eight pixels, the reset velocity falls below 0.1 pixel, and the 0.20 motion-blur difference falls correspondingly. This verifies the velocity and postprocess contract independently of the host branch. The fixture ran with assertions enabled; the host source also passed a syntax compile. The later integrated app capture below provides the original-media check.

## Original-media return-turn receipt

After the fix was integrated, a temporary one-shot capture was added to the current app build and removed afterward. Original PC34 media ran in 640×400 offscreen mode with Modern 3D and GPU flags. Public HUD clicks turned from the Hall start south to west, north, then back west (`click:610:270`, `click:610:270`, `click:495:270`, each separated by `wait:30`). The capture took the first Modern frame after the return turn at map 0, party (1,3,W), game tick 23. The east-facing attempted pose was guarded and produced no Modern capture; it is not part of this receipt.

| Cut mode | Max viewport velocity | Draw-to-present return | Viewport vs blur-on | HUD vs blur-on |
| --- | ---: | ---: | --- | --- |
| GPU, motion blur 0.20 | 0.000 px | 12.241 ms | Reference | Reference |
| GPU, motion blur disabled by temporary test flag | 0.000 px | 11.155 ms | Exact pixel match | Exact pixel match |
| GPU, TAA enabled | 0.000 px | 11.910 ms | 10,621 changed pixels, RGB MAE 0.039/255 | Exact pixel match |

The TAA cut resets history and starts at a different jitter sample, accounting for the small first-frame viewport difference. All three runtime probes reported the same pose and tick. These are single-frame, offscreen timing samples, not steady-state frame-rate measurements. Temporary instrumentation and its test-only blur override were removed; the shared app was rebuilt from the clean integration source. Local PPM frames and probes are under `.codex-scratch/live-cut/` in the temporal-audit worktree.
