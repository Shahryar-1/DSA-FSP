# TrafficMind Module 2: Traffic Simulation Engine

## Purpose and scope

Module 2 is a deterministic logical traffic simulator using Module 1's manual data structures. One step is one simulated second. It supports normal vehicles, ambulances, fire trucks, travel delays, route-aware movement queues, adaptive traffic signals, emergency preemption and congestion snapshots. It contains no HTTP server, dashboard, database, asynchronous thread, machine learning or vehicle physics.

Runtime verification is recorded separately in Module2_Verification.md. Compilation is not evidence that a blocked test passed.

## Architecture and files

```text
main.cpp -> demo/TrafficSimulationDemo.cpp -> TrafficEngine
                                             |
                     +-----------------------+----------------------+
                     |                       |                      |
                 RoadGraph             Intersections[4]       VehicleHashTable
                 (routing)                   |                (VehicleData)
                                      +------+------+
                                      |             |
                                 Lane queues   SignalController
                                 LinkedQueue

TrafficEngine -> Vehicle metadata[128] (route, status, travel timer)
              -> EmergencyManager -> EmergencyPriorityQueue
              -> TrafficActionStack (generation, request and signal events)
```

- **Vehicle.h/.cpp**: route and travel/status metadata with guarded lifecycle transitions.
- **Lane.h/.cpp**: capacity-limited movement queue containing IDs only, with FIFO, duplicate rejection and queue statistics.
- **Intersection.h/.cpp**: owns outgoing lanes and one SignalController, and aggregates queue, waiting, processed and congestion statistics.
- **SignalController.h/.cpp**: tick-driven single-green phases, adaptive durations, clearance and round-robin selection.
- **EmergencyManager.h/.cpp**: heap ordering plus explicit pending/active/served request bookkeeping and sequence validation.
- **TrafficEngine.h/.cpp**: owns and coordinates all simulation state, registration, arrivals, departures and reset.
- **Road.h**: small configuration struct; RoadGraph owns the real road network, so no duplicate Road class/implementation is needed.
- **EngineConfig.h**: fixed bounds of four intersections and 128 generated vehicles per reset.
- **demo/TrafficSimulationDemo.h/.cpp**: three fixed console scenarios; no simulation logic lives in main.cpp.
- **tests/TestVehicle.cpp**, **TestLane.cpp**, **TestIntersection.cpp**, **TestSignalController.cpp**, **TestEmergencyManager.cpp**, **TestTrafficEngine.cpp**, **TestTrafficIntegration.cpp**: individual tests, each with its own guarded main.
- **tests/TestEngineAll.cpp**: combined Module 2 test runner.

Each major class has its own guarded declaration header and implementation source. Classes with owned nodes/arrays disable copying; Vehicle has only value fields and a fixed route array, so its ordinary value assignment is safe.

## Reusing Module 1

| Existing class | Engine responsibility |
|---|---|
| LinkedQueue | Sole storage for lane IDs; FIFO insertion and removal |
| EmergencyPriorityQueue | Orders requests by priority, time, then sequence |
| RoadGraph | Sole road network and Dijkstra route selection |
| VehicleHashTable | Authoritative shared vehicle records, indexed by ID |
| TrafficActionStack | Latest generation, emergency registration and signal-transition history |

Only one backward-compatible Module 1 addition was needed: `LinkedQueue::contains(int) const`, an O(n) read-only node traversal. It allows duplicate rejection and state validation without destructive queue rotation or a second lane-membership collection. Existing queue methods and their behavior are preserved. No other Module 1 algorithms or shared enums were rewritten.

All required data structure work uses those manual implementations. Arrays store fixed network configuration, route/timer metadata and signal/request bookkeeping; none replace a queue, heap, hash table or graph.

## State ownership and identity

TrafficEngine owns a VehicleHashTable. Its VehicleData records are the sole stored copies of type, currentIntersectionId, destinationIntersectionId, arrivalTime (creation tick) and cumulative waitingTime. A search result is a temporary copy: the engine calls update after changing it.

