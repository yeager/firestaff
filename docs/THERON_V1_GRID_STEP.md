# Theron source grid step

Bank $68 $50AF stores X/Y into $32/$33, indexes the X delta at $5084
and Y delta at $5088 using A, and adds each delta with carry cleared.
The results are byte values in X/Y and $32/$33. The four cardinal
entries are X = 00, 01, 00, FF and Y = FF, 00, 01, 00.

The helper supports directions 0 through 3. It wraps coordinates to
eight bits. The caller must separately check map bounds, tile collision,
objects and movement effects. Out-of-range direction indexes are rejected,
since the source routine itself does not validate its table index.

The stair route uses this helper for its probe and exit coordinates.
The general movement query and mutation paths still add signed direction
vectors to host integers. Their command ownership remains to be verified.
The helper alone does not establish movement command admission or a
complete movement transition.

Set FIRESTAFF_THERON_TRACK02_JP_RAW to the private raw JP Track 02 for
the source check. Missing media returns 77. Optional
FIRESTAFF_THERON_V1_GRID_STEP_FLOW supplies a private paired entry/return
trace with SHA-256
`aefca0d2f607f4ac0228c2dd4c6d58d22f803417c1c5d21f283ff5a9469938c3`.
The cold JP trace contains two east steps from (0,0) to (1,0) at
frames 4232 and 4233. It does not show party movement or collision.
Keep original media and traces outside the repository.
