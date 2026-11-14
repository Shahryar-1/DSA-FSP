# TrafficMind - Modules 1, 2, 3 and 4

University C++11 project implementing five data structures manually. Module 2 adds a deterministic traffic engine using these structures. Module 3 provides a local C++ HTTP backend. Module 4 adds a React/Vite dashboard displaying real engine state.

## Module 4: Run the dashboard

Use this inner folder (containing `main.cpp`) as your working directory. In PowerShell terminal 1:

```powershell
./scripts/Build.ps1 -Target App
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
./build/trafficmind.exe --server
```

In terminal 2 (Node 22.12+ required):

```powershell
cd frontend
npm.cmd ci
npm.cmd run dev
```

Open **http://127.0.0.1:5500**. Add a car, ambulance or fire truck, then use Start, Pause, Resume, Step or Reset. Start enables a single sequential client tick loop; C++ remains authoritative. Use one controlling tab. After reloading a running session, choose “Continue.” No mock fallback is used when the backend is offline.

The redesigned single screen puts the live map beside one vehicle form, with three summary metrics below. Click an intersection, road or vehicle for details; use Vehicles for records and Statistics for charts. The SVG network uses real directed edges, FIFO queues, signals and vehicle progress. Charts retain up to 120 genuinely observed session ticks.

From `frontend/`, run `npm.cmd test` and `npm.cmd run build`. With ports 8080/5500 free and the C++ application built, `npm.cmd run test:integration` owns fresh temporary servers and checks real backend integration. `npm.cmd run preview` serves the production build locally on 5500 with the same API proxy; keep the C++ server running separately.

- [Frontend architecture, file inventory, startup, testing and limitations](docs/Module4_Frontend_Explanation.md)
- [Verified frontend API contract](docs/Frontend_API_Contract.md)
- [Build, test and browser results](docs/Module4_Verification.md)
- [Redesigned frontend screenshot](docs/screenshots/trafficmind-simple.png)

## Files

- `dsa/VehicleData.h`: small shared enums and plain vehicle, request and action records.
- `dsa/LinkedQueue.h`, `dsa/LinkedQueue.cpp`: singly linked FIFO of IDs.
- `dsa/EmergencyPriorityQueue.h`, `dsa/EmergencyPriorityQueue.cpp`: dynamic-array max heap of requests.
- `dsa/TrafficActionStack.h`, `dsa/TrafficActionStack.cpp`: linked LIFO action history.
- `dsa/VehicleHashTable.h`, `dsa/VehicleHashTable.cpp`: vehicle records with separate chaining.
- `dsa/RoadGraph.h`, `dsa/RoadGraph.cpp`: directed adjacency matrix, BFS and Dijkstra.
- `demo/Demonstrations.h`, `demo/Demonstrations.cpp`: individual and integrated sample demonstrations.
- `main.cpp`: small console menu; `--all` runs every fixed demonstration.
- `tests/TestLinkedQueue.cpp`, `tests/TestPriorityQueue.cpp`, `tests/TestStack.cpp`, `tests/TestHashTable.cpp`, `tests/TestGraph.cpp`: independently runnable tests.
- `tests/TestAll.cpp`: combined test entry point.
- `tests/TestHelper.h`, `tests/TestHelper.cpp`: PASS/FAIL reporting, separate from production code.
- `docs/Module1_DSA_Explanation.md`: algorithms, dry runs, complexities, integration and viva answers.
- `docs/Verification.md`: actual compiler/runtime status for this environment.
- `.gitignore`: excludes generated files in `build/` and object/executable files.

## Build prerequisites

Use GCC/g++ supporting C++11. Run commands from the project root. No third-party dependencies or STL containers/algorithms are used. The DSA core retains its minimal headers. Module 3 adds standard text/formatting headers and Windows Winsock, isolated from the core. The full application is now Windows-specific; Modules 1 and 2 can still compile independently.

In PowerShell, create the output directory once:

```powershell
New-Item -ItemType Directory -Force build | Out-Null
```

On Linux/macOS, use `mkdir -p build`. Independent Module 1/2 compiler commands also work there; the full Module 3 application uses Windows Winsock.

## Console demonstration

```powershell
g++ -std=c++11 -Wall -Wextra -Wpedantic -g main.cpp demo/Demonstrations.cpp demo/TrafficSimulationDemo.cpp engine/Vehicle.cpp engine/Lane.cpp engine/Intersection.cpp engine/SignalController.cpp engine/EmergencyManager.cpp engine/TrafficEngine.cpp dsa/LinkedQueue.cpp dsa/EmergencyPriorityQueue.cpp dsa/TrafficActionStack.cpp dsa/VehicleHashTable.cpp dsa/RoadGraph.cpp backend/TrafficManager.cpp backend/Simulation.cpp backend/AnalyticsManager.cpp backend/StateSerializer.cpp backend/JsonRequest.cpp backend/ApiServer.cpp -lws2_32 -o build/trafficmind.exe
./build/trafficmind.exe
./build/trafficmind.exe --all
```