The Vehicle array stores only additional engine metadata: immutable ID/origin, fixed route, route position, status, remaining road time and tick guards. Its current-intersection getter derives a value from the route position; the consistency checker compares that derived value with the authoritative hash record. Metadata is stored at ID-1 because IDs are allocated consecutively. Vehicle record retrieval still uses the hash table; the array is not a replacement record-search structure.

Generation validates type/endpoints and obtains a Dijkstra route before registering anything. A full origin lane rejects creation with false and a meaningful lastError; it does not count the vehicle, change the output ID or consume an ID. This keeps rejected traffic outside the simulation until the caller retries. The maximum is 128 successful generations, including retained completed records. IDs start at 1, never repeat during a session, and restart at 1 only after reset clears all prior vehicles.

start==destination creates a completed record with a one-vertex route, no queue entry and no emergency request. Unreachable trips are rejected. All read-only getters return const views or record copies. Borrowed pointers refer to engine-owned slots and must not be treated as independent snapshots across reset.

## Road network and route assignment

The default configuration appears once, in TrafficEngine::reset, as five Road records. Each is explicitly added bidirectionally:

| Road | Cost in ticks |
|---|---|
| 0 <-> 1 | 3 |
| 0 <-> 2 | 5 |
| 1 <-> 2 | 2 |
| 1 <-> 3 | 4 |
| 2 <-> 3 | 3 |

Intersections inspect the same RoadGraph to create their outgoing lanes. There are no unrelated lane directions. Lane ID is from*4+to; signal movement indices are compact indices mapped to actual outgoing destinations. Intersection 0 therefore has two movement lanes; intersections 1 and 2 have three each, and intersection 3 has two.

Dijkstra uses a caller-provided four-integer route array and a long long cost. The returned route is copied into the Vehicle's fixed array. For trip 0->3 it selects 0->1->3, total road time 7. Signal/queue delays add to that road time. Ties follow Module 1's deterministic ascending-index selection; either equal-cost route would be valid.

setRoad/removeRoad allow directed or explicitly bidirectional edits only before the first successful generation. They rebuild lanes from the graph. Editing roads during a trip is rejected, preventing invalid stored routes. Reset restores the default network.

## Vehicle lifecycle and road timing

```text
Generated -> WAITING -> TRAVELLING -> [BLOCKED at road end]
                         ^                    |
                         |                    v
                    next departure <- WAITING after accepted arrival
                                              |
                                  or COMPLETED at destination
```

- WAITING means exactly one movement queue contains the ID.
- TRAVELLING means a road countdown greater than zero and no queue membership.
- BLOCKED means the road countdown is zero but a receiving lane could not accept the vehicle. It remains logically on that road, not in the intersection queue.
- COMPLETED means the destination was reached, the route position is final and no queue contains the ID.

A vehicle departing at tick t on a weight-3 road retains remainingTravel=3 at the end of t. It has 2 at t+1, 1 at t+2, and reaches the road end at t+3. Decrementing is guarded by departure and last-update ticks. A newly accepted arrival cannot depart until a later tick. Thus a vehicle is not processed twice or allowed to chain road traversals within one tick.

For a blocked intermediate arrival, neither route position nor currentIntersectionId is advanced until the next lane accepts the ID. All travel timers update first. Blocked arrivals are then retried by earliest road-arrival tick, with ID breaking ties. A later arrival cannot pass an earlier blocked vehicle on the same directed road, even for a different outgoing lane. Different roads merge by the same deterministic rule. Destination completion needs no outgoing lane. Road capacity is not modeled; multiple vehicles may be travelling or blocked on a road.

## Lane behavior and waiting statistics

Lane wraps LinkedQueue. Insertion rejects invalid IDs, duplicate IDs and full capacity. Queue insertion/removal remains FIFO; emergency requests never remove a middle node or reorder a queue. TrafficEngine removes only the front of the currently green movement and at most one vehicle per intersection per tick. Lane's public remove operation is a low-level primitive; the engine enforces signal permission.

Capacity defaults to 10 per movement and can be set to 1..128 in the engine constructor. Invalid constructor capacities use 10. A rejected initial generation remains the caller's responsibility. An already travelling vehicle is never dropped due to a full receiving lane.

