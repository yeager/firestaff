# English PC34 Time route after native event ordering

The permanent campaign controller now completes Time Is Of The Essence and
recovers its fourth original Gold key. It also passes the actual map3 arrival,
first supply floor and first Gold/gate escape. The full campaign still fails
later at a blocked southern Worm approach.

## Real-input route

The old initial lure could leave G68 between the party and the northern
return. Read-only observations found one valid live owner throughout;
there was no demonstrated native ownership corruption. An added eastern
corridor loop got past that blockage with all champions alive, but an extra
western tour exhausted the unchanged 512-step attempt budget.

The controller instead leads the guard into the eastern loop, observes its
commitment, and uses the other side to reach the actual Gold pickup pose
at (21,5,E). The path search chooses the currently unoccupied route instead
of demanding the possibly occupied intermediate square (21,4). Every move
uses the existing F0702 collision checks, native movement gates and M11 input.
No clock, RNG, NPC, health, item or resource state is installed.

The original 512 budget, final live-group raw/typed health and physical
ownership checks, Star at (17,4), and closed pit at (16,5) remain. The entire
subsequent Time routine is unchanged: visible Gold pickup/stow, return-path
combat, Gold/Ra/Star ownership, retained gear/food lifetimes and group
live-or-retired checks still run.

## Observed boundary

The real-data Release replay uses the permanent driver and all 48 included
headers, with hash-verified native engine objects and frozen dependencies.
It is a targeted link, not a fresh full-repository build or sanitizer campaign.
Original media runs locally only.

The lure ends at T21821, HP53/64/40. The party returns to map2 (14,17,N) at
T21979, HP53/28/21, owning the fourth Gold and Ra keys with the original
Star still uniquely on (17,4). Later ordinary recovery restores HP53/64/40.
The full test exits **1** at T24650, map3 (9,28,N): the expected unoccupied
southern loop path is blocked before Worm/Teowand continuation. No champion
has died at this stop. Inputs remain unchanged and no timeout occurs.

The complete replay log has SHA-256
`f2cac58fe8874497a172117c74de91311525112808ac51da98630115c21063fb`.
The native ending, remaining campaign, EVENT allocation/address ties and other
editions remain open. See [Cavern evidence](cavern_event_order_campaign.md)
and [native FUSE scope](f0225_native_escape.md).
