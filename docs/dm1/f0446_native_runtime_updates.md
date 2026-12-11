# PC34 F0446 runtime updates and native END playback

The working change replaces admitted I34E/I34M's immediate mutation/replay
with 43 source-ordered updates and connects the final F0666/END boundary to
native frame, palette and PCM presentation. Component and original-media
playback checks pass. The assisted English PC34 HoC-to-END campaign now
also passes: all 43 F0446 updates and 900 END frames/43 queued sounds, with
completed1/interrupted0 and phase4 at tick76314. See
[full campaign evidence and limits](../../DONE-dm1.md). Normal resource
balance, physical output and other-edition campaign verification remain open.

## Runtime order

ENDGAME.C F0446:805-819 establishes GameWon, closes inventory, removes the
highlight and sets light/shields before the first F0445. It does not clear
G0506 through F0391 or resume MENU.C:1620-1630's common C11/stamina/XP tail.
The selected actor is retained; new action dispatch is rejected while the
native owner is live.

Step0 starts the first F0445 without preparing Chaos or removing cages.
Step1 performs ENDGAME.C:829-831's one-time health/F0146/F0148 preparation
and MEDIA233 cage removal before the second F0445. The remaining rows use
the existing source plan in order. Fireball/HNM bursts now use real F0213
C15/C25 publication, prelink prioritized sound and native burst processing.
Morphs change only Type; other-group retirement uses F0189.

Each F0445 resets the shared input-wait count/flag, runs F0887's due timeline
dispatch, yields to M11's actual draw entry point, then flushes pending F0065
sound. Only after a draw/flush acknowledgement and the modeled PIT wait does
GameTime increment once. The existing PC34 timer models its BIOS callback
as 55 ms with count increment3 and threshold12; it is not a measurement of
original hardware timing. The main loop excludes its ordinary timer Update
while this owner is active, avoiding a second elapsed-time feed.

A long elapsed slice cannot cross an unacknowledged draw. Completing one
wait begins at most one next source update. After43 updates the owner enters
phase3, a distinct pending F0666/END continuation. It does not run MEDIA130's
text780/final600/F0444. END remains required; zero legacy flags and a pending
handoff are not completed playback.

## Native END continuation

The main loop starts the native player after the 43rd update, retaining the
last F0445 raster rather than drawing an extra world tick. IBMIO.C G8102:2417
invokes `anim end -as -ae`; playback uses the same erase flags without a final
hold. The player runs the bounded END VM with shared F8288 decoding, TITLE's
eraser and PIT counter deadlines. It presents source frames and palettes,
waits for counters and queued PCM, and admits keyboard breaks only at source
record boundaries. Natural EOF, source interruption, host quit and errors
remain distinct results. The normal launcher return path follows playback.
A failed F0445 preparation or sound flush terminates through the host cleanup
path with a diagnostic instead of leaving a stopped coroutine in the loop.
The terminal-error main-loop correction compiles and integration-links in
snapshot `f0446-terminal-error-v142`; no injected natural-media failure is claimed.

END is required at launch and authenticated by size/SHA256. Runtime loading
uses the retained, verified GRAPHICS locator, bounded immutable bytes and the
same installation root. Loose DATA companions and virtual package roots
cannot fall back to another installation. An EUDATA-only French package
without END is incomplete and is blocked rather than borrowing English data.

A separate local check finds a complete French installation inside
`Dungeon-Master_DOS_FR.zip` -> `dungeon-master-fr/dungeon_master.exe`.
The executable contains a RAR archive at offset 17721. Reading it in memory
with the installed diagnostic decoder yields `dungeon_master/END` with the
exact admitted END SHA256, and `dungeon_master/EUDATA/GRAPHICS.DAT` with
admitted MD5 `f934d97e43e1ba6e5159839acbcd0611`. Neither the installer nor
its stub is executed, and no original member is written to disk or uploaded.
This establishes available original media, not native intake or French
playback. RAR archives and RAR-based SFX are now outside scope; this
historical diagnostic does not establish runtime support. Metadata-only receipt: task `french-sfx-intake-v148/RESULT.json`.


TD unsigned and SD signed samples use the source divisor238/volume3 transport.
The float conversion uses exact rational sample boundaries; SO replaces the
previous voice and WA waits for actual queued-sound completion. There is no
procedural replacement for missing source PCM. Erasure preserves source pixel
order, but its presentation rate is modeled rather than measured on hardware.

## EUDATA companion roots

