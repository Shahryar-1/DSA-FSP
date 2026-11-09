# Module 2 verification and delivery report

Date: 2026-11-09 (Asia/Karachi). Compiler: MSYS2 UCRT64 GCC 16.1.0. Debugger availability: GDB 17.2.

Module 2 is implemented and build-integrated. Full runtime acceptance remains incomplete because Windows Application Control blocked most generated executables. The integration tests did execute: 18 passed, 0 failed, exit code 0. No blocked test is counted as passed.

## Build evidence

All 15 ordinary targets below compiled and linked successfully, with no compiler diagnostic output. Flags included C++11, -Wall, -Wextra, -Wpedantic and -g; VS Code tasks also use -O0.

| Target | Compiler exit |
|---|---|
| TrafficMind: build | 0 |
| TrafficMind: build test vehicle | 0 |
| TrafficMind: build test lane | 0 |
| TrafficMind: build test signal | 0 |
| TrafficMind: build test emergency | 0 |
| TrafficMind: build test intersection | 0 |
| TrafficMind: build test engine | 0 |
| TrafficMind: build test integration | 0 |
| TrafficMind: build tests Module 1 | 0 |
| TrafficMind: build tests Module 2 | 0 |
| test_queue | 0 |
| test_heap | 0 |
| test_stack | 0 |
| test_hash | 0 |
| test_graph | 0 |

The application and newly added test/suite tasks were read back from the actual tasks.json and executed with workspaceFolder resolved to this workspace. The five independent original Module 1 tests were also rebuilt from their actual sources. See Module2_BuildResults.json for exact captured compiler results.

## Actual execution results

| Target | Observed result |
|---|---|
| test_vehicle | LAUNCH BLOCKED: checks/output not executed |
| test_lane | LAUNCH BLOCKED: checks/output not executed |
| test_signal | LAUNCH BLOCKED: checks/output not executed |
| test_emergency | LAUNCH BLOCKED: checks/output not executed |
| test_intersection | LAUNCH BLOCKED: checks/output not executed |
| test_engine | LAUNCH BLOCKED: checks/output not executed |
| test_integration | PASS: 18 checks, 0 failed, exit 0 |
| test_engine_all | LAUNCH BLOCKED: checks/output not executed |
| test_all | LAUNCH BLOCKED: checks/output not executed |
| trafficmind --simulation | LAUNCH BLOCKED: checks/output not executed |
| trafficmind --all | LAUNCH BLOCKED: checks/output not executed |
| test_queue | LAUNCH BLOCKED: checks/output not executed |
| test_heap | LAUNCH BLOCKED: checks/output not executed |
| test_stack | LAUNCH BLOCKED: checks/output not executed |
| test_hash | LAUNCH BLOCKED: checks/output not executed |
| test_graph | LAUNCH BLOCKED: checks/output not executed |

See Module2_RuntimeResults.json for complete captured output and launch errors. The successful integration run checks FIFO passage ahead of an ambulance, active request tracking, priority release, yellow/all-red timing, restoration, ambulance/fire-truck priority, intermediate emergency registration, adaptive durations, hash waiting-time updates, 24 mixed trips, conservation at every tick and deterministic repeated scripts.

The blocked launches reported: "An Application Control policy has blocked this file". No alternate execution loader or policy change was used. Individual vehicle, lane, signal, emergency, engine, and full-suite verification remains pending. Although integration exercises those production classes, it does not substitute for every independent boundary test. The phase-by-phase requested runtime checks were attempted but could not all run; compilation continued with this restriction explicitly reported.

## Actual integration-test output

```text
PASS: one request registered despite repeated generation scans
PASS: normal vehicle ahead of ambulance departs first
PASS: ambulance tracked active while FIFO traffic clears
PASS: second FIFO vehicle also stays ahead of ambulance
PASS: ambulance departs and releases priority
PASS: normal scheduling restored through yellow
PASS: all trips including ambulance reach destinations
PASS: new emergency cannot switch directly between green movements
PASS: preemption second yellow tick
PASS: preemption all-red tick
PASS: preemption grants passage after clearance
PASS: ambulance before fire truck pending priority
PASS: fire truck eventually served after ambulance
PASS: emergency re-registers at intermediate intersection without stale tickets
PASS: heavy queue receives capped adaptive green
PASS: remaining queued vehicles update authoritative waiting records
PASS: 24 mixed vehicles conserve state at every tick across four intersections
PASS: identical scripts reproduce final records and action counts
Results: 18 passed, 0 failed
```

