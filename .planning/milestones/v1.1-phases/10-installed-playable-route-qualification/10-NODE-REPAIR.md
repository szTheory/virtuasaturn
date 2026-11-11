# Task 2 — Configured node repair

**Current disposition: PASS on second-renewal run 1; return to Task 2/3 execution. Two end-to-end diagnostic runs remain unused; no diagnostic repetition is needed.**

The exhausted original cycle below is retained unchanged as history.

The executor exhausted its auto-fix limit and stopped. This record invokes the separate, previously unconsumed `verification_failure_gate` / `node-repair.md` operator; it does not reset the task or auto-fix count. Configuration grants two repair attempts. Root confirmed using that existing budget under whole-milestone authority.

## Prior attempts (exhausted)

1. Correct JSON numeric truth validation; copied native failed and record was lost.
2. Retain actual failed record; diagnostic run observed `focus_release` after first policy.
3. Bounded other-key-window wait; compilation rejected an ARC variable crossed by cleanup jumps.
4. Scalar deadline correction; actual `focus_release` persisted. This exceeded the executor limit, so execution stopped.

## Diagnostic decision

Production `open` requires a visible window and first responder, but does not require the host window to become key. The focus assertion depends on an actual prior key state and actual resignation notification. The existing record does not expose host/other key status, held input or status text, so the precise failed predicate is unknown. No unrelated test/GUI process was found. These are source observations; initial key acquisition as the cause remains inference.

## Repair disposition

RETRY: Add bounded structured observations of actual host key acquisition, other-window transfer, held input and controlled status at the focus seam. First inspect a real observed failure/predicate before changing the notification test. Then, only if evidence supports it, acquire the actual native host key state before the existing held-input/resignation sequence and wait within the current bound for real native notifications. No direct clear, synthetic notification, reduced predicate or increased deadline is allowed.

Configured budget starts at **2 remaining**. Each post-disposition verification attempt decrements the budget on failure; preserve its exact result here. At zero, ESCALATE and stop dependent retries. No fresh agent renews the budget. The existing source, pending Task 2 work and failed records remain intact.

## Attempt 1 — structured diagnostic (failed; 1 remaining)

The focused four-test CTest selection ran in the main checkout. The installed
setup failed in 9.71 seconds with `focus_release`; dependent tests correctly did
not run. The actual copied Release integration recorded:

| Stage | App active | Host key | Other key | Host first responder | Held buttons | Focus-lost status |
| --- | --- | --- | --- | --- | --- | --- |
| Before hold | false | false | false | true | 0 | false |
| After hold | false | false | false | true | 52 | false |
| After transfer | false | false | false | true | 52 | false |

This observes that neither window acquired key status; the test had no prior
key state to resign. The production first-responder condition still held.
The diagnostic records contain only controlled state fields, without paths.

RETRY: Explicitly request native application activation and host key acquisition
before holding input, and require the actual key/first-responder precondition.
Then wait for the complete real focus-release predicate within the existing
quarter-second bound. Preserve notification-driven production behavior, grouped
negative controls and all existing resource limits. **1 remaining** before this
final verification; any failure consumes it and requires ESCALATE.

## Attempt 2 — real key precondition (failed; 0 remaining)

The same focused four-test CTest selection ran from the main checkout with
authorized macOS GUI access outside the sandbox. The copied Release integration
compiled, and the installed setup failed in 11.52 seconds. Its three dependent
tests did not run. The actual focus sequence for policy 0 was:

| Stage | App active | Host key | Other key | Held buttons | Focus-lost status |
| --- | --- | --- | --- | --- | --- |
| Before hold | true | true | false | 0 | false |
| Key acquired | true | true | false | 0 | false |
| After hold | true | true | false | 52 | false |
| After transfer | true | false | true | 0 | true |

The host remained first responder throughout. Actual native key resignation
therefore cleared held input and changed the production status through its real
notification path. This run supports that focused observation only: verification
subsequently failed at `sampled_buttons_counter`, after the first policy's 49
checkpoints. It does not establish Task 2 success or full policy invariance.
The observed difference between sandboxed and unsandboxed activation does not
independently establish why activation was unavailable in the first run.

