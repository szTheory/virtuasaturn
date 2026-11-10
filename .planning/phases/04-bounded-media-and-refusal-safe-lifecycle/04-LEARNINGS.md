# Phase4 Learnings

## Decisions
### Native media proof without a pretend guest device
Actual copied descriptor/request/result bytes validate a reusable host seam. It neither creates guest CD visibility nor stalls CPUs. Authored2048-byte block policy is separate from Saturn formats, CD command timing or boot.
### Separate mounted identity from request lifetime
Reset/load preserve mount/counters but clear pending/ready work. Mount generation and nonrewinding instance-local tickets prevent stale response alias; existing wrapping reset metadata is not a ticket.

## Lessons
### Validate every candidate before capacity classification
An early aggregate-cap check hid a later malformed track. Genuine RED expansion caught the precedence and complete preflight was repaired before commit.
### State output-storage preconditions precisely
Two writable outputs cannot simultaneously hold independent values when overlapped. The new media_read API explicitly requires disjoint payload and out_size storage; valid-call byte/suffix/size tests remain meaningful, no prose-only test was invented.
### Refuse unsupported persistence without inspecting content
Separate backup import/export and snapshot capture/restore return unsupported after pointer validation, without touching content, sizes or machine state—even at SIZE_MAX extents. Peer continuation checks include pending/ready media and future input/SCU.
### Normalize state positions atomically
Installed transition/state writers can leave stale duplicate plan-position fields. Remove all old position/total lines within Current Position before adding a single consistent set for the next executor; preserve the rest of state.

## Patterns
### Use public peers and private limit evidence honestly
Matched live peers expose hidden refusal mutation. The private include-core seam covers unreachable counter exhaustion and is explicitly not public-path evidence. Preserve both forms through installed qualification where applicable.
