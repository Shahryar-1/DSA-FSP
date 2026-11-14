# Module 3: Backend and system integration

Module 3 connects the existing simulator to console clients and a future browser dashboard. The original implementation left Modules 1/2 unchanged. The 2026-11-12 audit fixes add a const FIFO-copy accessor to the existing queue/Lane and road-arrival ordering to the existing engine. All five manual DSA implementations remain the storage and algorithm foundation; none were replaced. Every major class retains a guarded header and separate implementation. Test-only browser fixtures are not a Module 4 frontend.

## Inspection findings and integration decisions

The implementation was preceded by inspection of main, all DSA/engine/demo files, existing tests, documentation and VS Code settings. There was no existing backend folder or duplicate lifecycle/API implementation.

| Question | Actual existing interface or behavior |
|---|---|
| Who owns roads? | `TrafficEngine::graph`, a manual `RoadGraph`; `getGraph()` returns const access. |
| Who registers vehicles? | `TrafficEngine::generateVehicle`, using `VehicleHashTable::insert`. |
| Who generates IDs? | Engine assigns `generated + 1` only after validation; IDs 1..128 per reset. |
| Who owns the clock? | Engine `tick`; `stepSimulation()` advances exactly once. |
| Where are states stored? | Hash records own shared fields; `Vehicle[128]` owns routes, status and travel metadata. |
| How are emergencies scheduled? | `EmergencyManager` uses the manual priority heap, one global active ticket, and per-ID ticket metadata. |
| How do signals update? | Engine calls controllers after arrivals/request registration and before departures. |
| Which metrics exist? | Generated/completed/status counts, per-intersection departures/occupancy/queues, cumulative per-vehicle waiting. |
| Does reset exist? | Yes: `TrafficEngine::reset()` clears traffic/history/clock/IDs and restores default roads. |
| What was missing? | Lifecycle policy, global analytics aggregation, JSON contract, request validation, local HTTP transport. |
| What must not be confused? | Departures and SERVED tickets are movement events, not completed trips. |

The queue now exposes `copyTo(int*, int, int&) const`, forwarded by Lane. It copies existing nodes front-to-rear into caller-owned storage in O(q) without changing the queue. Failure sets output length to zero and leaves storage unchanged; empty snapshots allow nullptr with capacity zero. JSON adds `orderedVehicleIds` for FIFO visualization while retaining ID-sorted `vehicleIds` and the actual `frontVehicleId`. No nodes are removed or rotated. Road capacity and coordinates remain unmodeled.

## Ownership and class responsibilities

```text
main --server
  ApiServer (owns)
    TrafficManager (owns one TrafficEngine)
    Simulation (borrows that same manager)
  StateSerializer -> AnalyticsManager -> const TrafficEngine reads
  JsonRequest -> validated command -> manager/controller -> actual engine
```

- `TrafficManager`: delegates creation, emergency creation, stepping and reset; exposes const engine/vehicle/intersection views and copied hash records. Construction initializes the default network through the engine constructor. Explicit `initializeNetwork()` is a reset.
- `Simulation`: borrows a manager that must outlive it. Stores lifecycle state only, not another clock, graph, queue or vehicle database.
- `AnalyticsManager`: returns a temporary value struct derived from current engine data. It changes no simulation state.
- `StateSerializer`: formats actual data into JSON strings. Strings/streams are communication buffers, not traffic containers.
- `JsonRequest`: validates the small command schema without building a general JSON object tree. Rejects duplicate/unknown fields, wrong types, invalid integers, trailing input and unsupported enum strings.
- `ApiServer`: owns the manager/controller, serializes all requests, dispatches commands, and isolates Windows HTTP/socket details. `handleRequest` allows direct command tests; `run` supplies real TCP transport.
- `config/TrafficConfig.h`: port 8080, default lane capacity 10, logical tick duration 1000 ms, C++ batch limit 1000, HTTP body/header/deadline limits and allowed browser origin. Engine bounds remain in `EngineConfig.h`.

No microservices, worker threads, databases or external libraries were introduced. Winsock is part of Windows; UCRT64 GCC links its import library with `-lws2_32`. This makes HTTP Windows-specific, while the manager/controller/analytics/serializer remain usable independently of Winsock. A native adapter avoids a dependency download or STL-based third-party framework. It intentionally supports only the HTTP subset needed by this local demo.

## Lifecycle and advancement

| Command | Valid starting state | Result |
|---|---|---|
| start | STOPPED | RUNNING, no tick |
| pause | RUNNING | PAUSED, no tick |
| resume | PAUSED | RUNNING, no tick |
| stop | RUNNING or PAUSED | STOPPED, retains traffic and clock |
| reset | Any | STOPPED, engine reset |
| step | Any | Exactly one engine tick, lifecycle state unchanged |
| advance / HTTP tick | RUNNING | Exactly one engine tick |
| runTicks(n), C++ only | RUNNING | 0..1000 synchronous ticks; prechecks count and clock overflow |