At the end of a step, each vehicle still queued gains one unit of cumulative waitingTime in its hash record. Departures do not gain that tick's wait. Newly accepted arrivals that stay queued do gain one unit. Road travel and blocked-road time do not increment queued waitingTime. After updates, each lane's statistics are refreshed by summing the cumulative waitingTime of its current queued vehicles; intersection statistics aggregate its current lanes. These are current-queue snapshots of accumulated trip waiting, not historical intersection-local delay totals. Average is that sum divided by current queue length, or zero for an empty queue.

## Signal timing and safety

A controller begins all-red with one clearance tick. Only one movement can be GREEN; all other movement states are RED. The active movement is YELLOW during a switch, with no green movement. Transitions are:

```text
GREEN (3..12 demand ticks) -> YELLOW (2 ticks) -> all RED (1 tick)
     -> select requested emergency lane or next nonempty round-robin lane
```

For ordinary scheduling, compute min(12, 3 + queueLength*2), bounded below by 3. The calculation avoids overflowing on a large queue length by clamping before multiplication. The duration is sampled when granting green, rather than recalculated every tick. A countdown value indicates the number of green/yellow interval outputs left including the current output. The transition tick becomes the first interval of the new state.

Round robin advances its cursor after every grant and skips empty lanes. A permanently busy normal lane cannot continually win over another nonempty normal lane. The controller retains the full normal green duration even if its queue drains. No OS timers, sleeps or threads influence the simulation.

## Emergency handling

Only ambulances (priority 3) and fire trucks (priority 2) register. The heap uses earlier request time, then lower sequence for ties. Each ID has one current ticket containing intersection, movement, sequence and state. Pending/active duplicates are rejected; served vehicles may register again at their next intersection.

There is one globally active emergency request in this educational version. The strongest pending request is extracted only when no request is active and remains explicitly tracked as ACTIVE. A newly arriving higher-priority request waits for an already active request to finish; there is no nested preemption or green-wave coordination.

The relevant controller receives the requested movement on each tick. A different active green transitions through yellow and all-red first. If the request is already on green, it uses that green. The requested green can be extended in bounded-duration chunks until vehicles ahead pass and the emergency itself departs. All departures remain FIFO. Once it departs onto a road, the ticket becomes SERVED for that movement and priority is released. The following update returns through yellow/clearance to ordinary round robin (or another valid emergency).

A pending emergency may pass on ordinary green at another intersection while a different request is active globally. Its ticket is marked served immediately. Old heap entries are discarded lazily by checking both state and sequence. This also prevents an old previous-hop request from matching a re-registered ticket. No request remains logically valid after the vehicle departs or completes its trip.

Emergency priority can delay ordinary round robin while an emergency clears. No unrestricted stream of emergencies is generated automatically; scripted traffic and the finite vehicle bound keep demonstrations controlled. Emergency status is request status, not trip status: a served request may belong to a vehicle still travelling.

## Exact tick order

stepSimulation advances by exactly one tick:

1. Increment the clock (reject overflow).
2. Decrement vehicles already travelling, once each.
3. Retry road-end arrivals; complete destinations or enqueue accepted intermediate arrivals.
4. Register waiting emergency vehicles not already pending/active.
5. Activate the strongest pending request if needed, then update every controller.
6. Depart one eligible front vehicle for each green intersection.
7. Increment waitingTime only for vehicles still queued, explicitly update the hash table, and refresh queue statistics.
8. Return the resulting read-only state.

New departures are processed after the road-update pass. New arrivals are guarded against same-tick departure. A slot freed during departures becomes available to a blocked arrival on the next tick because arrival processing has already happened. runTicks(n) repeats steps synchronously; it does not skip events. Negative counts and clock overflow are rejected. reset clears traffic, queues, requests, history, counters and metadata, resets the clock/IDs and restores default roads while retaining the configured lane capacity.

## Congestion and counters

Occupancy = queuedVehicles*100.0 / totalLaneCapacity. Using floating point here avoids integer truncation. Levels are LOW below 40%, MODERATE from 40% to below 75%, and HIGH from 75%. Empty/no-road intersections report zero occupancy and average waiting safely.

