# ReDMCSB source-gap and patch report

**Review date:** 2026-12-13
**Reference:** ReDMCSB source archive and Apple IIgs disk images found in the
locally installed ZIP under `.firestaff` (program revision not authenticated)
**Scope:** source defects and omissions relevant to Firestaff DM1/CSB work.
**Status:** report and Firestaff-side patch only; the external ReDMCSB archive
was not modified.

The native remote-square correction recorded on 2026-12-12 is a Firestaff
routing defect, not a missing ReDMCSB function. MOVESENS.C F0272:1194–1206
calls F0268:1013–1037 to publish a square EVENT. Firestaff now uses its
canonical square scheduler for that native route; no upstream patch is
warranted. Focused normal/sanitizer controls cover publication and a full
queue, not complete native campaign or all fatal-return paths.

The native F0190 sensor-failure correction is also a Firestaff port defect.
GROUP.C F0190:831–840 calls F0188 before F0189; F0189:759–766 clears health
before F0267 and frees the row only after it returns. DUNGEON.C F0164:1919–1920
sets an unlinked row's Next to END, not the later free marker NONE. Firestaff's
raw/typed split now publishes that health step without replacing the native
ACTIVE alias, and its outer killed-all path stops on sensor failure. Normal
and sanitizer controls cover this bounded source prefix; later-sensor/rotation
and other fatal paths remain open. No missing ReDMCSB function is identified
and no upstream patch is warranted for this correction.

The later-sensor correction is another Firestaff port defect. MOVESENS.C
F0276:1771–1796 calls F0272 for each sensor, then performs final F0271 rotation.
TIMELINE.C F0238:623–637 has a separate MEDIA720 branch including I34E: its
full-capacity guard calls F0019. Firestaff now stops that native continuation
and preserves direct F0189/F0190 receipt prefixes. Seven constructed cases
pass, including full/room controls; the same test object fails on the public
baseline. Generic F0267/reaction receipt ownership and sound-order gaps remain
open. No missing upstream function or ReDMCSB patch is identified here.

The native ACTIVE projection correction is likewise a Firestaff port defect.
GROUP.C F0183:434–435 moves packed Cells into ACTIVE_GROUP and puts the
ACTIVE index into the current-map C04 union; F0184:477–478 restores Cells
off-map. F0189:759–766 does not restore Cells on a freed row. Firestaff now
preserves these arms across core full-record writers and map commits. Eight
constructed controls pass without a post-admission raw repair. Ordinary M11
native startup integration remains open; the separate opt-in factory probe
below is bounded evidence. No missing upstream function or ReDMCSB patch is
identified for this correction.

The opt-in native NEWGAME construction is also a Firestaff integration
correction, not a missing ReDMCSB function. LOADSAVE.C:2040–2064 derives the
source EVENT allocation from original expanded thing counts. Firestaff now
selects the 467-slot native pool before F0196/F0195 for authenticated factory
English I34E only. A local original-media probe produces 15 actual first-map
ACTIVE/C37 owners and advances eight fault-free ticks; the C37 count stays
at 15. Event identity and dispatch were not tracked. This does not establish
combat, full-campaign, custom-data, capacity 2916 or other-edition parity. No upstream source patch is warranted.

The native C37 failure-prefix correction is another Firestaff port defect.
MOVESENS.C F0270:1090–1092 awards XP before a later F0268 call;
TIMELINE.C F0238:635 calls non-returning F0019 when full. Firestaff previously
lost the reaction-owner XP prefix and continued to the next C20 after that
failed insertion. The combined correction marks the native failure terminal
and delivers existing XP receipts once, skipping already-owned sound. Nine
constructed cases pass with the same test object whose public baseline fails
at the terminal-cut assertion; this is not an isolated XP-only differential.
Physical restoration, WANDER continuation RNG and other generic receipt owners
remain open. No original-media/native-campaign, sanitizer or full-rebuild
claim follows. ReDMCSB already contains both source behaviors: no missing
upstream function or patch for Christophe is identified by this port bug.

The loaded-group admission correction is also a Firestaff port defect.
Original GROUP.C F0183:434–435 stores the ACTIVE index in current-map C04
byte5, while F0184:477–478 restores packed Cells off-map. Firestaff's shared
loaded-owner validator previously required the packed arm even for a genuine
native ACTIVE owner. It now selects the correct arm only after validating
actual floor/ACTIVE identity and source-slot ownership; other checks and
legacy/off-map contracts remain. Two native and eleven compact controls pass
with the same test object whose baseline rejects the first F0180 after genuine
F0195 admission. No raw repair is used; invalid slots reject without mutation.
Production M11 Chaos-escape/teleporter callers are source-audited, not executed
by these controls. No original-media gameplay, native campaign, sanitizer or
full rebuild is established. ReDMCSB already defines the union correctly;
no missing upstream function or patch for Christophe follows from this defect.

The original-media native first-Gold result is bounded gameplay verification,
not a newly identified ReDMCSB defect. The initial post-combat test incorrectly
required live ACTIVE rows to equal retained source-slot storage. GROUP.C
F0189:762–765 retires a slot and reduces live count without shrinking capacity;
Firestaff's reader now respects that distinction, keeps unique/bounded source
slots and leaves queued-C37 checks unchanged. The identical 21-row gameplay
trace passes real Mummy death, original key/lock use and first-Gold passage
at tick 699 with two living champions and 14 validated native owners.
No gameplay, resource, NPC, RNG or clock mutation was added by the reader correction.
Dummy SDL/retained archives limit the result; full native campaign and later
route-reader adaptation remain open. No upstream source bug, missing function
or patch for Christophe follows from the false live/storage equality.

The source files used for the findings have these local SHA-256 identities:
`BASE.C` `d0dd42b1443d171cb56e59e9e1c63fee4c0308b8dc2cbafcca403ff2bfa26b31`,
`IBMIO.C` `2e56d93e2e6a61168279b6723ade3686d65c325fdad73f80622bdeea88cda3bb`,
`MUSIC.C` `b3216caa7c350a0de66ff8b669290a85e54ca4b6c5c9478ebd9acf9995a2cd88`,
`REVIVE.C` `d0168118386c297cadab04525ab24efcf7138e0156074207d727d1edc3d4a18b`,
`PANEL.C` `88b706cb539ae848c065a8ad02162a43c1d6344a6285160adaf0c59b2b1d074a`,
`DEFS.H` `33b3160a5dd7d9c62b9ad0f3d26ac09ddacd6328c9717656fe2bbe8786625728`,
`COPYPRO6.C` `7fb68f2a3c10c6e4fceb0ba60c1eca4631254186c54120245b02166372d6cfee`,
`CHAMDRAW.C` `8192e23c011575b69da1e5a4c62616665f590cc37df1de9a548a266b24883a7c`,
`COMMAND.C` `68c7388a693c08c207c8dc7907acf1322b99a9467a035a044600c343c903a20f`,
and `STARTUP1.C`
`86b2498d027e4815505869028beae0f0023baf15ead8348d8a1955213e79120d`, and
`SWITCH.C` `3acc4d7dae9949d3bfd34ed6fad5b6e77940e7b652774e01340fcc8603dab494`.
The primary disk image's unadmitted `DUNGEON.MASTER` has MD5
`3265c912344d847a628e8e27e481f17a` and SHA-256
`46abaf65e3265cf305969b147abf322624762a823255ebf341c3f8d284d18107`.

Additional source identities inspected for the 2026-12-05 native creature review:
`MENU.C` `f3bdd1d7ca6480bd93becee6df07d4f3912ffb583fc9b8e35615438dabbb9fa3`,
`GROUP.C` `838cdf1bdb0d09a9771be8e8e9ef41a6a806688c9715b5f284dbb8986973e662`,
`MOVESENS.C` `35cfd3ba0a4e33bd5f8731eb52184271cd22093e95ff98b639f240b3afb508da`,
`CHAMPION.C` `f4983741edc1c6ef4a7673271a36fefed39345c9dcb15e5a2eee06deaa7b8787`,
and `DUNGEON.C` `57b2aba28bab373ce1cd0e09b906def30b7754210a7634595029c0611d79259c`.

## English PC34 input ownership: source present, bounded port evidence

`COMMAND.C F0357:1348–1375` retains C129/C254, unlocks and invokes F0360
for the pending click. F0361:1811–1813 repeats that processing after each
raw word. Firestaff's actual M11 source consumer now uses these existing
queue owners; the former pending-classification-only continuation was a port
integration defect. The typed FIFO, current-list mapping, raw-ring cut and
public consumer have focused coherent-cohort controls. They do not establish
complete physical IRQ/SDL timing, every modal caller or all platform lanes.

