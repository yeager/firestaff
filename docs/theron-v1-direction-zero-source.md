# Theron mode-zero direction update

The JP $D26B entry clears $2911, calls $44E7 with A=$03, and
branches on $290D. The mode-zero path at $D280 sets $2911=$50,
indexes $D616 with the upper nibble of $28B8, and either takes
the negative-entry reset at $D2EF or selects a pair of words
through $D626 and $D666. US equivalents are $D279, $D28E, $D624,
$D634, and $D674. The source reader verifies the full instruction
span and both table windows against authenticated regional media.

The low-byte ADC carry feeds the next ADC, including the Y-coordinate
and flag calculation. The second word starts with CLC. $2921 and
$2920 advance as in the source before the call to $D5C1 (US $D5CF). The
negative-entry route clears $2921, $2912 and $2920, and returns
without that call. The caller supplies live RAM and owns the
$D5C1/$D5CF continuation and $D2EA's subsequent $2927 increment.
The state field names use JP addresses where US shifts the shadows
by one byte. Decimal mode, bank mapping and the nonzero-$290D
branch remain caller-owned. No party movement or IRQ timing is inferred.

The optional test accepts FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_TRACK02_US_RAW,
and FIRESTAFF_THERON_TRACK02_US_ISO. It returns 77 without media.
