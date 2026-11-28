#include "Export.h"
#include "MapLoader.h"
#include "JsonExport.h"
#include <cstdio>
#include <cstring>
#ifdef _WIN32
#include <direct.h>
#define TRAFFICMIND_MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define TRAFFICMIND_MKDIR(path) mkdir(path, 0755)
#endif

static const int SCENARIO_COUNT = 7;
static ExportSpec specs[SCENARIO_COUNT];
static bool specsBuilt = false;

static void addEvent(ExportSpec& s, int tick, ScriptKind kind, int a, int b, int c, int d) {
    ScriptEvent& e = s.events[s.eventCount++];
    e.tick = tick; e.kind = kind; e.a = a; e.b = b; e.c = c; e.d = d;
}
static ExportSpec& startSpec(int index, const char* id, const char* title, const char* description, MapChoice map) {
    ExportSpec& s = specs[index];
    s.id = id; s.title = title; s.description = description; s.map = map;
    s.config = SimConfig();
    s.totalTicks = 900; s.frameEvery = 5; s.eventCount = 0;
    return s;
}
static void buildSpecs() {
    if (specsBuilt) { return; }
    specsBuilt = true;
    ExportSpec* s;
    s = &startSpec(0, "rush_hour", "Rush hour", "Heavy morning traffic on the 3 by 3 grid. Watch queues form at the centre signal.", MAP_GRID);
    s->config.baseSpawnPerMille = 700;

    s = &startSpec(1, "accident", "Accident", "A road next to Court Chowk closes. Traffic reroutes and an ambulance and a police car cross the centre.", MAP_GRID);
    s->config.baseSpawnPerMille = 700;
    addEvent(*s, 200, SCRIPT_ACCIDENT, 8, 5, 400, 4);

    // The next two scenarios use identical traffic; only the emergency priority switch differs.
    s = &startSpec(2, "priority_off", "Emergency, priority off", "Three emergency calls in heavy traffic. Emergency vehicles wait in queues like everyone else.", MAP_GRID);
    s->config.baseSpawnPerMille = 1000; s->config.emergencyPriority = false; s->totalTicks = 700;
    addEvent(*s, 150, SCRIPT_EMERGENCY, AMBULANCE, 5, 5, 0);
    addEvent(*s, 150, SCRIPT_EMERGENCY, FIRE_TRUCK, 6, 3, 0);
    addEvent(*s, 150, SCRIPT_EMERGENCY, POLICE_CAR, 0, 2, 0);
    s = &startSpec(3, "priority_on", "Emergency, priority on", "The same three calls with priority: green corridor, and other traffic yields.", MAP_GRID);
    s->config.baseSpawnPerMille = 1000; s->config.emergencyPriority = true; s->totalTicks = 700;
    addEvent(*s, 150, SCRIPT_EMERGENCY, AMBULANCE, 5, 5, 0);
    addEvent(*s, 150, SCRIPT_EMERGENCY, FIRE_TRUCK, 6, 3, 0);
    addEvent(*s, 150, SCRIPT_EMERGENCY, POLICE_CAR, 0, 2, 0);

    // Identical traffic again; only the signal logic differs.
    s = &startSpec(4, "signals_fixed", "Fixed signals", "Every signal rotates on a fixed timer, ignoring the queues.", MAP_GRID);
    s->config.baseSpawnPerMille = 800; s->config.smartSignals = false;
    s = &startSpec(5, "signals_smart", "Smart signals", "Signals pick the approach with the longest queue and longest wait.", MAP_GRID);
    s->config.baseSpawnPerMille = 800; s->config.smartSignals = true;

    s = &startSpec(6, "city_rush_hour", "Big city, rush hour", "The same system on a 20-intersection city with one-way streets and dead ends.", MAP_CITY);
}

int exportScenarioCount() { buildSpecs(); return SCENARIO_COUNT; }
const ExportSpec& exportScenarioAt(int index) { buildSpecs(); return specs[index]; }
const ExportSpec* findExportScenario(const char* id) {
    buildSpecs();
    if (id == nullptr) { return nullptr; }
    for (int i = 0; i < SCENARIO_COUNT; ++i) { if (std::strcmp(specs[i].id, id) == 0) { return &specs[i]; } }
    return nullptr;
}

bool makeDirectories(const char* path) {
    char buffer[512];
    if (path == nullptr || std::strlen(path) == 0 || std::strlen(path) >= sizeof(buffer)) { return false; }
    std::strcpy(buffer, path);
    size_t length = std::strlen(buffer);
    for (size_t i = 1; i <= length; ++i) {
        if (buffer[i] == '/' || buffer[i] == '\\' || buffer[i] == '\0') {
            char saved = buffer[i];
            buffer[i] = '\0';
            TRAFFICMIND_MKDIR(buffer); // already existing folders are fine
            buffer[i] = saved;
        }
    }
    return true;
}

static void applyEvents(Simulation& sim, RoadGraph* graph, const ExportSpec& spec) {
    for (int i = 0; i < spec.eventCount; ++i) {
        const ScriptEvent& e = spec.events[i];
        if (e.tick != sim.getTick()) { continue; }
        if (e.kind == SCRIPT_ACCIDENT) { sim.reportAccident(graph->findRoad(e.a, e.b), e.c, e.d); }
        else { sim.requestEmergency((VehicleType)e.a, e.b, e.c); }
    }
}

