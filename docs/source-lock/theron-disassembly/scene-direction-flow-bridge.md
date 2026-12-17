# Direction flow and the D312 bridge

The opt-in flow reader authenticates both the existing direction flow and
the D312 bridge. The original flow entry retains its previous behavior.
The integrated entry binds the bridge to the flow's IRQ, zero and sub312
shadows. The caller initializes bridge_ram.c8, .ca and .db from live RAM.

Each $D2F9 starts a separate bridge invocation after refresh_begin.
External $D4EC/$D4FA, $D588/$D596 and $D479/$D487 calls remain
caller-owned. Supply the actual returned flags and publish all RAM writes
before resuming. When using an adapter on flow.bridge.live, publish it
with direction_bridge_publish before resuming. The page and $2923
argument must reflect the current mapping at the continuation boundary.

A post-search result exposes flow.bridge.live and .post for the existing
post-search owner. Complete its nested calls and publish their writes.
after_post is valid only after the entire $D312 call has returned.
The flow then finishes the suspended $D2F9 refresh and resumes display.
A second refresh may yield another external call.

The test supplies controlled external returns to verify scheduling and
binding against authentic source. It does not claim that those returns
occur in a live game.
