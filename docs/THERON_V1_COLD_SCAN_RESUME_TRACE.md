# Cold JP scan-resume capture

Run `python3 scripts/verify_theron_cold_scan_resume.py TRACE RAM` with
the external trace and its adjacent slot RAM capture. The trace SHA256 is
`f02347137564e65139f380f4f02a0b4ae06499f38da94b3318bd94fd3e1c4862`
and the RAM SHA256 is
`2fb283013789fe57255b898d3a6f38624ec4f42a084ebae1c5bb4600e0082289`.
These identify the private frame-4233 Mednafen PCE Fast JP capture. Each
event has a separate 240-byte snapshot of $2C0B..$2CFA. The script checks
capture identity, event order and actual slot words against the following
event. It does not authenticate a disc image or establish behavior for other
frames. The private capture is not distributed with the project.

For CTest, set `FIRESTAFF_THERON_V1_COLD_SCAN_TRACE` and
`FIRESTAFF_THERON_V1_COLD_SCAN_RAM` to the private capture paths.
The test skips when either path is absent.