Menu options 1-5 demonstrate individual structures, 6 runs the Module 1 integration example, 7 runs the Module 2 simulation scenarios, and 0 exits. Use --simulation for just Module 2 or --all for both modules. Non-numeric input produces an explanatory message. Each demonstration uses its own local objects so repeated runs start with the same sample data.

## Independent tests

Compile and run each pair of commands separately. Compile only the listed files; each test file has its own `main()` by default.

```powershell
g++ -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestLinkedQueue.cpp tests/TestHelper.cpp dsa/LinkedQueue.cpp -o build/test_queue.exe
./build/test_queue.exe

g++ -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestPriorityQueue.cpp tests/TestHelper.cpp dsa/EmergencyPriorityQueue.cpp -o build/test_heap.exe
./build/test_heap.exe

g++ -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestStack.cpp tests/TestHelper.cpp dsa/TrafficActionStack.cpp -o build/test_stack.exe
./build/test_stack.exe

g++ -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestHashTable.cpp tests/TestHelper.cpp dsa/VehicleHashTable.cpp -o build/test_hash.exe
./build/test_hash.exe

g++ -std=c++11 -Wall -Wextra -Wpedantic -g tests/TestGraph.cpp tests/TestHelper.cpp dsa/RoadGraph.cpp dsa/LinkedQueue.cpp -o build/test_graph.exe
./build/test_graph.exe
```

The graph uses the queue for BFS; it does not depend on the heap, stack or hash table. Every other structure compiles without another DSA implementation.

## Complete suite

The macro disables each individual test's `main()` so only `TestAll.cpp` supplies one. Do not include the application `main.cpp` in this command.

```powershell
g++ -std=c++11 -Wall -Wextra -Wpedantic -g -DTRAFFICMIND_ALL_TESTS tests/TestAll.cpp tests/TestLinkedQueue.cpp tests/TestPriorityQueue.cpp tests/TestStack.cpp tests/TestHashTable.cpp tests/TestGraph.cpp tests/TestHelper.cpp dsa/LinkedQueue.cpp dsa/EmergencyPriorityQueue.cpp dsa/TrafficActionStack.cpp dsa/VehicleHashTable.cpp dsa/RoadGraph.cpp -o build/test_all.exe
./build/test_all.exe
```

Each check prints `PASS:` or `FAIL:` with a description. Each test prints counts. Exit code 0 means all checks passed; nonzero means failure. In PowerShell inspect `$LASTEXITCODE` immediately after a program runs. A launch error is not a test pass, even if a previous compiler command left that variable at zero.

On a compiler/platform supporting sanitizers, add `-fsanitize=address,undefined -fno-omit-frame-pointer` to the complete-suite command, producing `build/test_all_sanitized.exe`, then execute it. Sanitizer support is toolchain dependent. Runtime memory checking has not been established merely by compiling a binary.

## Interface contracts and limits

- Every owning class disables copy construction and copy assignment. Keep instances local or pass them by reference.
- Core operations are silent. Only explicit `display()`/`displayGraph()` methods and demonstration/test files print.
- Failed queue, heap, stack, hash lookup and weight lookup operations leave output records unchanged. Graph algorithms reset length/distance on failure; read arrays only on success.
- Queue accepts all integer payloads and duplicate IDs; Module 2 is responsible for lane membership rules. Stack stores records without enforcing simulation rules.
- Hash table rejects negative or duplicate IDs. Updating a record does not change its key. Other vehicle fields are stored as supplied; Module 2 validates simulation state.
- Heap rejects negative IDs/times/sequences and nonpositive priorities. Priorities 3, 2, 1 represent ambulance, fire truck, normal traffic by convention. Requests need not have unique vehicle IDs. Caller supplies monotonic sequence numbers for deterministic equal-time requests. Completely equal ordering keys are equivalent.
- Heap insertion is amortized O(log n), but the individual insertion that grows the array is O(n). Capacity doubles manually and `clear()` retains storage.
- Graph supports 1..1024 vertices, labeled 0..V-1. Invalid constructor counts use six; `getVertexCount()` reports the actual count. Queue/heap/hash constructor defaults are documented in headers.
- Roads have positive `int` weights and are directed. Adding an existing road replaces its weight; self roads are rejected. A zero matrix diagonal represents no road, while Dijkstra from a vertex to itself returns distance zero. Bidirectional insertion writes both directions. Removal deletes just one direction.
- Both graph algorithms require a non-null caller array of at least V integers, even for a shorter route. Dijkstra returns `long long` cost to accommodate sums larger than `int`. `false` covers invalid input or no route; it is not a sentinel distance.
- Fixed bucket count: hash performance depends on collisions and load factor. There is no automatic resizing.
- Allocation failure uses standard throwing `new`; there is no recovery from memory exhaustion. Boolean results describe ordinary validation/empty/missing-data outcomes, not allocation failures. No thread safety or persistence is provided.

