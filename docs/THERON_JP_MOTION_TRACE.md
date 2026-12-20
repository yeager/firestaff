# Theron JP position-copy trace

The optional native motion receipt test checks a private Mednafen 1.32.1
PCE Fast trace against the pinned original JP Track 02 and the native TII
adapter. It verifies the $6E:$C1FC copy of $20B4/$20B5 to $2040/$2041 and
the observed position change 02/03 to 03/03. The trace and track are not
included in the repository.

Configure `FIRESTAFF_THERON_TRACK02_JP_RAW` and
`FIRESTAFF_THERON_JP_PAIRED_MOTION_TRACE` with private paths and run
`ctest -R theron_v1_native_motion_receipt_jp_pair` in the build directory.
CTest supplies the native probe. To run the Python test directly, set
`THERON_MOTION_NATIVE_PROBE` to the built probe executable.

This receipt contains the copy boundaries and position bytes. It does not
contain the host input or hardware pad reads, so it cannot independently
establish which input caused the movement or general collision behavior.
