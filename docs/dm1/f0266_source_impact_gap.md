# Native F0266 projectile impacts

A strict synthetic native-producer baseline reproduces incorrect FF83 direct
damage in the movement collision path. With an admitted PC34 source context,
a material Trolin falls from HP100 to HP9 during its genuine F0266 departure.
Raw and typed HP agree on the wrong value. Release and ASan/UBSan both fail
the restored HP100 assertion. Launcher and champion controls retain HP100.
All six runs use the unchanged R6 engine objects and frozen dependencies;
there are four passing controls and two expected baseline failures, not six
parity passes. The result receipt has SHA-256
`fec4ce10c8cccf990c6bd55bc4d07c56f2583ccd9852f6dccc66137800484a45`.
No original media is involved.

## Source contract and earlier misreading

ReDMCSB `PROJEXPL.C`, F0216:311–323, returns zero for FF83 before the common
attack/RNG postlude. F0217:532–536 admits HNM against a non-material creature,
but its direct damage remains zero because it calls F0216. The later F0220
explosion owns harm-non-material damage. The earlier composition-test comment
read F0217 alone and incorrectly described direct damage as permitted.
Its permissive living-HP assertion establishes ownership composition only.
It must not be used as evidence of correct damage.

## Native correction

The regular C48/C49 dispatcher already used the explicit source profile
and raw C14 F0216 provider. The moving-group precheck reconstructed a
cached kinetic projectile. It now threads the admitted source context to
the authenticated source solver before event retirement, then applies the
native group-action, explosion and associated-object owners. The explicit
legacy fixture route retains its compatibility behavior.

F0266 explicitly excludes C48 (`MOVESENS.C:294-296`), while F0218 scans
matching projectile cells without that exclusion (`PROJEXPL.C:629-639`).
The shared precheck carries that distinction. F0266:306-307/F0217:462-469
also distinguish the group source square from the projectile square:
direct damage, death smoke and reactions use the former; impact explosions and
floor drops use the latter. An ordinary same-map F0267 move does not
relocate existing source-square timers (`MOVESENS.C:873-885`).

The source collision solver also preserves Open Door's creature-impact
C004 explosion (`PROJEXPL.C F0217:459`), despite the earlier door-specific
return. The native movement tail requests physical/Slime impact thuds
before F0214/F0215 retirement (`F0217:559-608`). Black Flame's Fireball
branch skips this tail's sound/explosion effects as in the source.

## Verification

The unchanged-engine baseline above remains a failing historical control.
The permanent composition test now requires exact material HP100.

Sixteen focused F0212-to-F0267 movement cases pass in each of Release and
leak-enabled ASan/UBSan. They cover source and intermediary destination
HNM/Open Door impacts, C48 preservation, ordinary Fireball passage through
a non-material Ghost, last/partial creature deaths, retained daggers and
floor-dropped clubs. Assertions cover physical group placement, raw/typed
HP, preserved unused HP words, compacted cells/directions/aspects, C14/event
retirement, source-square death smoke and projectile-square C15/C25.
A synchronous sound callback checks that the thud occurs after damage and
before C14 retirement. Inputs and protected archives remain unchanged;
there are no skips or sanitizer diagnostics. Receipt SHA-256:
`d1233bc555f9f83025123e99e92d3e5d1d6f00d66381514514a5d1cbdeb41653`.

Northward intermediary collision fixtures use destination cell 3, following
F0266:275-279; destination cell 0 is not a collision for that move.
DUNGEON.C F0163:1832-1837 appends the arriving group after an already dropped
destination weapon, so the weapon's Next then names that group.

These synthetic PC34 checks do not prove complete campaign/platform parity.
The C38/F0218 C48 path, poison/RNG and event-index mutation boundaries,
non-PC34 source policies and a fresh original-media campaign remain open.
The original ReDMCSB functions are present and specify the required behavior;
this is a Firestaff correction, not a missing-function patch for ReDMCSB.

The broader native group/sound/FUSE suite passes 48 executable runs, and
projectile flight/queue/creature regressions pass 26 more, split across
Release and ASan/UBSan. All 74 runs have no skips or sanitizer diagnostics;
inputs and protected archives remain unchanged. Receipt SHA-256 values:
`cdd32000320e6a5316dacbc5127cccab3cf3bc991ebb56b37c5f71930e3bd80d`
and `7aa4037d8140961f1efcf871a4dae449e7c25b48b9692c1ba30a8241429d729a`.
Disk exhaustion interrupted two links; completed cases were retained and
only remaining cases resumed after deleting owned rebuildable executables.

