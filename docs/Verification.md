# Verification report

Date: 2026-11-09 (Asia/Karachi).
Toolchain: GCC g++ from C:/msys64/ucrt64/bin/g++.exe.

## Compilation

All ordinary builds completed with exit code 0 using C++11, -Wall, -Wextra, -Wpedantic and debug symbols. No compiler warnings were emitted:

- Independent LinkedQueue test.
- Independent EmergencyPriorityQueue test.
- Independent TrafficActionStack test.
- Independent VehicleHashTable test.
- Independent RoadGraph test, linked with LinkedQueue.
- Complete test suite with TRAFFICMIND_ALL_TESTS.
- Console menu application with separate demonstration source.

## Actual runtime results

| Executable | Observed status |
|---|---|
| test_queue | Windows Application Control blocked launch; checks not executed |
| test_heap | PASS: 14 checks passed, 0 failed, exit 0 |
| test_stack | Windows Application Control blocked launch; checks not executed |
| test_hash | Windows Application Control blocked launch; checks not executed |
| test_graph | PASS: 21 checks passed, 0 failed, exit 0 |
| test_all | Windows Application Control blocked launch; checks not executed |
| trafficmind --all | Windows Application Control blocked launch; no demonstration output produced |

See RuntimeAttempts.txt for actual captured output and errors. There were 35 executed checks and zero observed failed checks. Blocked programs are unverified, not passed. Graph execution exercises the queue internally, but does not substitute for its independent tests.

Windows reported: "An Application Control policy has blocked this file". No policy changes or alternate execution loaders were used. The phase requirement to execute all tests could not be fulfilled; implementation and compilation continued with this limitation explicitly recorded. Full Module 1 acceptance remains pending execution of the blocked tests and demonstration on a policy-approved environment.

## Sanitizers and memory review

See SanitizerAttempt.txt for the actual sanitizer compiler result. The runtime availability query did not resolve libasan/libubsan library filenames. No claim of sanitizer-clean execution is made. Node deletion, array deletion, final-element pointer resets, clear/reuse and disabled copying were reviewed in source. Manual review does not replace runtime memory instrumentation.

## Restriction audit

Source searches found no prohibited std container/algorithm uses or template declarations. All five classes have separate .h/.cpp files and deleted copying. All headers use #ifndef/#define/#endif guards. Only shared plain enums/structs live in VehicleData.h. Debug displays are explicit; ordinary operations do not print. No simulation, server, API or frontend was added.

## Demonstration output

Actual demonstration output is unavailable because launching the executable was blocked. The following integration excerpt is EXPECTED FROM SOURCE, NOT OBSERVED RUNTIME OUTPUT:

```text
=== TrafficMind Module 1 integration ===
Lane A
Queue front -> rear: 101 102
Lane B
Queue front -> rear: 103
Found vehicle ID=102 type=ambulance
Shortest route: 0 2 1 3 4 5 | cost=9
Highest emergency ID=102 priority=3
Most recent action ID=3 vehicle=102
Summary: intersections=6 vehicles=5 queued=3 pending emergencies=1 actions=3
```

Use the exact commands in README.md where execution is permitted to establish remaining results and capture actual output. This project is not yet fully runtime verified.
