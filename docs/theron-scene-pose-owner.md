# Theron scene pose ownership

The regional source reader authenticates the complete Track 02 image and
checks the caller, mapping, selector, pose decoder and party-store instruction
spans. Both the known BIN and ISO layouts are accepted. CPU addresses below
refer to the mapped code, and bank numbers are physical CD-RAM banks.

At $6E:C254 the caller loads X/Y from $B4/$B5 and calls $68:502F (JP)
or $68:5034 (US). The latter calls the coordinate lookup and jumps to
$68:5142 (JP) or $68:5147 (US). The lookup result $36/$37 selects a table
using bits 2–5 of the high byte. The low ten bits select a record using
the stride and address tables at $68:69E3 (JP) or $68:69B7 (US).
$44E7/$44ED maps the selected bank relative to $00. The adapter reads
the caller's live table and record views, returns $3A and the selected
MPR3, and applies the existing $C27A decoder. The supported record must
fit in mapped page 3. Unsupported types and missing or short views fail
without changing the output. The views can alias.

The source executes intervening calls and $C72F/$539D. The caller owns
those effects and the $C2AF gate before copying $B4/$B5 to $40/$41.
At $C48B the source calls $C14E before storing live $B4/$B5/$B0 to
$27EE/$27EF/$27F0. The subsequent $5104 (JP) or $5109 (US) returns the
high two bits of $37 in the low two bits for $27F1. This field is not
interpreted as a facing direction. The party projection requires the
post-call values and does not establish that the source reached $C48B.
No world state, live mapping, or bank bytes are changed by either helper.

The private JP cold trace observed $B4/$B5=$00/$00 before the lookup,
$74:75B7 with decoded position (2,3) and value zero, then $40/$41=(2,3)
and $27EE–$27F1=(2,3,0,3) at frame 4238. This does not establish a
general input trigger or prove that initial source banks remain unchanged.
The tests exercise the initial JP/US media as explicit live views and
check the observed JP values. The US projection uses its authenticated
regional code and tables, without asserting a matching live trace.
