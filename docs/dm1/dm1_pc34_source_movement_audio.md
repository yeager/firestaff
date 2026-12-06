# English DOS PC34 source movement audio

A creature-movement observation previously played a generic full-volume sound
in M11. It had no source-map field, bypassed F0064's distance/priority checks,
and could replace the last observed portal BUZZ14 with an off-party Worm31.
The ordinary movement observation remains available, but a bound sound owner
now receives the request at its source boundary and marks that observation as
already handled. Other editions and unbound engine controls retain their paths.

## Source contract and ownership

ReDMCSB `MOVESENS.C` F0267:799–807,847–853,869–873 orders departure floor
receipts, movement C01 at the actual destination, then destination floor
receipts. `SOUND.C` F0064:1524–1526 rejects off-map C01 before reading a row;
1564–1578 keeps the inclusive SoftDistance endpoint and signed volume;
1634–1640 selects a louder request, or higher priority at equal volume, keeping
an exact tie. C00 is immediate and does not clear pending C01.
`GAMELOOP.C`:114–115 flushes F0065 before F0320 damage and GameTime increment.

M11 binds the owner only for a DM1 source kind with the admitted English
PC34 graphics identity `fa6b1aa29e191418713bf2cda93d962e`. It uses the actual
`&state->world`, request-time listener snapshots and its own pending state.
It does not infer a platform from HUD artwork, use a global borrowed World or
serialize audio ownership. Init, Shutdown and World adoption clear this owner.
The internal RuntimeContext grows from 40 to 48 bytes on the verified 64-bit
cohort; all users must be rebuilt. `World=105440`, `Dungeon=680` and `TickResult=1316`
remain unchanged. Existing M11 state offsets are preserved by tail fields.

Off-party movement first runs in a private transaction. Sound requests are
captured there and delivered with the live World only after physical/raw/world
commit. Rejected staging attempts cannot emit frontend audio. The temporary
bound is the movement-chain limit plus the floor-receipt bound plus one movement
request, independently of the 64-entry observation buffer. An admitted callback
must accept valid requests even when host audio is unavailable; callback failure
after publication is not a general rollback promise. A missing request callback
is rejected before staging commit.

Normal M11 party movement already issues portal C00 directly from each native
pipeline hop before floor effects. That path is retained, independently of the
pending C01 owner. Remaining generic producers and M10 map-entry observations
are separate source-order coverage gaps, not evidence of full sound parity.

## Source PCM transport

`IO.C` F0709:3832–3842 calls F0060 with volume and 6000 Hz; F0060:3787–3812
skips the two-byte big-endian sample-count prefix. `IBMIO.C` F8122:2055+
dispatches Sound Blaster to F8120. F8120:1970–1976 converts the unsigned sample
to signed eight-bit, arithmetic-shifts by `3-volume`, then adds 128.

The resident SND3 decoder checks the complete table envelope and selected
payload bounds. Attenuation implements negative floor division without signed
shift/narrowing ambiguity, including source volume −1. It runs **before** host
interpolation from 6000 to 22050 Hz. Samples remain in bounded RAM; SDL copies
the queued temporary buffer before it is freed. No game-data extraction or
sound disk cache is introduced, and missing source samples get no generated
marker. Explicit sound packs retain the existing replacement/original cache;
normalized host WAV samples receive source gain without a byte-parity claim.

This is the Sound Blaster byte path, not PC speaker, Tandy or Adlib emulation.
Host interpolation/queuing does not establish hardware interrupt timing,
replacement cadence, filtering or physical audible parity.

## Verification

Current public-source cohort (2026-12-06):

- Release and strict ASan/UBSan: 19 selected registered tests pass in each; the optional original-media gate
  is explicitly skipped on the media-free build host. The same gate passes
  locally against original PC34 data: 35 resident payloads and 175 independently
  derived source-byte hashes, plus rendered sample counts/endpoints/bounds.
- Pure PCM tests exhaust 1,280 byte/volume combinations using an independent
  unsigned-bit/sign-extension SAR oracle, with bounds and negative-rounding
  controls. SDL dummy tests queue all five volumes and preserve explicit packs.
- The real M11 public idle boundary installs the owner; tests cover pending,
  immediate, snapshots after transition, foreign World rejection, damage/clock
  ordering, no generic movement replay, and Init/Shutdown reset.
- F0209/F0267/F0276 tests retain physical/raw/timeline/RNG checks for normal,
  full-queue and C14 cases. An invalid owner cannot commit a staged move.
  A 65-audible-teleporter fixture delivers 66 ordered live-owner callbacks after
  actual commit, exceeding the old observation-sized capture limit.
- A wider selection of 80 registered audio, movement, sensor and source-frame
  checks has no failures in either cohort: 79 pass and one viewport-data branch
  skips. These overlap the focused selection and are not additive test counts.
  Three ReDMCSB source-reference audits pass locally with the configured
  operator checkout; the build host has no configured ReDMCSB checkout or PC34 game media.
- Restoring the previous 64-entry capture bound in a same-API control makes
  the valid 65-hop case fail before publication, leaving requests=0, the original
  RNG and the source group owner intact. Protected library hashes match.
- DEFS.H M029/M033 uses eight map-index bits, independently of five-bit X/Y.
  Request controls accept map metadata 32 and 255, while rejecting 256.

The earlier unpublished native Ng/Ne overlay, coherent M11/Context callers and
unchanged v12 real-input controller produce byte-identical 4,883-line Release
and strict ASan/UBSan logs without sanitizer diagnostics. TP50 passes at
command tick 28790 / post tick 28791 with `sourceAudible=1`, `audioDelta=1`, `lastSound=14`, followed
by six more passing portal receipts. The original Bow, Mirror, Blue Gem and Gold Coin
(icons 49, 134, 129 and 127) survive the real store/pit return. Both overall runs still
exit 1 at T29515, map 4 `(9,17,N)`, HP53/93/49: a live Swamp Slime 41 at `(10,16)`
blocks the approach before door 60. door 60 and map 5 are not reached.

The first 1,221 lines match the old v12 log exactly; ignoring only the explicit
logical audioEvents counter, 4,704 prefix lines match until the old portal gate.
The counter now includes source-owned movement playback. This private campaign
is not the public campaign controller or a finished game. Original media,
executables and source hashes match before/after their scoped runs. Original
media was never uploaded to the build host.
