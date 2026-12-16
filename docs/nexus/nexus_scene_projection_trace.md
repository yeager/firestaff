# Nexus scene projection traces

The scene projection analyzer consumes one Ymir `--debug` capture with SH-2
read-register snapshots, bounded read and write traces, and `wram-hi.bin`.
Capture the vertex read at PC `0x0608ed2c` and include both the projected
table and matrix slots in the write address interval. Use matching half-open
VDP1 frame ranges for both traces. Keep the retail DGN files outside Git.

Run the analyzer with the capture dump directory, retail data directory and
frame number.

```sh
python3 scripts/analyze_nexus_ymir_scene_projection.py "$DUMP" "$RETAIL" --frame 1605
```

Pass `--native-library` with a shared library containing
`nexus_v1_fixed_project` to check the native arithmetic against the reference
for each evaluated vertex. The analyzer rejects incomplete trace receipts,
dropped rows and inconsistent store sequences.

The Japanese retail frame-1605 capture binds all 496 read rows to retail mesh
signatures. Several matrix candidates reproduce the observed table values.
Matrix slots and projected tables are reused within a frame, so matching
values alone do not establish temporal ownership or draw order. Source mesh
bytes are checked in capture-end WRAM. The report remains a diagnostic and
does not authorize rendering.
