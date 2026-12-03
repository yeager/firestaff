# Theron JP title and story frame follow-up (2026-12-03)

## Media and capture method

These were cold PCE Fast reference captures from authentic Japanese Rev. 1
Track 02. The raw BIN MD5 was
`b7afb338ad31be1025b53f9aff12d73a`; the verified MODE1/2048 projection MD5
was `62a39bbf43415c9739c41c2481080a49`. System Card 3.0 MD5 was
`ff1a674273fe3540ccef576376407d1d`. Each exact-frame bundle records the
rendered frame, input-script frame, shared event sequence, pixel format, and
PCE display rectangle in one receipt. The surface was interpreted using its
recorded format tag `0004208208600210` and display rectangle `0,4,256,232`.

The traces and decoded PNGs remain outside Git on the external disk. Capture
IDs and transition/snapshot hashes are listed below. No emulator or BIOS
dependency was added to Firestaff's native runtime.

## Observations

### Frame 600 — file selection

Capture ID: `97ed3635bd0242a7b562491af5dd2422`.

The input timeline was `run@120:240,i@420:240`. The frame-600 display shows
Theron's Quest artwork and the Japanese file-selection prompt with FILE 1–3.
Both scheduled events were followed by System Card controller and mask reads.
No non-System-Card poll was observed. This is a same-session screen/input
observation; it does not source-bind the screen transition or prove that the
game-owned runtime was entered.

| Artifact | SHA-256 |
|---|---|
| Transition receipt | `f2cff633a977127416df60b74bc12a4f81a50fe5445dbfdda8f8b21a035cc30b` |
| Frame receipt | `20b8d76fd950b09d36387240369419b9a4a58c7842ae5f05a1bc2be7c9464c1d` |
| Frame surface | `2cce8434af4d2d0a56f111f3d6e3430b1cbb205928eb68a05517d364752b411c` |

### Frame 900 — second long hold

Capture ID: `e87d132bb4624ce883e7e25eec054f84`.

The input timeline added a second four-second Button I hold at frame 720. Its
frame-900 display rectangle is black. All three scheduled events were
followed by System Card polls; there was no game-owned poll or accepted
transition. The black frame is not assigned story or loading semantics.

| Artifact | SHA-256 |
|---|---|
| Transition receipt | `46c39ecd9348b9cc3878d106d23d07ed9639db07207f351f19601cb244fbdfe9` |
| Frame receipt | `25fb026c8b7fb19da416eca7f291736eac15dbd11a4e2553e37c016e575024b5` |
| Frame surface | `47d169db94e6ced71a06dae72d8d188e0518a7149c51055ef484d5323dbe5db0` |

### Frame 2500 — story screen

Capture ID: `47697a54ae6f4eb19b39628b3b9b349b`.

The input timeline retained the two long holds and added twelve one-second
Button I pulses with one-second gaps. The frame-2500 display shows a story
screen with a `DUNGEON MASTER` heading and Japanese text. The wrapper rejected
the package: the `$E11D` BIOS-to-game branch, CD IRQ, and game `$E009`
dispatch were absent; it recorded 256 authenticated CD-to-RAM receipts and
`transition=missing`. Its scripted-input verifier also rejected event frame
2220 because no controller-port read exposed that event's mask before the
next scheduled frame. Do not treat all twelve pulses as consumed.

| Artifact | SHA-256 |
|---|---|
| Transition receipt | `f2d167ab39286ea40114c97c1b6840128d7ff4fc8f45870bf9fe1e2d1dc9e577` |
| Frame receipt | `9cf9b1b4bec17d1a3689a26c74c205bde59692f673ab4c5153e229bba58b807f` |
| Frame surface | `655526e2585a799eec59382ad6395be37e75d158cbdc70afb303b6f60da2c1fa` |

## Boundary and next capture

These frames establish that the isolated authentic-media cold replay reached
the file-selection and story display states at the recorded frames. They do
not establish a retail cold handoff, active-map identity, party pose, tile
consumer, or native parity. The later-frame input timeline also has one
unverified poll boundary at frame 2220. The earlier [JP cold active-map
capture](theron-jp-active-map-cold-capture-20261201.md) remains the reference
for the missing `$E11D` and authenticated source-to-game handoff evidence.

Next, preserve the observed long-hold route while giving each story input
enough time to reach a matching controller read. Continue exact-frame capture
through the first-person dungeon, then join the active map, party coordinates
and heading, tile consumer, and authenticated source bytes in the same cold
session. See the [capture runbook](../../theron/THERON_MAC_SDL_MEDNAFEN_LOCAL.md)
and [open Theron work](../../../TODO-theron.md#2026-12-03--bind-the-native-start-pose-to-retail-evidence).
