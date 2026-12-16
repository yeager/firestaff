# Theron palette selector inputs

The authenticated JP $68:4F6E and US $68:4F73 compare X with
zero-page $29. On change they map MPR3 to $00+$0C, store X in $29,
and load $2D/$2E from the mapped regional tables ($691D/$6921 JP,
$68F1/$68F5 US). The prefix ends before the rest of the routine
at $4F83 JP / $4F88 US. The caller owns X, the remainder and its
effects. The bounded prefix supports directions 0 through 3.
At JP $68:4128 and the corresponding US startup path, $29 is
initialized to $FF before this call.

At $6A:C1D7 the palette path reads $29 into X and tests the mapped
table at $693D,X JP / $6911,X US. The nonzero path reaches
$6A:C219 after other work. It sorts $20B1..$20B8 descending by
adjacent swaps. $B1 aliases $20B1 and is incremented once, then
the first four bytes are reduced with byte addition and three
logical right shifts into $B9. $C24F reads signed $2D84 JP /
$2D85 US. Negative values subtract the $C28C entry indexed by
their byte negation. Nonnegative values add the table entry at
min(value,13). Arithmetic wraps to eight bits. $C26C clamps the
result to 0..8, and $C276 reads $C283,Y. The existing base-index
helper consumes this Y and the live selector table.

The negative source branch has no table bound check. The helper
rejects magnitudes above 13, since the verified table spans only
$C28C..$C299. It does not execute the preceding nonzero path or
derive the live slot values or adjustment. Its caller supplies those
and the live offset table. Source $6D:D9FF JP / $6D:DA3A US
increments the pending counter after the 32-byte copy to $28BC.
Main display tests and clears the counter after queue initialization.
The helper does not schedule those operations or infer a frame.

SHA256 of original instruction/data spans, in mapped bank coordinates.

| Span | JP | US |
| --- | --- | --- |
| $68:4F6E JP / 4F73 US, 21 bytes | 224b15ce5beeff999f597f9e12f5c50334879e9cab7ff5c4eab02eada9e9f19c | df98092634f223c0313a36fec6fec8250506b16f2c4514ef6f2fb93c9dd1da66 |
| $6A:C219, 99 bytes | 4401d927ebfd3e64cb4ee6b07ef66fa415e3b5425647e0b18ad4f539560156fc | f288b06acf5d2e4f109a7333690513f5319132d5c5c601cba8a9fde743a77eb5 |
| $6A:C283, 9 bytes | 024c9d591d9aaae08dcee21e998a44952ffc71367d9fd65d55509dedf0879784 | same |
| $6A:C28C, 14 bytes | 880a02286aa9969a9d472198a99f35b81d76226d53f5ad744d9217ce1721c49e | same |

The focused test requires private authenticated Track 02 media and
skips when absent. Its bank views and input slots are controlled test
inputs. They do not establish live US bank contents or a gameplay
producer for the slot values.
