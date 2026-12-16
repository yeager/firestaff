# Theron US scene text payload

The US $6D:DB9F mode $82 route reads the packed five-bit stream
at $75:71D8 plus the shifted descriptor field. The existing US
bounds reader checks the regional instructions and authenticates
the entire BIN or ISO. The retained payload reader uses the same
decoder, including dictionary modes 29 and 30 and terminator 31.
The first three newlines, two skipped bytes and three four-byte
bounds retain the existing bounded acceptance rules.

The payload additionally retains the next 32 decoded bytes after
the bounds when they fit the 256-byte decoded buffer and are
nonzero seven-bit bytes. Failure to retain a tail does not
invalidate previously accepted bounds. The source's text consumer
and subsequent rendering are outside this projection.

The authenticated US image has eight supported bounds and tails
among the 17 projected type-2 records. The test checks independent
tail fingerprints, the existing bounds path, identity rejection,
gate inputs and initial-ground joins. It runs with either the US
BIN or its authenticated full ISO projection.

The caller supplies the initial world from the same US media and
the live gate and stage values. The join does not establish a
live scene trigger, mutated chains, or a graphics dispatch.
