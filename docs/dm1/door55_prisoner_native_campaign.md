# PC34 Door55 and prisoner release

The original English PC34 campaign passes Door55 crushing, real food pickup
and consumption, and the prisoner's native death and departure effects.
The continuation stops at T26099, map3 `(0,4,S)`, HP53/11/40: living Worm33
occupies `(0,5)`. The current navigation helper rejects this unsupported
blocker. Map4 arrival, the complete campaign and ending remain unverified.

## Player input and source checks

The controller uses the original F0070 formation drag to move CHANI from the
front into the empty back cell, with IAIDO remaining in front. Independent
F0070 projection checks every champion's cell and direction; actual input
preserves tick, RNG and the empty object cursor. Ordinary rune, inventory
and mouth inputs produce and drink Vi; native AI and poison remain active.

At T25667 both generated Worms die in one real door phase. Their prior HP2/4,
APPROACH behavior7 and cells08 are checked, together with the phase RNG
2f90df5e -> 9a0a11d2. TIMELINE.C F0244:787 calls F0191 with Attack5;
GROUP.C F0191:958-969 iterates descending slots and permits both to die.
The test therefore counts both actual deaths instead of requiring a separate
input phase for each creature.

A separate source replay starts at the observed first F0191 call's seed
31155266, after earlier AI RNG calls in the same phase. Damage5 kills slot1;
damage4 kills slot0. DUNGEON.C:543-546 and GROUP.C F0186:605-636 predict
two Rounds per creature, cells0/2/0/1 and final seed9a0a11d2. All twelve
observed native RNG calls match the independent replay's modulus, value
and post-seed. A linker wrapper delegates each call exactly once. Removing
its trace lines and normalizing diagnostic source line numbers produces the
identical complete campaign log as the unwrapped observer.

The continuation checks all four packed Things2876/a887/288e/68da against
their actual floor chain, raw/typed links, JUNK34 payload and unique physical
owners. Native C04, possessions, AI and creature-event owners retire; four
real meals use the existing source food/ownership checks.

The real ThrowingStar144a kills HP1 prisoner38 at T25827. Its entire native
C14 lifetime retires. All seven exact departure events and four resident
transports pass with original HP/count/possessions, unique physical and AI
owners, source slots, preserved active history and due C37 events. The later
real pit-barrier rest and Axe destruction of Door58 also pass. No creature
pose, health, behavior, RNG or timer is installed by these changes.

## Evidence and limits

The unwrapped Release run exits1 after 85.56 seconds at the living-Worm
frontier above, with unchanged hashed inputs and no timeout. Log SHA-256:
d7daed8355cf52580cc4900914a3818a270e08ceae0135fdfb8e79754119c402.

Local receipts: `.codex-scratch/public-map4-prisoner-combined-v121` contains
the tested caller, engine bindings and complete run; `public-map4-prisoner-rng-v120`
contains the call-site trace, source replay, trace-purity checks and hashes.
Original media remains local. This is a controller correction consistent
with ReDMCSB, not evidence of a missing ReDMCSB function. No new sanitizer
campaign or full campaign completion is claimed.
