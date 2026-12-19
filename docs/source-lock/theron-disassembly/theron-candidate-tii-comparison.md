# Candidate TII comparison

This opt-in diagnostic compares a source-qualified two-byte transfer with a
preceding observed pad read. It does not establish movement, collision,
map identity, or mouse parity. The original JP capture documented in
[the observer notes](theron-pce-fast-tii-position-observer-20261029.md)
uses II+UP and a saved state. Cold-start identity is a separate requirement.

Use the PCE Fast input and movement-context observers from the existing capture
tooling in the same run. Both files must contain their shared-event-sequence
headers. Verify original media, firmware, state and capture hashes separately
with the appropriate existing verifier. A matching log header alone does not
authenticate a capture.

In a **private** source copy, generate the two diagnostic translation units
with new output paths, then replace the corresponding files in that private
copy before building the existing `test_theron_v1_native_frontend` target.
The native game-command unit is linked together with the generated frontend
test unit. Neither generated unit belongs in the production build.

```sh
python3 scripts/instrument_theron_candidate_tii_native.py   src/theron/theron_v1_native_game_command.c /private/scratch/game_command.c
python3 scripts/instrument_theron_candidate_tii_frontend.py   tests/test_theron_v1_native_frontend.c /private/scratch/frontend.c
```

With the private test executable and authenticated media environment configured,
run the existing frontend handoff runner with a native world replay. For example,
use `FIRESTAFF_THERON_WORLD_PROBE=script`,
`FIRESTAFF_THERON_WORLD_PROBE_FRAME` set to the first stimulus frame, and
`FIRESTAFF_THERON_WORLD_PROBE_SCRIPT` set to the independently matched
input plan. Capture both stdout and stderr. Native and reference frame origins
can differ. Select corresponding frames or ordinals only after independently
aligning game state and the preceding input history.

```sh
python3 scripts/compare_theron_candidate_tii.py   --input /private/reference.input --reference /private/reference.movement   --native /private/native.log --mask 0x12 --lag 16
```

The comparator requires the observed $C1FC mapping, MPR1 $F8, the ordered
$20B4/$20B5 reads and $2040/$2041 writes, and a recent matching input sample.
The reference input must be a physical game poll at $44C1 or $44D2 with the
same scripted mask. Native samples record the host pad value at a physical
port read. This does not prove that the sample caused the transfer. Repeated
transfers can be idempotent. Inspect the event history, screen and map state
before interpreting a match. The existing observer has bounded coverage and
may omit writes. Missing evidence is a failure, not a match.

The native diagnostic uses the frontend test's completed-frame counter and
prints only in the private instrumented build. Mouse motion and click mapping
require separate SDL event and port traces. The parser unit tests use
synthetic rows solely to test parsing and rejection.

## Reference capture on 2026-12-19

The private PCE Fast 1.32.1 capture used the verified dungeon state with
SHA-256 `d9f596eaeee63a88ec2b955b296b8358a08c9b96d310119c5fe48114415c3791`.
This is the December 17 state, distinct from the historical F5 capture.
The normalized JP Track 02 SHA-256 is
`9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5`.
The script held II at frame 61 and UP at frame 62 for 120 frames.
The physical poll and ordered transfer occurred at frame 67, with bytes
`03,03`. The reference parser returned one qualifying pair.

The input and movement trace SHA-256 values are
`9a7c2a3f580b9f5d1ad19021b09809df85db9607fda0d17a779f49433b5178fa` and
`e00f2531424f3f274ec29f47084f68ac3fbf9263bf15dafa8c22fdca1fb6bef1`.
The raw state and traces remain private. A corresponding native state
and transfer comparison remain unverified.

The same capture shows the transfer replacing `02,03` with `03,03`.
The immediately preceding writes to the source bytes came from a
self-modified block transfer at $4593. An earlier $456C transfer saved
the bytes to staging RAM. This establishes a save and restore path.
An earlier $C16F transfer wrote `03,03` from $2045/$2046. The $C80B
transfer wrote `00,00` before the restore and is therefore not the
producer of the restored value. The physical source and map consumer
have yet to be established.
The earlier producer and active map remain unproven.

The captured instruction sequence reads `6B18` from $6A9F/$6AA0 with
MPR3=$74. The subsequent path adds $33 to the low byte, then loads
the coordinates at $40/$41 into X/Y before $461F and saves them at
$B6/$B7. In this capture X/Y were `02,03`. Neither $2A/$2B nor $40/$41
was written between the loaded state and the first $C1FC. Their earlier
ownership and the active map identity remain unproven.

A separate cold JP run without an imported state first reached $C1FC
after frame 3000 at frame 3378. At frame 3372, $4F89/$4F93 wrote the
pointer bytes at $2A/$2B from the indexed table at $6A91/$6A92. The
coordinate writes at $41F6/$41FA used X=Y=0. The resulting transfer
copied `00,00` to $2040/$2041. The source of the table contents and
the map identity still require verification. The imported-state
coordinates above cannot be attributed to this cold run.

The cold run loaded the 114-byte table into bank $74 at frame 3269
through SysCard $EA9C. Its contents match the original JP Track 02
ISO span at $2A291, SHA-256
`30fd48219520053e4588aecc357bd211a6c3a3f3cb217dfb40c41544426431db`.
The PCE Fast CD drive reported LBA 3822 for the matching sector with
the current CUE. This establishes the CD transfer provenance. The
selected map identity remains unproven.

The cold trace also shows $4F77 selecting index zero. The pointer loads
at $4F86/$4F8B read $6A91/$6A92 and store `99,6A` at $2A/$2B.
The later $50D2/$50D6 reads at $6A9B/$6A9C produced `0A,6B`,
within the first source array. This identifies the source list and its
index in that run. It does not establish a semantic world map or party pose.

A separate cold JP comparison matched the foreground call at $5025 by
its bank mapping and stack. The original reached it at frame 1999 and
the native run at frame 2008. Both had A=$50, X=$03, Y=$01, P=$00,
SP=$ED, $2A/$2B=$9D/$5B and $29/$33=$60/$60. The nine-frame difference
remains to be explained. This comparison does not establish later
gameplay timing or movement parity. The original and native receipts
remain private.

The cold JP reference also demonstrated movement with II+UP. Compared
with an otherwise identical II-only run, the source copied `03,03` to
$2040/$2041 at frame 4400 instead of retaining `02,03`. The subsequent
$C490/$C4A0 pose copy and frame-4450 raster differed. Native movement
parity for this input sequence remains unverified. The private trace and
image receipts remain outside the repository.

The native foreground continuation now checks the saved stream pointer
and regional return chain before entering the System Card input poll at
$E063. The JP and US source-backed tests cover the call, the first poll
step, the regional return, and rejection of a crossed outer frame. The
record continuation checks the JP comparison and retry branch and both
regional service call frames. Separate tests cover the
display toggle, graphics return, and scale handoff. These checks do not
yet establish a playable dungeon or movement parity.
