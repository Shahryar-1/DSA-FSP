# Module 4 — TrafficMind frontend

The React dashboard presents the existing C++ engine through one simulation screen with optional detail dialogs. It does not simulate traffic, replace DSA structures, or modify the C++ algorithms. Read the verified [frontend contract](Frontend_API_Contract.md) before changing data mappings.

## Run on Windows

Open the **inner project directory containing `main.cpp`**, `frontend/`, and `scripts/` in VS Code. Node 22.12+ (tested with Node 24.13) and the existing MSYS2 UCRT64 compiler/runtime are required.

Terminal 1, from that directory:

```powershell
./scripts/Build.ps1 -Target App
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
./build/trafficmind.exe --server
```

Terminal 2:

```powershell
cd frontend
npm.cmd ci
npm.cmd run dev
```

Open **http://127.0.0.1:5500**. Keep both terminals running. Use the exact address because the backend allows that Origin. Vite refuses to silently move to another port. There are no additional environment variables, API keys or cloud services. Existing C++ VS Code tasks are unchanged. If Windows blocks execution, resolve it through approved environment administration; do not disable protections or treat the UI as verified against a running server.

Production build/local preview:

```powershell
cd frontend
npm.cmd run build
npm.cmd run preview
```

Stop the dev server before preview; both bind 5500. Preview also proxies to the running C++ backend. `dist/` by itself requires a host with equivalent `/api` routing; opening it with `file://` is unsupported. Stop each terminal with Ctrl+C when finished.

## Architecture and files

| Area | Files | Responsibility |
|---|---|---|
| Application | `frontend/src/main.jsx`, `App.jsx` | React root, single screen, connection/error UI, selection |
| Shell | `components/layout/DetailDialog.jsx` | Native modal, Escape handling, focus containment and scroll lock |
| Shared display | `components/Common.jsx` | Real KPI values, badges, signals, congestion, empty states |
| Commands | `components/simulation/SimulationControls.jsx`, `VehicleForm.jsx` | Lifecycle, general creation, emergency dispatch |
| Network | `components/traffic/TrafficNetwork.jsx`, `Inspector.jsx`, `VehicleTable.jsx` | SVG, queue and route inspection, filtered registry |
| Charts | `components/charts/TrafficCharts.jsx`, `Statistics.jsx`, `index.jsx` | Lazy-loaded Recharts and meaningful empty states |
| Previous compositions | `pages/`, `components/layout/AppLayout.jsx` | Retained reference files; no longer imported by the application |
| Session | `hooks/useTrafficSimulation.js`, `services/SimulationSession.js` | React lifecycle plus one serialized request scheduler |
| HTTP | `services/trafficApi.js` | Central Fetch API, JSON parsing, errors, cancellation and timeout |
| Validation/layout | `utils/snapshot.js`, `networkLayout.js` | Authoritative schema checks, bounded observations, SVG geometry |
| Design | `styles/global.css`, `components.css` | Simplified theme, responsive screen and shared detail styling; old layout.css is no longer imported |
| Build | `package.json`, `package-lock.json`, `vite.config.js`, `index.html` | Locked dependencies, local proxy and build |
| Tests | `tests/model.test.js`, `integration.js`, `localServers.js`, `preview.js`, `fixtures/serializer_snapshots.json` | Logic, real server integration and temporary browser preview |

React hooks hold one session view. The session class isolates asynchronous scheduling so it can be tested without a browser or a state-management framework. The map, form, summaries and dialogs share that snapshot. Separate analytics/vehicles endpoint polling is unnecessary and could mix ticks; the dashboard intentionally uses the coherent full state.

## Design and interaction

The November 13 redesign follows the installed design-taste-frontend skill's typography, equal edges, restrained color, meaningful whitespace and quiet interaction guidance, adapted to the user's request for a simple simulation app. It uses a navy/charcoal surface, mint action color, Segoe UI/system fonts, and existing Lucide icons. No remote fonts or decorative image dependencies are needed.

- **Main screen:** large interactive map, Start/Pause/Resume (Continue after reconnect), Step and Reset; one form for cars, ambulances and fire trucks.
- **Summary:** active vehicles, completed trips and average queue wait.
- **Map details:** click or keyboard-activate an intersection, road or vehicle to inspect its actual state. Vehicle routes link to intersection details.
- **Vehicles:** status-filtered registry including completed trips, with emergency movement-ticket records when relevant.
- **Statistics:** lazily loaded observed throughput/wait history, occupancy, vehicle distribution and emergency outcomes.

Below 800 px, the form moves beneath the map. Narrow-phone route fields stack to avoid truncating intersection IDs. Tables scroll inside dialogs. Native dialog behavior contains focus and supports Escape; labels, focus outlines, a skip link, status/error announcements and reduced-motion support are present. Dense map records remain easier to inspect through the Vehicles list on phones.

The former sidebar, five-page navigation and six-card KPI row are no longer mounted. Original page composition files are retained as unused reference code. API, validation, scheduling, C++ algorithms and manual DSA implementations are unchanged.
## State and simulation controls

