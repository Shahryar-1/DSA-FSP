# TrafficMind local HTTP API, schema version 1

Base URL: `http://127.0.0.1:8080`. Run `./build/trafficmind.exe --server` from the inner project folder. No frontend is served at `/`. Read responses are JSON with `Cache-Control: no-store`. Simulation starts empty and STOPPED. GET requests never change state or tick.

## Endpoints

| Method | Path | Success body / behavior |
|---|---|---|
| GET | /api/health | `{"status":"ok","schemaVersion":1}` |
| GET | /api/state | Full coherent snapshot described below |
| GET | /api/analytics | The snapshot's statistics object |
| GET | /api/intersections | The snapshot's intersections array |
| GET | /api/vehicles | The snapshot's vehicles array, including completed records |
| POST | /api/vehicles | Accept NORMAL, AMBULANCE or FIRE_TRUCK; 201 with assigned vehicleId and currentTick |
| POST | /api/emergency | Accept AMBULANCE or FIRE_TRUCK; same engine creation, 201 |
| POST | /api/simulation/start | STOPPED -> RUNNING, no tick |
| POST | /api/simulation/pause | RUNNING -> PAUSED, no tick |
| POST | /api/simulation/resume | PAUSED -> RUNNING, no tick |
| POST | /api/simulation/stop | RUNNING/PAUSED -> STOPPED, retain clock/vehicles |
| POST | /api/simulation/step | One manual tick in any state, keep lifecycle status |
| POST | /api/simulation/tick | One ordinary client-driven tick, RUNNING only |
| POST | /api/simulation/reset | Any -> STOPPED, restore initial default network and clear traffic |
| OPTIONS | Any listed path | 200 `{"ok":true}`, CORS preflight; no state mutation |

All successful lifecycle POSTs return the full new snapshot with status 200. They accept no parameters: an empty body, whitespace or `{}` only. Stop and tick extend the originally proposed endpoints to provide explicit lifecycle and frontend scheduling semantics. C++ `Simulation::runTicks` is not exposed as an HTTP batch endpoint.

Vehicle request schema (all three properties required, any order, no extra/duplicate keys):

```json
{"type":"NORMAL","source":0,"destination":3}
```

Emergency example:

```json
{"type":"AMBULANCE","source":1,"destination":3}
```

Endpoints are integers 0..3. Integers may not be strings, booleans, decimals or exponent notation. Types are case sensitive. Source=destination is supported and creates an immediately completed trip. IDs are assigned by the engine, never accepted from request data. Full origin lanes or the 128-record limit give 409 without consuming an ID or incrementing generated counts. Completed records still consume a slot until reset. Both creation endpoints register emergency types through the engine automatically.

Example first creation response (values depend on state):

```json
{"vehicleId":1,"currentTick":0}
```

## Full state contract

Root properties are `schemaVersion: 1`, `simulation`, `statistics`, `roads`, `intersections`, `vehicles`, `emergency`. All arrays are JSON arrays even when empty. IDs and ticks are integers. Percentages/averages/progress are JSON numbers. This response is a transient view; a new reset reuses vehicle IDs.

### Simulation

| Field | Type and meaning |
|---|---|
| status | STOPPED, RUNNING or PAUSED |
| currentTick | Sole engine tick, initially 0 |
| tickDurationMs | 1000 logical ms per tick; not an automatic timer |
| advancement | CLIENT_DRIVEN |

### Statistics

| Field | Definition |
|---|---|
| totalGenerated | All successfully generated records since reset |
| waitingVehicles / travellingVehicles / blockedVehicles / completedVehicles | Counts of the four engine statuses; sum equals generated |
| totalWaitingTime | Sum of cumulative queued ticks over all generated vehicles |
| averageWaitingTime | Total queued ticks / totalGenerated, or 0 if empty |
| maximumWaitingTime | Largest cumulative per-vehicle queued wait, or 0 |
| totalIntersections | 4 configured graph vertices |
| activeIntersections | Intersections with nonempty queues at this instant |
| totalQueuedVehicles | Sum of lane queue lengths, equal to waitingVehicles |
| totalLaneCapacity | Sum of configured movement-lane capacities |
| emergencyVehiclesGenerated | Successfully created ambulance/fire-truck records |
| emergencyVehiclesHandled | Emergency records with COMPLETED trip status |
| congestionPercent | Queued/capacity *100, or 0 for zero capacity |
| congestion | LOW <40, MODERATE 40..<75, HIGH >=75 |
| simulationTick | Same tick as simulation.currentTick |
| processedPerIntersection | Array of `{id, processedVehicles}` counting departures |

