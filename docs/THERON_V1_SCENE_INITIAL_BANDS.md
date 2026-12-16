# Theron initial scene bands

The bounded native sequence combines the initial canvas, the $C807 stage
commit, and the initial and conditional neighbor bands of $C710. Its
inputs include the source-owned bounds and visibility bytes. Mutable
record flags are supplied separately from the retained initial values.

The sequence preflights a device copy with its write observer disabled.
On valid input it repeats the operations on the live device in source
order. It does not derive the live flags, run the later $C81E/$C85D
calls, or publish a complete frame.
