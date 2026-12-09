# Deferred items — Phase 20

## 20-06: host_audio_sink_contract exceeds its 10 s CTest TIMEOUT under heavy host load

On build/phase20-move (sanitizers ON) with host load 25 to 31 on 18 CPUs, the test passes when run
directly (`host_audio_sink_contract: PASS`, about 11 s user, 37 s wall) but ctest reports Timeout at
the limit set in CMakeLists.txt (`set_tests_properties(host_audio_sink_contract ... TIMEOUT 10)`).
The committed HEAD version of the test times out identically, so it predates plan 20-06. Out of scope
for 20-06; plan 20-07 (TIMEOUT rule) and 20-08 (check-time go/no-go) should re-measure on a quiet host
before relying on the sanitized time. Not fixed here.

## 20-07: review amendments (recorded in 20-LAUNCH-CHECK.md)

A: sh2_kernel_oracle and sh2_kernel_incomplete_control fail in canonical build/native and build/sanitize trees (runner path rule); fix in a later reviewed change before any canonical run. C: sh2_decode_oracle.build_path and cpu_classification_contract.check_runner accept wider paths than the fixed CMake argv. D: launch guard gaps (--opt=appkit_x, uppercase, os.fork, posix_spawn, subprocess.getoutput, runpy). E: sh2_decode_oracle default work dir resolves under the test cwd. F: the record must exist before sh2_kernel_oracle runs.