`PANEL.C F0349/F0352/F0350/F0353` already defines current-mouse acquisition,
held Eye/Mouth and release ownership. A test that dismisses a host dialog
without releasing C254, or assumes an accepted release has not consumed its
first FIFO post, has incorrect port API preconditions. Such cursor/chest test
failures are not evidence of missing upstream code; unchanged pixel and
object-owner assertions still require actual successful original-media runs.

The F0444 loss/presentation port now has thirteen focused passing controls and
an authenticated original-media C006/C005/font pixel/timing control. It follows
existing ENDGAME.C F0444:202–218/440–624 and CHAMPION.C F0320; this is a port
integration correction, not missing upstream code. The optional control uses a
constructed loss and headless presentation acknowledgement. Correcting a
missing clock advance in that test does not justify an upstream patch.
A separate original Mummy-driven loss control now passes with a one-time HP1
assist, actual fatal damage, decoded SCREAM sink identity and C006/C005 headless
presentation. Its Hall setup needed the existing campaign driver's real Idle
phases: CLIKMENU.C F0366:283–284 blocks door state2, while TIMELINE.C
F0241:803–816 advances C01 animation. UI-idle alone is not door completion.
This was a test protocol defect; no upstream patch is justified. Normal-resource
loss, physical SDL/audio and genuine saved-game restart remain open. The callable-symbol ledger pointers for
F0357/F0360/F0361/F0380 are updated without promoting their audit dispositions
or any game/platform completion score. No ReDMCSB patch is proposed for these
port/test corrections.

## Findings

### F0188 stolen-container record stride: Firestaff port defect

The English native campaign exposed a valid stolen chain containing a weapon
and C09 container index1. A paid F0190 death retired the Giggler but left both
items without an owner. Firestaff's generic F0188 preflight admitted types5–10
yet addressed every raw Next as `base + index * 4`; container records require
eight bytes. Index1 therefore read bytes inside container0 and could reject
the entire valid chain before the first Random4/F0267 call.

ReDMCSB DUNGEON.C G0235:45–61 and F0156:1584–1596 already select the correct
type stride. GROUP.C F0188:723–732 obtains each Next through F0159 and drops
the saved item through F0267. The Firestaff correction uses its existing
central stride table, preserving type/index guards and source call order.
A genuine two-theft/public-input paid-death regression fails with the old
core and passes with the correction using the same test object. A complete
corrected campaign and broader failure propagation remain separate work.
No missing upstream function or patch for Christophe follows from this defect.

### PC34 sound, ACTIVE admission and CM2: Firestaff port gaps

The 2026-12-12 sound/reaction audit found no missing upstream implementation
in these paths. No ReDMCSB patch is proposed for them:

- `SOUND.C F0064:1523-1544` already ignores off-party delayed requests before
  sound lookup and publishes C20 with the source sound priority before its
  later listener-distance logic. Local bounded decoding of the English PC34 program's
  numeric sound table matches all 35 source rows, including metallic/wooden
  priorities 11/10. The audit tool keeps media in memory.
- `MENU.C F0407:1311-1317` already requests combat and delayed wood at the
  party square; only F0232 uses the champion-facing door target.
- `GROUP.C F0209:1946-1953` already returns for a won archenemy before
  ACTIVE_GROUP access, flux reset, F0228 or RNG. Native C04 byte 5's ACTIVE
  source-slot semantics and sparse owner chain also belong in the port's
  admission layer; comparing that byte with packed cells was a Firestaff bug.
- `GROUP.C F0209:2108-2128` already deletes old group events and enters
  attack through descending per-creature direction/aspect/event publication.
  A full queue retains the prefix already performed. The bounded Firestaff
  correction and its partial/full tests restore that existing behavior.

Normal and sanitizer constructed components verify these port corrections,
including real paid-impact event production. A declared winning World is not
a naturally replayed FUSE victory, and the bounded CM2 branch does not prove
all AI. The older compact C37 regression remains a separate baseline question:
its mandatory-only-exit assertion lacks an independently proved APPROACH target.
Neither changing that expectation to match the port nor adding exhaustive
exit search upstream is justified.

Additional source identities: `SOUND.C`
`a070a349962a988a23988a906b81400ab23fed77abf02b35db3fd1f903896a54`,
`DATA.C` `47b8070a78d9cf4bf26881680bc10cfc46babb4ac55afa859354a888415e4266`,
and `PROJEXPL.C`
`646ef22e6cc9f2b7e67770e78c20713f762193b64e9fc8bc945774e225e785e0`.
The GROUP/MENU identities above are unchanged. No original media or BIOS is
included in the patch/report.

### PC34 F0234 needs heap history, not a strict priority sort

ReDMCSB `TIMELINE.C F0234:148–151` already contains the relevant behavior.
The final address clause checks equal Type, without requiring equal Priority.
For simultaneous same-Type events, slot 0/priority 1 compares before
slot 1/priority 2 by address; the reverse comparison also succeeds by priority.
This relation is not a strict ordering and cannot be passed to a generic sort
as a substitute for the original event heap.

Local execution of the original EN PC34 FIRES routine at decoded image
`0x14D05` confirms both comparisons. Executing F0238/F0237/F0239 confirms
this mutation sequence: add slot 0/priority 0, add slot 1/priority 2, delete
slot 0, reuse slot 0/priority 1. The actual C4 heap is then `[0,1]`, and
priority 1 pops before the older priority 2 event. This is original-program
control evidence; no original program bytes are included in this report.

The required Firestaff patch is literal physical EVENT-slot ownership plus
F0236/F0237/F0238/F0239 heap mutations, retaining C4 history across reuse.
Adding an equality guard to ReDMCSB would change the historical program and
is not a fidelity fix. The private native-queue implementation has focused
original-program comparisons; live producer, dispatcher, import/export and
M11 lifetime integration remain required before complete scheduler parity.

### F0264 explosion levitation is edition-specific source behavior

`MOVESENS.C F0264:151–154` has two explicit policies. MEDIA014 returns true
for C14 only: early ST, IIGS, Amiga 2.x and FM Towns 2.0 retain BUG0_26,
where a C15 explosion can fall through an open pit. MEDIA593 includes C15
as well: PC34 and later Amiga/PC-98/X68000 versions keep it levitating.
`F0267:538` applies that result at the pit check. Its stairs condition is a
separate source rule and must not be changed merely to resemble the pit rule.

ReDMCSB is not missing this code. Firestaff must bind an explicit movement
policy to the authenticated selected edition, rather than infer it from
unrelated projectile, bones or floor-sensor flags. A global C15 exemption
would fix the PC34 path while silently changing early-edition behavior.
The source-bound policy is now integrated with 20 DM1 and eight CSB graphics
identities, independent of other policy flags. The coherent combat/effect
batch passes 181 Release and 159 ASan/UBSan cases without skips, including
actual early/later C15 pit movement and complete retirement. The CSB addition
binds the shared legacy route; native CSB_BOOT resident C15 transport remains
separate. Destination-sensor BUG0_29 is not closed by this pit correction.
See [integration evidence](../dm1/dm1_pc34_native_melee.md).

### Host C20 insertion must preserve source C14 ownership

`SOUND.C F0064` creates a delayed C20 through `TIMELINE.C F0238`. The
original physical EVENT pool leaves an existing projectile's EventIndex
stable. Firestaff's compact compatibility queue shifts indices instead.
The prior bare F0230 hurt-sound insertion shifted C14 without repairing its
raw/decoded owner. An actual F0212/F0219 projectile due at T104 reproduces
that drift when a genuine C20 at T102 is inserted.

The Firestaff patch shares C25's validated non-merge insertion boundary with
C20. Its positive flight and malformed-owner controls are RED before and
GREEN after correction; the next real C14 flight remains due at T107. This
repair does not replace the required literal native C4 heap/slot history,
and it did not resolve the separately observed natural Mummy survival failure.


### Fluxcage expiry and native append order are present in ReDMCSB

`PROJEXPL.C F0224:983-994` stores the exact cage Thing in C24;
`TIMELINE.C F0261:1906-1916` later expires that owner. A mutable Next link
is not its identity. The Firestaff regression reproduces two public synthetic
cage actions plus an ordinary Rock append: both original timers were lost
when full-record fingerprints changed. The C24-specific correction keeps
Type/Centered/Attack and the explicit Thing, with raw/typed/runtime checks,
while leaving the global raw-layout fingerprint unchanged. Viewport presence
uses the same C24 receipt and checks all active slots rather than assuming
the live count is an occupied prefix.

