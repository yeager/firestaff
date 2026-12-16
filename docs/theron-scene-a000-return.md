# Theron cold display and $A000 return

The private JP run47 boundary trace has SHA-256
2d29cfff0160ba80fa5e21b37ca19863a1e5d9eec6db17c8e3a5bce3cefe4393.
It records the initial $C7DE at pose (0,0,1), then the later
$4227/$A097 call at pose (2,3,1). The cold draw precedes that display
call. The pose at the two boundaries must be supplied independently.

For the first two $A000 calls, $A013 masks the tile with $E0, $A015
transfers it to X, and $59A3 preserves X through the return to
$A0CB/$A0D3. The trace uses HU_X/HU_Y at the CPU instruction boundary.
The bounded projection does not reproduce the scratch writes or IRQs.

Set FIRESTAFF_THERON_A000_RETURN_TRACE to the private capture and run
the Python test. An unset variable exits 77.
