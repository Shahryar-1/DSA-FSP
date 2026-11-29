#include "Demonstrations.h"
#include "../dsa/LinkedQueue.h"
#include "../dsa/EmergencyPriorityQueue.h"
#include "../dsa/MinHeap.h"
#include "../sim/MapLoader.h"
#include "../sim/Scenario.h"
#include "../sim/JsonExport.h"
#include "../sim/Export.h"
#include <cstdio>
#include <iostream>

static const char* typeName(VehicleType t) {
    return t == AMBULANCE ? "ambulance" : (t == FIRE_TRUCK ? "fire truck" : (t == POLICE_CAR ? "police car" : "vehicle"));
}
static void printRoute(const RoadGraph& g, const RouteResult& r, const char* unit, double divisor) {
    for (int i = 0; i < r.nodeCount; ++i) { std::printf("%s%s", i ? " -> " : "", g.getNode(r.nodes[i])->name); }
    std::printf("\n    %d roads, %.1f %s\n", r.nodeCount - 1, r.cost / divisor, unit);
}

void demonstrateQueue() {
    std::cout << "\n=== Queue: vehicles waiting at a signal (FIFO) ===\n";
    LinkedQueue lane;
    for (int id = 101; id <= 105; ++id) { lane.enqueue(id); }
    std::cout << "Lane after 5 arrivals:"; lane.display();
    int released;
    lane.dequeue(released);
    std::cout << "Green light releases vehicle " << released << "; remaining:"; lane.display();
}
void demonstrateEmergencyHeap() {
    std::cout << "\n=== Max-heap: emergency calls served by priority ===\n";
    EmergencyPriorityQueue calls;
    calls.insert({1, 21, 5, 0, 14, POLICE_CAR});
    calls.insert({2, 53, 6, 1, 19, AMBULANCE});
    calls.insert({3, 32, 7, 2, 9, FIRE_TRUCK});
    calls.insert({4, 43, 8, 3, 15, AMBULANCE});
    EmergencyRequest next;
    while (calls.extractMax(next)) {
        std::printf("Dispatch request %d: %s, priority %d (called at t=%d)\n", next.requestId, typeName(next.type), next.priority, next.requestTime);
    }
}
void demonstrateMinHeap() {
    std::cout << "\n=== Min-heap: what Dijkstra and top-K congestion use ===\n";
    MinHeap heap;
    long long keys[] = {42, 7, 19, 3, 25};
    for (int i = 0; i < 5; ++i) { heap.push(keys[i], i); }
    HeapItem item;
    std::cout << "Pop order (smallest key first):";
    while (heap.pop(item)) { std::cout << " " << item.key; }
    std::cout << "\n";
}
void demonstrateGraphAlgorithms() {
    std::cout << "\n=== Graph algorithms on the sample city ===\n";
    RoadGraph* g = buildSampleCity();
    int order[MAX_NODES], length;
    g->bfs(0, order, MAX_NODES, length);
    std::cout << "BFS from Gate Chowk (" << length << " intersections reached):";
    for (int i = 0; i < 6; ++i) { std::cout << " " << g->getNode(order[i])->name << ","; }
    std::cout << " ...\n";
    g->dfs(0, order, MAX_NODES, length);
    std::cout << "DFS from Gate Chowk (" << length << " reached):";
    for (int i = 0; i < 6; ++i) { std::cout << " " << g->getNode(order[i])->name << ","; }
    std::cout << " ...\n";
    int cut[MAX_NODES], cutCount;
    g->articulationPoints(cut, MAX_NODES, cutCount);
    std::cout << "Critical intersections (closing one cuts the city in two):";
    for (int i = 0; i < cutCount; ++i) { std::cout << " " << g->getNode(cut[i])->name << ";"; }
    std::cout << "\nConnected components: " << g->connectedComponents() << "\n";
    RouteResult dijkstra, astar;
    int settled, expanded;
    g->shortestPath(0, 19, COST_TIME, dijkstra, 0, &settled);
    g->aStar(0, 19, COST_TIME, astar, &expanded);
    std::printf("Dijkstra Gate Chowk -> Ring Road South: %.1f s, settled %d intersections\n", dijkstra.cost / 10.0, settled);
    std::printf("A*       Gate Chowk -> Ring Road South: %.1f s, expanded %d intersections\n", astar.cost / 10.0, expanded);
    delete g;
}
void demonstrateRouting(int source, int destination) {
    std::cout << "\n=== Route recommendation ===\n";
    RoadGraph* g = buildSampleCity();
    if (source < 0 || destination < 0 || source >= g->getVertexCount() || destination >= g->getVertexCount() || source == destination) {
        std::cout << "Choose two different intersection numbers between 0 and " << g->getVertexCount() - 1 << ".\n";
        delete g; return;
    }
    // Put some load on the network so time and distance disagree.
    SimConfig config; Simulation sim(g, config); sim.run(400);
    RouteResult fastest, shortest, fewest;
    std::printf("From %s to %s (traffic at tick %d)\n", g->getNode(source)->name, g->getNode(destination)->name, sim.getTick());
    if (!g->shortestPath(source, destination, COST_TIME, fastest)) { std::cout << "No route exists.\n"; delete g; return; }
    g->shortestPath(source, destination, COST_DISTANCE, shortest);
    g->bfsPath(source, destination, fewest);
    std::cout << "Fastest (Dijkstra, current congestion):\n  "; printRoute(*g, fastest, "seconds", 10.0);
    std::cout << "Shortest distance (Dijkstra):\n  "; printRoute(*g, shortest, "metres", 1.0);
    std::cout << "Fewest intersections (BFS):\n  "; printRoute(*g, fewest, "hops", 1.0);
    RouteResult alternatives[3];
    int found = g->alternativeRoutes(source, destination, 3, alternatives);
    for (int i = 0; i < found; ++i) { std::printf("Option %d:\n  ", i + 1); printRoute(*g, alternatives[i], "seconds", 10.0); }
    delete g;
}
void demonstrateRushHour() {
    std::cout << "\n=== Rush hour: 20 simulated minutes (08:00-08:20) ===\n";
    RoadGraph* g = buildSampleCity();
    SimConfig config;
    Simulation sim(g, config);
    for (int i = 0; i < 4; ++i) { sim.run(300); if (i == 1 || i == 3) { sim.printDashboard(); } }
    delete g;
}
void demonstrateAccident() {
    std::cout << "\n=== Accident: Civil Hospital -> Court Chowk closed for 5 minutes ===\n";
    RoadGraph* g = buildSampleCity();
    SimConfig config;
    Simulation sim(g, config);
    sim.run(300);
    int road = g->findRoad(6, 7);
    int reroutesBefore = sim.getStats().reroutes;
    sim.reportAccident(road, 300, 4);
    std::printf("t=%d: road closed (both directions), ambulance and police requested. Components: %d\n", sim.getTick(), g->connectedComponents());
    sim.run(300);
    std::printf("t=%d: incident cleared automatically; open roads again. Reroutes during incident: %d\n",
                sim.getTick(), sim.getStats().reroutes - reroutesBefore);
    sim.run(300);
    sim.printDashboard();
    delete g;
}
void demonstrateEmergencyPriority() {
    std::cout << "\n=== Emergency priority: same traffic, priority off vs on ===\n";
    std::cout << "(4 calls of different severity during heavy rush hour; only 2 units may be out at once)\n";
    ScenarioSpec spec;
    spec.emergencies = true; spec.warmupTicks = 400; spec.totalTicks = 1000;
    spec.config.baseSpawnPerMille = 1100;
    ScenarioResult off, on;
    spec.config.emergencyPriority = false; off = runScenario(spec);
    spec.config.emergencyPriority = true;  on = runScenario(spec);
    std::printf("%-26s %12s %12s\n", "", "priority OFF", "priority ON");
    std::printf("%-26s %10.1f s %10.1f s\n", "emergency on-road time", off.avgEmergencyTravel, on.avgEmergencyTravel);
    std::printf("%-26s %10.1f s %10.1f s\n", "emergency response time", off.avgEmergencyResponse, on.avgEmergencyResponse);
    std::printf("%-26s %12d %12d\n", "emergencies completed", off.emergencyCompleted, on.emergencyCompleted);
    std::printf("%-26s %10.1f s %10.1f s  (cost to other drivers)\n", "normal trip time", off.avgTripSeconds, on.avgTripSeconds);
    std::cout << "Dispatch order (heap, by severity):";
    for (int i = 0; i < on.dispatchCount; ++i) { std::cout << " #" << on.dispatchOrder[i]; }
    std::cout << "\n";
}
void demonstrateSignalComparison() {
    std::cout << "\n=== Signals: fixed timers vs heap-based smart signals ===\n";
    ScenarioSpec spec;
    spec.warmupTicks = 0; spec.totalTicks = 1200;
    ScenarioResult fixedResult, smartResult;
    spec.config.smartSignals = false; fixedResult = runScenario(spec);
    spec.config.smartSignals = true;  smartResult = runScenario(spec);
    std::printf("%-28s %10s %10s\n", "", "fixed", "smart");
    std::printf("%-28s %8.1f s %8.1f s\n", "average trip time", fixedResult.avgTripSeconds, smartResult.avgTripSeconds);
    std::printf("%-28s %8.1f s %8.1f s\n", "average wait per vehicle", fixedResult.avgWaitPerVehicle, smartResult.avgWaitPerVehicle);
    std::printf("%-28s %10d %10d\n", "trips completed", fixedResult.completed, smartResult.completed);
}
bool demonstrateExport(const char* directory) {
    std::cout << "\n=== Export for the frontend ===\n";
    RoadGraph* g = buildSampleCity();
    SimConfig config;
    Simulation sim(g, config);
    sim.run(100);
    sim.reportAccident(g->findRoad(6, 7), 200, 4);
    bool ok = exportRun(sim, directory, 600, 5);
    if (ok) { std::printf("Wrote %s/map.json and %s/frames.jsonl (one frame every 5 ticks).\n", directory, directory); }
    else { std::printf("Could not write to %s (does the folder exist?).\n", directory); }
    delete g;
    return ok;
}
bool demonstrateExportAll(const char* directory) {
    std::cout << "\n=== Export every scenario for the frontend ===\n";
    ExportSummary summaries[16];
    if (exportScenarioCount() > 16 || !exportAllScenarios(directory, summaries)) {
        std::printf("Could not write to %s\n", directory);
        return false;
    }
    for (int i = 0; i < exportScenarioCount(); ++i) {
        std::printf("  %-15s %3d frames  avg trip %6.1f s  avg wait %5.1f s  emergencies %d/%d\n", exportScenarioAt(i).id, summaries[i].frames,
                    summaries[i].avgTripSeconds, summaries[i].avgWaitPerVehicle, summaries[i].emergencyCompleted, summaries[i].emergencyRequested);
    }
    std::printf("Wrote %s/scenarios.json and one folder per scenario.\n", directory);
    return true;
}
void runAllScenarios() {
    demonstrateQueue();
    demonstrateEmergencyHeap();
    demonstrateMinHeap();
    demonstrateGraphAlgorithms();
    demonstrateRouting(0, 19);
    demonstrateRushHour();
    demonstrateAccident();
    demonstrateEmergencyPriority();
    demonstrateSignalComparison();
    demonstrateExport("output");
}
