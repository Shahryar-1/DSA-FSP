# Audit corrections and verification — 12 November 2026

The independent Modules 1–3 audit was reviewed against source and reproduced before changes. F01–F06 have focused code/configuration corrections. V01 now has current real HTTP and browser evidence. No DSA structure was replaced and no Module 4 dashboard was built.

## Corrections

| Finding | Change |
|---|---|
| F01: missing FIFO snapshot | Added `LinkedQueue::copyTo(int*, int, int&) const`, forwarded through `Lane::copyVehicleIds`. JSON adds `orderedVehicleIds` in exact front-to-rear order. Existing ID-sorted `vehicleIds` remains unchanged for schema-v1 compatibility. |
| F02: generation-ID admission | Vehicle records the first tick it reaches its current road end. Engine updates all travel timers before selecting blocked arrivals by earliest arrival tick, with ID as the deterministic tie-breaker. Earlier blocked vehicles on the same road cannot be passed, including by a later vehicle targeting another outgoing lane or its destination. Different roads merge by the same arrival/ID rule. |
| F03: CORS omitted on transport errors | A separate bounded pass validates the complete header block and exactly one allowed Origin before granting error-response CORS. It works even when Origin appears after a failing Content-Length. Duplicate, malformed and foreign origins are never reflected. |
| F04: inaccurate Allow | HTTP 405 now advertises GET/POST only when that route supports them, plus OPTIONS. |
| F05: obsolete debug profiles | Removed the placeholder attach profile and another user's C/C++ Runner paths. Retained only TrafficMind console and API profiles. GDB is currently missing from the configured location and PATH, so actual debugger execution remains unavailable. |
| F06: duplicated build setup | Application and full-suite VS Code tasks plus both Code Runner mappings now delegate to Build.ps1. Added `-Compiler`, `TRAFFICMIND_CXX`, a PATH fallback, `-OutputDirectory` and `-Run`. Editor tasks/IntelliSense share `C_Cpp.default.compilerPath`. Standalone class-test tasks retain their deliberate minimal source sets. |
| V01: current network/browser evidence | Extended real TCP suite passes. Browser fetch workflow passes at allowed origin; foreign-origin browser access is rejected. No browser security setting was disabled. |

The queue copy is O(q), does not allocate or mutate nodes, and checks capacity/null storage before writing. Failed calls set length=0 and leave output unchanged. Empty queues accept nullptr with capacity zero. Serializer uses a bounded raw array of 128 IDs. This is a snapshot buffer, not a replacement queue.

Arrival selection uses simple manual scans and a per-step attempted array, O(n²) at the existing n<=128 bound. Metadata stores one arrival timestamp per vehicle, reset on each new road. No second road queue or vehicle database is introduced. Same-road head-of-line blocking is intentional. This change addresses admission order, not full car-following physics or finite road capacity.

CORS cannot safely be granted when headers are incomplete or exceed the available bounded block such that a later duplicate Origin cannot be ruled out. Such early malformed/header-limit responses may still appear as browser network errors. For complete valid headers, the tested 400/411/413/415/408 responses are readable by the allowed frontend.

## Actual verification

Compiler: MSYS2 UCRT64 GCC 15.2.0. Normal builds use C++11, `-Wall -Wextra -Wpedantic -g -O0`, and Winsock linkage where required. Application and all three suites compiled without diagnostics into a separate clean output directory using an explicit compiler path. No existing build directory was deleted.

