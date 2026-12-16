# Theron JP activation queue reference

The private cold trace records a ten-byte copy at $6D:CBCC from $2934
to the queue slot $76:60FF..6108 at frame 4409. Its bytes are
`1a 00 00 00 08 00 02 03 00 00`. At frame 4647 $6D:CC0B reads the
same slot and payload. The subsequent $CC10 writes restore the context,
$6C:DD75 changes the source tile from $B4 to $BC, and $6E:C2AF copies
the teleport destination. The source copy loop and restore loop are
verified against the authenticated JP image.

The static map and linked actuator are checked by the companion activation
verifier. The trace establishes the queue slot and payload across this
sequence. It does not record the original actuator record pointer at
dispatch, establish a general delay conversion, or prove a native scheduler.

## Optional verification

Set `FIRESTAFF_THERON_V1_ACTIVATION_QUEUE_` followed by each of
`CAPTURE`, `ISO`, `TRACK`, `CUE`, `BINARY`, and `BIOS`. The capture
contains the pinned trace files and launch script. Run
`python3 scripts/verify_theron_v1_activation_queue_jp.py`. The matching
lowercase CLI options are also accepted. Unconfigured runs exit 77.
Partial configuration or mismatched identities fail.

The script uses the companion `verify_theron_v1_activation_jp.py` module.
Keep captures, media, firmware and executables outside Git. The CUE hash
does not authenticate referenced audio. Emulation is for reference
verification only.
