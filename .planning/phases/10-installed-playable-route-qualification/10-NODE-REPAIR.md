# Task 2 — Configured node repair

**Terminal disposition: ESCALATE. Remaining repair budget: 0.**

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