1. Initial GET is validated, then displayed. A 1000 ms timeout schedules the next operation only after the previous one finishes.
2. Start and Resume await the lifecycle response before enabling client-driven ticking. Start does not advance a tick itself.
3. One promise chain serializes polling, commands and follow-up reads. There is no `setInterval` and no overlapping request stream within the session.
4. A user command increments a generation token and cancels the pending timer. Pause/Stop/Reset disable driving immediately; a tick already received by the server is allowed to finish, then the command runs. Cancelling a request cannot undo a server mutation.
5. Step requests one manual tick regardless of lifecycle. The backend Stop command retains state; the simplified UI uses Pause and Reset. Reset uses the confirmed backend response, clears selection/form messages/history and remounts map components.
6. A busy guard rejects duplicate command submissions. Unmount aborts the pending fetch and clears timers; React StrictMode cleanup cannot leave an old ticking loop active.
7. HTTP failures stop driving. Connectivity failures mark the existing snapshot stale, disable unsafe controls, freeze interpolation and continue GET reconnection attempts. There is no automatic mutation retry.
8. After reload/reconnect into RUNNING state, explicitly choose “Continue.” Use one controlling tab. The backend has no cross-client ownership/locking endpoint.

## SVG visualization and correctness

The four presentation coordinates are fixed in `networkLayout.js`; only actual `roads` entries are drawn. Reciprocal directed edges are offset in opposite directions and have arrowheads and travel-cost labels. Selection reveals exact road endpoints/cost, node queues or vehicle details.

On-road positions map the backend `roadProgress` onto that directed edge. A car marker is drawn only for a real record. Consecutive validated ticks on the **same edge** may use a 650 ms CSS transform transition; route changes, gaps, manual steps while paused/stopped and reconnect/reset snap to authoritative positions. There is no extrapolation beyond a received snapshot and no local traffic timer. Pause removes the transition and freezes the marker at the latest authoritative position. Completed records disappear from the map.

Waiting vehicles occupy schematic queue trays below their node, in exact front-to-rear order from `orderedVehicleIds`. These are diagram slots, not physical road distances. Normal cars are cyan, ambulances pink and fire trucks amber with a cross marker; no unnecessary flashing is used. At high density, identical road-progress records may overlap because the engine does not expose physical spacing; the registry and inspector still expose every record.

Signals display backend phase and remaining ticks without inventing a wall-clock countdown. Only the reported active movement receives its GREEN/YELLOW phase; all other movement lanes show red. Emergency route highlighting uses the selected vehicle's actual engine route, never frontend routing.

## Emergency semantics

The dispatch form uses real intersection options and allows matching source/destination (immediate completion). It awaits creation plus a state refresh and shows backend validation errors. Priority 3/2 is explicitly labeled the engine type policy; an ACTIVE ticket is a request for safe priority, not proof the signal is already green. SERVED concerns one movement, while COMPLETED concerns the entire trip. The UI does not present retained latest tickets as a full event history.

## Analytics

History contains at most 120 distinct observed ticks. Same-tick updates replace the latest point, useful when creating vehicles without advancing time. Gaps are not backfilled; chart dots are actual observations. Reconnect and reset clear the series. No history is persisted across reloads. Throughput is cumulative departures; a trip can contribute at multiple intersections. Average wait includes every generated record, including completed trips. Congestion is occupancy of outgoing movement queues, not road density. Units and populations are shown in chart notes.

Charts load lazily so Recharts does not block the application shell. The chart implementation follows the official [Recharts container documentation](https://recharts.github.io/api/ResponsiveContainer/); proxy/strict-port settings follow [Vite server options](https://vite.dev/config/server-options).

## Test commands

From `frontend/`:

```powershell
npm.cmd test
npm.cmd run build
# Stop manual C++/Vite servers first. This owns fresh servers on 8080 and 5500.
npm.cmd run test:integration
```

The logic suite uses four **actual C++ serializer outputs**, copied from `build/serializer_snapshots.json` after `TestSerializer`. They are test fixtures only; production source never imports them. The integration suite starts the built C++ executable and Vite, validates real snapshots through the proxy, runs commands, tests capacity rejection and deliberately stops its owned backend to verify offline behavior. It refuses occupied ports and cleans up its children in `finally`. Node is frontend/test infrastructure, not a replacement backend.

Optional temporary combined browser preview (ports free, C++ already built):

```powershell
node tests/preview.js
```

This owns both local servers, stops them with Ctrl+C and expires after one hour. Normal usage is the two-terminal workflow above.

Backend regressions from the inner root:

```powershell
./scripts/Build.ps1 -Target All
$env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
./build/test_all.exe
./build/test_engine_all.exe
./build/test_backend_all.exe
```

See [Module4_Verification.md](Module4_Verification.md) for measured results and browser checks.

## Limitations

No new C++ fields or algorithms are needed. No geographic coordinates, physical car spacing, road capacity, full emergency event log, signal override or fixed-time comparison is exposed. Existing 128-record-per-reset limit includes completed vehicles. Use one controlling tab; the dashboard cannot prevent other API clients from independently advancing the engine. An external reset hidden between polls can be indistinguishable without a run epoch. Wall-clock tick frequency includes request latency and browser background throttling. The project remains local to Windows; it is not a hosted multi-user traffic service.

