# Nexus Structure3 source inspection

The engine can retain visible Structure1A owner cells and Structure3 topology candidates from an authenticated LEV buffer before PRS3 placement is available. This permits capture requests to be constructed from the running engine. Material admission still requires the existing placement and material checks.

The capture target writer independently constructs the same target from the level and compares it with the engine result before writing. Its arguments are the data directory, level, party X, party Y, direction, Structure1F entry, Structure3 entry, face ordinal and output path.

For the Japanese retail data, level 1 at `15 6 2` with Structure1F entry 78, Structure3 entry 0 and face 0 produces a no-draw target. The target does not establish a Structure3 model mapping. An original Saturn capture is still required to establish that mapping.