## Module 2 integration

Keep one authoritative `VehicleHashTable`. A lane queue contains only IDs, which are looked up to obtain a record copy and updated with `update()`. Emergency requests reference the same IDs and guide later safe signal decisions; they do not move cars in queues. `RoadGraph` returns routes through caller-owned arrays. Store history with `TrafficActionStack`; popping a record never undoes state. Module 2 must coordinate ID membership, sequence counters and validation. See the explanation document for a concrete call sequence.

Current Module 1/2/3 suites and console demonstrations executed successfully on 2026-11-11; see `docs/Module3_Verification.md`. Older verification reports preserve earlier environment restrictions.

## VS Code on Windows

See [VS Code setup](docs/VSCode_Setup.md) for Ctrl+Shift+B builds, Ctrl+Alt+N full-application runs and F5 debugging. Current runtime results are in the Module 3 verification report.


## Module 2: Traffic Simulation Engine

The engine reuses all five manual structures. It adds four connected intersections, unique IDs, Dijkstra routes, timed road travel, FIFO movement lanes, adaptive signals, safe emergency priority, congestion and deterministic stepping/reset.

- [Architecture, file inventory, algorithms, build/test commands and 25 viva answers](docs/Module2_TrafficEngine_Explanation.md)
- [Historical Module 2 compilation/runtime status](docs/Module2_Verification.md)
- VS Code: Ctrl+Shift+B builds all three modules; Ctrl+Alt+N runs the application; F5 uses the TrafficMind GDB profile. Menu option 7 runs the simulation. The executable remains build/trafficmind.exe.
- Tests: Terminal > Run Task > TrafficMind: test Module 1 or TrafficMind: test Module 2. Independent tasks are also provided for vehicle, lane, signal, emergency, intersection, engine and integration tests.

Module 1 source interfaces remain compatible. LinkedQueue gained read-only membership and FIFO-copy accessors during Modules 2/3. Reset clears traffic and restores default roads/IDs. The engine supports four intersections, at most 128 generated vehicles per reset and configurable movement-lane capacity (default 10). Modules 3 and 4 are implemented.

## Module 3: Local backend

Open this inner folder (the one containing main.cpp) in VS Code.

```powershell
./scripts/Build.ps1 -Target All
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
./build/test_all.exe
./build/test_engine_all.exe
./build/test_backend_all.exe
./tests/TestHttp.ps1
./build/trafficmind.exe --server
```

The server is at http://127.0.0.1:8080. Existing `--all`, `--simulation` and interactive menu modes remain; `--console` explicitly opens the menu. Build/test details, lifecycle semantics, limitations and 25 viva questions are in [Module 3 explanation](docs/Module3_Backend_Explanation.md). All endpoints and the versioned JSON contract are in [API documentation](docs/API_Documentation.md). Actual results are in [Module 3 verification](docs/Module3_Verification.md).

`TrafficManager` owns the existing engine, `Simulation` controls lifecycle, analytics read actual records, and the sequential HTTP server exposes coherent snapshots. The manual DSA implementations are preserved. Audit fixes add a const queue-copy accessor and road-arrival ordering; demo sources remain unchanged. The frontend drives ordinary ticks explicitly and uses `/api/state`. CORS allows `http://127.0.0.1:5500`. Start alone does not advance time.

## Audit corrections (2026-11-12)

FIFO lane rendering now uses `orderedVehicleIds`; existing ID-sorted `vehicleIds` stays compatible. Road-end admission follows arrival time rather than generation ID. Allowed-origin transport errors preserve CORS, and Allow headers match their route. See [audit fixes and current verification](docs/Audit_Fixes_2026-11-12.md).

The main editor builds and Code Runner delegate to `scripts/Build.ps1`. It accepts `-Compiler`, `-OutputDirectory`, and `-Run`. Editor task/IntelliSense compiler selection is in `C_Cpp.default.compilerPath`; terminal/Code Runner selection can use `TRAFFICMIND_CXX`. Set both consistently for a nonstandard installation. Only the two intentional TrafficMind debugger profiles remain; adjust their GDB path if your debugger is installed elsewhere.

Optional deeper regression: `./scripts/Build.ps1 -Target Stress`, then `./build/test_stress.exe`. For browser tests with ports 8080/5500/5501 free, run `node tests/BrowserSmokeServer.cjs`, visit `http://127.0.0.1:5500` then `http://127.0.0.1:5501`, and stop the test service at `http://127.0.0.1:5500/shutdown`. It runs a fresh backend and saves results under build/. Node is needed only for this optional test harness, not the C++ application.

