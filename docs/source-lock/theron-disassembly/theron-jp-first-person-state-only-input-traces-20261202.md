# JP first-person save-state input traces (2026-12-02)

## Scope and provenance

An isolated Mednafen 1.32.1 PCE Fast session used the authentic Japanese Rev. 1
Track 02 CUE and a save state created during a first-person dungeon session.
The state was created with the emulator; it was not supplied as synthetic
game data. The state inspector rejects it because Mednafen records zero preview
width and height. The state and media remain private on TRV2. These are
save-state reference traces, not native Firestaff runs or cold-loader captures.

The two bounded replays were:

| Replay | Script | Input trace SHA-256 | Movement-context trace SHA-256 |
| --- | --- | --- | --- |
| r4 | `up@61:120` | `5332e413f93e1039d830ad0604dae8a9e5a612b54653bde37b2cbdf97bf1eb4e` | `797ba734d085329aefa9a4c302fc0b4f2d3270535bc384af7e8089512a414847` |
| r5 | `right@61:1,up@181:120` | `87ac47c31103debd320b14326edb55efa49382148264b5ee37fc775399453d9a` | `fbed3fb0b20185e788b1bfcf8b3eb06b36de9637c7218d37a365ce6dab1184e4` |

The exact input verifier passed for each replay. r4 applied and guest-read one
event; r5 applied and guest-read both events. The reads were observed at
`$44C1`, with witness sequences 121 and 361 respectively. The input sidecars
recorded 1,908 and 1,946 input reads. They contain no System Card polls; this
is consistent with save-state autoload, which bypasses the cold BIOS route.

## Map and movement observations

The movement-context sidecar reached its 4,096-row sample cap for
`map_index_reader_instruction_context` in both runs. r4 recorded 2,545
`map_array_read` and 2,545 matching `map_array_instruction_context` rows; r5
recorded 2,602 of each. Both recorded 4,096 `movement_data_read` rows and
runtime-state writes (3,802 in r4 and 3,884 in r5). Neither recorded a
`movement_command_write` or `movement_state_write` row. These capped traces
cannot establish the complete reader sequence or explain the state writes.

The trace demonstrates execution through the instrumented reader sites while
the scripted controller masks are consumed. It does not identify a selected
map, bind a tile read to the party pose, establish movement/collision
semantics, or join map reads to VDC/VCE/VRAM output. No native renderer change
is justified by these observations. The active-map-to-pose-to-tile-consumer
join and an atomic video-state comparison remain open.

Raw traces are retained outside Git at
`/Volumes/Extern-disk/.codex-scratch/theron-map-state-inspection-20261202/`.
No game media, save state, screenshots, or BIOS image are included in this
repository.

## Next source-bound step

Increase or split the reader-context capture so it does not cap before the
relevant input interval; preserve the active selector candidates and the
`$50E4/$50E7/$50E9` pointer-store context identified by JP disassembly. Join
those rows to a source-backed selector, current party pose, and a pose-bound
tile read, then capture VDC/VCE/VRAM state in the same replay. Keep the
inspector's preview-dimension rejection intact and keep the result classified
as state-only evidence until loader provenance is established.
