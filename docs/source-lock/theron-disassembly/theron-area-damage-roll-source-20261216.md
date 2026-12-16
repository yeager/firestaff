# Theron area damage roll

The candidate $D352 routine computes a pre-defense amount for each party
slot. The active pit branch at $C38B passes A=$14, X=$30, Y=$02 through the
bank trampoline with inline word $D352. This helper models only the amount
calculation. It does not publish a pit transition, apply damage, select a
target, or establish the runtime bank mapping.

At $D352 the routine stores the byte-sized base in $8A/$8B and copies it
to $B6/$B7. Zero returns before the loop. At $D36B–$D393 it copies the
base to $B4/$B5, shifts right three times, increments, subtracts that
value from the base, and doubles it. At $D39F it calls $462A with the
low byte of the doubled value. The latter advances the RNG and reduces
the result by repeated subtraction for a nonzero bound. $D3A4–$D3B7
adds the remainder to the lower bound and replaces a zero result with
one. Thus for nonzero base, q=(base>>3)+1 and the result is
max(1, base-q+(next_rng_byte % (2*q))).

For the pit's base 20, q=3 and the pre-defense range is 17–22. The
loop draws before calling $D1B8 at $D3C1, which separately checks
the slot and computes further attack effects. The number of later RNG
draws and the resulting HP loss are outside this helper's contract.

Authentic Track 02 source projections were checked against JP Rev. 1
MD5 `b7afb338ad31be1025b53f9aff12d73a` and US MD5
`f23601102138f87c33025877767ebf76`. Offsets below refer to the
MODE1/2048 user-data projection, with raw BIN file offsets in parentheses.
Each listed span is within one sector.

| Span | JP | US |
|---|---|---|
| $C38B, 13 bytes | `0x8db8b` (`0xa2bab`) | `0x8e38b` (`0xa34db`) |
| $D352, 125 bytes | `0x8eb52` (`0xa3dd2`) | `0x8f352` (`0xa4702`) |
| $462A / $4630, 20 bytes | `0x81e2a` (`0x951ca`) | `0x82630` (`0x95b00`) |

SHA-256 of the $D352 spans is
`d7fe17ff6a59498ec6316e3b249c34cb4b564c22f42fd8b81bcf3ca64f9db506`
for JP and
`c0139582eecc96ffc1cde4d789e53e94d2a1dba4b65d80fcc0b5d8d1c784b890`
for US. The corresponding entry bytes begin
`85 8A 64 8B 20 3A 45 08` and
`85 8A 64 8B 20 40 45 08`.
The helper uses the existing source RNG implementation. Live bank
selection and actual gameplay scheduling remain separate evidence.