Both attempts are preserved at `build/native/phase10-node-repair-1/` and
`build/native/phase10-node-repair-2/` (`appkit-evidence.json` and
`installed-consumer.json`). No further verification or corrective attempt was
made after the second failure. No passing fix commit was created. The integration
diagnostic/key-precondition changes remain pending with the existing Task 2 work;
the other four dirty implementation files were not edited by this repair.

ESCALATE: The configured diagnostic attempt established missing native key
acquisition; the final attempt observed correct real focus release but exposed
`sampled_buttons_counter`. The separate node-repair budget is exhausted.
Parent must preserve the stop and surface the failed condition and repair
history for a scope/budget decision before any dependent retry. Task 3 and final
canonical observations remain unstarted.

## Owner-renewed diagnostic cycle

The owner explicitly answered “yes” to two additional diagnostic repair attempts,
keeping deadlines and coverage unchanged, then continuing the authorized milestone
if verification passes. This renewal applies to the current Phase 10 Task 2
failure only; it does not reset earlier counts, create a perpetual retry budget,
or change project defaults.

RETRY: First record each failed predicate operand (guest previous-button word,
host held state, sample counter) together with requested, delivered and admitted
native input at the fixed guest boundary. Diagnose actual delivery before any
synchronization fix. Only apply a remedy supported by those observations; preserve
the real native responder/notification path and all semantic/raw/capture checks.

**Renewed attempts remaining: 0.** Record each verification outcome and decrement
on failure; at zero, preserve ESCALATE and stop dependent retries. Successful
repair resumes the existing Task 2/3 implementation, required reviews and final
milestone audit/closeout under the original whole-milestone delegation.

Preparation: bounded input tracing now records guest/host operands, requested
event identity, actual AppKit delivery and admitted input around guest boundaries.
The initial local build rejected a GNU omitted-middle conditional under `-Werror`;
the same preparation error was printed by a second build before correction.
An ordinary ternary corrected it and the diagnostic target now builds. No renewed
GUI verification has run. Parent disposition counts that preparation compiler
failure as renewed attempt 1: **one attempt remains**, without resetting or
narrowing the owner budget. These compiler checks ran in the main checkout.

Source diagnosis for the last attempt: `post()` queues at the end of the native
event queue, pumps for one millisecond, and previously returned without checking
that its event had been delivered. `through()` then lifts the fixed guest ceiling.
This leaves the plan's before-boundary native delivery precondition unestablished;
it is source evidence of a harness synchronization gap, not observation of the
runtime cause. The last attempt requires the exact posted event to be dequeued
and dispatched by NSApplication, then checks the production first responder and
held state before lifting the predetermined schedule ceiling. A bounded native
wait replaces the fixed delay; guest input timestamps, semantic/raw/capture
assertions, controls and outer resource deadlines remain unchanged. Runtime
operand/delivery tracing remains enabled. A failed build or runtime verification
consumes the final attempt and requires ESCALATE.

## Renewed attempt 2 — native acknowledgement (failed; 0 remaining)

The combined build and focused four-test CTest selection ran in the main checkout
with authorized native GUI access outside the sandbox. The build passed; installed
setup failed in 7.28 seconds and the three fixture dependents did not run. The
copied Release native child failed `input_responder_delivery` in 0.86 seconds,
before reaching the original sampled-button failure. Retained actual values:

| Stage | Policy/checkpoint | Guest tick/ceiling | Guest buttons | Held buttons | Sample counter | First responder | Last admitted tick/buttons |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Space requested (key 49, down, nonrepeat) | 0/1 | 393216/393216 | 0 | 0 | 13 | true | 0/0 |
| Acknowledgement deadline | 0/1 | 393216/393216 | 0 | 32 | 13 | true | 0/0 |

One event was requested; zero dequeued events matched its original object identity.
Actual held state nevertheless changed to 32. This exposes an invalid assumption
in the new diagnostic acknowledgement: native delivery can occur without the
explicit dequeue returning the identical event object. The records do not
distinguish event copying from dispatch through another AppKit run-loop path.
The source-level missing delivery precondition was real, but this attempted remedy
did not verify it correctly. **The original `sampled_buttons_counter` cause remains
unproven.** No guest/core/production file was modified, and no assertion or resource
deadline was removed or raised.

