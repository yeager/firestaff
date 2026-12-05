# Native C25 and C49 event clocks

ReDMCSB has two distinct clocks at this boundary. PROJEXPL.C F0220:870-872
copies the consumed EVENT and increments Map_Time for a continuing effect.
F0219:755-762 similarly advances its consumed projectile event by the native
one/three-tick period. F0261 drains every event due at current GameTime.
A newly created F0217 door command, however, uses GameTime+1 (:485-489),
and new F0213 effects use their creation GameTime (:158-165).

The adapter previously rebased native C25 continuation onto current
GameTime. A C100 due105 consumed at107 therefore kept C101 alive until108,
instead of consuming its genuine due106 in the same drain. Explicitly
owned native C25 now supplies its consumed fireAtTick to F0220. Ownerless
and unflagged legacy callers retain their existing caller-tick API behavior.

The coupled regression exposed the same issue for native C49: a real
launch100/F0219T101 creates C49T104. At explicit dispatch107, only one of
the two source-due advances104/107 occurred, leaving cell1/KE70 instead of
cell0/KE60 at the next square. Native continued flight now rebases only
its generated move deadline onto the consumed event, preserving the period
selected by the existing source helper. The runtime commit stores that
same deadline; raw/typed C14 indices still follow actual queue ownership.

Do not change the whole F0219 solver's time argument to the old event.
F0217's new ZO command must remain due108 after an impact processed at107,
even when that projectile's consumed event was due104. Its impact effects
continue using current GameTime. Native flight continuation and new impact
side effects therefore remain separate source contracts.

## Verification

Ten permanent cases cover native rebirth/centered rebirth, on-time control,
partial/full smoke and poison catch-up, plus three unchanged ownerless
legacy contracts. They use actual F0213 births and an independent BASE
unsigned32 LCG oracle; dispatching at107 is explicit synthetic test input.

The coupled case creates real C25T102 and C49T104, then requires four cloud
phases102..105 plus two projectile advances104/107 in the same drain,
exactly four common RNG draws, complete C15 retirement, and exact final
raw/typed/runtime/physical C14 ownership with its sole C49T110. The separate
late-ZO control requires new C10T108, preserved door data and full C14
retirement. The pre-flight correction actually failed the coupled case
with five rather than six dispatches while late-ZO passed; both now pass.

All 112 selected Release cases (45 executables), 79 ASan/UBSan cases
(12 executables), and seven selected original-media CTests pass without
skips. All 31 selected source hashes match both dedicated-host builds
before/after. The local media selection uses 69 frozen relevant files.
The continuous original-PC34 replay still reaches map4(1,8,W), T28462,
HP70/71/42, with all retained inventory owners and no wounds/poison.

These are scoped copied-event corrections. No naturally overdue original
save/replay producer has been demonstrated. Source F0435 and native world
adoption can preserve older deadlines, but normal UI delay/rest/slow wall
clock is not proof of skipped game ticks. The media replay verifies normal
playback compatibility, not a naturally occurring catch-up sequence.
C13 altar creation/ordering, other timer families, off-party AI and complete
campaign/ending parity remain separate open work. No wire format, BIOS,
emulator dependency or release/version change is introduced.
