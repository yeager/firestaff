# JP cold scene camera trace

The optional verifier checks a private Mednafen pce_fast cold replay and
the corresponding original JP Track 02 source. Set `THERON_TRACK02_JP` to
the original JP BIN or ISO, `THERON_COLD_CAMERA_TRACE` to the private
camera-owner capture, and `THERON_COLD_CAMERA_BRANCH_TRACE` to the
private branch capture, then run

```sh
python3 tests/test_theron_v1_scene_cold_camera_trace.py
```

The verifier also accepts `FIRESTAFF_THERON_TRACK02_JP_RAW` or
`FIRESTAFF_THERON_TRACK02_JP_ISO` for the media path.

With no inputs set it returns 77. A partial input, unrecognized media
or capture hash, or mismatched source spans fails. The reviewed capture
SHA-256 is `2e1347834d49e9c4fc1be93699823d2837420a92ecb6eb8acf09dea606e08534`.
The branch capture SHA-256 is
`b507b4876f9cf9917f7335714da66b10c7706a02f58d76421a62e754a940796a`.
The original BIN and ISO MD5 identities are
`b7afb338ad31be1025b53f9aff12d73a` and
`62a39bbf43415c9739c41c2481080a49`.

At entry to $68:50AF in frame 4233 the CPU has A=$01, X=$00,
Y=$00. The JSR stack holds $CD97, identifying the call at $6A:CD95.
The source at $6A:CD8F–CD95 loads X/Y from $40/$41 on its
fall-through path and always loads A from $3F. The preceding $CD89
conditional may bypass those X/Y loads. The separate branch capture
shows the cold path executing $CD8C, $CD8F, $CD91, $CD93 and $CD95.
X changes from $06 to $00 after $CD8F and Y from $01 to $00 after
$CD91. This establishes that this call loaded the origin from $40/$41.

The last observed writes of $3F/$40/$41 were $68:41F2/$41F6/$41FA
in frame 4232, with values $01/$00/$00. These stores belong to the
source initializer at $68:41EC. The $50AF routine uses A as the
direction index, stores X/Y in $32/$33, then adds the corresponding
byte vectors at $68:5084/$5088. Thus $32 is an output X scratch
coordinate at this boundary. Before the observed call it held $01,
last written at $68:50BA in frame 4232. That earlier value must not
be treated as a persistent direction selector. The last writer of
$33 was $68:50C8. $B8 held $03 after a block-transfer write whose
instruction PC was $68:4593.

These observations apply to the pinned cold replay. They do not prove
that the initial pose persists after input or that later handler
returns preserve $32. The source verifier checks source identity and
instruction spans, while the trace identifies the observed runtime
boundary and last writers. No private media or captures are distributed.
