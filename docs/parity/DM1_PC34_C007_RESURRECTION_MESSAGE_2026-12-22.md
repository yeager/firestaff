# PC34 first resurrection message pixels

The original English DOS PC 3.4 C007 FOOD/WATER frame after CHANI's first
Hall resurrection was captured in DOSBox-X 2026.08.02 from the private retail
archive. Its raw 640×400 screenshot has SHA-256
`fb1444e5b1f2a4c2a9f30d6b5dadffe363f06d372b3a2f536fd206c37e7ca23f`.
It remains outside Git. The same 28-move Hall route, C127 portrait click,
C160 resurrection, and C007 name click were replayed in the current M11 app
against that archive. The app presented a 320×200 BMP at map 0 `(14,3,N)`
with one champion, C007 inventory open, and FOOD/WATER active.

ReDMCSB `REVIVE.C:F0282` lines 847–875 sends a linefeed, the champion name,
and ` RESURRECTED.` to the C015 message area for I34E. `DATA.C` line 423
selects color 7 for the first champion. `TEXT.C:F0053` uses six-pixel M653
text cells. The current upstream renderer publishes and draws this source
message. All 211 green message glyph pixels match the normalized original;
the entire C015 message area and movement hatch match pixel for pixel.

The current upstream app was built from `5e30b09534` with only the `firestaff`
target in `.codex-scratch/build-picst-current` (`-j1`). Its native CLI route
used `--boot-probe-frames 0`, an initial `wait:720`, a `wait:30` after each
movement key, and five-frame waits after C127, C160, and C007. This timing is
essential: the probe's frame count is also applied *after every input*, so
using `--boot-probe-frames 720` expires the 70-tick C015 message between C160
and C007. That stale-message capture differed by 455 pixels and lacked the
211 green glyph pixels; it is not the same transient state as the DOS frame.

With the fast route, the presented C007 frame differs by **229 of 64,000**
RGB pixels. Of these, 177 lie in the pointer region `(50,0)`–`(69,24)`;
the remaining 52 are confined to the FOOD and WATER bar tips at
`x=192..197,y=102..109` and `x=191..193,y=125..132`. No current source
change was needed for the message. An earlier isolated indexed-frame
comparison counted 4,982 differences; the current presented-frame result
supersedes that count for the upstream app.
