# Theron scene projection arithmetic

The bounded helper executes the arithmetic body at JP $570D or US $570F
through RTS. It authenticates the complete original Track 02 image and the
instruction spans through the existing scene ground projection source reader.
The relevant multiply entry is $59B9/$59BB and divide is $5A74/$5A76.

The caller supplies the live MPR1 work RAM and binary arithmetic mode. The
helper updates the source-owned $0B/$0D/$11/$13/$14-$1F scratch and returns
A/X/Y. CPU stack, flags, mappings and timing remain caller-owned. A zero
divisor takes the source's early return and the caller's final LDA $0B
still applies. The projected dividend is shifted right twice, so it is
bounded to $3FFF and divisor scaling cannot wrap for nonzero divisors.

The independent test executes the authenticated instructions with a small
HuC6280 instruction reference, including TII, SAX and the arithmetic
branches. It compares all 8192 work RAM bytes and A/X/Y for 4096 controlled
input states per image. The states exercise arithmetic boundaries and
preserved scratch; they are not claimed as captured gameplay states.
Set the standard JP/US Track 02 media environment variables to run it.
Missing media skips the test. The helper does not execute the surrounding
scene scan, scratch-save trampoline or display operations.
