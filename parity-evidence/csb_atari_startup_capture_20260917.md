# CSB Atari ST original startup capture receipt

## Scope

This receipt records a private, emulator-owned original startup capture. It
contains no game image, firmware, screenshot, audio bytes, or local path. It
is not a Firestaff pixel-parity or gameplay claim.

## Source and session

- TOS 1.62 SHA-256:
  `220fc9b35fd99908db9f9075fb3d850bf196d25741405ac6fa062facbbbd1583`.
- CSB STX SHA-256:
  `d9aed23f7916d60dfef61c7b79bc3eb1995f8afbb6a6c8b7b4160ee12ada1025`.
- Hatari 2.4.1 ran a write-protected STE session with audio synchronisation
  enabled at 44100 Hz and a 100 ms host buffer.

## Private artifacts

The emulator wrote two PNG screenshots at 18 and 36 seconds after boot:

```text
18s  aa5db159cfa011d07f665b5f6e44d2fa9a8b759c4a950509c317f0f9be6caee5
36s  7dd601bbdfaba1f2278a9cde6ba47a0d4c6f208baa1b1529538212098515e53d
```

The same session recorded a private WAV stream:

```text
sha256 57eea0f0d79eafd4e0a54d19627098fdfd8835c913ce4336995c9c405cca3911
bytes  6374824
```

The capture tool reported a non-silent signal and zero Hatari emulation-sample
warnings. The screenshots and WAV remain private. They establish only a
reproducible original startup/audio capture channel; HUD, dungeon viewport,
door, DSA and gameplay parity still require their own authenticated routes.

## Entrance long-press transition

A second private run used the same verified TOS and STX inputs. A 1.5-second
pointer hold at original Entrance coordinate `(260,50)` was issued at 70
seconds after boot. Emulator screenshots were taken at 60 and 76 seconds:

```text
60s  7dd601bbdfaba1f2278a9cde6ba47a0d4c6f208baa1b1529538212098515e53d
76s  c2e935a38bfad0fa0c878c321ebcec3c06cd992a303c008f332301a46219a87f
```

The latter is a private original Prison/Resume state with a rendered corridor,
not an Entrance-screen or red-placeholder frame. Its same-session private WAV
has SHA-256 `2f4a4935ebdc8872a485da70792393d3843712f7d07bdb7f4f9968db3a93cea4`
and passed the non-silent/no-sample-warning gate. This proves only the
long-press transition; it is not yet a dungeon, HUD, door, DSA or full audio
parity claim.

## Resume hold result

A third private run repeated the Entrance hold and then held the apparent
Resume control at original coordinate `(270,82)` for six seconds. Screenshots
at 92 and 108 seconds were byte-identical:

```text
92s   8fada6df878bfb77fde0760daf0876f663a9fa9487fecb0f674246ace4c87ad0
108s  8fada6df878bfb77fde0760daf0876f663a9fa9487fecb0f674246ace4c87ad0
```

The session's private WAV passed the non-silent and zero-emulation-warning
checks. A longer primary-button hold therefore does not advance the original
Prison/Resume state. The next capture route must establish the original
control's input semantics rather than retrying the same pointer hold. These
artifacts remain private; this is a negative routing receipt, not a Firestaff
gameplay-parity claim.

## Paired Atari ST 2.1 English Entrance, 2026-12-19

An isolated Xvfb session paired Hatari 2.6.1 (STE, TOS 1.62) with
Firestaff at 682d7bd7e2 using the same authenticated ST 2.1 campaign.
Both captured the static Prison/Resume Entrance at 640x400, with no crop or
rescaling after capture. Private images remain outside Git.

- Hatari SHA-256 `5cd79c00946900baae52279b141b896b99ae353bf32fc1fff5f061bd57fc276f`
- Firestaff SHA-256 `d4ca46acbc4ba2db9c9a0e9c7fb7abb54d10b5663181baf6d23def04a2d0f2f2`
- Raw RGB matched 16,240 of 256,000 pixels. Mapping each Firestaff source
  color to its most frequent Hatari counterpart matched 255,960 pixels.
  The remaining 40 pixels lie near the pointer in the upper right.
- Hatari's [ST/STE RGB conversion](https://github.com/hatari/hatari/blob/v2.6.1/src/screen.c#L150-L165)
  expands ST channel levels to 0, 34, ..., 238. The CSB Atari presentation
  conversion now follows that mapping.

This pair covers the static Entrance only. Dungeon viewport, HUD and
interactive states remain unpaired.

A post-change Firestaff capture at 606b3ea069 matched 255,960 of 256,000
raw RGB pixels. Its SHA-256 is
`9ead7ccdfff06432c321d0aced6d0f769f1690ca683e092953c5a7431d8f3aa9`.
The 40 differences are in x=638–639, y=4–29 at the upper-right edge.
Their cause remains unconfirmed. The private image is retained outside Git.

## Static Entrance comparison, 2026-12-19

An isolated Xvfb session paired Hatari 2.6.1 (STE, TOS 1.62, sound at
44100 Hz with sound sync) with Firestaff using the same English CSB Atari
ST 2.1 game and utility disks. The game STX SHA-256 was
`aea724d663554e84393a77c45c010753c5bfb1a3a5a83d1264b5ef2af9aa5c6f`.
The tested Firestaff executable SHA-256 was
`c7107d466c8fe4140abccc09c3776f9fc2602054f2d09d7cf8969e14d7dd6fd9`.

The static Entrance screenshots were taken after 75 seconds. Hatari's
640x400 native screenshot consisted of exact 2x2 pixel blocks and was
reduced to 320x200 with nearest-neighbor sampling. Against the 320x200
Firestaff window, 63,917 of 64,000 RGB pixels matched exactly. All 83
differences lay within the original pointer bounds (251,51)-(260,66).
The private screenshot hashes were
`2f978e8596efde396930c64c4816667a6daaf9ab7a1675374d2567d60c94cb49`
and `bce3a9debcc9937842bc4c047d4380c9c717a20f86d68c33e7e352c09ade3bbc`.

The subsequent click did not produce matching states in the two programs,
so this run provides no credits or transition parity evidence. No screenshots,
firmware, or original media are included in this receipt.
