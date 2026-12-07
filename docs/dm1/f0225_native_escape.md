# PC34 FUSE: native creation, escape and event ownership

The admitted English and multilingual PC 3.4 FUSE path now creates its
Harm Non Material effect through native C15/C25 ownership, reads the native
Chaos/cage lists, selects an escape with the source RNG loop and moves the
group through F0267. F0180 owns the ordinary escape continuation. Other
editions retain their existing FUSE route.

## Source contracts

ReDMCSB `PROJEXPL.C`, F0213:133–168, initializes C15, requests F0064 SPELL
mode 1, links the explosion and publishes C25 at T+1. The pre-link callback
preserves that order. A centered effect uses native Thing cell 0. Valid
C15 exhaustion returns without sound and does not prevent the subsequent
F0225 query; malformed state or a failed publication remains an error.
HNM has no initial explosion damage. F0216:311–323 also returns zero for
FF83 direct impact. The moving-group source path now uses that calculation;
see the [F0266 correction and remaining verification](f0266_source_impact_gap.md).

F0225:1080–1119 reads actual F0221 cage owners in W/E/N/S order and draws
RANDOM4 again for each next untried direction. Four cages consume no escape
draw. PC34's `GROUP.C` F0223:161–174 admits corridor, teleporter, pit and door
elements, including closed doors; an open fakewall is not an allowed escape.
Out-of-map neighbors are denied walls. Corrupt ownership is never a reason
to declare Chaos trapped or start F0446.

`MOVESENS.C` F0267:799–886 owns physical movement, sensors, transport and
occupied-destination C60/C61 handoff. Its native zero/nonzero return is
separate from API success. F0225 calls F0180 only after native zero, then
returns after the first selected destination even when transport defers it.
`GROUP.C` F0180:328–338 resets nonpersistent behavior and schedules C37 at
T+1 with C.Ticks=0 and priority 255-MovementTicks. Ordinary F0209 direction,
terrain choice, history and continuation remain outside the shared move core.

Native C48/C49 and C25 now expose their actual type and priority to the
same-time comparator. `TIMELINE.C` F0234:145–151 (MEDIA707 I34E/I34M) orders
higher type, then priority. Thus a native C48/C49 precedes C37, which precedes
C25. Native first-flight metadata comes from the real C14 reservation and
source grace flag; generic ownerless events are not guessed to be C49.
Queue insertion runs on a private copy and relocates reciprocal raw/decoded
C14 EventIndex owners to the actual sorted positions. F0208 continuations
use the same relocation owner. No native EVENT-pool address is fabricated;
equal or unknown keys still retain compatibility insertion behavior.

M11 consumes only each new direct-action emission batch, avoiding replay of
an earlier lastTickResult or extra projectile/explosion presentation cycles.
I34E/I34M use the same source sound context and native PC playback path.
Source SOUND.C guards and all 35 DATA.C sound rows agree for both editions;
F0065 clears both pending index and volume. This is source evidence, not
proof of original sample bytes or audible equality.

## Verification and limits

Baseline-distinguishing public M11 tests require a real native HNM C15/C25
owner and the actual F0180 C37 continuation for each edition. The old M11
fails those specific assertions; the new path passes Release and leak-enabled
ASan/UBSan. Additional mixed-event tests create HNM, then genuine C14, then
F0180; the old engine fails the required C48/C49 → C37 → C25 order. Tests
check reciprocal C14 indices, actual subsequent dispatch and finite retirement.
The public M11 next-tick test covers both admitted editions.

The existing action-stamina, sensor transaction, resident teleporter,
off-party movement, C15 publication, source sound and ending-clock controls
also pass the combined overlay. These synthetic source-shaped tests are not
a fresh full-repository sanitizer build or a natural ending proof.

An unchanged original-data campaign reaches a different Creature Cavern
fight after the event-order correction and stops on a champion death.
Read-only paired replays identify the first ordering fork. At T4445 both
have RNG 0x2bed97ab and the same seven event records; the old engine orders
C37 before C49, whereas the correction orders C49 first as F0234 requires.
Removing diagnostic lines restores each entire parent trace exactly. Later
combat takes a different course; the failed replay is not a campaign pass.
No campaign death gate or prior checkpoint has been waived.

There is no whole-move or whole-FUSE rollback: earlier sound, sensor, pit or
transport effects can precede a later failure. Native EVENT allocation,
address-tie history, other event schemas, complete F0445 interleaving,
final presentation/audio, other editions and a full DM1 campaign remain open.
