#ifndef TRAFFICMIND_EXPORT_H
#define TRAFFICMIND_EXPORT_H
#include "Simulation.h"
// Scripted scenarios that are recorded for the frontend. Each scenario becomes a folder
//   <root>/<id>/map.json and <root>/<id>/frames.jsonl
// and exportAllScenarios also writes <root>/scenarios.json (the manifest the frontend loads).
enum MapChoice { MAP_GRID, MAP_CITY };
enum ScriptKind { SCRIPT_ACCIDENT, SCRIPT_EMERGENCY };
// SCRIPT_ACCIDENT : a = road from node, b = road to node, c = duration in ticks, d = severity 1..5
// SCRIPT_EMERGENCY: a = VehicleType, b = incident node, c = severity 1..5
struct ScriptEvent { int tick; ScriptKind kind; int a, b, c, d; };
static const int MAX_SCRIPT_EVENTS = 8;
struct ExportSpec {
    const char* id;
    const char* title;
    const char* description;
    MapChoice map;
    SimConfig config;
    int totalTicks;
    int frameEvery;          // a frame is saved every N ticks (tick 0 is always saved)
    ScriptEvent events[MAX_SCRIPT_EVENTS];
    int eventCount;
};
struct ExportSummary {
    int frames;
    int ticks;
    int spawned, completed, dropped, reroutes;
    double avgTripSeconds, avgWaitPerVehicle;
    int emergencyRequested, emergencyCompleted;
    double avgEmergencyResponse, avgEmergencyTravel;
};
int exportScenarioCount();
const ExportSpec& exportScenarioAt(int index);
const ExportSpec* findExportScenario(const char* id); // nullptr if unknown
bool makeDirectories(const char* path);               // like mkdir -p; true if the folder can be used
bool exportScenario(const ExportSpec& spec, const char* rootDir, ExportSummary* summary);
bool exportAllScenarios(const char* rootDir, ExportSummary* summaries = 0); // summaries: optional array of exportScenarioCount() entries
#endif
