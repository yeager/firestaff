# Theron ground command execution

The bounded command owner connects the ground owner’s handler call to the
source inline command parser ($B02D JP, $B0B0 US). The media reader authenticates
Track 02 and the existing parser, handler and lookup source spans. The six
inline triples and $FF terminator are retained from the selected regional
media. The parser’s $47/$48 tests are evaluated against live RAM for each
triple, including changes made by earlier handlers. The selected handler
address is written to the source self-modifying JSR operand.

Enter with the live CPU bus, its RAM alias, and MPR5=$70 in binary arithmetic
mode. Supply the actual X at each parser boundary. A SCAN result advances
through the existing lookup bridge with a live bank view and MPR callback.
A DRAW result exposes the active simple or lookup renderer in the state;
execute it through the existing renderer and supply the actual return PC.
CONTINUE requires the live Y after drawing. RTS identifies the handler’s RTS
instruction. After executing that RTS, acknowledge the parser return PC with
commands_rts. EXTERNAL leaves execution at the reported source PC for the
caller to handle. DONE restores $01/$02 and supplies the continuation PC.

This projection does not emulate CPU stack operations, interrupts, elapsed
cycles, arbitrary handler bodies, or the renderer itself. The caller must
preserve the live bus, registers and mapping at each boundary. In particular,
a command list evaluated once using initial $47/$48 cannot replace this
execution when a handler changes those bytes.