Total generated includes every successful creation, including completed trips. Processed counts are departures per intersection, not completed trips; one journey can cause several departures. Completion increases only at the final destination (or immediately for start==destination).

The invariant is:

```text
totalGenerated = WAITING + TRAVELLING + BLOCKED + COMPLETED
```

validateState verifies this equation, hash record count, completed count, queue capacity, road/lane correspondence, at most one green, exactly one correct lane per waiting ID, no lane for any nonwaiting ID, record/route synchronization and logically valid pending/active emergencies. Tests call it after every tick of mixed-traffic scenarios. This diagnostic does extra traversal and is not needed as a fast simulation operation.

## Dry runs (reasoned from source, not runtime claims)

### One direct road

Generate normal ID 1, 0->1 at tick 0. Tick 1: movement 0->1 is green and vehicle 1 departs with travel=3. Ticks 2 and 3: remaining travel is 2 and 1. Tick 4: currentIntersectionId becomes 1 and status becomes COMPLETED. It was not completed when dequeued.

### Full receiving lane

With capacity 1, generate vehicle A for 0->3 at tick 0. Run through tick 3; A is one tick from intersection 1. At tick 3 generate B for 1->3, filling that lane. Tick 4: A reaches the road end but stays BLOCKED at route position 0; B departs later in that tick. Tick 5: A retries, enters lane 1->3 and advances to route position 1. It cannot depart until tick 6 or later.

### Emergency behind ordinary vehicles

Queue normal IDs 1 and 2, then ambulance ID 3, all for movement 0->2. Its requested green still removes 1 first, then 2, then 3, one per tick. When 3 departs its request is served; it is still travelling for the five-tick road. Ordinary signal scheduling returns through yellow/all-red.

### Heavy congestion

At intersection 0, put nine vehicles in each of its two capacity-10 lanes. Occupancy is 18/20*100=90%, HIGH. The first green grant is 12 ticks. Round robin next serves the other nonempty lane, rather than continually selecting the larger queue.

## Console and VS Code

Existing menu options 1..6 remain Module 1 demonstrations. Option 7 runs the three Module 2 scenarios. `--simulation` runs just Module 2; `--all` runs both modules' demos. No application main was added in a second file.

Ctrl+Shift+B still runs TrafficMind: build and produces build/trafficmind.exe with debug symbols and warnings. Ctrl+Alt+N still invokes Code Runner, now linking the Module 2 sources as well. F5 uses TrafficMind: debug (GDB), which still builds first and targets the same output. GDB 17.2 was found in the UCRT64 bin directory. Other user-created launch profiles were retained.

The application source list in tasks.json is explicit and excludes tests. Code Runner uses the same source set. The added test tasks each compile a separate executable and run only after a successful build. Use Terminal > Run Task > TrafficMind: test vehicle/lane/signal/emergency/intersection/engine/integration, or TrafficMind: test Module 1 / TrafficMind: test Module 2. Save changes before starting a task or F5.

## Exact terminal build and test commands

Run from the project root in Windows PowerShell. These arrays are shell compiler argument lists, not C++ data structures.

```powershell
New-Item -ItemType Directory -Force -Path build | Out-Null
$trafficCompiler = 'C:/msys64/ucrt64/bin/g++.exe'
$dsaSources = @('dsa/LinkedQueue.cpp', 'dsa/EmergencyPriorityQueue.cpp', 'dsa/TrafficActionStack.cpp', 'dsa/VehicleHashTable.cpp', 'dsa/RoadGraph.cpp')
$engineSources = @('engine/Vehicle.cpp', 'engine/Lane.cpp', 'engine/Intersection.cpp', 'engine/SignalController.cpp', 'engine/EmergencyManager.cpp', 'engine/TrafficEngine.cpp')
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g -O0 main.cpp demo/Demonstrations.cpp demo/TrafficSimulationDemo.cpp @dsaSources @engineSources -o build/trafficmind.exe
if ($LASTEXITCODE -eq 0) { & ./build/trafficmind.exe --simulation }
```

