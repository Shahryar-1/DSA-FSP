#ifndef TRAFFICMIND_DEMONSTRATIONS_H
#define TRAFFICMIND_DEMONSTRATIONS_H
void demonstrateQueue();             // LinkedQueue: FIFO lane
void demonstrateEmergencyHeap();     // max-heap of emergency calls
void demonstrateMinHeap();           // min-heap used by Dijkstra, top-K and signals
void demonstrateGraphAlgorithms();   // BFS, DFS, Dijkstra, A*, critical intersections
void demonstrateRouting(int source, int destination); // fastest vs shortest vs alternatives
void demonstrateRushHour();          // 20 simulated minutes, dashboard
void demonstrateAccident();          // road closure, rerouting, ambulance + police
void demonstrateEmergencyPriority(); // priority off vs on on identical traffic
void demonstrateSignalComparison();  // fixed timers vs heap-based smart signals
bool demonstrateExport(const char* directory);
bool demonstrateExportAll(const char* directory); // every scripted scenario plus scenarios.json for the frontend
void runAllScenarios();              // non-interactive tour of everything above
#endif
