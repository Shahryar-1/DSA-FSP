# TrafficMind

TrafficMind is a C++11 smart traffic management simulation with a plain HTML, CSS and JavaScript replay viewer. The backend models a directed road network, vehicles, congestion, traffic signals, incidents and emergency response. The frontend reads saved JSON recordings and draws the simulation on a canvas.

The browser replays recorded data. It does not run the traffic simulation.

## Features

- Hand-built data structures: linked FIFO queues, a min-heap and an emergency max-priority queue.
- Road graph algorithms: BFS, DFS, Dijkstra, A*, alternative routes and critical-intersection detection.
- Traffic simulation with congestion, fixed or smart signals, road closures, emergency dispatch and priority corridors.
- Seven repeatable scenario recordings, including a 20-intersection city.
- Offline replay viewer with speed controls, frame stepping, timeline seeking, event markers, lane congestion colours, signal lamps, queues and emergency vehicle symbols.

## Repository layout

- `dsa/` — data structures, vehicles and road graph algorithms.
- `sim/` — map loading, simulation, scenarios and JSON export.
- `demo/` — console demonstrations.
- `data/` — source road maps.
- `tests/` — backend unit, simulation and export checks.
- `frontend/` — offline replay viewer, bundled fonts and recorded scenarios.

## Requirements

For the C++ backend:

- A C++11 compiler such as `g++`.
- Windows: PowerShell and `g++` on `PATH` or MSYS2 UCRT64.
- Linux/macOS: `g++` and `make`.

For the frontend:

- Node.js to use the included local server, or Python for Python's built-in HTTP server.
- A modern browser with Canvas 2D.

The bundled recordings mean you can use the frontend without building the C++ backend.

## Run the frontend

From the repository root:

```powershell
cd frontend
node tools/serve.js
```

Open [http://127.0.0.1:8000/](http://127.0.0.1:8000/) in your browser. Keep the terminal open while using the viewer; press **Ctrl+C** to stop the server. If port 8000 is busy, run `node tools/serve.js 8001` and open port 8001.

Choose a scenario from the list and press **Play**. The viewer starts paused. Choose **Emergency, priority on**, then use **Jump to event** to find the emergency vehicles and blue priority corridor. The larger **Big city, rush hour** scenario shows the 20-node map.

For controls, local file imports and frontend notes, see [`frontend/README.md`](frontend/README.md).

## Build and run the C++ backend

### Windows PowerShell

Run these from the repository root:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build.ps1
```

The program opens the console menu. To run the scenario tour or the full test suite:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build.ps1 -Scenarios
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build.ps1 -Test
```

### Linux or macOS

```sh
make run
make scenarios
make test
```

The test suite runs 165 checks.

## Recordings and scenarios

The frontend recordings are in `frontend/data/`. The `frontend/data/scenarios.json` manifest lists the scenarios and comparison pairs. Each scenario folder contains `map.json` and `frames.jsonl`.

- `rush_hour` — heavy traffic on the 3 by 3 grid.
- `accident` — a road closure with ambulance and police response.
- `priority_off` and `priority_on` — the same demand with emergency priority disabled and enabled.
- `signals_fixed` and `signals_smart` — the same demand with fixed and adaptive signals.
- `city_rush_hour` — the larger 20-intersection city.

To regenerate all recordings, build the application, then run:

```text
trafficmind --export-all frontend/data
```

For one scenario, run:

```text
trafficmind --export accident frontend/data
```

The backend uses fixed random seeds so the recordings can be reproduced.

## Map format

Source maps use this text format:

```text
V <vertexCount>
N <id> <x> <y> <J|H|F|P> <name>
R <from> <to> <length_m> <speed_kmh> <capacity> <oneway 0|1>
```

`J`, `H`, `F` and `P` identify junctions, hospitals, fire stations and police stations. Coordinates are in metres. Road lengths should be at least the straight-line distance between endpoints because A* uses that distance as its heuristic.

## Project notes

One simulation tick represents one simulated second. Congestion uses the BPR travel-time function. Closed roads are avoided by route planning, and a two-way incident closes both directions. The simulation supports up to 64 intersections, 1,024 roads and 2,000 active vehicles.

See `sim/` and `dsa/` for implementation details, and `tests/` for examples of the algorithms and simulation behavior.
