# CSB Atari C015 message area

ReDMCSB `TEXT.C` F0042–F0047 and F0044, `BASE.C` T0017009–T0017012,
and `CHAMPION.C` F0304 define the S20E/S21E message path.

The native 320×28 indexed raster retains the separate seven-line staging
bitmap, source cursor, row expirations and per-VBlank pixel shifts. The
selected original GRAPHICS.DAT supplies the 768-byte M653 font. Direct text
and staged text use different baselines. The renderer copies the raster
without advancing it. Source waits are accounted for against subsequent
host VBlank edges. F0304 preserves its separate text calls.

Data-free tests cover font bounds, direct and staged output, seven shifts,
final injection, wrapping, interrupted scrolling, expiry and source fragment
order. Original Atari ST handoffs cover the native font and presentation
modes. Broader matched captures remain needed for other text and expirations.

A read-only comparison on 2026-12-22 used the original Atari STX Hatari
capture after the second forward step and the original GRAPHICS.DAT font.
The source C015 model at VBlank 18 matches the complete 320x28 message
area at all 8,960 RGB pixels (black and RGB 238 white). The current native
original-STX boot capture matches the model's initial message bitmap
shifted down three scanlines, also at all 8,960 RGB pixels. This locates
the observed difference in capture phase rather than glyph or palette
content. It does not establish synchronized SDL presentation, later row
expiration, or behavior for other messages.

Synchronous source waits currently advance the stored message raster before
intermediate host frames can be presented. Other interrupt owners continue on
the host clock, so their relative timing during those waits remains open.

A second original STX Hatari sequence captured the instruction immediately
after the second forward step, then the cleared C015 area after fast-forward
advanced the game clock. The later stable full-frame SHA-256 is
`fc45dee4a7eac94e7434ba4308e7c8298f15a5a13e28a39b6730ba7326cc9d15`.
The normal SDL original-STX route at the same empty-party pose after 900
scripted frames matches all 64,000 RGB pixels. This verifies the settled
F0044 result and pointer pose, not the intervening VBlank or exact expiry edge.

A normal-speed original STX Hatari sequence captured twelve distinct C015
message surfaces during the second-step scroll before the complete three-row
instruction settled. One intermediate 320x28 surface has SHA-256
`11c9706126436a89c9963b1345f019411fa9d4b0efe8971e970174ac81fb8e91`.
The native original-STX boot probe reproduces all 8,960 RGB pixels of that
surface after the second scripted step and one wait frame. This checks one
scroll raster stage; the capture methods do not establish equal VBlank counts
or the complete cadence.

A follow-up comparison of the normal-speed Hatari captures `grab0008` through
`grab0013` against the original-font C015 source model found exact 8,960-pixel
matches at model VBlank steps 14, 15, 17, 18, 20, and 21 respectively. The
earlier captures `grab0001` through `grab0007` were taken while the message was
still being written and did not match a completed model step. This confirms
that the stable intermediate scroll rasters are already generated correctly
by `csb_atari_message_vblank`; the ordinary SDL loop does not present every
source wait step because `wait_for_scroll` in
`src/csb/csb_v1_atari_message_area.c` advances the stored raster synchronously
and accounts for those advances with `prepaid_vblanks`. A presentation fix
must preserve the logical source order while exposing the intervening raster
states on host VBlank edges. The matched step numbers do not establish a
wall-clock phase match between the two capture methods.

The ownership boundary for a presentation change is now explicit.
`csb_v1_runtime_pc34_compat.h` embeds `CSB_AtariMessageArea` in the
party-text receipt, which participates in whole-receipt rollback.
`csb_v1_atari_message_area.c` advances the logical 320x28 raster inside
`wait_for_scroll`, records those source waits as `prepaid_vblanks`, and
continues printing subsequent fragments before the host presents a frame.
`m11_game_view.c` copies that logical raster directly into the displayed
C015 region, while its gameplay VBlank handler advances the same receipt.
Consequently, a future presentation queue must retain intermediate image
states without changing the receipt's logical end state, rollback behavior,
or F0044 expiry. Simply lengthening the host VBlank interval cannot expose
states that have already been overwritten by synchronous source printing.

