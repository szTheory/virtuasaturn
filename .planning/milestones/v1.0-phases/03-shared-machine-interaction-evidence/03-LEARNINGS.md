# Phase3 Learnings

## Decisions
### Keep synthetic machine profiles distinct
Preserve single-CPU instruction-attempt ticks while shared profile uses bounded timestamps with separate CPU/SCU counters. A fixed priority table is model policy, never hardware arbitration evidence.
### Stage configuration, observe real guest data
Typed SCU admission contains only addresses/count/time; common scheduler reads source bytes produced by guest code and guest reads the destination. Source/time interventions demonstrate causality.

## Lessons
### Read architectural context around manual pseudocode
Renesas PC-relative MOV.L uses the second following instruction as PC; stored current-instruction address therefore needs A+4 before alignment. Keep independent literal cases at both alignments. Interrupt resume remains unqualified until SLEEP/exception semantics are reconciled.
### Fail closed while retaining observations
A host control assertion must not erase earlier runs/attempts. Own mutable bounded report state before work and publish normalized failure with prior evidence.
### Omit untrusted raw output from shareable evidence
Token redaction cannot reliably identify paths containing spaces/quotes. Publish omission markers, captured-byte counts/hashes and normalized outcomes; conservatively validate structured strings with exact public allowlists. Real child privacy cases remain retained.
### Validate workflow syntax before costly phase work
Run the canonical user-story validator before planning MVP phases; missing “to” was a wording-only guard failure, not a new scope decision. Prepare explicit Current Plan/Total Plans markers before executor dispatch because initial generated state otherwise defeats state.advance-plan.

## Patterns
### Review stable slices while separate files evolve
Read-only core/C reviews overlap fixture/host work; preserve exact identities and re-review only changed repairs. Final combined checks and goal verifier remain mandatory.

## Surprises
### Matching memory words do not establish completion
A preloaded-results guest can fault with every expected word already present. JSON success and process exit now share the full observed completion/time/work predicate; actual adversarial guest control is retained.
