# Retained diagnostic qualification observations

These normalized reports preserve the actual fresh final-verifier native run and final-code sanitizer run reviewed at milestone close. Raw child output and private paths are omitted by the collector. Reports are observations on one named host, not reproducible-binary, hardware-accuracy, redistribution or public-release claims. The core source did not change after these runs; only documentation/workflow state changed.

Native reports were refreshed by the final verifier; public qualification.md contains the explicitly historical executor run. Built versus installed archive identities differ legitimately because the observed macOS install performs ranlib on its copy. Final verification records both sets. Regenerate local products with `./scripts/check.sh` or `./scripts/check.sh --sanitize`; new observations may have different generated archive metadata/elapsed time.
