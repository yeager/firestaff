# Theron visibility walk

The bounded walk joins the $C861 handle decision, the $C87B descriptor
resolution and the $C8C0 record continuation. It stops at $C8CC or
before the $45DD trampoline. A caller-selected step budget yields the
next handle without executing a further decision.

The caller supplies stable live bank views and the current masks and
registers. The returned MPR3 value describes the last mapping performed
within the walk. The caller retains CPU timing, earlier mappings and
other scratch state when resuming. No drawing or native frame publication
is performed here.

The regional tests use authenticated JP and US media. They check the
observed $0401 → $0C05 → $FFFE chain and compare descriptor routes
against the separate source projection. Cold live type-$0E execution
remains unobserved.
