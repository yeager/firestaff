# Theron pit movement bypass

The authenticated JP Track 02 bytes at raw offset `0xA2B52` and US
Track 02 bytes at `0xA3482` contain the same movement gate. The JP
user-data projection at offset `0x8DB32` maps to logical `$C332`
under the overlay's `0x81800` source base. The following
`JMP $C3E3` targets the next tile dispatch at user-data offset
`0x8DBE3`, which starts with `CMP #$60`.

The original instructions at `$C332-$C344` are
`C9 40 D0 0E A5 AB D0 0A 8A 29 08 F0 05 8A 29 01 F0 03 4C E3 C3`.
The pit handler is reached for type `$40`, zero actor bypass value
`$AB`, active bit `$08` set and imaginary bit `$01` clear.
Other cases continue to the next dispatch. The party route starts
with the actor bypass value clear. The native movement path therefore
permits closed and imaginary source pits as ordinary squares, using
the current source-square overlay when present.

The active real-pit route remains gated. The landing, level handoff,
levitation and damage effects still require source-bound consumer
evidence. The regression checks authentic JP/US pit attributes and
an open-bit overlay on an authentic pit. It does not claim full
original-game pit parity.