A local, uncommitted prototype retained up to 48 intermediate logical C015
screens and replayed one after each prepaid host VBlank. Its focused source
model test passed, but the original-STX boot probe showed a cleared 320x28
C015 region at each `wait1` through `wait12` after the second entrance step.
The previously passing `wait1` intermediate hash was
`11c9706126436a89c9963b1345f019411fa9d4b0efe8971e970174ac81fb8e91`;
the prototype instead produced the cleared hash
`010928b46bb6bf8bb3cee61ac400e2d808ef5064a1eb9e6a83ceb008d68b80a7`.
The prototype was removed. Its failure showed that replay could not be
attached to the prepaid counter in the boot probe. The source-model unit
test by itself did not cover the host VBlank boundary.

A transient original-STX trace resolved that boundary. The fast boot probe
printed the 142-character entrance instruction at game time 21 and prepaid
14 scroll VBlanks, but did not call C015's host VBlank handler during its
scripted `wait1`. The normal SDL loop printed the same instruction at game
time 1 and then consumed all 14 prepaid VBlanks in order. The revised
presenter therefore replays the saved 320x28 raster stages only in the
ordinary SDL loop; boot probes still display the source-logical result.
Frames are packed to four bits per pixel inside the rollback-owned receipt,
with a 48-frame bound. A longer burst retains the first cached stages and
the exact logical end state, but can skip later intermediate presentation.

The focused source-model test checks seven replayed stages and the bounded
overflow end state. The original-STX boot regression still passes all its
complete-frame comparisons and its `wait1`, `wait69`, `wait70` C015 checks.
Three independent normal SDL captures at 8.3 seconds after launch matched
Hatari `second-step-normal/grab0011` on all 8,960 C015 RGB pixels, SHA-256
`2b250c5c043b8f5bdddd97fd27b946afca8ffffbec338bbe0c8fe7e35bd54c0f`.
The focused live original-media test locks that intermediate capture and
also passes the later settled text, expiry, Mirror Resurrect, F1 inventory
and Escape frames. Other C015 messages, the exact full scroll wall-clock
cadence and bursts beyond the bounded presentation cache remain open.

Further normal SDL captures with the same original STX matched five of the
normal-speed Hatari C015 surfaces exactly:

| SDL exit time | Hatari capture | C015 source-model VBlank | 320x28 RGB SHA-256 |
| --- | --- | --- | --- |
| 8230 ms | `grab0008` | 14 | `11c9706126436a89c9963b1345f019411fa9d4b0efe8971e970174ac81fb8e91` |
| 8260 ms | `grab0009` | 15 | `42c3edeae4c0b691a06ea2adb7431b0bb399e0b220b8fdebb6ad5bcafec2bee9` |
| 8300 ms | `grab0011` | 18 | `2b250c5c043b8f5bdddd97fd27b946afca8ffffbec338bbe0c8fe7e35bd54c0f` |
| 8360 ms | `grab0012` | 20 | `7e93b6f2c41356882629c037b032accfa5336750363ffd4d9d4a3650543a8c5f` |
| 8370 ms | `grab0013` | 21 | `3c7e5a929d91b9ff33d1b96b517623451c844078ad13097734393b40663a3629` |

The focused live regression locks the early, middle and late rows. Each of
those three timing points repeated with the same hash on this host. These
captures establish raster order and several matching stages, not equal
wall-clock phase between independently started emulator and SDL runs.

The original Hatari screenshot files for `grab0008` and `grab0013` were
written 139 ms apart. They correspond to model steps 14 and 21, seven 50 Hz
VBlank intervals or 140 ms. The matching SDL samples above span 8230 to
8370 ms, also 140 ms. Screenshot file write times and process exit times
are indirect timing measurements, so these observations support the broad
source cadence without proving exact presentation edges or phase alignment.

The packed 48-frame queue increases `CSB_AtariMessageArea` from 11,240 to
235,248 bytes and its containing runtime profile from 361,232 to 585,240
bytes on the local 64-bit build. It remains inline in the existing
rollback-owned receipt, so copying a receipt retains the pending visual
state. The focused overflow check confirms that exceeding the cache still
reaches the exact logical end state. Memory use on other targets and longer
live message bursts remain to be checked.

In the boot probe, the same intermediate surface remains through `wait69`;
`wait70` clears C015 to the original Hatari settled surface, SHA-256
`010928b46bb6bf8bb3cee61ac400e2d808ef5064a1eb9e6a83ceb008d68b80a7`
for the 320x28 area. This bounds the scripted expiry transition. It does not
show the intervening Hatari scroll stages in the ordinary SDL loop.