Independent tests, with no additional main functions linked:

```powershell
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestVehicle.cpp tests/TestHelper.cpp engine/Vehicle.cpp -o build/test_vehicle.exe
./build/test_vehicle.exe
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestLane.cpp tests/TestHelper.cpp engine/Lane.cpp dsa/LinkedQueue.cpp -o build/test_lane.exe
./build/test_lane.exe
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestSignalController.cpp tests/TestHelper.cpp engine/SignalController.cpp -o build/test_signal.exe
./build/test_signal.exe
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestEmergencyManager.cpp tests/TestHelper.cpp engine/EmergencyManager.cpp dsa/EmergencyPriorityQueue.cpp -o build/test_emergency.exe
./build/test_emergency.exe
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestIntersection.cpp tests/TestHelper.cpp @dsaSources @engineSources -o build/test_intersection.exe
./build/test_intersection.exe
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestTrafficEngine.cpp tests/TestHelper.cpp @dsaSources @engineSources -o build/test_engine.exe
./build/test_engine.exe
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestTrafficIntegration.cpp tests/TestHelper.cpp @dsaSources @engineSources -o build/test_integration.exe
./build/test_integration.exe
```

Run an executable only if the preceding compiler succeeded. The last three independent builds link all production engine sources for convenience; the earlier four show minimal class dependencies. No tests depend on another test executable.

Complete Module 2 suite:

```powershell
$module2Tests = @('tests/TestEngineAll.cpp', 'tests/TestVehicle.cpp', 'tests/TestLane.cpp', 'tests/TestIntersection.cpp', 'tests/TestSignalController.cpp', 'tests/TestEmergencyManager.cpp', 'tests/TestTrafficEngine.cpp', 'tests/TestTrafficIntegration.cpp', 'tests/TestHelper.cpp')
& $trafficCompiler -std=c++11 -Wall -Wextra -Wpedantic -g -DTRAFFICMIND_ENGINE_TESTS @module2Tests @dsaSources @engineSources -o build/test_engine_all.exe
if ($LASTEXITCODE -eq 0) { & ./build/test_engine_all.exe }
```

The macro disables individual test mains, leaving only TestEngineAll's main. Original Module 1 test commands in README remain valid; the new Module 1 task also builds and runs that original suite with its existing macro. Each test prints PASS/FAIL descriptions and totals. A nonzero test exit means failure; a blocked launch means tests did not run.

On a toolchain with sanitizer runtimes, add `'-fsanitize=address,undefined' -fno-omit-frame-pointer` (quote the comma flag in PowerShell), then run the sanitized test executable. Consult the verification report for this installation's actual sanitizer result.

## Complexity and memory

- Route assignment: RoadGraph Dijkstra O(V squared), V=4.
- Lane add: O(q) duplicate scan followed by O(1) queue insertion; removal/peek O(1).
- Heap insert/extract: O(log e) amortized insertion and O(log e) extraction, with occasional O(e) array growth.
- Record lookup/update: expected O(1) under reasonable bucket distribution, worst O(n).
- Signal update: O(number of outgoing movements), at most 3 here.
- Each simulation step scans generated metadata and the small fixed network. The arrival-selection scans now cost O(n squared) in the worst case (n <= 128), plus heap insertions/extractions; stale heap entries are removed once each. Hash collision worst cases increase scan costs.
- validateState is intentionally more expensive: it checks each ID against lane chains; worst O(n squared) plus small network overhead.
- Vehicle routes occupy O(n*V) fixed metadata storage; graph O(V squared); queue nodes O(waiting vehicles); hash records O(n+B); request heap/tickets O(number of generated movement requests + n); history O(recorded events). Completed records and event history are retained until reset.

LinkedQueue, heap, hash, graph and stack destructors release owned allocations. Engine and Lane/Intersection/EmergencyManager copies are disabled through explicit deletion or owned noncopyable members. Fixed route arrays require no manual deletion. As in Module 1, throwing new reports memory exhaustion; recovery from allocation failure is not implemented.

## Known limitations