Snapshots: `build/native/phase10-owner-repair-1/compile-failure.md` and
`build/native/phase10-owner-repair-2/` (actual AppKit/installed records, CTest log and
exact attempted integration source). The native process was reaped, without a
timeout or collector error. The second directory preserves the failed source
identity reported by the copied installation.

ESCALATE: both renewed attempts are consumed. No additional source fix, build or
test follows this failure. There is no passing repair commit. The failed candidate
is retained uncommitted with the existing Task 2 implementation; reverting the
whole integration file would also discard earlier pending focus work and must
not be used as an indiscriminate rollback. Parent acts next to preserve this stop,
surface the evidence and obtain a new explicit decision before any dependent
repair or retry. Task 3 and final canonical observations remain unstarted.

## Second owner renewal — explicitly counted end-to-end runs

The owner explicitly approved three further end-to-end diagnostic runs, with
compile-only checks handled beforehand and existing deadlines/coverage unchanged.
The earlier exhausted cycles remain closed; no earlier failure is reclassified.
This budget applies to the current Phase 10 Task 2 repair only. Record each
end-to-end diagnostic run and its result; each failed diagnostic run consumes one
of these three. Compile-only preparation does not consume this new run budget,
but must be recorded and bounded rather than used for unrelated work.

RETRY: Replace NSEvent pointer identity as a receipt oracle with observed
production responder state and stable receipt fields through actual AppKit
dispatch, keeping the guest at its fixed ceiling until delivery is established.
Use the existing failing evidence (actual held state 0→32 despite zero identity
matches); retain requested/delivered/admitted event observations and both original
sampled-input operands. Do not infer the original cause from that oracle defect.
At zero remaining runs, stop dependent edits/builds/tests and ESCALATE. A passing
repair resumes the already authorized final qualification, reviews, audit and
local milestone closeout. No new default or perpetual retry budget is created.

**Second-renewal end-to-end diagnostic runs remaining: 3.**

Compile-only preparation: the integration-only NSApplication subclass observes
actual `sendEvent:` dispatch using key type/code, repeat flag, window and timestamp,
then calls the original superclass dispatch. Receipt requires that dispatch to
return and the production first responder/held state to match; unchanged-state
repeats still require a receipt. The fixed guest ceiling is retained. Requested
and observed stable fields plus both sampled-input operands remain in the bounded
trace. `cmake --build build/native --target appkit_host_integration` passed in the
main checkout before any new end-to-end run; no new run was consumed. The prior
sampled-button cause remains unproven. All deadlines and coverage are unchanged.

## Second-renewal run 1 — dispatch receipt (passed)

The focused four-test CTest selection passed in the main checkout with authorized
native GUI access outside the sandbox. Total CTest time was 21.65 seconds;
installed setup took 21.38 seconds, followed by actual copy-contract and both
fresh-report validators. The installed record reports 21.232142 seconds; the
native wrapper reports 5.696023 seconds and its successful copied Release child
3.742549 seconds. Consumer configuration is Release/NDEBUG; consumer and core
instrumentation are both false for this native run.

The actual child completed all 100 semantic/raw/capture observations and both
policies, with 270 requested events and 270 completed dispatch receipts. The
retained trace includes unchanged-state repeat receipt through the superclass
dispatch and production responder (key 124, repeat true, guest tick 1/ceiling
4096, faulted held state 0 before and after). Both policies observed real key
transfer: host key true and held 52 before transfer; host key false, other key
true, held 0 and focus-lost status true after transfer; host first responder
remained true. Policy/event invariance, reload/fault/close lifetime and every
existing native control passed with their original predicates and bounds.

This establishes the corrected receipt synchronization passes the actual copied
route. The earlier `sampled_buttons_counter` cause is still not independently
proven; that assertion is unchanged and passed throughout this run. No product,
core, game, rendering, deadline, or negative-control change was made by this
repair. The earlier focus activation/key-acquisition correction is preserved.

The exact passing integration source, installed/AppKit records, run identity,
CTest log and production captures are retained at
`build/native/phase10-second-renewal-1/`. One of the three approved end-to-end
runs was used and passed; two remain unused. The repair cycle closes on this
pass without another diagnostic run. Parent acts next: continue Task 2/3, then
the required final canonical pair and independent reviews under the existing
milestone authority. No owner action is needed; no final qualification is claimed
from this focused result alone. Earlier exhausted cycles remain closed.