A fresh local original-data run of the unchanged permanent controller with
the corrected engine exits 1 after 47.28 seconds. It reaches the Cavern
Gold approach at T13719, map2 (18,28,W), HP47/64/40, then fails the singleton
floor-chain assertion. Inputs remain unchanged, with no timeout or runtime
diagnostics. This is a partial campaign result, not a campaign pass. The
floor chain and live occupants need inspection before revising that check.

A read-only local observer confirms that the original Gold retains its
identity, type, object ID, exact payload and one physical owner; no creature
occupies its square. Its raw and decoded Next agree and point to a weapon,
which ends the two-item chain. The entire observer trace equals the V83
trace after removing only four diagnostic lines. Log SHA-256 values:
`ede0e5f9a757d0eb66e2921f52635132437a253af51df812f8670b97446d56bb`
and `0a7fbb4ac100f6238a5693ccc6b9e4db1286757ecd79ae753f4775a9e775c490`.
The singleton expectation is therefore invalid after genuine possession
drops. A controller correction must preserve exact key payload/ownership and
prove real rendered pickup and original lock use with the linked floor loot.

The controller now preserves that mutable chain invariant and walks onto the
cleared key square before using the real rendered pile pickup/store routine.
A fresh local run completes Cavern's original Gold pickup and second lock,
Gem's third lock and Ra. It exits 1 after 59.50 seconds at T22226, map2
(18,1,S), HP53/8/0: WUUF dies during the northern Time Trolin lure while the
controller cannot find an unoccupied path to (18,2). Inputs remain unchanged;
there is no timeout or runtime diagnostic. This does not establish a full
campaign pass.

## Multiple-impact cell ordinals

A strict two-projectile baseline exposes a second native movement error.
After a Poison Bolt kills the first member, F0190 compacts the survivor into
slot 0. A following HNM projectile on the survivor's cell then rejects the
move because the cached creature ordinal still names slot 1. Release and
ASan/UBSan each reproduce that expected failure; the source-square baseline
stops before its destination-square case. Baseline receipt SHA-256:
`9112f37e63e36d23ea080e5440e62ffc04b8ae84fb69575659887f181adfbe49`.

MOVESENS.C F0266:268-270 stores source-cell ordinals, not creature ordinals.
PROJEXPL.C F0217:524 calls F0176 again at impact. Native admission now retains
those source cells and resolves the current occupant before each impact.
The legacy fixture representation remains separate. Source and intermediary
destination cases now both complete the move, preserve survivor/unused HP,
retire both C14/events and create the expected source smoke and impact C25s.
All 18 focused cases pass in each of Release and leak-enabled ASan/UBSan,
with unchanged inputs/archives and no skips or diagnostics. Receipt SHA-256:
`0ac704b83531cb421d7845fcf064d0530623451cc1555e8e46a2a349a684eca7`.
The broader suites were repeated after this follow-up: all 48 group/sound/
FUSE runs and 26 projectile regressions pass again with unchanged inputs and
archives and no skips or sanitizer diagnostics. Compaction-revision receipt SHA-256:
`c17674909e40e9afeb88b2e917f2c8c28d85ab238cdcca4616b12f8c98feb795`
and `f1f76f314c6bfbb95c082a28bf1b4db2c2105e9dc6fb0595a66ca5c37d9576be`.
A fresh local original-data run takes 92.11 seconds, remains stable, and
produces the exact entire V88 gameplay trace after the cell correction.
It still exits 1 at the Time death described above. Current log SHA-256:
`1b9b1638319ee55ec258b7ae1553397337c2df292a726268725730407f8530bc`.

## Initial explosion burst targets

PROJEXPL.C F0213:133-143 separates the actual projectile square from the
low-byte target square encoded by F0266/F0217. Publication and C25 use the
projectile square; initial Fireball/Lightning damage at F0213:165-190 uses
the target square. The old native adapter built both from effect placement.

A paired synthetic baseline reproduces missing destination-impact damage
and different RNG. With Mummy defense 25, HP1000, KE80 and Attack40:

| Projectile | Source-impact HP | Old destination-impact HP | Corrected destination-impact HP |
| --- | ---: | ---: | ---: |
| Fireball | 934 | 983 | 934 |
| Lightning | 876 | 890 | 876 |

Source and destination HP/RNG must agree while C15/C25 placement differs.
The source control also requires damage beyond a read-only F0216 direct-hit
calculation, so suppressing both initial bursts cannot pass. All four
baseline executions fail as expected (two families, Release and ASan/UBSan).
Baseline receipt SHA-256:
`6d273a0270cba2b44e2279e41833f719cfdc9b8953e3b91f865f034db66a2cc7`.