`DUNGEON.C F0163:1798-1837` appends to occupied lists. Firestaff's previous
C04 prepend produced the actual Door57 chain `1003 -> 0039 -> FFFE`, hiding
the door owner and making its real button click fail. Canonical append
preserves the structural door prefix. The original-media replay then kills
the generated two-Worm group through real door mechanics, validates four
new Worm Rounds and consumes original food2828 with exact +990 nutrition.
It reaches (6,18,N), tick25850, HP46/55/33, with original Worm30/31 and
Ghost32 still alive. Dynamic Next bytes are checked against actual source
links and decoded records; immutable door/sensor properties stay byte-exact.

Thirty-six distinct Release targets, six ASan/UBSan targets and seven
original-media regressions pass without skips on 17 frozen runtime source
files. These fixes integrate available ReDMCSB functions, not missing
upstream code. F0446 raw cage cleanup and full native ending behavior remain separate
gaps below. The subsequent bounded C25 integration is described separately.

### Explosion timer Slot identity is present in ReDMCSB

`PROJEXPL.C F0213:158-165` appends the newly allocated explosion, then
stores its exact packed Thing in C25 `C.Slot`. Subsequent list changes do
not change that identity. Before this correction, Firestaff's C25 adapter used a
full four-byte C15 fingerprint, which includes the mutable Next link.

Two source-only synthetic runtime probes reproduced the integration gap.
Appending a real Rock before the one-shot timer leaves both raw and runtime
explosion owners alive. With identical explosions born at T100/T101 before
the first T101 dispatch, the first event frees the second raw C15 while
retiring its own first runtime projection. These captured RED failures are synthetic runtime evidence,
not an original-media or original-executable parity capture.

The Firestaff integration now carries the exact native Thing in unused
upper bits of the existing runtime/event priority receipt, with presence
bit 24 and native priority in the low eight bits. Attack remains in aux2. Event/runtime
publication snapshots must agree; the exact current raw/typed payload,
cell and physical square are validated without treating a changed Next
link as a new object. Requeues retain this identity while updating Attack.
Old unflagged receipts retain strict full-record behavior; the global raw
layout fingerprint and C24-specific policy are unchanged.

Nineteen focused Release cases pass, including the two original RED probes,
independent raw/runtime indices, all cells, centered C15, poison-cloud
Attack decay/requeue, malformed metadata and legacy compatibility controls.
The existing native export/import/quick-resume test also passes after a real
Rock append, retaining packed cell 1 and original priority 7. These are
synthetic source-shaped tests, not original-media or executable ending
captures. Broader validation is recorded below from terminal runs rather than
inferred from the design.

The final owner-and-door revision passes 69 selected Release checks and
39 ASan/UBSan checks across eight executables, without skips. All 23 source
hashes match the frozen source in both build trees. Six companion
original-media tests pass on this corrected revision, without skips. At publication its
continuous original-media campaign was still being reverified; that batch
does not inherit the preceding published runtime's seven-media PASS claim.

The companion public two-cage snapshot regression fails before the C24
snapshot admission switches from the full raw-row hash to its existing
canonical C24 owner helper, then passes. This aligns snapshot validation
with the published live-expiry policy; no timer or live-cage semantics change.

The resolver detects cycles and duplicate bare Things in the target chain;
it does not scan every other map/square for pre-existing duplicate ownership.
Global duplicate-cross-square admission remains open. This implements
available upstream Slot ownership, not missing ReDMCSB code; no external
source patch is proposed here.

### Updated permanent original-media campaign on the corrected core

The permanent PC34 public-input replay now reaches (6,18,N), tick26957,
HP60/54/34, on the core containing native C25 ownership/door checks and
C100/C101 lifecycle fixes. It proves real Falchion/wall-switch access,
finite Screamer recovery, native Cavern movement, a live Worm corridor
bypass, paid FF83 impact followed by the named C25 Ghost death, and the
complete source death-smoke lifetime. The actual plate129/C05/generator122
producer is bound to the first-free native C04; its two Door57 deaths have
separate full cleanup proof and five unique native JUNK34 births (3+2).
Original ration2828 grants exactly990 food through the public mouth input.
No initial NPC positions, champion stats, poses or RNG are installed.

Five drops is observed birth provenance, not an independently cloned
optional-loot RNG result. GROUP.C F0186:605-643 and DUNGEON.C:543-546
provide one mandatory and two optional Worm Rounds per creature. The
preceding revision's four-drop endpoint above is historical. The new
permanent tests reuse small scoped path/formation helpers and retain every
death/food ownership oracle; they prove a bounded original-media prefix,
not the later dungeon or full ending.
All seven selected original-media CTest regressions pass without skips,
including this permanent campaign on 52 frozen core/test files.

### Compact queue insertion must preserve native C14 EventIndex

`PROJEXPL.C F0219:755-762` schedules ordinary PC34 off-party projectiles
at +3. A standalone native runtime probe now launches via F0212 at T100,
dispatches at T101 to a real C49 dueT104, then creates a genuine C15/C25
dueT102 through F0887. The sorted host queue moves the C49 from index0
to index1, but raw/typed C14.EventIndex stays0. Both physical owners and
RNG remain unchanged. The exact owner assertion is RED; generic snapshot
serialization still passes and therefore cannot establish C14 congruence.

Firestaff now admits affected raw/typed owners before publication and
rebases their physical queue indices when a native C25 inserts. Native
continuation stages the actual AoE RNG until admission, before changing
C15 Attack/Type or applying damage. Malformed owners and allocated FFFF
sentinels with a remaining C49 reject before publication; congruent freed
or actually popped source rows remain valid. Equal-time and later insertions
preserve the existing owner. The existing F0219 scheduler demonstrates the
same adapter requirement; no original ReDMCSB EVENT pool is rewritten.

Fourteen focused cases pass, including the original RED, poison requeue,
malformed Fireball before initial-burst RNG, full/equal/later controls and
actual wall-impact retirement. Review exposed a missing sentinel guard;
the two added controls are RED on that draft and GREEN with the final guard.
The integrated revision passes 87 Release, 54 ASan/UBSan and seven selected
original-media tests without skips. All 25 core hashes match both host
builds; the permanent original-media campaign matches 53 core/test hashes
and retains its T26957/HP60/54/34 endpoint. This does not claim that the
original-media route itself reproduced the off-party insertion failure.

F0190/smoke may create further timers after admission, so the scoped fix
is not generally atomic damage/fullqueue handling. C13 altar adoption,
same-time C25/C13 ordering, creation sound and overdue-event timing remain
separate integration work. This integrates available source ownership;
no missing ReDMCSB routine or external source patch is claimed.

### Rebirth explosion phases already mutate and retire their source C15

`PROJEXPL.C F0213:158-165` schedules the initial C100 at +5.
`F0220:849-852,869-877` increments its source Type, requests prioritized
strong-explosion sound and copies its event at +1. C101 has no special
continuation and therefore unlinks/frees the exact source C15.

Actual standalone synthetic RED probes on the published owner/door revision
show raw/typed C100 unchanged while runtime becomes C101 and schedules +5;
a separately created C101 loses its timer but remains physically/runtime
owned. A separate sound probe observes no strong-explosion request. The
correction passes those same four cases, including Centered-bit
preservation, using the changed objects before unchanged Release archives.
Production integration passes 39 CTest cases plus the direct two-cage
runtime check in both Release and ASan/UBSan builds, without skips. All
24 frozen source hashes match both builds. These are native-engine
source-shaped checks, not original-media or executable captures.

The C13 altar caller still creates ownerless effects, creation spell sound
and overdue-event Map_Time behavior remain open. No missing ReDMCSB source
patch is needed for these available routines.

### Delayed nonmaterial damage still needs its floor owner

`PROJEXPL.C F0220:808-815` calls F0175 to find the actual floor GROUP.
Firestaff's current C25 digest searches active AI coordinates, which can
omit a legitimate inactive or off-party raw C04 owner. A fixed-seed synthetic
runtime probe now demonstrates this: Ghost 8 starts at HP 1000 with one raw
floor owner and no active AI entry. The independent F0220/F0191 formula
requires 16 damage and final RNG `af3ec7e3`; production leaves raw/typed
HP 1000 and RNG `bb40e638`, while correctly retiring its exact C15.

A separate proposed object makes that same nonlethal probe pass at HP 984
with the exact required RNG. Production is unchanged. The required patch
must also preserve F0190 death/loot/smoke effects and connect the party-map
Materializer 19 Aspect gate (`F0220:832-846`) without applying F0191's random
fanout a second time. Those broader production regressions remain unverified.
A separate original-PC34 encounter now proves the existing active/current-map
Ghost32 path: paid Lo Des Ew, source F0327 launch KE24/step5, no direct FF83
impact damage, actual type3 C15/C25 retirement and Ghost death, followed by
the complete type40 smoke lifetime (Attack110/70/30/free). This does not
cover the inactive/off-party omission demonstrated above or original-executable
parity. This is available ReDMCSB logic needing integration,
not missing upstream source or a completed production correction.

