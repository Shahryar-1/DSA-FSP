# Module 4 frontend API contract

Verified against `backend/ApiServer.cpp`, `StateSerializer.cpp`, `AnalyticsManager.cpp`, `Simulation.cpp`, `config/TrafficConfig.h`, the engine and real loopback responses on 2026-11-12. The complete backend field reference remains [API_Documentation.md](API_Documentation.md).

## Address and compatibility

- C++ API: `http://127.0.0.1:8080`.
- Dashboard: **`http://127.0.0.1:5500`**. Use this exact hostname; `localhost:5500` has a different Origin.
- Browser service base: `/api`. Vite development and preview proxy `/api` to `http://127.0.0.1:8080`, changing Host while preserving Origin. Both use strict port 5500 and loopback binding.
- No C++ changes are required. No public deployment is configured; this dashboard depends on the local Windows backend.
- JSON schema version 1, including the additive `orderedVehicleIds` field from the audit corrections.

## Endpoint inventory

| Method | Endpoint | Result | Dashboard usage |
|---|---|---|---|
| GET | `/api/health` | `{status:"ok",schemaVersion:1}` | Integration startup check |
| GET | `/api/state` | Full snapshot | Initial load and serialized polling |
| GET | `/api/analytics` | Statistics object | Available; not separately polled |
| GET | `/api/intersections` | Intersection array | Available; read from coherent snapshot |
| GET | `/api/vehicles` | All vehicle records | Available; read from coherent snapshot |
| POST | `/api/vehicles` | 201 `{vehicleId,currentTick}` | General creation form |
| POST | `/api/emergency` | 201 `{vehicleId,currentTick}` | Emergency form |
| POST | `/api/simulation/start` | Snapshot; STOPPED → RUNNING | Start, no tick itself |
| POST | `/api/simulation/pause` | Snapshot; RUNNING → PAUSED | Pause |
| POST | `/api/simulation/resume` | Snapshot; PAUSED → RUNNING | Resume |
| POST | `/api/simulation/stop` | Snapshot; running/paused → STOPPED | Stop; retains traffic |
| POST | `/api/simulation/step` | Snapshot; +1 tick in any state | Manual Step |
| POST | `/api/simulation/tick` | Snapshot; +1 tick only while RUNNING | Sequential automatic driver |
| POST | `/api/simulation/reset` | Snapshot; empty STOPPED engine, tick 0 | Reset |
| OPTIONS | Any listed endpoint | `{ok:true}` | Backend preflight support |

Lifecycle requests send JSON `{}`. Vehicle requests send exactly:

```json
{"type":"NORMAL","source":0,"destination":3}
```

Types are NORMAL, AMBULANCE or FIRE_TRUCK; `/api/emergency` rejects NORMAL. Endpoints are integer graph IDs 0–3. Matching source and destination is valid and creates an immediately completed trip. No batches, arbitrary properties or client-generated IDs are sent. Creation is followed by an awaited GET snapshot before updating displayed metrics.

## Snapshot fields used by the frontend

Root: `schemaVersion`, `simulation`, `statistics`, `roads`, `intersections`, `vehicles`, `emergency`.

**Simulation:** `status` (STOPPED/RUNNING/PAUSED), `currentTick`, `tickDurationMs` (1000 logical ms), `advancement` (CLIENT_DRIVEN). GET never advances time. Automatic requests are scheduled 1000 ms after the previous operation finishes, so network latency can lower wall-clock speed. Phase counts and waiting units remain logical ticks.

**Statistics:** `totalGenerated`, `waitingVehicles`, `travellingVehicles`, `blockedVehicles`, `completedVehicles`, `totalWaitingTime`, `averageWaitingTime`, `maximumWaitingTime`, `totalIntersections`, `activeIntersections`, `totalQueuedVehicles`, `totalLaneCapacity`, `emergencyVehiclesGenerated`, `emergencyVehiclesHandled`, `congestionPercent`, `congestion`, `simulationTick`, `processedPerIntersection:[{id,processedVehicles}]`.

Mappings:

- Active = waiting + travelling + blocked; completed records remain in the registry.
- Mean wait is cumulative queued ticks / all generated records, including completed trips. It excludes travel and road-end blocking.
- Occupancy is queued / outgoing movement-lane capacity × 100. LOW < 40%; MODERATE < 75%; HIGH ≥ 75%.
- Processed means intersection **departures**, not distinct completed trips. The history chart sums intersection departure counters; it is explicitly labeled cumulative.
- Emergency handled means COMPLETED emergency trips, not SERVED movement tickets.