| Check | Observed result |
|---|---|
| Module 1 suite | 71 passed, 0 failed |
| Module 2 suite | 116 passed, 0 failed |
| Module 3 suite | 68 passed, 0 failed |
| Real TCP/HTTP suite | 49 passed, 0 failed |
| Allowed-origin browser | 15 passed, 0 failed, Chromium 157 |
| Foreign-origin browser | 1 passed: browser blocked fetch |
| Optional stress regression | 7 grouped checks passed: 80 mixed-load scenarios, 62,400 primary ticks, 14,400 replay ticks, 6,400 Dijkstra comparisons, 800 BFS traversals |
| Console --all | Executed successfully, exit 0 |
| Shared Code Runner build/run, input 0 | Compiled and console exited normally |
| Saved VS Code application task | Executed successfully outside sandbox, exit 0 |
| Editor configuration | JSON and Code Runner PowerShell syntax parsed successfully; stale profiles removed |
| Restriction scan | No prohibited container types/includes or STL algorithm headers in production layers |
| ASan/UBSan attempt | Link failed: installation lacks `-lasan` and `-lubsan`; no sanitizer runtime result |
| GDB attempt | Configured gdb.exe missing; not found on PATH or under the installed MSYS2 tree; F5 UI not verified |

There are 255 C++ assertions, 49 HTTP assertions and 16 browser assertions (320 total), with the larger stress workload reported separately. No failed normal test remains. Runtime scripts needed approved execution outside the sandbox for loopback access. A sandbox-only PowerShell authorization error also occurred when testing the editor task; the same task succeeded outside the sandbox without changing execution policy.

The browser used a test-only page served at `http://127.0.0.1:5500`, drove reset/create/emergency/start/tick/pause/manual-step/resume, read 413 and 415 JSON bodies, checked state and FIFO consistency, and reset afterward. A second page on port 5501 verified browser-enforced CORS rejection. Test-owned servers were shut down after testing. These fixtures do not implement a user-facing dashboard.

See [captured results](Audit_Fixes_Results.txt). Prior Module3_Verification.md and the independent audit remain historical records; their test counts and descriptions refer to pre-correction code.

## Files changed

- `dsa/LinkedQueue.h/.cpp`: const FIFO-copy accessor only; existing queue operations preserved.
- `engine/Lane.h/.cpp`: forwarding snapshot accessor.
- `engine/Vehicle.h/.cpp`: road-arrival tick metadata/accessor.
- `engine/TrafficEngine.cpp`: arrival ordering and timestamp invariant validation.
- `backend/StateSerializer.cpp`: additive ordered lane field.
- `backend/ApiServer.cpp`: validated error CORS and per-route Allow.
- `tests/TestLinkedQueue.cpp`, `tests/TestSerializer.cpp`, `tests/TestTrafficIntegration.cpp`, `tests/TestHttp.ps1`: regressions.
- `scripts/Build.ps1`, `.vscode/tasks.json`, `.vscode/settings.json`, `.vscode/c_cpp_properties.json`, `.vscode/launch.json`: shared build entry points and cleanup.
- README and current engine/backend/API/VS Code guides: updated contracts and limitations.

New files: `tests/TestStress.cpp`, `tests/BrowserSmoke.html`, `tests/BrowserSmokeServer.cjs`, this report and its captured-results text file. Browser harness uses built-in Node modules only; Node is not required to compile or run the C++ application.

## Reproduce

From the inner folder containing main.cpp:

```powershell
./scripts/Build.ps1 -Target All -Compiler 'C:/msys64/ucrt64/bin/g++.exe' -OutputDirectory build/clean
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
./build/clean/test_all.exe
./build/clean/test_engine_all.exe
./build/clean/test_backend_all.exe
./scripts/Build.ps1 -Target App
./tests/TestHttp.ps1
./scripts/Build.ps1 -Target Stress
./build/test_stress.exe
```

For browser verification, ensure ports 8080, 5500 and 5501 are unused, then run `node tests/BrowserSmokeServer.cjs`. Visit the two test origins, inspect their results, and visit `http://127.0.0.1:5500/shutdown` to stop the isolated service. It also stops after ten minutes. Result JSON files are saved in build/.

Use `orderedVehicleIds` for Module 4 lane rendering. Keep one sequential awaited tick loop and clear ID-based selections on reset. Backend behavior is now verified for this integration path; memory instrumentation and interactive F5 debugging remain environment-dependent work, not claimed successes.
