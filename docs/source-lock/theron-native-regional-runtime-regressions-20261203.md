# Theron native regional runtime regression (2026-12-03)

## Authenticated inputs and build

The focused regressions used the user-owned files under
`~/.firestaff/data/theron`:

| Input | MD5 | Purpose |
|---|---|---|
| `TQJP02.bin` | `b7afb338ad31be1025b53f9aff12d73a` | Japanese Rev. 1 raw Track 02 |
| `TQUS02.bin` | `f23601102138f87c33025877767ebf76` | US raw Track 02 |
| `TQJP19.iso` | `f9f069a5e489b91207f3156059b756f1` | JP Track 19 and authentic Track 02 ISO-projection prefix |
| `TQJP02End.iso` | `397039af02d50d15c70b74088eb8a1cb` | JP Track 02 ISO-projection suffix |

The full 6,596,608-byte JP MODE1/2048 projection was assembled from the two
authentic ISO components in an external-disk build directory. The repository
projection verifier joined it byte-for-byte to the raw JP BIN and reported
ISO MD5 `62a39bbf43415c9739c41c2481080a49`. This was a real-media projection;
no fabricated game content was used.

The native Firestaff executable and focused Track 02 loader test were built
from the current `main` source at merge commit `3d4e3a27a2` using CMake on
macOS. The configured workspace data root was the external-disk data
directory. Runtime input tests used SDL dummy video/audio drivers and
`--debug`; the game runtime itself was native Firestaff, not an emulator.

## Results

Three loops of `test_theron_v1_track02_dungeon_loader` passed with both
authentic raw BINs, the full JP projection, the empty JP suffix, and Track 19
data. The test loaded all seven dungeon banks for both editions, checked map
and source-object counts against raw Track 02 and its JP projection, validated
region-specific item-name/type tables, and exercised authentic movement,
teleporter, actuator, door, and item transaction cases. For each edition it
enumerated 41 coordinate-teleporter routes and 91 preview/command comparisons;
unsupported or unresolved chains remained explicitly deferred. The JP empty
suffix was rejected as a complete dungeon source.

Three loops of `tests/test_theron_v1_jp_sdl_input_events.sh` passed. Its
runtime-receipt checks covered native JP keyboard and keypad movement, Button
II, mouse-panel movement, touch gestures, champion selection, wait, and
source-backed pickup/select/drop. Three loops of
`tests/test_theron_v1_keyboard_action_events.sh ... us` also passed for the
native US keyboard route, including G/I/P/U/Return actions.

## Evidence boundary

These are bounded source-data, loader, input-dispatch, and transaction
regressions. They do not prove physical mouse-device behavior, retail
rendering/audio parity, combat or campaign completion, complete save/load
semantics, JP retail start pose, or full Theron parity. The focused harnesses
did not retain screenshots or emulator traces; their current evidence is the
authentic input hashes, executable test assertions, and successful three-loop
results. The source-bound retail start-pose gap remains open.
