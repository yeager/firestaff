# Theron cold palette schedule

This adapter connects the existing sprite and background palette owners to
the source $4526 (US $452C) timer waits. Call sprite begin at $D610,
then enter, sample and poll each wait at its source boundaries. Resume only
after the wait has returned. An IRQ may run between enter and sample, between
polls, or before the continuation. The existing IRQ palette flush handles the
live queue independently. A timer change alone does not prove a flush occurred.

The sprite continuation returns control to the caller. The caller must execute
the intervening source work and invoke background begin only at $D9B5
(US $D9F0). The adapter does not execute or infer that work. Supply the live
$411D pair at the first sprite continuation and the live $2926 byte at the
second. Keep the same live scratch and queue across the operations.

The authenticated JP cold call trace records $D64C return at frame 4229 with
$2926=01 and queue source $28BC, destination $0120, count zero. Subsequent
observed control boundaries are $4629 RTS, $41E3 JSR, $4221 RTS, $41E6 JSR,
$4159 JSR, $461F JSR and $D9B5. $461F is a self-modifying call site.
The source IRQ flushed sprite queues at frames 4228 and 4229 and background
queues at 4230 and 4231. The source schedule is not evidence that every
execution follows this cold route.

The optional call-trace verifier checks the private capture hash and those
boundaries. Set `FIRESTAFF_THERON_PALETTE_CALL_TRACE` to the trace file.
It exits 77 when absent. The native test needs authenticated Track 02
BIN/ISO media and exercises the four timer waits and IRQ queue flushes.
It does not prove the intervening source dispatch or CPU timing.

The base palette mapper can be split from the subsequent live $29 read.
The caller owns IRQ delivery between the two calls and supplies the current
MPR3 bank view. See the regional evidence in
`source-lock/theron-disassembly/theron-base-palette-live-map-20261217.md`.
