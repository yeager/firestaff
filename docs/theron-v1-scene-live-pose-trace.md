# JP cold-to-live scene pose provenance

The optional verifier joins two private instrumented pce_fast replays to
original JP Track 02. Set `THERON_TRACK02_JP` to the JP BIN or ISO,
`THERON_COLD_CAMERA_TRACE` to the camera-owner capture, and
`THERON_LIVE_POSE_TRACE` to the live-pose capture. Run

```sh
python3 tests/test_theron_v1_scene_live_pose_trace.py
```

No inputs returns 77. Partial inputs, changed captures, unrecognized
media or source mismatches fail. The pinned cold capture SHA-256 is
`2e1347834d49e9c4fc1be93699823d2837420a92ecb6eb8acf09dea606e08534`.
The pinned live capture SHA-256 is
`62679a49b6a5b9f6006070339e4b41d894acd926cbfd74f9cf70549b60a8ea4b`.
The verifier also authenticates the complete media and source spans.
Neither capture nor original media is distributed.

At the cold camera call, $3F/$40/$41 are $01/$00/$00, last written by
the $68:41F2/41F6/41FA initializer. The live replay later reaches
$70:A097 in frame 4239 with $3F/$40/$41 equal to $01/$02/$03.
The $40/$41 stores in frame 4238 are the $6E:C2AF two-byte TII from
$B4/$B5. Those fields were written at $6E:C295/C297 after decoding
the record selected by the $68:502F lookup at the previous (0,0) coordinates. The live $3A pointer
at $6E:C27A is $75B7 in mapped bank $74, with its low/high bytes
last stored at $68:5167/516E. The authenticated initial bank contains
the same record at that address. Its source user-data offset is $9ADB7,
using the verified JP initial CD bank $74 projection at $99800. The
type-one table at $74:69E3 supplies the base and six-byte stride. $68:5372 takes its X from byte 2
masked to five bits. $68:5379 combines the upper three bits of byte 2
with the low two bits of byte 3 for Y. The result is (2,3).
The later $6E:C48E–C495 path copies $B4/$B5 into $27EE/$27EF.
Those party-field writes occur after the $40/$41 copy in this replay.

The instruction ring uses live CPU-local X/Y and status. At the
initial selection, $68:4185 loads X from $3E, $411F preserves it,
$4126 stores it to $3E, $412A initializes $29 to $FF, and $412C
calls $4F6E. The $4F77 store then writes $00 to $29. The source
initializer at $41EC also writes $3E, but the trace does not prove
its last writer before $4185. The replay uses earlier RUN/I inputs
to reach the scene. The observed selection and record projection
are initialization work. This trace does not establish a direct
movement-key-to-pose update or arbitrary later mutable-map behavior.
The $40/$41 copy and $27EE/$27EF writes need separate ownership
when integrating a native live state.