### Delayed explosion door damage already calls F0232 in ReDMCSB

`PROJEXPL.C F0220:824-831` sends Fireball/Lightning C25 door damage to
`F0232(TRUE,0)`. F0232:1575-1592 checks MagicDestructible, target-map door
info Defense and exactly CLOSED; delay zero changes the square immediately.
It neither schedules a C02 nor consumes another attack RNG draw. Lightning
has already been halved by F0220 before this call. F0217:506-507 separately
passes FALSE and must continue using MeleeDestructible even for a spell
projectile impact.

The actual synthetic RED had raw C00 properties 0060, C25 attack 200 at T101,
no destruction flag and a real native C15/C25 owner. The old adapter
forwarded the generic C02 descriptor regardless of native flags, leaving a
C02 at T101 and changing this indestructible door to state 5 at T102. Firestaff
now shares its native F0232 helper between the two callers with the correct
TRUE/FALSE selector. Native C25 validates raw/typed C00 before its common
AoE RNG, but does not suppress that source RNG merely because destruction
will fail. The old unbound descriptor path remains unchanged.

Fourteen focused door cases and all 69 selected Release checks pass,
including exact wood threshold 42 versus 41, no C02 for native results,
open/partial/destroyed states, target-map defense, Lightning one-halving,
raw/typed C00 mismatch before RNG and preserved legacy behavior. All 39
sanitizer checks pass as recorded above; the original-media replay was
pending at that revision's publication. The updated permanent prefix above
now passes on the subsequent corrected core.
This is source-present integration work, not missing upstream code; it does
not implement the separate Des Ew inactive-GROUP/Materializer gap or F0446.

### Magical projectile identity is present in ReDMCSB

`CHAMPION.C F0327:2091-2102` passes the encoded magical Thing through
F0326; `PROJEXPL.C F0212:76` stores it in `PROJECTILE.Slot`. F0216 reads
that same Slot for the impact calculation, and F0217:607-608 unlinks the
projectile before F0215 frees it. This is available upstream code, not a
missing ReDMCSB routine.

An original-media Firestaff campaign trace establishes an integration defect:
at tick4683 a genuine Fireball has native Slot FF80 but runtime associated
Thing FFFF. Its first two native moves succeed; the tick4685 impact rejects
this disagreement. The frontend then advances the runtime mirror alone to
(31,20), while the original C14 remains physically linked at (30,20), cell1.
A later frontend wall impact frees the raw pool record without removing that
original owner. Reusing the slot consequently creates two physical owners.

The working patch retains the encoded Thing in both champion and creature
projectile constructors and keeps allocated source C14 projectiles under M10
ownership even in a fresh game. The updated constructor and four focused native projectile fixtures pass
ASan/UBSan. The corrected original-media prefix confirms runtime/native FF80
agreement, zero owners before slot reuse and exactly one owner afterward.
Genuine reserve-caster selection and actual gated disengagement around
living creatures subsequently pass the first descent, Matrix, Cavern, Gem
and Time. The continuous replay obtains map3 first Gold at tick24218 and
Teowand at tick25308, HP64/65/43. Both Worm groups and Ghost retain living
native owners: this verifies the path, not a Worm kill or Des Ew hit.
The campaign and six other original-media regressions pass without skips
on the same frozen runtime. Thirty-one distinct Release targets and
five native projectile ASan/UBSan targets pass; the separate packed fixture
also passes ASan/UBSan with negative sight lines and genuine empty-square
movement while preserving the adjacent projectile owner. These checks do not establish complete F0266
projectile parity or full campaign completion.


### Party transport sensors and movement scents are present in ReDMCSB

`MOVESENS.C F0267` owns party floor removal/addition, movement scent updates
(lines 764-783), occupied-destination drops/retirement (812-815), and the
map-entry distinction (817-822). `GAMELOOP.C:60-61` calls F0003 before a
separate F0267 PARTY(-1,0) destination entry. A held-object snapshot belongs
to the synchronous runtime context; a later creature event must observe the
movement scent already published. Audible teleporter hops use immediate
F0064 C00 playback at each actual destination, whereas a pressure-switch
sound retains its source square.

Firestaff commit `2fab51441` restores these source-present integration
paths, with 19 relevant Release regressions and eight ASan/UBSan fixtures.
Five separate original-media fixtures also pass without skips on this exact
source: IIgs action-menu/rest and PC34 object-teleporter, floor-object and
possession sensors.
This supplies no evidence of missing upstream code and requires no patch to
the external ReDMCSB archive. Continuous original-media campaign verification
on this corrected scent runtime is pending: real scent following changes
encounters and finite resource tactics. The historical campaign endpoints in
this report refer to their recorded engine snapshots.

The preceding commit's map-entry helper commits destination sensors and
scent records without repeating the complete entry environment resolution.
The follow-up below addresses that specific gap. Party text, C05/C06 actuator
targets, complete native fall damage and full off-party-map AI remain outside
the established coverage. Focused transport regressions do not establish
full dungeon or ending parity.

A separate source-only native raw/typed probe reproduces the entry gap:
a cross-map C08 transport ends on an active audible self-target teleporter
with relative rotation1. The first F0267 correctly performs both hops; after
F0003, entry must perform the self-target hop once more. The preceding entry implementation gives
facing2/no additional BUZZ instead of facing3/one additional immediate BUZZ.
This is a constructed source-boundary regression, not an original-campaign
claim: the inspected initial PC34 dungeon has self-target teleporters but
no directly matching cross-map teleporter or pit destination. Preserve the
source's one-hop self-target break after audio/rotation. The follow-up shares the C08 party environment kernel with F0003 entry and
restores that exact extra rotation and immediate sound. Both focused native
M10 and public M11 regressions pass; the final source also passes nine
relevant Release regressions, eight ASan/UBSan fixtures and five separate
original-media fixtures without skips. It preserves GAMELOOP:62's unconditional
map-request clearing after entry rather than adding a pre-timeline loop.
The inherited fixed 20-HP fall model still does not establish F0324 parity
for wounds, RNG, rope stamina or scream audio.

### Party-floor target admission and text behavior are source-present

F0272 (`MOVESENS.C:1191-1206`) supports all C05..C10 square events,
including corridor and selected wall-cell targets. The preceding Firestaff
party-floor queue and its capacity preflight admit only C07..C10 even though
its C05/C06 native dispatch kernels already exist. The follow-up widens both
gates together, retaining source T+Value, priority, OnceOnly raw/typed
mutation and wall-cell versus non-wall-cell0 semantics. It also synchronizes
C06's native C02 visibility bit instead of updating only the decoded copy.
Original PC34 examples include party sensor544 at map2(20,17), targeting
corridor(24,28)/generator545, and sensor625 at map2(10,28), targeting
wall(4,27). These examples locate authentic source/data coverage; they do
not establish that the current timed party transport path handles them.
A separate source-only raw/typed probe confirms both queue omissions:
C05 CLEAR@102/cell0 and C06 CLEAR@102/cell2 are absent, while the control's
real C07 destination SET@103 is present. This isolates queue admission;
it does not claim verification of the full downstream actuator behavior.
The corrected native M10 and public M11 tests additionally verify real
downstream C05/C06 visibility changes, raw/typed agreement, selected-cell
isolation and unchanged native chains. Both target types retain gameplay
when the presentation ledger is full. A two-source/one-free-slot control
proves their admission to the real capacity preflight; it does not invent
whole-move rollback beyond the established per-floor-pass policy.
Seventeen relevant Release regressions and nine ASan/UBSan fixtures pass;
five separate original-media fixtures also pass without skips on this source.
A pre-existing CSB route-guard fixture required native tick packing and an
in-range listener; its production runtime was unchanged, and the original
exact materialization/audio/C65 assertions now pass.

F0276 (`MOVESENS.C:1630-1632`) also prints visible C02 floor text on party
addition when PartySquare is false, continuing through the native chain.
The current party adapter handles C03 sensors without that text branch.
A correction should reuse the existing text-message receipt/decoder and
F0168 visibility gate, preserving text-before-sensor ordering. It must not
print on departure, unchanged-square rotation or scope rejection. Genuine
visible Text118 at map0(9,1) and initially hidden Text31 at map0(1,4) provide
separate visibility cases. A source-only native raw/typed C02 probe now
reproduces the missing visible-text receipt while observing the destination
SWITCH; hidden text and same-square rotation controls stay silent as
required. Neither correction requires an upstream source patch. The remaining text-entry branch still requires native raw/typed, timed-entry
and downstream message regressions before it can be marked resolved.

### Native fall injuries remain a Firestaff integration gap

