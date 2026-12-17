# Host line and audio clock bridge

The bridge borrows the host line clock and ADPCM scheduler. The caller
establishes their common time origin and owns their lifetimes. Master
ticks actually consumed by the line clock are passed to the audio
scheduler, including at a frame wrap or a failed line callback.

Before invoking the line owner, the bridge checks a copy of the audio
scheduler against the entire requested interval. A full queue or
arithmetic overflow rejects the request without advancing either owner.
This conservative check can reject an interval that would have wrapped
early. Drain the queue or submit a shorter interval. On FRAME, begin the
next display frame and resubmit the unconsumed ticks. On FAILED, the line
owner may have made partial progress. The bridge accounts the consumed
ticks and then requires both owners to be rebuilt.

Audio accounting occurs after the line call returns. Callbacks cannot
advance, dispatch or mutate the borrowed audio owner, and cannot
reenter the bridge. Split intervals at actual audio dispatch boundaries.
This is line-level host scheduling with host-frame audio quantization.
It does not establish subline CPU, BIOS, DMA or ADPCM interrupt timing,
and it does not deliver PCM to SDL. The caller drains and delivers the
mixed frames separately. No wall clock is consulted.

The focused test exercises frame wrap, partial failure, reentry,
backpressure, and exact rational tick accounting.
