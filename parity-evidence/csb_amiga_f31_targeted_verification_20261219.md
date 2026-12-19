# CSB targeted verification, 2026-12-19

The local Ninja build linked the current CSB FM Towns M11 handoff test and
the Amiga TITL, ENDA and APPB tests. The original A31M title archive produced
32 frames over 606 VBLs. The original A33M ENDA expanded to 426 frames over
5,408 VBLs. The A31M APPB image matched its expected decoded hash.
The TITL and ENDA decoders and shared graphic expansion were also built with
AddressSanitizer and UndefinedBehaviorSanitizer and passed on the loose originals.

The FM Towns handoff test was also run with the original English data and a
private, symlink-only disc layout with the original CUE/BIN. The CD-DA handoff
assertion passed with the SDL dummy audio driver. The full test still reported
12 other assertion failures, so this run does not establish full parity.
No original media was added to Git.

The Atari STX launcher test also exercised the native frozen viewport and
repaint assertions in original presentation mode. The full run reported
5,489 passes, four other failures and four skips. The loose hard-disk archive
was not a matching ST 2.1 graphics identity and was excluded from this result.

After the title clock correction, the A33M launcher handoff run reported 443
passes and no failures. Two optional gameplay scenarios printed skip messages
because the selected dungeon lacked the required records.

Twenty-one focused Amiga, Atari and FM Towns test executables completed
successfully after supplying their required original archives where applicable.
The FM Towns portrait test also passed with the Japanese language selected.

All 16 registered CSB startup tests passed locally. The Amiga A31E and FM Towns
English/Japanese CLI smoke scripts reached their source-owned runtime states.
The A35 original-ADF smoke also passed after synchronizing its menu input with
scan and startup readiness. The F31J full handoff run still reported two other
assertion failures. The new native file-choice dialogs do not yet transfer files.
SDL2 and SDL3 dummy-window probes verified text-session ownership transitions.

Original A31M, A33M, A35E and A35M C696 data place C007 at `(0,33)` with a
224 by 136 viewport. After correcting the origin, the A31M and A33M original
launcher handoffs each passed 444 checks. The F31J file-choice dialogs are
available for display and cancellation. File transfers remain deferred.

The original CSB Atari STX C232 record was decoded in memory and its 96
viewport palette words compared with the DATA.C Atari RGB comments.
Offset 1278 matched all 96 words, including the zero at each row end.
Offsets 1276 and 1280 each matched only 10 words. An earlier contrary
result used a stale library with the old offset. The current source and
the real-data palette assertions retain offset 1278.

The CSB Amiga edition-palette change modifies the boot-profile structure.
The consistent trv2 incremental rebuild completed 57 of 57 steps for the
F0093, launcher, FM Towns handoff and ANM targets. The F0093 replacement,
F0093 viewport and ANM tests passed. The FM Towns original-media handoff
was skipped on trv2 because matching media was unavailable there.

A short local probe linked the current FM Towns switch and graphics
decoders against the operator's original SWITCHTW.EXP. Both language
pages matched their unmodified decoded rasters. Drawing each of the four
buttons changed pixels only inside its source rectangle. The language
button changed 119 and 113 pixels respectively. This does not verify the
interactive switch-to-game handoff.

The Atari stair/ceiling source plan was rebuilt on trv2. The layout
unit test passed. Matched original-frame pixel verification remains open.

An in-memory check of the original Atari graphics covered 39 door
projections across D1/D2/D3, states and axes. The existing source offsets
matched the native F0102 records. A proposed extra horizontal offset came
from the later F0654 media branch and was reverted before publication.

A short local probe linked the production viewport background routine and
FM Towns IMG2 decoder separately. With original CDATA and CJDATA
GRAPHICS.DAT items 78/79, both parities matched the source-ordered
39-row ceiling and 97-row floor across all 30,464 viewport pixels.
Sentinel pixels outside the aperture were unchanged. This checks
composition using decoded originals, including the decoder's output
as the reference, and does not establish full runtime or independent
IMG2-decoder parity.

Original A31E/M, A33M and A35E/M graphics were decoded in memory.
Their floor/ceiling dimensions are 224x97 and 224x39, so the source
black-band byte count is zero. A33's decoded images were passed through
the production viewport routine for both parities. All 30,464 viewport
pixels and the outside sentinels matched the source-ordered composition.
The 29/37/70 layout does not apply to these CSB Amiga graphics.

The current native boot identity probe accepted the original A33 program and
rejected an incompatible edition. This is a focused identity check and does
not establish a complete native boot.

The Atari D0L/D0R stair paths were checked against F0125/F0126. Both
use C18 only, and F0126 has no trailing F0112 call. The focused layout
test covers the near stairs in all directions and both vertical states.
The consistent trv2 layout build and test passed.

The F31 rest transition closes its inventory owner first. The SWITCHTW wait
test checks the source hit bitmap and unchanged pixels outside the button.
The C06 test uses a private missing-medium path so that an existing user save
cannot change its result. With that fixture, the English and Japanese
original-media handoffs retain 17 and 5 failures respectively, compared with
18 and 6 on the production baseline. The rest-transition check accounts for
the difference. Full handoff parity remains unverified.

F31 presentation tests inspect the unmasked HUD and verify a real move
into an adjacent empty corridor before comparing viewport hashes. With
these oracles, original handoffs retain 15 English and 3 Japanese failures
versus 16 and 4 on the previous production baseline.

The F0115 test now advances to the source-owned frame after direct input.
The original-media runs retain 14 English and 2 Japanese failures.

The F0351 skill-label test now uses the source NUL-terminated rank width.
The original-media runs retain 12 English and 2 Japanese failures.

The F31E text-origin test uses the source C556 position and F0342 baseline.
The full original-media runs retain 11 English and 2 Japanese failures.

The F31J food and water shadow uses the source G2097 offset of one.
F31E and Amiga retain two, with the original rectangle dimensions.
The focused presentation test passed.
