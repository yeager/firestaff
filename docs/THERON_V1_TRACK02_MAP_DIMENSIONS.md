# Theron Track 02 map dimensions

The two dimension bytes in the Theron's Quest directory are counts. DMBUILDER6
`loadTheronsQuestDungeonData` passes them to `setLevelDims`, which stores
each minus one internally. Its tile reader then iterates through that
inclusive internal index. See [loaddungeon.c](https://github.com/gbsphenx/dmbuilder/blob/7f080387adc13a5b9ea1383c0604f97c8f78c2b2/DMBUILDER6/src/loaddungeon.c#L672-L677)
and [level.c](https://github.com/gbsphenx/dmbuilder/blob/7f080387adc13a5b9ea1383c0604f97c8f78c2b2/DMBUILDER6/src/level.c#L55-L62).
The tile stream is column-major and successive maps follow immediately.
Adding one to the raw counts shifts both column and map boundaries.

An isolated JP state-only replay of movement command $06 recorded $2D/$2E =
$05/$07 at $4FB6/$4FBF, with the original's exclusive bounds checks
at $4FB2/$4FBB. The $50F1 lookup returned $B4 at party position (2,3)
and $00 at the requested (2,2); the $CDF1 mask and $CDF5 comparison
then led to the blocked path, leaving the pose unchanged. The authentic
JP first map has raw dimension bytes $05/$07 at normalized offset $9A11D
and tile stream at $9A303. Its bytes at column stride 7 match both
observations. Stride 8 returns $20 for (2,3).

The private trace is SHA-256
`f46f6222fb0b12f1879742503dc9c1ba8106b2a2de94d0d1502a0591399f8b00`.
It is a save-state replay, not cold CD-to-RAM provenance or a successful
movement. The dimensions are corroborated by the source format reference.
The regression checks every loaded tile against the authenticated raw stream
for all seven dungeons of each supplied edition. Missing media returns 77.
Keep game data and raw traces outside the repository.
