# PC34 short native entrance

The original Arena Skeleton Key opens the two source fakewalls at map7
(6,20) and (10,18). After the existing verified shortcut, ordinary movement
can reach the alternate stair at map7 (8,19). It lands at map8 (16,25),
beside the down stair at (16,27). The original map9 landing is (18,22);
the adjacent stair chain proceeds from map9 (18,24) to map10 (18,24),
then map10 (18,26) to map11 (8,16), and map11 (8,18) to map12 (3,8).

The opt-in real-media test uses the authenticated DOS 3.4 archive and native
boot with normal resources. It retains the original party, inventory and
creature simulation, and checks each actual stair handoff. This establishes
arrival at map12 only. It does not establish a route through the rest of the
campaign.

Run `ctest -R m11_dm1_pc34_short_native_map12_entrance_real --output-on-failure`
from a configured build directory with the original archive available in
`FIRESTAFF_DM1_WORKSPACE_DATA_DIR`. The test skips when the archive is missing.
