# Nexus SH-2 trigonometry

The retail `DM.BIN` contains the signed big-endian lookup table used by
the software cosine and sine routines at Saturn addresses `0x06087424`
and `0x06087450`. The table starts at file offset `0x7745c`. The
corresponding loaded address is `0x0608745c`. The Japanese retail file and
the local English retail file have the same SHA-256
`3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124`.

The routines discard the low four angle bits, reflect the second half
of the table, sign-extend the selected word, and shift it left twice.
Sine uses the cosine routine with a wrapped `0xc000` angle offset.
The native helper reads the table from the supplied file. No table is
copied into the source tree.

A complete Ymir read trace for Japanese retail frame 1605 records seven
reads at the table-load instruction. Each address equals the loaded table
base plus the reflected byte offset in R4. The full 4,098 table bytes also
match the captured WRAM image.

## SCU DSP rotation inputs

The scene traversal calls `0x060426a4`. This routine folds a signed
16-bit angle into a quadrant and interpolates a separate table at
`DM.BIN` offset `0x3273c`. Each table entry contains a delta and a
base word. The routine writes cosine, sine, and sine to the SCU DSP data
port at `0x25fe008c`. The output uses a maximum magnitude of 65,535.
The native helper `nexus_v1_sh2_dsp_trig` reproduces these writes.

A complete Ymir trace of Japanese retail frame 1605 contains 57 calls.
The native helper and the independent Python calculation match all
171 recorded port writes. This verifies the inputs supplied to the DSP.
The DSP program and its resulting matrices still require verification.

To repeat the comparison with a capture containing the SH-2 read at
`0x060426d2` and writes to the DSP data port, run

```sh
python3 scripts/analyze_nexus_ymir_dsp_trig.py CAPTURE_DUMPS DM.BIN --frame 1605
```

Pass `--native-library PATH` to compare a shared library built from
`src/nexus/nexus_v1_sh2_trig.c` as well. The analyzer rejects incomplete
traces and checks the port-write order.

Run `ctest -R nexus_v1_sh2_trig_retail` to verify the native helpers
against the installed retail data. The test skips if `DM.BIN` is absent.

## Movement vector

The producer at `0x0601ac24` calls the sine and cosine routines,
multiplies each by the supplied scale using `0x060873b4`, and adds the
results to the horizontal components at offsets 0 and 8. The multiply
uses the signed product shifted right by 16. The retail table yields
`(sin, cos)` of `(0, 65536)`, `(65536, 0)`, `(0, -65536)`, and
`(-65536, 0)` for the four quarter turns. Paired movement captures
establish the North and East signs in DGN coordinates. South and West
are derived from this arithmetic and await direct movement captures.

The native `nexus_v1_sh2_move_horizontal` applies the same signed fixed-point
products and wrapping additions to an X/Y/Z position. It preserves Y and
leaves collision and input timing to its caller. The retail-data test checks
the captured 30-frame North displacement and signed East/West steps using
the supplied DM.BIN table. The game loop still uses its existing grid movement
until the continuous pose and collision route are joined.
## Live angled travel

A Japanese retail Ymir `--debug` run loaded state 3, pressed A to resume,
held Right for 80 frames at capture frame 1450, and held Up for 15 frames
at frame 1560. The complete bounded SH-2 write trace contains the angle
writer at `0x06018c30` and the four placement writers at
`0x0601942c..0x06019438`. The last observed angle is `0x3543`.
The native scaled placement operation matches all 11 consecutive travel
transitions at that noncardinal angle. The matching scales are `0x400`
and `0x800`; these are inferred from the placement writes.

Run the verifier with the retained dump, authenticated Japanese DM.BIN
and a shared library built from `nexus_v1_saturn_position.c`,
`nexus_v1_saturn_motion.c` and `nexus_v1_sh2_trig.c`.

```sh
python3 -B scripts/verify_nexus_ymir_angled_travel.py /path/to/dump \
  --dm-bin /path/to/DM.BIN --position-library /path/to/position.so
```

The trace CSV SHA-256 is
`09b7168a8b3174c461c7fee6e77db7ead6fc16d7a37bc5ec15685698f82bb059`.
The bundle receipt SHA-256 is
`41618561bc6018604caa3e7963a95548fe7f3613feb8bc9723506659ab5c3710`.
The high-WRAM snapshot SHA-256 is
`b5d0fa362308319ea13a9a95cf7c1b8d03bd833eb6a97ca9f581ad8a0d7aaf61`.
The middle placement word has a separate owner. This capture does not
establish exact South or West movement, collision decisions, or live
input scheduling in Firestaff.

Two further runs used Right holds of 127 and 184 frames before the same
Up input. Their final angles were `0x0063` and `0xc043`, close to South
and West respectively. The verifier matched 14 consecutive placement
transitions in each run at scale `0x400`. These angles are not the exact
cardinal values. The respective trace CSV SHA-256 hashes are
`e8d228929cee6ef49febdfe4cd7f547e2ba9ea4c98bb319a838c2e026a260bb6`
and `cdfca05aeb8eed26c4418a31e9a9c6ff37a82ae1a2cdc0cfc18c42981fd8a746`.
The verifier also rejects a modified placement write in the earlier
`0x3543` run's trace. The raw captures remain outside Git.

## Continuous scene pose binding

`nexus_v1_game_bind_saturn_pose` binds a normalized source placement,
independently supplied height and full 16-bit heading to the current game
grid pose. The scene transform path consumes these values, including
noncardinal headings. A grid, level or direction change invalidates the
binding. A mismatched or unnormalized placement is rejected without changing
the game state. The caller must supply the live source state and bind it after
each change. Input scheduling and collision ownership remain unbound in the
retail game loop.

`nexus_v1_game_bind_saturn_pose_from_level` resolves the interpolated actor
height from the DGN and adds the supplied vertical offset. The terrain vertex
scale is twice the actor height scale used at SH-2 0601ac76.
The retail New Game launcher binds the authenticated start placement and
heading with the source-owned `0xe666` vertical offset after loading LEV01.
Subsequent grid or direction changes invalidate this binding until the live
movement owner supplies a new pose.
Once a continuous pose has been bound, the game scene rejects rendering
without a fresh binding. It cannot recover the source position by selecting
the center of the current grid cell. Applying a new dungeon start resets this
requirement before the new pose is bound.

The retail dungeon-start test compares this route with the direct live scene
transform route. Set `FIRESTAFF_NEXUS_LIVE_POSE_CAPTURE` to an 18-byte file
containing a paired 16-byte Ymir placement and its big-endian heading to
exercise a noncardinal captured pose. The file stays outside Git.

The travel verifier can export the last verified noncardinal pose with
`--export-pose /path/to/new-pose.bin`. It creates a new file only after all
travel transitions pass and refuses to overwrite an existing file. For the
frame-1510 export from the `0x0063` run, SHA-256 is
`a4a6d6cd6d29f2bfc7b5b4cad407776c6316811645891c15198bf1200ed5ee57`.
