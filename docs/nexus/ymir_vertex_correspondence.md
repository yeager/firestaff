# Nexus source vertices and projected coordinates

The vertex correspondence analyzer extends the Ymir face-to-command join. It
checks each cited retail DGN hash and face row, then groups faces by CPU, file
and entry. Faces sharing at least two source vertices and two projected points
are treated as a candidate common instance. For each connected component the
analyzer searches for assignments of source vertices to projected points that
satisfy every face. A vertex is reported as unique only when excluding its
assigned point makes the constraints unsatisfiable. Ambiguous and degenerate
cases are counted separately.

For components with at least 20 unique correspondences, the analyzer fits a
normalized projective model and reports error on an interleaved held-out fifth
of the vertices. Singular fits are omitted. The model is a hypothesis about
the captured coordinates, and its error does not establish the Saturn's
transform implementation. Shared projected edges can occur across instances.
The input face join remains responsible for trace and command provenance.

On the retained authentic frame-1605 join, 138 rows yielded 23 unresolved
face rows, six degenerate rows and 28 candidate components. The constraints
identified 139 unique vertex correspondences and left 112 ambiguous. The
largest master and slave components provided 49 and 25 correspondences. Their
held-out maximum errors were approximately 0.77 and 0.98 pixels respectively.
This supports further projection analysis for those components only. It does
not prove camera parameters, pixel ownership, other frames, or production
renderer admission.

The optional multiframe mode joins the control staging records to SH-2 `r2` and
`r9` snapshots. It checks the anchor frame against the original face join.
Frames 1598–1605 produced identical vertex correspondences in the stationary
control capture. Intermediate face bytes are taken from the anchor identity,
so this does not prove that the bytes were unchanged at each frame. The
existing staging analyzer and face join must independently validate their
trace receipts and cross-capture provenance before these files are used.

```sh
python3 scripts/analyze_nexus_ymir_vertex_correspondence.py \
  --face-join /path/to/face-to-command-final.csv \
  --retail-data /path/to/hash-verified-retail-dgn \
  --firestaff-repo . \
  --json-out /path/to/output/vertex-correspondence.json
python3 scripts/test_analyze_nexus_ymir_vertex_correspondence.py
```

For the control frame window, add `--control-staging-join /path/to/paired-joins.csv`,
`--register-trace /path/to/sh2-memory-read-register-snapshots.csv`,
`--first-frame 1598` and `--anchor-frame 1605`. The report includes normalized
projection coefficients for each fitted component and frame.
