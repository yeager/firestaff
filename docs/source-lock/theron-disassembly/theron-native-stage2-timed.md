# Native stage 2 timed entry

The initial CD transfer enters $4002. The $40FA cold host is a
separate path. The stage 2 binder accepts caller-owned live CPU, MPR, CD RAM,
backup RAM, device owners and time phase at $4002. It checks the retained
Track 02 identity and compares the live 15-byte first TII against the bootstrap
receipt. It does not initialize or copy CD RAM. The caller must establish the
actual transfer completion and live mapping. The stage 2 source projections
assume the verified System Card 3 behavior, with MPR7 mapped to bank $00.
No firmware is executed or supplied by this adapter.

The native stage 2 owner uses the runtime's existing bus, video, line and audio
owners. Execute and advance frames through the stage 2 API exclusively. The
alternate $40FA controller remains idle. The caller owns speed, interrupt
arbitration between instructions and external service execution. The scanout
API can use the same runtime line owner at a frame origin.

The source dispatch reports instruction cycles after applying bus effects.
Before executing, the timed adapter preflights a conservative bound of 107,
785 or 1379 CPU cycles for the TII at $4002, $4009 and $4055 respectively.
Other currently dispatched instructions take at most 8 cycles. Actual returned
cycles advance the shared line/audio owners once. A frame wrap retains remaining
master ticks for drain after the next frame begins. Callback failure after CPU
commit latches a fault. The conservative preflight can require more line budget
or audio capacity than the instruction actually uses.

The $E04E and $E054 services support the bounded empty-directory owners
described below. The caller supplies elapsed ticks and arbitrates interrupts.
Other results require an external owner and validated resume. $E009 and
$E00F are reported as service boundaries with validated external return
frames. $C01D remains unsupported. No external service duration, IRQ timing,
later CD transfer, or playable scene is inferred.

The media-gated test checks JP/US BIN/ISO source bytes and the native binder,
TII timing and preflight, service handoff/resume, frame debt and callback failure.
The service and later TII entry states are controlled test fixtures, not a
captured full boot. The test returns 77 when no media paths are supplied.

## Empty BM_READ ownership

The timed stage-two owner can begin the bounded $E04E empty-directory
projection after a SERVICE result. Supply the live clock-speed callback.
WAIT means the CPU has entered the VDC wait. Call
`theron_v1_cold_stage2_timed_bm_read_advance` with elapsed master ticks
and retain any unconsumed ticks across frame boundaries. Call
`theron_v1_cold_stage2_timed_bm_read_poll` for one live status read.
The caller owns poll timing and interrupt arbitration. READY after polling
means the $4166 return was validated and applied. The game then takes
the nonzero branch to $4172, which calls $E054. Nonempty or unformatted
directories remain unsupported.

The generic external resume API is blocked while this owner is active.
No BIOS execution time is inferred or advanced by begin or poll.

## Empty BM_DELETE ownership

After the missing-record return, $4172 calls $E054. The timed
`bm_delete_begin`, `bm_delete_advance` and `bm_delete_poll` functions
own the bounded empty-directory case. The $FA1A path calls $FC32 and
$FB96. The zero size sets C, reaching $FA6D (LDA #$01 / JMP $FC7F).
No record is changed. The same live VDC wait applies. Poll validates
the return to $4175; SEC / RTS then returns to $40E6. The caller owns
clock advancement and interrupt arbitration. Nonempty directories and
other call sites remain unsupported.

## Post-delete geometry mode

The $40E6 carry branch enters $40E9 (LDA #$01 / JSR $E069).
System Card $E069 jumps to $E267. The mode-one path updates the live
$2242 MWR shadow, $20F7 selection shadow and VDC register 9, then
returns to $40EE.
The source projection advances one instruction at a time using the
existing cycle clock and live stack and bus. It requires the caller's
existing shadow and does not invent a display state.

## Timed CD_EXEC ownership

At $E00F, `theron_v1_cold_stage2_timed_cd_exec_step` advances the
System Card source projection on the shared clocks. It stops at nested
$EC05 CD_READ. Supply that service's real effects and elapsed ticks, then
validate its return with `theron_v1_cold_stage2_timed_cd_exec_read_resume`.
A successful source jump reports HANDOFF at $4000. The error handler
$E0F3 remains unsupported. CD data events, device status, IRQs and service
time remain caller-owned. A frame crossing requires a drain before retry.

## Post-geometry VRAM clear

$40EE calls $44CD. The source routine masks interrupts, clears the VDC
display bits, writes 32,768 zero words from MAWR zero, resets MAWR,
then writes 2,048 words of $0100. It restores the background-enable bit,
executes CLI and returns to $40F1. The next $447C call initializes four VCE colors.
The $44E5/$44FB ST1/ST2/DEX/BNE groups advance at most 14 CPU cycles
per word. The caller retains frame debt and owns IRQ arbitration. VDC
address increments and writes use the live device transport.

## Post-clear palette initialization

$40F1 calls $447C. The source writes VCE entries $0CC=$000,
$0CF=$1FF, $0DC=$007 and $0DF=$1FF through $0402–$0405,
then returns to $40F4. The next $4438 call remains unsupported.
Each LDA/STA is projected separately through the live video bus.

## Stage initializer record scan and descriptor

The $4C27 call selects index $0A in the $313F dispatcher and enters
$34E1. The source loads $3001 into $37CC, calls $3A2C at $34E7,
and retains the stage initializer and IRQ return frames. $3A2C uses
the $3A1A helper to reset the zero-page pointer to $300B. The
$3A2E scan then returns to $34EA with its carry result.

The original JP and US Track 02 payloads supply the RAM instruction
bytes for the focused test. With the unmodified empty list in that
payload, the scan returns C set and $34EA branches to $3516. The
clear-carry fallthrough is $34EC. The test enters $3518 separately
with a controlled source-defined caller frame, executes $3315 and
its nested helper through $352B, and checks both BCC outcomes using
CPU flag inputs. The original empty input produces C set at $352B
and continues to $352D. Execution beyond $352D is outside this test.

Stack words and initial carry are controlled CPU inputs, not a
captured gameplay state. The test checks altered source bytes, bank
mappings and fixed return frames. The native caller retains ownership
of instruction timing and interrupt arbitration.