bool exportScenario(const ExportSpec& spec, const char* rootDir, ExportSummary* summary) {
    if (rootDir == nullptr || spec.frameEvery < 1 || spec.totalTicks < 0) { return false; }
    RoadGraph* graph = (spec.map == MAP_GRID) ? buildGridCity() : buildSampleCity();
    if (graph == nullptr) { return false; }
    char dir[512], path[600];
    std::snprintf(dir, sizeof(dir), "%s/%s", rootDir, spec.id);
    bool ok = makeDirectories(dir);
    FILE* mapFile = nullptr; FILE* frames = nullptr;
    if (ok) {
        std::snprintf(path, sizeof(path), "%s/map.json", dir);
        mapFile = std::fopen(path, "wb");
        std::snprintf(path, sizeof(path), "%s/frames.jsonl", dir);
        frames = std::fopen(path, "wb");
        ok = mapFile != nullptr && frames != nullptr;
    }
    if (ok) {
        Simulation sim(graph, spec.config);
        writeMapJson(*graph, mapFile);
        writeFrameJson(sim, frames);
        int frameCount = 1;
        for (int t = 0; t < spec.totalTicks; ++t) {
            applyEvents(sim, graph, spec);
            sim.step();
            if (sim.getTick() % spec.frameEvery == 0) { writeFrameJson(sim, frames); ++frameCount; }
        }
        if (summary != nullptr) {
            const SimStats& st = sim.getStats();
            summary->frames = frameCount; summary->ticks = sim.getTick();
            summary->spawned = st.spawned; summary->completed = st.completed;
            summary->dropped = st.dropped; summary->reroutes = st.reroutes;
            summary->avgTripSeconds = sim.averageTravelSeconds();
            summary->avgWaitPerVehicle = sim.averageWaitSecondsPerVehicle();
            summary->emergencyRequested = st.emergencyRequested;
            summary->emergencyCompleted = st.emergencyCompleted;
            summary->avgEmergencyResponse = sim.averageEmergencyResponseSeconds();
            summary->avgEmergencyTravel = sim.averageEmergencyTravelSeconds();
        }
    }
    if (mapFile) { std::fclose(mapFile); }
    if (frames) { std::fclose(frames); }
    delete graph;
    return ok;
}

static void writeText(FILE* out, const char* text) {
    std::fputc('"', out);
    for (const char* c = text; *c != '\0'; ++c) {
        if (*c == '"' || *c == '\\') { std::fputc('\\', out); }
        std::fputc(*c, out);
    }
    std::fputc('"', out);
}

bool exportAllScenarios(const char* rootDir, ExportSummary* outSummaries) {
    buildSpecs();
    if (rootDir == nullptr || !makeDirectories(rootDir)) { return false; }
    ExportSummary summaries[SCENARIO_COUNT];
    for (int i = 0; i < SCENARIO_COUNT; ++i) {
        if (!exportScenario(specs[i], rootDir, &summaries[i])) { return false; }
    }
    char path[600];
    std::snprintf(path, sizeof(path), "%s/scenarios.json", rootDir);
    FILE* manifest = std::fopen(path, "wb");
    if (manifest == nullptr) { return false; }
    std::fprintf(manifest, "{\"scenarios\":[\n");
    for (int i = 0; i < SCENARIO_COUNT; ++i) {
        const ExportSpec& s = specs[i];
        const ExportSummary& m = summaries[i];
        std::fprintf(manifest, "%s {\"id\":", i ? ",\n" : "");
        writeText(manifest, s.id);
        std::fprintf(manifest, ",\"title\":"); writeText(manifest, s.title);
        std::fprintf(manifest, ",\"description\":"); writeText(manifest, s.description);
        std::fprintf(manifest, ",\"folder\":"); writeText(manifest, s.id);
        std::fprintf(manifest, ",\"map\":\"%s\",\"ticks\":%d,\"frameEvery\":%d,\"frames\":%d,"
                     "\"summary\":{\"spawned\":%d,\"completed\":%d,\"dropped\":%d,\"reroutes\":%d,"
                     "\"avgTripSeconds\":%.1f,\"avgWaitPerVehicle\":%.1f,\"emergencyRequested\":%d,\"emergencyCompleted\":%d,"
                     "\"avgEmergencyResponse\":%.1f,\"avgEmergencyTravel\":%.1f}}",
                     s.map == MAP_GRID ? "grid" : "city", m.ticks, s.frameEvery, m.frames,
                     m.spawned, m.completed, m.dropped, m.reroutes, m.avgTripSeconds, m.avgWaitPerVehicle,
                     m.emergencyRequested, m.emergencyCompleted, m.avgEmergencyResponse, m.avgEmergencyTravel);
    }
    if (outSummaries != nullptr) { for (int i = 0; i < SCENARIO_COUNT; ++i) { outSummaries[i] = summaries[i]; } }
    std::fprintf(manifest, "\n],\n\"comparisons\":[\n"
        " {\"id\":\"priority\",\"title\":\"Emergency priority off and on\",\"a\":\"priority_off\",\"b\":\"priority_on\"},\n"
        " {\"id\":\"signals\",\"title\":\"Fixed and smart signals\",\"a\":\"signals_fixed\",\"b\":\"signals_smart\"}\n]}\n");
    std::fclose(manifest);
    return true;
}
