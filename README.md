# TrafficMind - Modules 1 and 2

University C++11 project implementing five data structures manually. Module 2 now adds a deterministic traffic engine using these structures. No API, backend or frontend is included.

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

Use GCC/g++ supporting C++11. Run commands from the project root. No third-party dependencies or STL containers/algorithms are used. Headers used are `iostream`, `climits` and `cstring`; the latter only compares the `--all` argument.

In PowerShell, create the output directory once:

```powershell
New-Item -ItemType Directory -Force build | Out-Null
```

On Linux/macOS, use `mkdir -p build`. The compiler commands below also work there; the `.exe` suffix is simply a filename.

## Console demonstration

```powershell
g++ -std=c++11 -Wall -Wextra -Wpedantic -g main.cpp demo/Demonstrations.cpp demo/TrafficSimulationDemo.cpp engine/Vehicle.cpp engine/Lane.cpp engine/Intersection.cpp engine/SignalController.cpp engine/EmergencyManager.cpp engine/TrafficEngine.cpp dsa/LinkedQueue.cpp dsa/EmergencyPriorityQueue.cpp dsa/TrafficActionStack.cpp dsa/VehicleHashTable.cpp dsa/RoadGraph.cpp -o build/trafficmind.exe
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

Implementation and compilation are complete. Runtime test and demonstration verification remain subject to the environment's executable policy; consult `docs/Verification.md` for the observed result.

## VS Code on Windows

See [VS Code setup](docs/VSCode_Setup.md) for Ctrl+Shift+B builds, Ctrl+Alt+N full-application runs, F5 debugging, and the current execution-policy limitation.


## Module 2: Traffic Simulation Engine

The engine reuses all five manual structures. It adds four connected intersections, unique IDs, Dijkstra routes, timed road travel, FIFO movement lanes, adaptive signals, safe emergency priority, congestion and deterministic stepping/reset.

- [Architecture, file inventory, algorithms, build/test commands and 25 viva answers](docs/Module2_TrafficEngine_Explanation.md)
- [Current Module 2 compilation/runtime status](docs/Module2_Verification.md)
- VS Code: Ctrl+Shift+B builds both modules; Ctrl+Alt+N runs the application; F5 uses the TrafficMind GDB profile. Menu option 7 runs the simulation. The executable remains build/trafficmind.exe.
- Tests: Terminal > Run Task > TrafficMind: test Module 1 or TrafficMind: test Module 2. Independent tasks are also provided for vehicle, lane, signal, emergency, intersection, engine and integration tests.

Module 1 source interfaces remain compatible. LinkedQueue gained one read-only contains method for lane duplicate checks. Reset clears traffic and restores default roads/IDs. The engine supports four intersections, at most 128 generated vehicles per reset and configurable movement-lane capacity (default 10). Modules 3 and 4 remain future work.
#   D S A - F S P  
 