Waiting includes active and completed trips, excludes travel and blocked-road time, and follows end-of-tick queue sampling. These are simulation thresholds and discrete statistics, not real-world engineering estimates.

### Roads

Each directed edge is `{from, to, travelCost, direction: "DIRECTED", capacity: null}`. `travelCost` is positive logical ticks. A bidirectional road appears as two directed edges (10 entries in the default graph). Road capacity is unmodeled, so it is explicitly null; lane queue capacity is a separate field. Coordinates are omitted; Module 4 supplies a fixed layout indexed by intersection ID.

### Intersections, lanes and signals

Each intersection has `id`, `congestion`, `congestionPercent`, `queuedVehicles`, `processedVehicles`, `lanes`, `signal`.

Each lane has:

- `laneId`: engine ID `from*4+to`.
- `movement`: compact signal movement index within this intersection (different from laneId).
- `nextIntersection`: directed lane destination.
- `capacity`, `queueLength`: real lane bounds/count.
- `frontVehicleId`: actual queue front, or null when empty.
- `vehicleIds`: current members **sorted by vehicle ID**, retained for schema-v1 compatibility.
- `orderedVehicleIds`: current members in exact FIFO order, front to rear. Added on 2026-11-12 without changing existing fields. Use this array for lane rendering; its first entry equals frontVehicleId when nonempty. It is copied non-destructively from the manual linked queue.

Signal has `state` (RED/YELLOW/GREEN), `activeMovement` (index or null), `remainingTicks` and `emergencyGreen` (boolean). When YELLOW, activeMovement still identifies that yellow movement. Other lanes are red. All-red has null activeMovement. The engine's countdown represents discrete phase intervals; the frontend must not advance it locally as authoritative state.

### Vehicles

| Field | Type and meaning |
|---|---|
| id | Engine-assigned positive ID |
| type | NORMAL, AMBULANCE, FIRE_TRUCK |
| status | WAITING, TRAVELLING, BLOCKED, COMPLETED |
| source | Original start intersection |
| currentIntersection | Last accepted intersection; remains the road origin while travelling or blocked |
| destination | Final destination |
| nextIntersection | Next route vertex, null once completed |
| route | Full engine Dijkstra route, array of intersection IDs |
| routePosition | Index of last accepted route vertex |
| currentRoad | `{from,to}` while TRAVELLING/BLOCKED, null otherwise |
| remainingTravelTicks | Engine countdown; 0 when not travelling |
| roadProgress | `1 - remainingTravelTicks / travelCost` on a road, null otherwise |
| waitingTime | Cumulative queued ticks across this trip |
| creationTick | Hash record arrivalTime (generation tick) |

A new departure has progress 0 and its full road countdown. BLOCKED has progress 1 but is not COMPLETED: it waits at the road end for receiving-lane capacity. Progress is null for WAITING/COMPLETED; use currentIntersection to place those vehicles. No fake positions, speeds or coordinates are returned.

Road-end admission now uses earliest road-arrival tick first, with vehicle ID breaking simultaneous-arrival ties. Vehicles cannot pass an earlier blocked vehicle on the same directed road, even when they want different outgoing lanes. Different roads merge by that same deterministic ordering. This is an admission rule, not car-following physics.

### Emergency

`active` is a boolean, `vehicleId` identifies the one active request or is null, `status` is ACTIVE if active, otherwise PENDING when pendingCount>0, otherwise NONE. `pendingCount` counts valid pending tickets, not stale heap entries. `tickets` contains each vehicle's latest registered ticket: `{vehicleId, intersectionId, movement, sequenceNumber, status}`. Ticket status is PENDING, ACTIVE or SERVED. SERVED is latest movement service, not whole-trip completion. Tickets may be replaced at later intersections and remain visible after service until reset. An emergency created at its destination needs no ticket.

## Errors and transport contract

Errors use `{"error":{"message":"explanation"}}`. No user input is echoed as unescaped text.

