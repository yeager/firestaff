# Cold JP scene VRAM evidence

The private PCE Fast capture spans $6B:C7DE at frame 4233 to
$6A:CE16 at frame 4235. It contains the VDC registers, VRAM, SAT,
palette and CPU RAM at both boundaries, plus the ordered VWR writes.
The capture includes IRQ work between the scene calls.

The verifier checks the SHA-256 identity of every artifact and
replays all 3,664 VWR word writes onto the initial VRAM snapshot.
The result must match the final snapshot byte for byte. It establishes
the capture's internal consistency. It does not establish that the
native scene renderer or its IRQ scheduling matches the capture.

Set `FIRESTAFF_THERON_V1_COLD_SCENE_VDC` to the private `vdc` prefix
or pass the prefix to `scripts/verify_theron_cold_scene_vram.py`.
Keep the original media and capture outside the repository.
