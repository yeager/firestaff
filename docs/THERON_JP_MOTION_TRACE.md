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

## Optional host and pad receipt

Set `FIRESTAFF_THERON_JP_INPUT_MOTION_TRACE` to the private input-aware
receipt and run the same CTest command. The additional test pins its SHA-256
as `af899858edf155cf15cceed8015c440165fb1ec102451293a3c215401c1f6db9`.
It checks the observed host word $0012 and the two guest port reads $D/$E
in frame 333, then passes these values and the original source bytes to the
native pad/TII probe. The observed copy changes 02/03 to 03/03.
This establishes the recorded same-frame association for one move. It
does not establish general movement or collision behavior.