A separate party-at-destination fixture reproduces spurious initial damage:
the old Fireball takes the hero from HP1000 to HP897; Lightning leaves HP970.
The group receives direct damage only. Those four expected baseline failures
have receipt SHA-256
`adc1cb352c133abdc4e04173d2b9fdf0c6119598cb5cfcc1416b3b29df40205b`.

The native moving-impact adapter now supplies explicit private burst-target
coordinates. Publication preserves the real C15/C25 location. After successful
publication, a local effect projection selects the damage digest and group
at the source target. Public APIs, default callers and the FUSE pre-link
callback retain their contracts. No persistent location is rewritten.

The corrected suite passes 22 scenarios in each of Release and leak-enabled
ASan/UBSan, including the paired moves and party-at-destination cases. The
party retains HP1000 and the group reaches HP934/876. Corrected source and
destination RNG agree. Inputs/archives are unchanged, with no skips or
sanitizer diagnostics. Receipt SHA-256:
`5da7dc53ffe00f4d87d0f4406ea07271931afd7ff36cb355605386600e0e6877`.

The broader suites were repeated: 48 group/sound/FUSE executable runs and
26 projectile regressions pass with the final burst-target implementation.
Their receipts have SHA-256
`3a8d1a0f3818c319b5f21080504a5d099a297e28f4576ae3438315cb2ce64438`
and `b60834057d137245dd91f47b8e20b6a1f5e3207c343415fc28c9f99838116e6c`.
A fresh local original-data run exits 1 after 100.69 seconds, without timeout or
diagnostics and with stable inputs. Its entire logged gameplay trace equals
the earlier compaction revision, including Cavern/Gold/lock/Gem/Ra completion
and the Time death at T22226, HP53/8/0. Log SHA-256 remains
`1b9b1638319ee55ec258b7ae1553397337c2df292a726268725730407f8530bc`.
The synthetic party-damage finding does not establish the cause of that
specific campaign death. Full campaign/ending and remaining parity work stay
open in TODO-dm1.md.

## Combined verification with F0129 item scaling

The merged PC34 Q6 item sampler and M11 caller were compiled afresh with
the corrected native projectile objects. Twenty-five synthetic executable
runs pass in Release and another 25 pass with leak-enabled ASan/UBSan,
including the new sampler, native impacts, FUSE, sound, action stamina and
endgame event ordering. There are no skips or sanitizer diagnostics; input
and archive hashes remain stable. Receipt SHA-256 values are
`e1f873813b0ee0652d30eeb424b38af72956a25582b8e098b02ee25ada515d44`
and `91b6388aa2dfe0fc19b2179eda9a7f778a50b17b3f3faa31e9b509507646d0c6`.

A fresh local original-data campaign using the combined engine exits 1 in
85.84 seconds, with unchanged inputs and no timeout or diagnostics. Its
entire gameplay log is identical to the preceding burst-target run
(`1b9b1638319ee55ec258b7ae1553397337c2df292a726268725730407f8530bc`).
It reaches Ra at T21122, HP53/64/40, then stops at T22226, HP53/8/0.
This verifies the unchanged campaign prefix, not a complete campaign or
pixel parity across editions.

A separate read-only diagnostic records the lure entry at T22155: party
(18,1,S), all three heroes alive, and G68 occupying (18,2), the requested
next waypoint. The controller's bounded northern route has no alternate
path around that occupied square. After removing its eight diagnostic lines, the entire log
equals the combined-engine baseline. The controller must create a real
escape opportunity instead of repeatedly waiting next to the attacker.

The subsequent real-input controller update uses ordinary War Cry and
follows the guard when it is ahead. It now completes Time's fourth Gold and
map3's first Gold/gate with these same native engine objects. The current
southern Worm stop and evidence are recorded in
[the route report](time_eastern_lure_campaign.md).

## Pending first-flight impact coverage

PROJEXPL.C F0218:630-640 checks the square, thing type and cell before
calling F0217. It does not exclude C48. MOVESENS.C F0266:294-296 explicitly
excludes C48 during group movement. The campaign-independent F0267 fixture
checks the latter by setting first-flight grace and requiring the queued
C48 and its raw C14 owner to survive the move.

The native movement regression dispatches a real C38 melee cell adjustment
while a C48 is still queued for a later tick on the old creature cell.
It checks that the cell changes, the raw and runtime C14 owners and queued
C48 are retired, and the material creature retains HP100 after HNM.
The complete native movement selection passes in Release and ASan/UBSan.
The wall/door retirement fixture separately covers a due projectile move.