`MOVESENS.C:583-605` calls F0324 for an ordinary pit hop. In PC34,
`CHAMPION.C F0324:2015-2018` draws the attack perturbation for each champion
ordinal before F0321's live/candidate guard. F0321 stages pending damage and
wounds; HP and newly applied wounds change later through F0320, after the
timeline. Its SELF defense includes native legs/feet F0313 and the PC34
F0303 Ninja addition. Shield, vitality, existing wounds and wound-threshold
RNG order must survive any shared helper extraction. Positive staged damage
also wakes the party before later champions or later pit hops are evaluated.

The rope flag applies only to the first actual pit hop: F0325 consumes
`(load * 25 / F0309 maximumLoad) + 1` stamina and the flag resets. A later
pit in the same move uses normal fall injury and scream rules. A closed pit
does not consume that flag through a fall or incur the extra fall cost.
Firestaff's existing fixed-20 HP resolver and separate rope handling do not
prove these behaviors. A complete correction needs an ordered pit/teleporter
hop receipt, one shared live consumer for ordinary movement, timed movement,
entry and CLIMB DOWN, source pending-damage staging, and interleaved immediate
scream/BUZZ audio at each hop destination. The source already contains this
logic; no upstream omission or binary-matched fall parity is claimed here.

### Closed-door action completion is present in ReDMCSB

`MENU.C F0407:1276,1308-1317` keeps ActionPerformed TRUE and uses a six-tick
action lock for the closed-door branch even when F0232 cannot destroy the
door. `TIMELINE.C` inserts events by deadline/priority; their array positions
are not append-only command ownership. Firestaff's M10 branch already
scheduled native delayed C20 and optional C02, but M11 scanned only indices
at or beyond the queue's old count to infer that branch.

The original PC34 campaign reproduced the gap with a real weak CHOP facing
Door48: twelve existing events became fourteen, the new native C20 was at
index1, input time incorrectly stayed19843 and the failure cooldown was4.
A dedicated transient TickResult receipt now carries verified actor/action/
door ownership and the source plan's lock before queue insertion. M11 reads
that current command receipt rather than old sounds or sorted positions.
It is independent of the bounded presentation list and is not serialized as
World/save/hash state. Rejected/NONE commands clear it; unrelated old thuds
cannot prove a performed action. The correction consumes no extra RNG.

Native raw/typed and public M11 regressions cover sorted existing traffic,
weak and indestructible doors, full emission/timer capacity, original actor
facing, exact stamina/RNG and old-thud negative controls. Twenty-one Release
and nine ASan/UBSan fixtures pass. All six original-media fixtures pass without skips; the real
campaign now destroys Door48 after natural stamina recovery and obtains
Gold287c, returning to map3(23,30,E), tick20129, HP54/32/40. This is a
Firestaff integration correction; the upstream source already contains the
performed branch. It does not establish full dungeon/ending parity.

### Native Worm poisoning: source-present Firestaff integration correction

`PROJEXPL.C F0230:1403-1407` follows positive melee damage with the poison
coin draw, F0307 Vitality adjustment and F0322. `CHAMPION.C F0322:1945-1962`
stages the initial poison damage, decrements the native 16-bit attack and
schedules C75 at current GameTime+36 with the champion priority and counter.
`TIMELINE.C:1991-1994` decrements that counter before re-entering F0322;
HP commits through F0320 after the timeline, not during the C75 handler.

The earlier creature bridge retained an unadjusted generic dose without
creating the native C75 chain; its C75 handler wrote HP directly and used
the expired event's time. The corrected native path resolves Parry and the
complete F0321 defense/wound RNG before the poison coin, stages initial
and recurring NORMAL damage, and owns separate byte-counted sting chains.
Byte42 mirrors PoisonEventCount; each remaining attack belongs to its C75.
Accepted attack zero wraps to 65535 after its initial one-point hit.
Overdue events requeue at actual GameTime+36 on the current party map.
NORMAL poison neither wakes a resting party nor invents a champion-hit sound.
The source F0217 projectile path must pass its raw poison attack after
F0321, without the creature bite's Vitality adjustment (PROJEXPL.C:557-558).
That requirement is not yet a complete live Firestaff implementation:
a new native source-lock regression is RED because the live boundary never
calls source F0216 and uses cached attack/poison values. Destination-impact
timing, duplicate door-pass handling and wall-impact energy also remain
source-present integration work. Existing projectile examples and the C75
kernel do not prove full F0216/F0217 parity.

The positive F0230 body hit also retains a separate audio integration gap:
`PROJEXPL.C:1404-1407` requests its C09+champion sound one tick later before
the poison coin. `SOUND.C:1523-1544` queues C20 with SOUND_DATA priority
(80/82/84/86). Firestaff's aggregate damage emission still plays that body
cue immediately. A future real C20 owner must suppress the implicit cue
without changing the HUD or inventing projectile/poison hit sounds.

Focused raw-owner tests cover an authenticated Worm C38 transaction, exact
RNG, deferred damage, independent chains, overdue/current-map requeueing
and zero attack. M11 tests cover silent surviving C75 damage, candidate
rejection and real mouth-controller antivenin cancellation for one recipient.
These are source-lock fixtures, not a completed original-media Worm route.
The no-raw-C14 legacy projectile fallback remains separate. The public PC34
campaign now passes through the previous First Gold endpoint on this native
runtime, ending at map3(23,30,E), tick21434, HP28/68/40. Genuine underpractice
is handled as a paid failed cast with exact partial XP and no input-phase
closure. If navigation bypassed Screamer153, the resource trip finds and
kills its actual four living creatures before recovering their six finite
source-proven Slices. The campaign, five additional original-media tests
and original GS startup pass without skips. Twenty-six relevant Release
fixtures and two ASan/UBSan fixtures for native poison and final-group floor
weight also pass, with matching motor source identities. Full dungeon, native projectile,
original-media Worm/Teowand, other-edition and binary parity are not claimed.

### Final creature removal must retain existing floor pressure

`MOVESENS.C F0276:1615-1641` scans the remaining floor objects and groups;
its C001 guard at `1665-1668` suppresses a removal effect while another
qualifying owner remains. This source behavior was absent from Firestaff's
generic C04-removal context used by F0190 and occupied-group deletion.

The original PC34 replay isolated the first divergence: real Katana input
at T18278 kills the last Mummy23 on map2(20,14). Raw HOLD96 still links the
actual Star1462, but the incomplete context queues SET for pit20,13 at
T18279. The following ordinary movement dispatches it and incorrectly opens
the pit. The correction shares the already existing rich group-removal
census across these native paths. The retained-Star final-death regression
is RED before the correction and GREEN afterward; an empty-floor control
still queues the authentic opening event. The corrected original-media
campaign passes without deleting the weight or altering the pit oracle.
This is a Firestaff integration correction, not a missing ReDMCSB routine
or a proposed change to the user's original dungeon data.

### Input-phase closure and zero-delay remote effects are present in ReDMCSB

`CLIKVIEW.C F0372:25` assigns F0275's actual trigger result to StopWaiting;
`MOVESENS.C F0275:1549-1550` returns whether a sensor triggered. A successful
wall trigger therefore closes input time T. The cyclic public engine boundary
must dispatch F0261(T), apply pending damage/F0319, then increment GameTime;
it must not dispatch future T+1 timers before the next input phase.
`CLIKMENU.C:317-323` keeps blocked movement in the input phase, while
F0408/F0391 return values determine spell/action closure. A paid practice
failure retains native mana/RNG/partial XP without incrementing time.

`MOVESENS.C F0272:1194-1210` schedules GameTime+Value even for zero delay,
and retains TargetCell only for walls. Native timeline dispatch owns square
occupancy retries and equal-deadline order. F0319 inventory and bones drops
also pass through F0267 before the clock increment; `DUNGEON.C F0166:2136`
marks a newly allocated record Next=END in both raw and typed views.
These are Firestaff integration corrections, not missing upstream code.
No additional ReDMCSB patch or binary-parity claim follows from this review.

The continuous original PC34 campaign now supplies authentic runtime evidence
for those source-present owners: Time Is Of The Essence passes Hit And Run,
silent scope0 TP30, actual C14 wall-impact Slot landing and floor90, followed
by CLEAR0/SET7 and the reset-list rotation. The fourth Gold46/Door32 and
actual map3 descent also pass. This required no further engine or upstream
patch. It establishes this campaign path, not matched binary timing, every
edition or full dungeon/ending parity.

### Native fright, flight and scent following are present in ReDMCSB

`MENU.C F0401:975-984` draws fright RNG even for fear immunity15, stops an
attacking group through F0182/F0180, then writes FLEE and its native delay.
`GROUP.C F0209:2294-2330` preserves the visible-party counter, predecrements
its unsigned byte otherwise, and chooses the stored target or home route.
The physical move, F0206 turn, deadline RNG, F0179 and F0208 have distinct
source owners. `MOVESENS.C F0267:831-886` transfers blocked insertion to
C60/C61, and owns the continuation after teleport or map handoff. Its F0276
passes also apply to nonlevitating ordinary group moves. These behaviors
were incomplete Firestaff integrations; they are not missing upstream code.