| HTTP status | Meaning |
|---|---|
| 200 / 201 | Successful read/command / vehicle created |
| 400 | Malformed JSON/framing, unknown or duplicate field, invalid type/endpoints, unsupported chunking/Expect |
| 403 | Disallowed browser Origin |
| 404 | Unknown exact route (no query-string routes) |
| 405 | Unsupported method for a known path |
| 408 | Request deadline exceeded |
| 409 | Invalid lifecycle transition, full lane/record limit, or engine command rejection |
| 411 | Missing Content-Length on POST |
| 413 | Body larger than 4096 bytes |
| 415 | POST is not application/json |
| 431 | Headers larger than 8192 bytes |
| 500 | Unexpected backend exception; process must restart |
| 503 | Faulted backend if called again before process exit |

HTTP/1.1, IPv4 loopback only, one request per connection, no TLS/chunking/keep-alive. Host must be `127.0.0.1:8080` or `localhost:8080`. POST must have Content-Length and Content-Type `application/json` (charset parameter accepted). GET/OPTIONS have no body. Requests are processed sequentially with a 3-second deadline; a slow client can delay others until timeout. Do not expose this educational server publicly. The engine is not transactional on allocation failure; the server stops on unexpected faults rather than claiming rollback.

CORS origin is exactly `http://127.0.0.1:5500`, configured in TrafficConfig.h. No wildcard or credentials. Same-origin requests at the API host are permitted; tools without Origin are permitted. Other origins including `null` are rejected before mutation. Serve the future dashboard through a local HTTP server, not file://. Changing the allowed origin requires rebuild.

Transport errors preserve CORS when a complete bounded header block contains exactly one valid allowed Origin, regardless of where it appears relative to the failing header. Duplicate, malformed or foreign origins never receive that header. Incomplete/over-limit header blocks that cannot be fully validated deliberately have no CORS grant; the browser may expose those errors as network failures. A 405 Allow header lists only the methods supported by that exact route, plus OPTIONS.

## PowerShell and curl.exe examples

Run from the inner project folder. First build and start the server in one terminal:

```powershell
./scripts/Build.ps1
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
./build/trafficmind.exe --server
```

Use a second terminal:

```powershell
$base = 'http://127.0.0.1:8080'
Invoke-RestMethod "$base/api/health"
Invoke-RestMethod "$base/api/vehicles" -Method Post -ContentType 'application/json' -Body '{"type":"NORMAL","source":0,"destination":3}'
Invoke-RestMethod "$base/api/emergency" -Method Post -ContentType 'application/json' -Body '{"type":"AMBULANCE","source":1,"destination":3}'
Invoke-RestMethod "$base/api/simulation/start" -Method Post -ContentType 'application/json' -Body '{}'
Invoke-RestMethod "$base/api/simulation/tick" -Method Post -ContentType 'application/json' -Body '{}'
Invoke-RestMethod "$base/api/simulation/pause" -Method Post -ContentType 'application/json' -Body '{}'
Invoke-RestMethod "$base/api/simulation/step" -Method Post -ContentType 'application/json' -Body '{}'
Invoke-RestMethod "$base/api/state" | ConvertTo-Json -Depth 20
Invoke-RestMethod "$base/api/simulation/reset" -Method Post -ContentType 'application/json' -Body '{}'
curl.exe -i http://127.0.0.1:8080/api/health
curl.exe -i -X POST http://127.0.0.1:8080/api/simulation/step -H 'Content-Type: application/json' --data-binary '{}'
```

For curl vehicle creation on Windows PowerShell 5.1, avoid native-command quote stripping by writing a UTF-8 JSON file:

```powershell
[IO.File]::WriteAllText((Join-Path (Get-Location) 'build/request.json'), '{"type":"NORMAL","source":0,"destination":3}', (New-Object Text.UTF8Encoding($false)))
curl.exe -i http://127.0.0.1:8080/api/vehicles -H 'Content-Type: application/json' --data-binary '@build/request.json'
```

For automated checks, stop the manual server then run `./tests/TestHttp.ps1`. It owns its test server and checks real framing, JSON, errors, lifecycle, congestion invariants, completion and reset. See [verification](Module3_Verification.md) for observed results.

## Connecting Module 4

Serve the frontend at the allowed origin; fetch `/api/state` for rendering. POST commands with JSON and inspect HTTP status before updating the view. While RUNNING, await each `/api/simulation/tick` response before scheduling the next request; do not run overlapping intervals. Use returned state as authoritative. Polling GET is safe but does not simulate time. Stop ordinary ticking while paused/stopped, keep manual step explicit, clear ID-based selection on reset, and use currentRoad/progress with a fixed vertex layout for travel animation. No frontend files or frameworks are included in Module 3.
