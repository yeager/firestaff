# Cold startup seed entry

The bounded seed entry projects the game instructions after the $4031
call reaches the first timer load. JP calls $464A and US calls $4650.
Both execute LDA $28B7, ASL A, ADC #$42, STA $28B9, LDA $28B7,
ADC #$64, EOR #$4D, STA $28BA, STA $28BB, RTS. At $4034 the caller
clears $DB and at $4036 clears $2E09 (JP) or $2E0A (US), then calls
$4190 at $4039.

The first projection stops before the second timer load at $4653
(JP) or $4659 (US). The caller must deliver any intervening interrupts
and restore the interrupted CPU registers and status. The second
projection reads the current timer and enters $4190 through the
existing startup wait coordinator. It preserves the binary ADC carry
and models the accumulator and status flags. Decimal and transfer
modes are rejected.

The authenticated startup source reader checks the regional $4031 and
seed instruction spans against original Track 02. The wait source
reader checks the wait and timer-increment instructions. The caller
owns CPU interrupt arbitration, stack, timing, the $4031 call and the
live source RAM. This helper does not establish a hardware clock or
execute the body of $4190. It is not a host launch trigger.

The regional cold schedules can resume the same embedded startup owner at
$4190 without repeating the seed stores. The IRQ integration test drives
the modeled display clock, CPU arbitration and pad handler with explicit
caller-owned hardware inputs. It does not establish host CPU timing.

The [startup prefix](../include/theron_v1_scene_start_prefix.h) projects
the five live RAM writes through $41A6 and stops before the banked BAT call.
The caller owns the mapped bus and interrupt delivery between instructions.
