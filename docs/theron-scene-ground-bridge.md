# Ground entry bridge

$5678 JP / $567A US maps $00+$0C into MPR3, loads X from $29,
loads A from $6931,X JP / $6905,X US, then sets X=$1E and calls
$5764/$5766. The $453A/$4540 trampoline reads the inline $06 count,
saves $20BB downward for six bytes, and resumes after the count.
It preserves the incoming A via $D8 and Y via $D9 and leaves X
untouched. The next instruction stores A in $BB. The outer return
through $4578 (regional address adjusted) restores $B6..$BB.
The arithmetic callees do not write $BB, so the comparison uses
the sampled byte for this particular entry. This is a scratch-frame
trampoline, not a call to a bank-$06 address $BB85.

The bridge takes the live selector fields and a stable bank view,
then invokes the existing bounded projection with that sample as
the threshold. The resulting setup enters $568D/$568F. The caller
must establish the actual $29/$2D/$2E, $42/$43, tile route and
bank base, and provide binary arithmetic. It owns the stack,
trampoline self-modification, $D4/$D5/$D6/$D8/$D9, arithmetic
scratch, interrupt scheduling and subsequent scan. The result does
not represent a complete CPU or RAM execution. No cold trace
has established execution of this entry.

The optional test uses authenticated JP/US BIN/ISO through
FIRESTAFF_THERON_TRACK02_JP_RAW, FIRESTAFF_THERON_TRACK02_JP_ISO,
FIRESTAFF_THERON_TRACK02_RAW and FIRESTAFF_THERON_TRACK02_US_ISO.
It returns 77 with no media. Controlled live table values exercise
the comparison and compare the bridge with the underlying projection.