`GROUP.C:2147` invokes F0201 only for a hidden C37/WANDER group.
F0201:1445-1452 queries the group's square through `CHAMPION.C F0315`,
reads strength at ordinal-minus-one, and follows coordinates at ordinal
(the next trail post). Firestaff previously queried the party's square and
sampled scent RNG on unrelated event paths. Source-cloned regressions expose
that difference before the correction. A missing next trail post now fails
bounded validation; this does not claim parity with an unproven native
out-of-bounds or uninitialized memory read.

No new ReDMCSB patch is proposed for these source-present behaviors.
Full off-party-map AI/reentry, Lord Chaos's separate special path and every
edition still require their own runtime evidence. This review does not
establish completion of those broader requirements or a matched binary trace.


### Held unlit torch charge drain is present in ReDMCSB

`PANEL.C F0338:459-473` scans champion hands and accepts dynamic icons
C004 TORCH_UNLIT through C007 TORCH_LIT before decrementing a nonzero
charge. `OBJECT.C F0033:176-179` leaves a torch marked unlit at C004,
so the source does not impose an additional `Lit` requirement. F0337
likewise derives held-torch light from charge independently of that flag.

Firestaff's extra `Lit` gate has been removed. The owning charge-drain
regression and periodic-light fixture retain both held states and verify
exact raw charge updates, light/palette changes and eventual retirement;
the control was not moved out of the hands to avoid the source case.
This is a Firestaff implementation correction. No ReDMCSB patch is needed
for this behavior, and these source checks are not a matched target-binary
trace of an unlit torch with remaining charge.

### Apple IIGS rest keyboard bindings are present in ReDMCSB

`COMMAND.C`'s G0460 table binds Return (`0x000D`) to C146 wake-up and
Escape (`0x001B`) to C147 freeze; G0461 binds Escape to C148 unfreeze.
Firestaff's IIGS input path had suppressed Return while resting and rejected
Escape whenever already frozen, leaving those source commands unavailable.
`M11_GameView_HandleInput` now routes Return to the shared rest wake-up and
toggles the IIGS frozen state in either direction. Other ordinary commands
remain suppressed during rest. The focused
`test_m11_iigs_rest_keyboard_bindings` regression checks the two Escape
transitions, rejects movement and rest-toggle while resting, and checks that
Return clears all three rest-state mirrors. It also checks that a frozen
party does not advance through an idle tick. Pointer assertions retain the
G0450 viewport edge, right-click whole-screen wake, and G0451 whole-screen
unfreeze bindings. This is a Firestaff integration fix; no ReDMCSB source
patch is indicated. Native IIGS runtime verification remains outstanding.

This report separates proposed fixes to ReDMCSB itself from Firestaff
implementation gaps. A source-complete behavior does not need a ReDMCSB
patch simply because Firestaff's corresponding path is incomplete.

### IIGS reincarnation RNG is present in ReDMCSB

The source-reading concern that triggered this audit was resolved by reading
the complete preprocessor condition. `BASE.C F0027`'s `MEDIA202` branch at
lines 1694-1695 includes `G20E/G21E`; F0027 therefore has an IIGS
implementation. `DEFS.H:1` maps `M002_RANDOM(n)` to F0027, while the
HORIZCNT-based F0028/F0029 helpers are separate one-bit/two-bit APIs.

I inspected the installed ZIP's primary 2IMG image using Firestaff's bounded
ProDOS reader. Its `DUNGEON.MASTER` is type `$B5` and 232,158 bytes, but its
MD5 does not match either admitted program owner (G20: `51b9d22c7418651ee49ad77f37c80a3c`; G21:
`eccc49e7b29ee233cfb10615e8ec86f3`). A second valid `[b][non boot]` image
contains a same-length program with MD5 `49bc1f77956e03978521adfd23550ea5`;
the two local program copies differ at 121 bytes in 25 ranges. None of those
differences occur in the six spans used by the current IIGS metadata adapter
for source-owned tables. These facts show matching table data but do not
authenticate either executable revision as G20E or G21E.

I also used the locally installed CiderPress II CLI to disassemble the primary
image's 65816 code. The output around code bank `02`, offsets `$05A0-$05E6`,
shows an F0027-shaped LCG operation: the `$BB40E62D` multiplier, `+11` state
update, and the shifted 16-bit result. The adjacent HORIZCNT routines begin
at `$05F2` and `$0627`, consistent with the separate F0028/F0029 source
branches. The OMF also resolves this file's seed path: the routine reads and
writes a 32-bit state as two direct-page words at `$0084/$0086` (`02/$05B2`,
`02/$05D0-$05D3`). IIGS startup
`STARTUP1.C:229-238` reserves four words, calls `ReadTimeHex`, then stores the
first two returned words to `G0349` and `G0349+2`; the OMF shows those stores
to `$0084/$0086` at `03/$C939-$C945`. CiderPress II documents the first four
IIgs date/time bytes as seconds, minutes, hours, and year minus 1900. This
matches the seed initialization described for the source F0027 path. Because
the local program owner is not version-authenticated, the disassembly is
supporting evidence for the source comparison, not proof that this installed
build is an admitted G20E/G21E executable.

**Disposition:** no ReDMCSB source patch is needed for IIGS F0027. Firestaff's
previous SDL-counter substitution and fixed `0xF1A5` initializer were gaps.
It now seeds the IIGS world from the local `ReadTimeHex` fields and uses the
source-compatible session RNG for each of the twelve `M002_RANDOM(7)` calls.
The native world initializer preserves a zero seed, while the generic PC34
initializer keeps its existing zero-to-one rule:

```diff
-static int m11_iigs_random_statistic(void)
+static int m11_iigs_random_statistic(M11_GameViewState* state)
 {
-    const uint16_t hostSample = (uint16_t)SDL_GetPerformanceCounter();
-    return (int)(hostSample % LIFECYCLE_STAT_COUNT);
+    if (!state) return 0;
+    return F0732_COMBAT_RngRandom_Compat(
+        &state->world.masterRng, LIFECYCLE_STAT_COUNT);
 }
```

The Firestaff IIGS implementation now matches the startup clock seed's byte
layout and preserves zero through world initialization. `F0280`'s two
`M003_RANDOM(256)` food/water draws also match the source order. Exact parity
still depends on matching every earlier runtime F0027 draw, not merely the
seed and C161's twelve final draws.

### Installed Apple IIgs images: metadata-comparison scope

The installed `Dungeon-Master_Apple-IIgs_EN.zip` contains four nested ZIPs,
including the primary 2IMG and a `[b][non boot]` 2IMG. Both images contain an
819,200-byte ProDOS volume. Their `DUNGEON.MASTER` files are 232,158 bytes;
the primary and `[b]` MD5s are `3265c912344d847a628e8e27e481f17a` and
`49bc1f77956e03978521adfd23550ea5`, respectively. Neither equals the admitted
G20/G21 executable hashes.

I then compared all 49 source spans read by the metadata and audio adapters
against the primary and `[b]` program files using Firestaff’s ProDOS reader
and the installed `libfirestaff_m12`/ZIP/zlib libraries. This includes all
startup and dungeon palettes, UI geometry, inventory/chest hit tables, ornament/object
frames and aspects, creature/projectile/explosion tables, attack sounds,
native sound records, and the distance-volume grid. Every span was byte-equal
between these two installed programs. This closes the earlier *between these
two files* comparison gap, but does not authenticate their ownership: neither
program was compared to the admitted G20/G21 executable at every span, and a
third-party modification could preserve these tables while changing code.

The primary disk's `GRAPHICS.GAME`, `DUNGEON.GAME`, `DUNGEON.BONUS`, and
`SYSTEM/START` match the currently recognized authentic resource hashes. The
`[b]` disk matches the first three, but its `SYSTEM/START` differs. Therefore
the primary is a strong candidate for an original-media variant with altered
program bytes, while the `[b]` image remains less fully bound. Firestaff's
current owner validator still requires an exact G20/G21 program hash. Do not
weaken that gate from table equality or matching companions alone; identify
the executable revision and bind the program to an authoritative original
release before admitting another identity.

**Remaining Firestaff gap:** admit and identify the installed program revision,
then verify startup and candidate RNG state at runtime on version-authenticated
original media, including source draws between `F0280` and C161.
The IIGS F0280 candidate path already consumes two matching F0027 draws for
`M003_RANDOM(256)` food and water at `REVIVE.C:184-185`; Firestaff's native
candidate constructor does the same. What remains unverified is the global
seed at first use and any intervening game-time draws before the C161 action.
The full IIGS C161 route also needs original-media runtime verification.