Both virtual and loose authenticated PC34 installations now resolve END
beside DATA or EUDATA. Nested archive prefixes and installation directories
remain intact. A child END that is invalid or ambiguous does not fall back
to the parent, and a neighboring installation is never searched.

The preceding player fails the new EUDATA path control; the corrected
standalone player passes strict C11 Release and leak-enabled ASan/UBSan.
The current production main-loop helper is compiled into a dedicated caller
and linked with the new player object. Five local original-byte controls
pass: authenticated French EUDATA parent, invalid child, ambiguous child,
neighboring installation and ambiguous parent. Original END and graphics
remain in RAM, exposed through temporary symbolic links to inherited memory
file descriptors; no media payload is written to disk or sent to the build
host. The enclosing archive is unchanged. This tests the real native
companion admission helper, not full launch or native SFX/RAR decoding.
Task receipts: `french-eudata-companion-v150/RESULT.json` and
`ORIGINAL_LOCAL_RESULT.json`.

The same five original-byte companion controls also pass after integrating
current main's CSB snapshot APIs and rebuilding M11, the world initializer
and dungeon parser (`dm1-current-main-v155`).

## Historical RAR feasibility (outside scope)

A separate local probe uses [unarr at commit
834ed49f82a4a4eba5baab033b72e38d0538793c](https://github.com/selmf/unarr/tree/834ed49f82a4a4eba5baab033b72e38d0538793c).
Its native C memory reader reaches EOF after 20 entries and successfully
decodes the French RAR v20 GRAPHICS and END with the exact identities above.
The original archive remains unchanged, the installer is never executed,
and no member payload is written to disk or uploaded. The library is built
from source on the build host; original-media execution stays local.
Task `french-rar-native-probe-v154/ORIGINAL_LOCAL_RESULT.json` records this
feasibility result. Firestaff's scanner and virtual-container dispatch are
not connected to this reader yet; the dependency has not been added to the
application. RAR work is outside scope and is not a completion requirement.

## Verification

The expanded compact-owner fixture exercises the public FUSE dispatcher for
both admitted graphics IDs. It checks initial draw before preparation, a due
T42 timeline event before the next draw, native C15/C25 burst owners, 43 draw
and sound-flush acknowledgements, and GameTime41 ->84 gated by PIT waits.
It also checks retained actor, suspended common action tail, blocked new
actions, raw/decoded/active group agreement and native retirement invariants.

Snapshot `f0446-end-backend-v138` passes four native-owner controls plus PCM,
playback and parser units in both Release and leak-enabled ASan/UBSan. The
current application-loop object compiles; its Release and sanitizer integration
links also pass. The link proves symbol resolution, not execution of the main loop.
Build receipts check frozen source/object inputs and archive member selection.
The standalone END player also builds and passes with `-std=c11 -Wall
-Wextra -Werror -pedantic`, using the new CMake target's five source units
without prelinked engine libraries (`f0446-standalone-c11-v146`).


After rebasing onto the concurrent wall-material diagnostics, snapshot
`f0446-end-backend-v139` recompiles M11 and the main loop, passes the four
native-owner controls and forces a complete main-loop integration link.
The current original-media HoC wall-material test also passes locally,
including stair torch/light and front inscription raster checks. The END
player and audio sources are unchanged from the sanitizer-tested snapshot.

Local original-media checks use the installed English PC34 archive only:

- Decoder: 900 frames, 977 records, seven TD resources and 43 SO operations.
- Production player with SDL dummy video/audio: all 900 presented RGBA frames
  match decoded source pixels/palettes, 43 PCM cues are queued, two erases and
  900 counter waits complete. Release wall time was 146.36 seconds; the
  leak-enabled ASan/UBSan run also passed in 148.05 seconds.
- Script, graphics and enclosing archive remain unchanged after playback.

These are actual software SDL transport checks, not physical scanout,
audibility, independent original-binary captures or natural gameplay-to-END
proof. Original media was not sent to the build host. The earlier map4/Bow
receipt predates the APPROACH correction. The current campaign reaches Gem
and Ra; see [current evidence](approach_target_rng.md). It has not reached
the natural END handoff.

## Remaining work

Verify the complete natural campaign through FUSE and the main-loop handoff,
compare timing/presentation with original-binary captures, and verify
supported media sources without crossing installation identity. RAR archives
and RAR-based SFX are outside scope and are not completion requirements.
ReDMCSB already supplies these functions; this is a Firestaff correction.
