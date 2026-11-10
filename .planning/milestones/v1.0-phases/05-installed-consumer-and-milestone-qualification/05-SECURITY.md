---
phase: "05"
slug: installed-consumer-and-milestone-qualification
status: verified
threats_open: 0
asvs_level: 1
register_authored_at_plan_time: true
created: 2026-11-10
---
# Phase5 Security Verification

Trust boundaries are ambient package discovery into the installed consumer, child output/processes into evidence, and the existing serialized valid-handle C storage contract. The native API is not a sandbox.

| Threat | Severity | Mitigation evidence | Disposition | Status |
|---|---|---|---|---|
| T-05-01 | high | tests/installed/CMakeLists.txt NO_DEFAULT_PATH/registries disabled; tests/installed_consumer.py moves prefix, inspects imports/build inputs, separately hides config/archive/header and requires fresh-build failure | mitigate | closed |
| T-05-02 | medium | tests/installed/consumer.c independent literal values plus stop/time/work predicates; real wrong-expectation invocation must fail | mitigate | closed |
| T-05-03 | medium | installed_consumer.py ten-second children/forty-second overall; check.py sixty-second remaining budget; reused interaction_record.py caps, process-group termination/reaping; owned temp cleanup | mitigate | closed |
| T-05-04 | high | Raw child streams and exceptions omitted from reports, normalized stages/byte counts/SHA only; actual private-output, failed/missing-child controls | mitigate | closed |
| T-05-05 | medium | CMake target exports sanitizer final-link usage requirement; actual imported options and link checked; native clean; no consumer compensation; ambient compile instrumentation explicitly unqualified | mitigate | closed |
| T-05-06 | medium | Installed real media/persistence/refusal sentinels, copied inputs and peer continuation; existing documented valid storage/handle preconditions retained | mitigate | closed |
| T-05-SC | high | No package installation, fetched content, new dependency or copied third-party implementation; original embedded diagnostic literals | mitigate | closed |

No accepted risks. All seven plan-authored mitigations are found in source, the exact-blob independent package review is clean, and final native/sanitizer reports pass the complete proof/control path. Installed secure-phase authored-register/all-closed/ASVS1 short-circuit applies; no duplicate auditor is needed. This establishes bounded diagnostic/package evidence, not isolation, hardware accuracy, rights or publication authority.