### ReDMCSB call-site patch A — MEDIA349 error argument order

`GSTHINGS.C:203-205` declares `F2165_PrintErrorMessage(errorNumber,
message)`. `BASE.C:1132` uses that order; the MEDIA349 call at line 1129
reverses it and already labels the defect.

```diff
diff --git a/Toolchains/Common/Source/BASE.C b/Toolchains/Common/Source/BASE.C
--- a/Toolchains/Common/Source/BASE.C
+++ b/Toolchains/Common/Source/BASE.C
@@
 #ifdef MEDIA349_G14ED
-        F2165_PrintErrorMessage("Dungeon Master system error ->", P0018_i_ErrorNumber); /* BUGX_XX: Wrong parameters order */
+        F2165_PrintErrorMessage(P0018_i_ErrorNumber, "Dungeon Master system error ->");
 #endif
```

**Apply after:** compile the G14ED target and exercise a nonzero error code to
check formatting and stop behavior. This repairs the source call contract;
the original executable may still contain the same defect.

### ReDMCSB call-site patch B — FM Towns CD state query

`MUSIC.C:459-474` defines `F2257_IsCDPlaying(void)` and returns live CD
playback state. In the MEDIA670 `F0740_MUSIC_Pause` branch, line 531 tests the
function designator instead of calling it. The designator is always
non-null, so the playing branch is always taken.

```diff
diff --git a/Toolchains/Common/Source/MUSIC.C b/Toolchains/Common/Source/MUSIC.C
--- a/Toolchains/Common/Source/MUSIC.C
+++ b/Toolchains/Common/Source/MUSIC.C
@@
-        if (F2257_IsCDPlaying) { /* BUGX_XX: function is not called because of missing () */
+        if (F2257_IsCDPlaying()) {
```

**Apply after:** compile F31E/F31J and exercise pause while CD audio is active
and after it has stopped.

### ReDMCSB defensive patch C — DOS device type bounds

`IBMIO.C:2167-2175` defines an eight-entry conversion table for device types
0 through 7. The DOS IOCTL result at `F8129_GetConvertedDeviceType:2193` is an
untrusted byte; the source comment records type 9 for a 2.88 MB floppy. The
`F0715_GetConvertedDeviceType` callers use zero as the unsupported/no-drive
result (`FLOPPY.C:389,418,427`; `CEDT029.C:67,78,87`), so use that value for
types outside the table. Initialize the result byte too, so a failed IOCTL
cannot leave the index uninitialized.

```diff
         L2687_auc_[0] = 0;
+        L2687_auc_[1] = 8; /* Unsupported device until DOS returns a type. */
         asm     mov     ax, 440Dh      /* INT 21,44,D / IOCTL,D - Generic I/O for Block Devices */
         asm     mov     bx, P3323_i_DriveNumber
         asm     mov     cx, 860h       /* 08 for disk drive (block device) / 60 get device parameters */
         asm     push    ds
         asm     lds     dx, L2688_puc_      /* DS:DX pointer to parameter block */
         asm     int     21h            /* DOS - 2+ - IOCTL - */
         asm     pop     ds
-        L2689_i_ = G8099_ai_ConvertedDeviceType[L2687_auc_[1]]; /* BUGX_XX: G8099_ai_ConvertedDeviceType only contains 8 bytes, no boundary check on the value of L2687_auc_[1]. For example, with a 2.88MB floppy disk drive on DOS 5.0, this would return 9 and read a byte outside of the array */
+        if (L2687_auc_[1] < 8)
+                L2689_i_ = G8099_ai_ConvertedDeviceType[L2687_auc_[1]];
+        else
+                L2689_i_ = 0;
```

**Apply after:** compile the DOS target and verify device types 7, 8, and 9
return the table value or unsupported result without reading beyond the
array. This is a source-level bounds fix; no DOS runtime trace was captured.

### ReDMCSB memory-safety patch D — preserve rename target after duplicate name

`REVIVE.C:639-642` temporarily points the edit cursor at the title when a
duplicate-name check fails during title editing, but the restore line always
points it at `Name`. Later backspaces can then edit before the champion name
buffer. Restore the pointer according to the active field after restoring the
trimmed name:

```diff
-                                M547_STRCPY(L0812_pc_RenamedChampionString = P0597_ps_Champion->Name, L0821_ac_ChampionNameBackupString); /* BUGX_XX L0812_pc_RenamedChampionString should be set to the champion name ONLY if L0809_i_RenamedChampionString != C0_RENAME_CHAMPION_TITLE. If the entered champion name is identical to the name of another champion already in the party and the title is being edited then an inconsistency appears: L0812_pc_RenamedChampionString points to the champion name whereas AL0808_ui_CharacterIndex contains the current character index in the champion title. If the title contains at least one character then this leads to the ability to use backspace past the beginning of the champion name and then overwrite data of the preceding champion in memory */
+                                M547_STRCPY(P0597_ps_Champion->Name, L0821_ac_ChampionNameBackupString);
+                                L0812_pc_RenamedChampionString =
+                                        (L0809_i_RenamedChampionString == C0_RENAME_CHAMPION_TITLE)
+                                                ? P0597_ps_Champion->Title
+                                                : P0597_ps_Champion->Name;
```

**Apply after:** compile affected editions and exercise duplicate-name rejection
while editing a title, then backspace and type at the start of the title. The
source comments document the unsafe pointer state; the proposed repair has
not been run against the original executable.

### ReDMCSB zone-consistency patch E — clear the P20JB music toggle zone

`PANEL.C:2391-2394` clears `C568_ZONE_TOGGLE_MUSIC_ICON` when the P20JB
inventory hides the music state. Under `MEDIA469_P20JB`, however,
`DEFS.H:3933-3934` defines `M701_ZONE_TOGGLE_MUSIC_ICON` as zone 570.
Independent draw and input owners both use that `M701` constant:
`CHAMDRAW.C:1099-1101` paints or clears the icon in zone 570, and
`COMMAND.C:417` routes `C141_COMMAND_TOGGLE_MUSIC` through zone 570. The
PANEL clear therefore targets the stale zone 568 and can leave the old music
icon pixels behind when this P20JB state is hidden.

```diff
diff --git a/Toolchains/Common/Source/PANEL.C b/Toolchains/Common/Source/PANEL.C
--- a/Toolchains/Common/Source/PANEL.C
+++ b/Toolchains/Common/Source/PANEL.C
@@
         if (!G2106_B_ShowMusicState) {
-                F0734_ClearZoneInInventory(C568_ZONE_TOGGLE_MUSIC_ICON);
+                F0734_ClearZoneInInventory(M701_ZONE_TOGGLE_MUSIC_ICON);
         }
```

**Apply after:** compile the P20JB target and verify that hiding the music
state clears the same zone that its draw and command tables own. The source
owners agree on 570; an authentic P20JB layout/hit-table check and runtime
redraw check are still needed before treating the patch as confirmed behavior.

### ReDMCSB copy-protection patch F — retain fuzzy-sector bytes

`COPYPRO6.C:149-198` implements the `MEDIA607_X30J_X31J` check. It skips the
eight-byte `HPR-0007` header, compares the next four random bytes against two
prior readings in `G0293_ai_FuzzyBits_CPSE`, shifts the newest reading to the
second slot, and then line 197 mistakenly stores `P0593_puc_SectorBuffer`
itself into that history array. `DEFS.H:5667-5669` declares the X30J history
as 32 `int16_t` values (64 bytes); `DEFS.H:3216-3218` maps the check buffer to
`G0295`, which `BASE.C:20-23` allocates as 256 bytes for X30J. Thus the four
bytes at offsets 8-11 are within the read buffer and the pointer write is an
incorrect history update, not an overrun of the history array.

Replace the pointer assignment with a bytewise copy of the same four values
the assembly compared:

```diff
-        *((unsigned char**)G0293_ai_FuzzyBits_CPSE) = P0593_puc_SectorBuffer; /* BUGX_XX: Stores the address ... instead of actual bytes in the buffer */
+        ((unsigned char*)G0293_ai_FuzzyBits_CPSE)[0] = P0593_puc_SectorBuffer[8];
+        ((unsigned char*)G0293_ai_FuzzyBits_CPSE)[1] = P0593_puc_SectorBuffer[9];
+        ((unsigned char*)G0293_ai_FuzzyBits_CPSE)[2] = P0593_puc_SectorBuffer[10];
+        ((unsigned char*)G0293_ai_FuzzyBits_CPSE)[3] = P0593_puc_SectorBuffer[11];
```