- Fixed four-intersection engine and 128 generated records per reset; completed trips still occupy a record slot.
- Discrete logical movements, one departure per intersection per tick; no speed/acceleration, turn geometry, pedestrian phases, lane changing, finite road storage or collision physics.
- No automatic random spawning, real-time timers, threads or advanced dispatching.
- One globally active emergency; active requests finish before another pending priority is selected. Continuous emergencies may delay ordinary traffic.
- Graph edits require no generated traffic; there is no mid-trip rerouting.
- Blocked arrivals retry in road-arrival order and use the next tick's newly available space. Same-road head-of-line blocking is intentional.
- Queued wait excludes blocked-road time. Intersection waiting statistics sum the cumulative trip waiting of vehicles currently queued, rather than historical local delay.
- No cancellation/removal of generated trips mid-simulation and no persistence. Reset invalidates the meaning of prior IDs/views.
- Allocation exhaustion is exceptional; no custom recovery. Simulation clock uses int and rejects overflow.
- Windows Application Control can block generated binaries independently of successful compilation. Do not treat absent runtime output as success.

## Module 3 integration

Module 3 can own one TrafficEngine, call generateVehicle, stepSimulation, runTicks and reset, and read const vehicle/intersection views plus copied VehicleData. It can serialize those states, map bool/lastError outcomes to commands, and provide start/pause/resume at an outer layer. No background thread or network contract is assumed here. Copy snapshots when persistence across future resets is needed; never expose mutable engine pointers. Request cancellation, dynamic network editing and additional analytics would require explicit extensions rather than bypassing the DSA ownership model.

## Viva questions

1. **Why are queues used for lanes?** Vehicles waiting in the same movement must depart in FIFO order.
2. **Why does an ambulance not jump to the front?** Preemption changes signal permission, not physical lane order.
3. **Why use a heap for emergencies?** The strongest pending request can be selected efficiently by priority, time and sequence.
4. **Why retain an extracted request as active?** Otherwise removing it from the heap would lose responsibility for completing its passage.
5. **How are stale requests rejected?** Compare ticket state and sequence; a prior-hop request cannot match a new ticket.
6. **Why use a graph?** Intersections are vertices and positive weighted roads represent travel time.
7. **Why Dijkstra instead of BFS for routing?** BFS ignores differing road costs; Dijkstra minimizes positive weighted cost.
8. **Why use the hash table?** Vehicle IDs retrieve authoritative records without an ordinary linear search.
9. **Does changing a search result update the stored record?** No; the engine must call VehicleHashTable::update.
10. **What does the action stack provide?** LIFO access to recent generation, emergency-registration and signal events; it does not undo simulation changes.
11. **What prevents ID collisions?** Successful generations use an incrementing counter, reset only after all old state is cleared.
12. **What is a tick?** One deterministic logical second advanced only by stepSimulation.
13. **Why process travel before departures?** A new departure must not lose one unit of travel time immediately.
14. **What is a blocked arrival?** A vehicle has finished road time but remains on the road because the next lane is full.
15. **When is a trip completed?** Only on reaching its destination, including the explicit zero-road case.
16. **How do signals avoid conflicting greens?** The controller stores only one active movement and exposes green for that movement alone.
17. **Why yellow and all-red?** Every movement switch passes through the modeled clearance intervals.
18. **How is green adapted?** Clamp 3+2*queueLength to 3..12 ticks at grant time.
19. **How is ordinary starvation avoided?** Round robin selects the next nonempty movement instead of always choosing the largest queue.
20. **What is the conservation invariant?** Generated equals waiting plus travelling plus blocked plus completed.
21. **What happens if initial creation finds a full lane?** Reject before registration; no generated count or ID is consumed.
22. **Why fixed arrays for routes?** The four-vertex network has a small known route bound, avoiding shared dynamic route ownership.
23. **Why disable copying owning objects?** Shallow pointer copies could double-delete their nodes/arrays.
24. **Why separate the demonstration from TrafficEngine?** Console presentation must not become part of reusable tick logic.
25. **What remains for Module 3?** System commands, serialization, backend/API integration and outer simulation controls, without recreating the engine.

