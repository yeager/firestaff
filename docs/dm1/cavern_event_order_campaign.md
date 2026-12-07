# PC34 campaign after native event ordering

The permanent campaign controller now reaches the original Creature Cavern
second Gold exit at map2 (24,30,E), T12069, HP47/64/40, with the corrected
native C48/C49/C37/C25 ordering. This verifies that prefix, not a complete
campaign or ending.

## Controller corrections

The original paid Lo Ful Ir input retains its mana, skill, practice-failure,
XP and native C14 checks. Cavern combat returns control immediately after
the cast and retreats through normal movement instead of spending five
optional idle ticks beside a living group. Earlier callers retain those
five ticks. Each retreat waits the actual G0310/G0311 gate before reading
live owners and selecting a step. An equal minimum distance to other enemies
may be used when the step increases distance from the current target.
The existing four-step limit and accepted-input/pose/survival checks remain.

The combat observer previously counted only deaths between its late
pre-attack census and the end of the action. A real creature could die during
recovery or retreat outside that interval. Monotonic population observations
now cover loop boundaries and final exit, require matching raw/typed count
and all four HP fields, and retain the original final retirement checks.
Two unconditional assignments of the death count are removed.

A read-only original-data replay found the Gold key exactly once with its
original payload: floor chain `281c -> 1013 -> END`, where `1013` was the
living Trolin group19. This was not a lost key. ReDMCSB `CLIKVIEW.C`,
F0373:99–114, blocks a front-square pickup when a non-levitating creature
occupies that cell. The controller now uses ordinary combat and collision-aware
movement to resolve the actual guard before returning to the pickup pose.
The original singleton-key, payload, pickup, consumption, delayed lock and
retained-item ownership checks are unchanged.

## Verification boundary

The Release campaign uses the current permanent driver and all 48 included
campaign headers, linked with the verified native event-order correction.
The targeted link uses the hash-verified native engine objects and frozen
archive dependencies; it is not a fresh full-repository build or sanitizer
campaign run. Original archive data runs locally only.

The permanent caller reproduces the candidate's complete trace byte for byte
(SHA-256 `89d9f54a334d497cd3d00dcb083d0b5e99320f2ab03c85f755ec1ca02e8411e0`).
It also completes Room Of The Gem's third Gold exit and the Ra key alcove.
The full test exits **1** after IAIDO actually dies in the northern G68 lure
at T21787, map2 (18,0,S), HP53/0/40. Inputs remain unchanged, no timeout or
sanitizer diagnostic is reported, and no death check is waived. This is a
failed full campaign with verified earlier checkpoints. Complete Time Is Of
The Essence, the remaining campaign and the native ending are still required. Native EVENT allocation/address ties and other
editions also remain open; see [native FUSE scope](f0225_native_escape.md).