Bytewise stores avoid alignment and aliasing assumptions while preserving the
assembly's four-byte read order. **Apply after:** compile the X30J target and
exercise repeated sector-7 reads using authenticated original media to confirm
the two-reading history and copy-protection result. Source and disassembly
evidence establish the defect and intended values; no matching X30J executable
or runtime trace was available to confirm the final behavior.

### ReDMCSB allocation-failure patch G — validate segment-header buffer

`SWITCH.C:103-109` allocates `L5182_puc_SegmentHeadersBuffer` using the
untrusted file header's bounded segment count, then checks
`L5181_puc_HeaderBuffer` instead. The first allocation has already succeeded
and is non-NULL, so failure of the second allocation is not detected; the next
cast and `Fread` receive a NULL destination. Check the pointer that was just
allocated:

```diff
         L5182_puc_SegmentHeadersBuffer = F1650_AllocateMemory(L5180_l_ByteCount, P5081_i_Requirements);
-        if (L5181_puc_HeaderBuffer == NULL) { /* BUGX_XX: Wrong variable tested, should be L5182_puc_SegmentHeadersBuffer */
+        if (L5182_puc_SegmentHeadersBuffer == NULL) {
                 L5179_i_Result = -6;
```

**Apply after:** compile each affected Amiga `exec` target and inject failure
of the second allocation after the header allocation succeeds. The existing
error label already closes the file and releases the first buffer; verify that
the corrected check returns `-6` before a read through a NULL segment-header
pointer. The source comment and control flow establish the faulty check; no affected-target runtime test
was available during this review.

### ReDMCSB deterministic-initialization patch H — reaction C.Ticks

The locally reviewed `GROUP.C` has SHA-256
`838cdf1bdb0d09a9771be8e8e9ef41a6a806688c9715b5f284dbb8986973e662`.
`F0209_GROUP_ProcessEvents29to41:1972-1978` creates C29/C30/C31 reactions
but leaves `L0465_s_NextEvent.C.Ticks` uninitialized before F0238 inserts
the event. The source itself marks this `BUG0_68`. Subsequent F0209/F0208
processing uses that field to separate behavior and aspect deadlines, so
an indeterminate value can alter later timing even when reaction creation
uses the intended delay.

Proposed portability patch, immediately after setting the new reaction type:

```diff
         if (P0429_i_EventType < 0) {
                 L0465_s_NextEvent.A.A.Type = P0429_i_EventType + C32_EVENT_UPDATE_ASPECT_GROUP;
+                L0465_s_NextEvent.C.Ticks = 0;
```

Zero is an explicit deterministic policy, not a recovered value from an
original executable's stack. Firestaff already zero-initialized its host
reaction record; its C29 producers now mark that zero as native C.Ticks
instead of allowing a legacy adapter to substitute absolute `fireAtTick`.
The ordinary C29 continuation has separate exact source regressions for
physical movement, F0206 RNG ordering, F0182 cleanup and F0179/F0208.
Those Firestaff checks do not prove this patch in any ReDMCSB target binary.

**Apply after:** build affected target editions and trace generated C29,
C30 and C31 through creation and their next aspect/behavior handoff. Compare
deadline differences and RNG/state against the unmodified target; record
the observed indeterminate value separately rather than presenting zero
as historical byte parity. The external reference archive remains unchanged.

### ReDMCSB portability patch I — signed sight-line scaling

`GROUP.C F0199:1293-1302` scales signed coordinate differences with `<< 6`
in six expressions. Westward or northward sight lines can make these
operands negative. Left-shifting a negative signed integer is undefined in
modern C; UBSan reproduced this in Firestaff's direct source translation.

For a portable build, replace each of those six scaling subexpressions:

```diff
- (signed_coordinate_difference << 6)
+ (signed_coordinate_difference * 64)
```

This is a schematic patch: retain each original coordinate expression,
parentheses, divisor, branch and tie rule. Native map coordinates and their
one-step candidates bound the product to the signed 16-bit range. This
replacement preserves the intended mathematical scaling without assuming
modern compiler behavior for negative shifts.

Firestaff applies the six replacements in its F0199 implementation. Exact
negative-X and negative-Y path/callback sequences, blocked sight and return
distances pass under UBSan. A separate packed movement fixture still needs
its own completed verification; it is not evidence that this portability
patch changes creature movement policy. No external reference file or
original target binary was modified or rebuilt for this proposal.

## Other ReDMCSB annotations to investigate

### Detached C60/C61 teleporter ACTIVE alias: original binary UNVERIFIED

The 2021 source has a statically verified representation edge, not yet an
original-binary bug reproduction or an upstream patch. `DEFS.H:1315–1316`
aliases `ActiveGroupIndex` to C04's `Cells` byte. `GROUP.C F0184:473–478`
restores packed Cells and Direction into C04, then marks its ACTIVE entry
free. A blocked move invokes this removal before creating C60/C61
(`MOVESENS.C F0267:831–843`). Once the EVENT destination clears,
`TIMELINE.C F0252:1530–1534` calls F0267 with SourceX=-1 and no ACTIVE owner.

F0267 nevertheless retains CurrentMap as sourceMap (`MOVESENS.C:439–440`)
and passes that sourceMap to teleporter rotation F0262 (`:524`). F0145/F0147
select ACTIVE solely when the supplied map equals partyMap
(`DUNGEON.C:1274–1276,1303–1304`); F0146/F0148 use the same rule for writes
(`:1289–1292,1323–1326`). F0262 calls these getters and setters
(`MOVESENS.C:77–100`). Thus detached packed Cells can be interpreted as an
ACTIVE index: centered Cells=0xFF selects entry 255, while other packed
values can select another group's entry. F0183 insertion occurs later
(`MOVESENS.C:864–865`) and cannot authenticate the earlier accesses.

Proposed API direction, pending binary evidence: carry an explicit
`hasACTIVERepresentation` fact through F0262 and the cell/direction
getters/setters. Read and write standalone C04 fields when detached; return
an ACTIVE owner from F0262 only when that representation and owner are
actually present. Do not fabricate an ACTIVE entry or substitute sourceMap=-1
to satisfy a getter. This is a candidate correction, not an applied patch
or evidence for a Firestaff engine fix.

An original I34 trace must distinguish a historical bug from a decompilation
omission. Produce C60 through a real blocked move onto a closed creature-only
teleporter, open it while the group waits, then clear the blocker before its
retry. Trace C04's aliased byte after F0184, sourceMap/SourceX at F0267 and
the effective ACTIVE addresses read and written by F0262's helpers. Check
both centered Cells=0xFF and packed cells matching an occupied ACTIVE slot.
Until that trace exists, no original-runtime parity or patch-validation
claim follows from this source path.

| Source | Candidate | Next evidence needed |
| --- | --- | --- |
| `GRF1.C`, `VDEO1.C`, `VDEO2.C` | Graphics/display paths contain platform assembly boundaries. | Retain the target ABI and authentic framebuffer/media evidence; no portable patch follows from the callable names alone. |

## Tooling and limits

`da65` and .NET SDK 10 were installed locally in `.firestaff/tools` because
system package installation is disabled. CiderPress II was cloned and built
there and used to disassemble the extracted OMF; Firestaff's ProDOS reader
performed the extraction. These tools and extracted game files are outside
Git; no user media was added to the repository.

The ReDMCSB hunks are proposed source patches, not changes to the external
archive. Patches E, F, G, and H remain source-supported candidates until their
target builds and relevant runtime behavior are checked. The IIGS patch is
applied in Firestaff.
No upstream message, release, or tag was created. Source/disassembly evidence
is not a substitute for a matched original-media interactive runtime trace.


## Mirror confirmation status: Firestaff identity-domain defect

Original REVIVE.C F0280:186–203 reads the candidate name from the party-square
TEXTSTRING; F0282 commits that champion and any F0281 rename. Firestaff's
confirmation status instead queried a mirror catalog whose ordinal follows
text storage order. An authenticated original-media negative control has an
actual IAIDO candidate and committed party slot but a LEYLA status message.
Formatting the committed slot's name fixes that same test, including subsequent
Mummy-driven loss presentation. The catalog layout and original source need no
patch; cancel/error paths and gameplay state are unchanged. This is a port
status correction, not a missing ReDMCSB function or generic rename parity.


## English C14 reclamation port (2026-12-14)

F0165/F0166 and F0212/F0214/F0215 already exist in ReDMCSB. Firestaff's new
explicit I34E context binds their delete-first reclamation and physical Slot
fallback to actual native and paid M11 callers. Four constructed component
targets pass, including source sensor effects and fatal versus accepted
no-birth prefixes. This is a Firestaff port correction, not a missing upstream
function or a patch to send to Christophe. A local original-media first-Gold
prefix passes on the new archives; original-media full-pool reclamation, other
editions and full-campaign coverage remain separate verification work.