**Roads:** `{from,to,travelCost,direction:"DIRECTED",capacity:null}`. Default graph has 10 directed edges: both directions of 0–1, 0–2, 1–2, 1–3, 2–3. Every drawn road comes from this array. Cost is logical travel ticks. Road capacity is not modeled.

**Intersection:** `id`, `congestion`, `congestionPercent`, `queuedVehicles`, `processedVehicles`, `lanes`, `signal`. Each lane has `laneId`, `movement`, `nextIntersection`, `capacity`, `queueLength`, `frontVehicleId`, legacy ID-sorted `vehicleIds`, and exact FIFO `orderedVehicleIds`. Movement is a compact signal index, distinct from laneId. Lane cards and map queue trays use **orderedVehicleIds**.

**Signal:** `state` (RED/YELLOW/GREEN), `activeMovement` (index or null), `remainingTicks`, `emergencyGreen`. Only the active movement has the reported phase; other movement cards show RED. Yellow retains its movement. There is no local countdown or manual override.

**Vehicle:** `id`, `type`, `status`, `source`, `currentIntersection`, `destination`, `nextIntersection`, `route`, `routePosition`, `currentRoad`, `remainingTravelTicks`, `roadProgress`, `waitingTime`, `creationTick`. Status values:

| Status | Presentation |
|---|---|
| WAITING | Node queue tray, exact FIFO order; no road progress |
| TRAVELLING | Directed currentRoad, interpolated between validated progress snapshots |
| BLOCKED | At currentRoad end, progress 1; never reported as complete |
| COMPLETED | Removed from map, retained in registry and totals |

`currentIntersection` remains the origin while on a road. `currentRoad` and progress are null off-road. Progress is `1 - remainingTravelTicks / travelCost`; a departure starts at zero. The frontend never calculates routes or independently advances travel.

**Emergency:** `active`, `vehicleId`, `status` (ACTIVE/PENDING/NONE), `pendingCount`, `tickets:[{vehicleId,intersectionId,movement,sequenceNumber,status}]`. Ticket status is PENDING/ACTIVE/SERVED. Only the latest ticket per vehicle is exposed; these are not an event log. Trip status and latest ticket are separate columns. The UI labels the type-priority convention from `EmergencyManager.cpp` explicitly: ambulance 3, fire truck 2; this is not a serialized runtime priority field. Signal preemption display comes from `emergencyGreen`.

## Validation, errors and reset

The service checks schema, enum values, finite metrics, valid road endpoints/routes, vehicle counts, unique IDs, FIFO lengths/fronts/membership, phase data and ticket references. An incompatible snapshot marks the connection unavailable and is not rendered. There is no mock-data fallback.

Errors use `{error:{message:"..."}}`. Display actual backend errors: 400 malformed input, 403 Origin rejection, 404 route, 405 method, 408 timeout, 409 state/capacity/record-limit conflict, 411 missing length, 413 body too large, 415 content type, 431 headers too large, 500/503 backend fault. Transport/non-JSON errors explain connectivity failure. Mutations are never automatically retried after timeout; the result may already have been applied. Polling resumes to obtain authoritative state.

Reset clears selection, animated components, form success messages and bounded history. Tick rollback or generated-count rollback also detects an externally observed reset. Reconnect begins new observed history. The API has no run epoch; an external reset followed by regeneration to indistinguishable counters between polls cannot reliably be detected. Use one controlling browser tab; there is no backend driver lease. A reloaded RUNNING session requires the explicit “Drive ticks in this tab” button to restart local progression.

## Missing data and deliberate limits

- Coordinates: supplied as documented schematic presentation coordinates keyed by ID, not geographic data.
- Road capacity, physical spacing/speed, geographic directions: unavailable. No invented physical measurements.
- Intersection mean wait: derived from cumulative `waitingTime` of currently queued records; label explicitly states this population.
- Historical logs: bounded browser-session samples only, maximum 120 distinct observed ticks. Same-tick responses replace that tick's point; no backfilled samples.
- Fixed-time baseline/comparison and manual override endpoints: absent; omitted.
- Full emergency event history and numeric runtime ticket priority: absent; latest ticket and documented type policy are shown.
- No backend change is necessary for the implemented features. A future robust multi-client history feature would need a read-only run identifier; a reliable fixed-time comparison would need explicit engine scenario/mode support.