## Demonstration output

Both trafficmind --simulation and trafficmind --all were attempted and blocked. No actual console demonstration output is available. The following excerpt is EXPECTED FROM SOURCE, NOT OBSERVED RUNTIME OUTPUT:

```text
SCENARIO 2 - HEAVY CONGESTION
Simulation Tick: 0 | generated=18 waiting=18 travelling=0 blocked=0 completed=0
Intersection 0: occupancy=90%, congestion=HIGH
Adaptive green duration granted: 12 ticks
```

This abbreviated excerpt explains the intended arithmetic; exact formatting and complete scenario output come from demo/TrafficSimulationDemo.cpp when execution is permitted.

## Sanitizers and audit

The sanitizer build was attempted with address and undefined-behavior sanitizers. Linking failed because this GCC installation lacks -lasan and -lubsan runtime libraries. Module2_SanitizerAttempt.txt records the actual linker output. No sanitizer-clean result is claimed.

The final static audit verified all application/test task source paths, 14 application sources with no tests included, matching Code Runner sources, valid Code Runner PowerShell syntax, valid VS Code JSON, header guards on every header, and no prohibited STL container/algorithm uses or template declarations in C++ sources. There are six engine class implementations and eight engine headers (including two plain configuration/model headers).

## Created files

- engine/EngineConfig.h; engine/Road.h.
- engine/Vehicle.h and engine/Vehicle.cpp.
- engine/Lane.h and engine/Lane.cpp.
- engine/Intersection.h and engine/Intersection.cpp.
- engine/SignalController.h and engine/SignalController.cpp.
- engine/EmergencyManager.h and engine/EmergencyManager.cpp.
- engine/TrafficEngine.h and engine/TrafficEngine.cpp.
- demo/TrafficSimulationDemo.h and demo/TrafficSimulationDemo.cpp.
- tests/TestVehicle.cpp; tests/TestLane.cpp; tests/TestIntersection.cpp.
- tests/TestSignalController.cpp; tests/TestEmergencyManager.cpp.
- tests/TestTrafficEngine.cpp; tests/TestTrafficIntegration.cpp; tests/TestEngineAll.cpp.
- docs/Module2_TrafficEngine_Explanation.md; docs/Module2_Verification.md.
- docs/Module2_BuildResults.json; docs/Module2_RuntimeResults.json; docs/Module2_SanitizerAttempt.txt.

## Modified files

- dsa/LinkedQueue.h and dsa/LinkedQueue.cpp: added only the backward-compatible read-only contains method.
- main.cpp: preserved options 1..6, added option 7 and --simulation, and included Module 2 in --all.
- .vscode/tasks.json: extended application sources and added separate test builds/runs.
- .vscode/settings.json: extended the complete-application Code Runner command.
- .vscode/launch.json: moved the existing TrafficMind debug profile first, retaining other profiles.
- .vscode/c_cpp_properties.json: aligned IntelliSense with UCRT64 g++ and C++11.
- README.md and docs/VSCode_Setup.md: current build, run, debug and test instructions.

Generated executables live in the existing ignored build directory. No Module 1 tests, other DSA algorithms, original demonstration sources or shared data enums were changed.

## Existing Module 1 observations

No functional Module 1 algorithm defect was found during inspection or the successful integration run. Its queue lacked non-destructive membership lookup; contains was added for lane duplicate rejection rather than adding an alternative collection. Hash lookup returns copies, so every mutable vehicle-record change uses update. EmergencyRequest has no intersection field, so Module 2 tickets hold intersection/movement context without changing the shared record. Fresh Module 1 regression binaries compiled, but this session cannot certify their runtime results because their launches were blocked.

## Limits and next module

This version uses four intersections, 128 generated vehicles per reset, finite configurable lane capacities, logical movement groups and unlimited road storage. Origin-lane overflow rejects creation; blocked intermediate arrivals remain on roads. One emergency is active globally; there is no dynamic rerouting, cancellation, real-time thread or vehicle physics. Waiting statistics are current-queue sums of cumulative trip waiting, excluding road/block time. See the explanation guide for the complete contracts and ownership model.

Module 3 can own TrafficEngine and add system commands, serialization/API integration and outer start/pause/resume controls around the existing synchronous generation, step, runTicks, reset and const-state interfaces. No Module 3 or 4 implementation was added.

Before declaring full completion, run the blocked independent tests, both complete suites, console demonstrations and debugger in an environment where executable policy permits them. Successful compilation and 18 integration checks are established; the remaining runtime checks are not.