Repeated invalid transitions return false/HTTP 409. Start/resume never launch a loop. A future frontend schedules sequential POST `/api/simulation/tick` requests while running, nominally one per logical second. Pause blocks that endpoint on the server even if a client has an old view. Manual step intentionally remains available while stopped/paused. GET requests never advance the clock.

Reset clears vehicles, route/status slots, lane nodes, emergency tickets/heap, action history and all counters; tick becomes zero, IDs restart at one, signals return to initial red, and the five default bidirectional roads are restored. The engine's constructor-configured lane capacity is retained. A reset does not stop the HTTP listener. Old ID meanings and borrowed views must not be retained across reset. Use `Simulation::reset()` when a lifecycle controller is attached; calling the lower-level manager reset directly does not change a separate controller's status.

## Metrics and definitions

- `totalGenerated` counts successful creation only, including retained completed records and zero-road trips.
- `waiting + travelling + blocked + completed == totalGenerated` uses the four real engine states.
- `totalQueuedVehicles` sums actual lane lengths and equals waiting count for a valid engine state.
- `totalWaitingTime` sums cumulative hash-record waiting across **all generated vehicles**, active and completed. Average divides by that same population; empty average is zero. Maximum is the greatest per-vehicle cumulative value, zero if empty.
- Engine waiting increments for vehicles still queued at the end of a tick, including accepted intermediate arrivals. Departures do not gain that tick's wait. Road travel and road-end blocking are excluded. Backend statistics preserve this discrete-time policy.
- `activeIntersections` means intersections with at least one queued vehicle at snapshot time. It does not mean every configured intersection or every non-red signal.
- `processedPerIntersection` counts departures, so a multi-hop trip can contribute to several intersections. It is not a completion count.
- `emergencyVehiclesGenerated` counts accepted ambulance/fire-truck records. `emergencyVehiclesHandled` counts those records that reached COMPLETED, including source=destination. A SERVED ticket only means its latest intersection movement was served.
- `congestionPercent = totalQueuedVehicles * 100.0 / totalLaneCapacity`; zero capacity gives zero. LOW <40%, MODERATE 40..<75%, HIGH >=75%. These are educational thresholds. Intersection congestion uses its actual lane capacities independently.
- The only simulation clock is `TrafficEngine::getTick()`.

## JSON and consistency

See [API documentation](API_Documentation.md) for every field. `/api/state` contains schema version, lifecycle, statistics, roads, intersections/lanes/signals, vehicles/routes/progress and emergency tickets. Null is used for absent roads/next vertices/active IDs and unsupported capacity. Numeric output uses the classic locale and 15 significant digits, independent of system decimal separators. Strings escape quotes, backslashes and all control bytes. All emitted text is internal ASCII; the public quote helper also preserves valid UTF-8 input. It is not an arbitrary-byte UTF-8 validator.

The single server thread completes each command before serializing its response or accepting the next command. Therefore all fields in one state response refer to the same tick without copying the engine. Separate GET responses are separate observations; the frontend should prefer `/api/state`. C++ callers must also serialize access; these classes are not thread-safe. Multiple browsers can each request ticks, so Module 4 should designate one controlling client and avoid overlapping requests.

## HTTP behavior and errors

The adapter binds only IPv4 loopback, checks the Host header, accepts HTTP/1.1 with Content-Length framing, and closes each connection after one response. It accepts no chunked bodies, upgrades, WebSockets, TLS or keep-alive sessions. Body limit is 4096 bytes, headers 8192 bytes, and an absolute receive/send deadline is 3 seconds. Slow clients can delay other requests up to the deadline because processing is sequential; this is deliberate for a small local demo. Early rejections half-close output and drain input for at most 100 ms so unread request bytes do not reset the response.

POST requires `application/json` and Content-Length (including zero). Browser CORS permits only `http://127.0.0.1:5500`; same-origin API requests and tools without Origin are allowed. Other origins, including `file://` represented as `null`, are rejected before commands. No authentication is provided. The strict parser supports the documented ASCII keys/types, including ASCII `\uXXXX` escapes; non-ASCII keys/types are outside the schema. These are schema restrictions, not fabricated data.

Expected validation errors return consistent JSON and appropriate status codes without mutation. Unexpected engine exceptions are different: the existing engine's allocation operations are not transactional. The backend marks itself unhealthy and stops the server rather than continue using potentially incomplete state. Restart is required; no rollback guarantee is claimed. Startup errors return a nonzero application status. Clock overflow is rejected by the engine.

## Build, run, test and file handling

Open the **inner** `DSA-FSP-main` folder (containing main.cpp) in VS Code. From that folder:

```powershell
./scripts/Build.ps1 -Target All
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
./build/trafficmind.exe --console
./build/trafficmind.exe --all
./build/trafficmind.exe --simulation
./build/trafficmind.exe --server
```

Build targets are App (default), Module1, Module2, Module3, All, and optional Stress. Supply -Compiler to choose an installed g++, or set TRAFFICMIND_CXX; otherwise the script uses the known UCRT64 location and then a Get-Command g++ fallback. -OutputDirectory allows an independent clean build. -Run builds and runs the console with the selected compiler directory on PATH. All use C++11, `-Wall -Wextra -Wpedantic -g -O0`. Only application sources go into trafficmind; each test suite has one separate entry point guarded by its suite macro.

```powershell
./build/test_all.exe
./build/test_engine_all.exe
./build/test_backend_all.exe
./tests/TestHttp.ps1
```

The HTTP script starts and stops its own hidden server, refuses an already occupied port, validates real responses with PowerShell's JSON parser, and leaves logs under ignored `build/`. Run it after the C++ suite to also inspect its serializer fixtures. It needs permission to access loopback; a sandbox socket denial is not a C++ test failure. No security policies are disabled or bypassed.

Ctrl+Shift+B, Code Runner Ctrl+Alt+N and F5 retain their existing behavior with backend sources/linkage added. The API server has a separate run task and GDB launch profile. Interactive F5 behavior still depends on the installed VS Code extensions; compilation/testing does not establish debugger UI verification.

No production file persistence is used. Build logs and test JSON fixtures are the only new output files. Runtime memory is discarded when the process exits.

## Limits and future work

Four intersections, 128 generated vehicles per reset, one global active emergency, no finite road capacity, no coordinates, no mid-trip rerouting and unbounded retained action history are inherited engine constraints. Waiting excludes road-end blocking. Legacy vehicleIds membership remains ID-sorted; orderedVehicleIds provides exact physical queue order. The API is Windows-only and sequential; it is for local demonstrations, not public hosting. No frontend has been built. Optional future work includes a portable HTTP adapter, explicit session epochs for resets, bounded event history, and analytics export, without replacing the manual structures.

Module 4 should serve its files at the allowed origin, use the version-1 snapshot, maintain a fixed coordinate layout indexed by intersection ID, interpolate currentRoad using roadProgress, and treat null as unavailable. Stop client ticking when paused, and clear selected vehicle IDs after reset. Never infer trip completion from queue departure or ticket SERVED.

## Viva questions and answers

1. **What does Module 3 add?** Commands, lifecycle controls, statistics, JSON and HTTP around the existing engine.
2. **Why keep it separate from the engine?** Traffic algorithms can run without HTTP or a browser, and communication changes do not rewrite algorithms.
3. **Who owns the road graph?** The engine; the manager owns that engine, not another graph.
4. **Does the manager generate IDs?** No, it delegates to the engine, which allocates consecutive IDs on successful creation.
5. **What is a borrowed reference?** A reference to an object owned elsewhere; the owner must live longer than the borrower.
6. **Why not store a second clock?** Two clocks could disagree; lifecycle code always reads the engine clock.
7. **Does start advance time?** No; it allows client-driven ticks. Each tick command advances one logical second.
8. **How does pause differ from stop?** Pause resumes with resume, stop restarts with start; both retain traffic and block ordinary ticks.
9. **Can a paused simulation step?** Yes, explicit manual step advances exactly once without changing PAUSED status.
10. **What does reset do?** Clears all traffic/counters/history, restores default roads and red signals, resets tick/IDs and sets STOPPED.
11. **How is average waiting computed?** Sum cumulative queued waiting for all generated vehicles and divide by their count; empty gives zero.
12. **Why exclude travelling time from waiting?** The engine increments waiting only while queued, so travel is a different activity.
13. **Why isn't a departure a completed trip?** The vehicle still needs to travel, possibly through more intersections, to reach its destination.
14. **What does emergency SERVED mean?** The latest requested lane movement was served; the trip may still be travelling.
15. **How is congestion calculated?** Queued IDs divided by total lane slots, multiplied by 100, with a zero-capacity guard.
16. **What is JSON?** A text format of objects, arrays, strings, numbers, booleans and null that both C++ and browser code can exchange.
17. **Why escape strings?** Quotes, backslashes and control characters otherwise break JSON syntax or change its meaning.
18. **Why use a classic numeric locale?** JSON requires a decimal point; a regional comma would make invalid or misleading output.
19. **Why prefer one state endpoint?** All vehicles, signals and counters in the response refer to the same completed tick.
20. **Why no mutex here?** One thread handles each request fully; external concurrent callers are not supported.
21. **What do 400, 409 and 201 mean?** Invalid input, valid command conflicting with current state/capacity, and successful creation.
22. **What is CORS?** Browser rules controlling which website origins may read cross-origin responses; this server allows one local development origin.
23. **Why bind to loopback?** The demo API should be available only on the local computer by default.
24. **Why limit request sizes and time?** A malformed or slow client should not consume unlimited memory or hold the sequential server indefinitely.
25. **Are standard strings replacing a DSA structure?** No. They buffer HTTP/JSON text; queues, heap, graph, hash table and stack remain the manual implementations.

