#include "../sim/Export.h"
#include "../sim/MapLoader.h"
#include "TestHelper.h"
#include <cstdio>
#include <string>
static bool readAll(const std::string& path, std::string& out) {
    FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) { return false; }
    out.clear();
    char buffer[65536];
    size_t n;
    while ((n = std::fread(buffer, 1, sizeof(buffer), file)) > 0) { out.append(buffer, n); }
    std::fclose(file);
    return true;
}
static int countChar(const std::string& s, char c) {
    int total = 0;
    for (size_t i = 0; i < s.size(); ++i) { if (s[i] == c) { ++total; } }
    return total;
}
// Every line must have balanced braces and brackets (names contain none).
static bool linesBalanced(const std::string& text) {
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos) { end = text.size(); }
        int curly = 0, square = 0;
        for (size_t i = start; i < end; ++i) {
            char c = text[i];
            if (c == '{') { ++curly; } else if (c == '}') { --curly; } else if (c == '[') { ++square; } else if (c == ']') { --square; }
            if (curly < 0 || square < 0) { return false; }
        }
        if (curly != 0 || square != 0) { return false; }
        start = end + 1;
    }
    return true;
}
// The manifest spans several lines, so check the whole text at once.
static bool wholeBalanced(const std::string& text) {
    int curly = 0, square = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '{') { ++curly; } else if (c == '}') { --curly; } else if (c == '[') { ++square; } else if (c == ']') { --square; }
        if (curly < 0 || square < 0) { return false; }
    }
    return curly == 0 && square == 0;
}
int testExport() {
    TestResults tests;

    // ---- the 3x3 grid map
    RoadGraph* grid = buildGridCity();
    tests.check(grid != nullptr && grid->getVertexCount() == 9 && grid->getRoadCount() == 24, "grid has 9 intersections and 24 directed roads");
    if (grid != nullptr) {
        int incoming = 0;
        for (int r = grid->firstInRoad(4); r != -1; r = grid->roadAt(r)->nextIn) { ++incoming; }
        int cuts[MAX_NODES], cutCount;
        grid->articulationPoints(cuts, MAX_NODES, cutCount);
        tests.check(incoming == 4 && cutCount == 0 && grid->connectedComponents() == 1, "centre has four approaches; the grid has no critical intersection");
        tests.check(grid->getNode(3)->type == HOSPITAL && grid->getNode(2)->type == FIRE_STATION && grid->getNode(8)->type == POLICE_STATION, "facilities sit at nodes 3, 2 and 8");
        bool bothWays = true;
        for (int r = 0; r < grid->getRoadCount(); ++r) {
            const Road* road = grid->roadAt(r);
            if (grid->findRoad(road->to, road->from) == -1) { bothWays = false; }
        }
        tests.check(bothWays, "every street can be driven in both directions");
        RoadGraph* fromFile = loadCityFromFile("data/grid3.map");
        tests.check(fromFile == nullptr || fromFile->getRoadCount() == 24, "data/grid3.map matches the built-in grid when the file is present");
        delete fromFile;
        delete grid;
    }

    // ---- the scenario table
    int count = exportScenarioCount();
    bool unique = count == 7;
    for (int i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) { if (std::string(exportScenarioAt(i).id) == exportScenarioAt(j).id) { unique = false; } }
        if (findExportScenario(exportScenarioAt(i).id) != &exportScenarioAt(i)) { unique = false; }
    }
    tests.check(unique && findExportScenario("nope") == nullptr && findExportScenario(nullptr) == nullptr, "seven scenarios with unique ids; lookup works");
    const ExportSpec* off = findExportScenario("priority_off");
    const ExportSpec* on = findExportScenario("priority_on");
    const ExportSpec* fixedSignals = findExportScenario("signals_fixed");
    const ExportSpec* smartSignals = findExportScenario("signals_smart");
    tests.check(off && on && off->config.seed == on->config.seed && off->config.baseSpawnPerMille == on->config.baseSpawnPerMille
        && !off->config.emergencyPriority && on->config.emergencyPriority, "the priority pair differs only in the priority switch");
    tests.check(fixedSignals && smartSignals && fixedSignals->config.seed == smartSignals->config.seed
        && fixedSignals->config.baseSpawnPerMille == smartSignals->config.baseSpawnPerMille
        && !fixedSignals->config.smartSignals && smartSignals->config.smartSignals, "the signal pair differs only in the signal logic");

    // ---- folders
    tests.check(makeDirectories("build/test-export/a/b") && !makeDirectories("") && !makeDirectories(nullptr), "nested folders are created; bad paths rejected");
    ExportSpec bad = exportScenarioAt(0);
    tests.check(!exportScenario(bad, nullptr, nullptr), "null folder rejected");
    bad.frameEvery = 0;
    tests.check(!exportScenario(bad, "build/test-export", nullptr), "zero frame interval rejected");

    // ---- one scenario end to end
    ExportSummary accident;
    const ExportSpec* acc = findExportScenario("accident");
    bool wrote = acc != nullptr && exportScenario(*acc, "build/test-export", &accident);
    tests.check(wrote && accident.frames == 181 && accident.ticks == 900, "accident scenario records 181 frames over 900 ticks");
    std::string frames, map;
    bool read = readAll("build/test-export/accident/frames.jsonl", frames) && readAll("build/test-export/accident/map.json", map);
    tests.check(read && countChar(frames, '\n') == 181, "frames.jsonl has one line per frame");
    tests.check(read && frames.compare(0, 10, "{\"tick\":0,") == 0 && frames.find("{\"tick\":900,") != std::string::npos, "first frame is tick 0 and the last is tick 900");
    tests.check(read && linesBalanced(frames) && linesBalanced(map), "every JSON line has balanced braces");
    tests.check(read && map.find("\"Clock Tower\"") != std::string::npos && map.find("\"type\":\"hospital\"") != std::string::npos, "map.json carries names and facility types");
    tests.check(read && frames.find("\"incidents\":[{") != std::string::npos && frames.find("\"closed\":true") != std::string::npos, "frames show the incident and the closed road");
    tests.check(read && frames.find("\"type\":\"ambulance\"") != std::string::npos && frames.find("\"type\":\"police_car\"") != std::string::npos, "frames show the ambulance and the police car");
    tests.check(accident.emergencyRequested == 2 && accident.emergencyCompleted == 2 && accident.dropped == 0, "both emergency calls are answered and no vehicle is lost");

    // ---- everything, plus the manifest
    tests.check(exportAllScenarios("build/test-export-all"), "all scenarios and the manifest are written");
    std::string manifest;
    bool haveManifest = readAll("build/test-export-all/scenarios.json", manifest);
    bool allListed = haveManifest;
    for (int i = 0; i < count; ++i) {
        std::string needle = std::string("\"id\":\"") + exportScenarioAt(i).id + "\"";
        if (manifest.find(needle) == std::string::npos) { allListed = false; }
    }
    tests.check(allListed && manifest.find("\"comparisons\":[") != std::string::npos && manifest.find("\"a\":\"priority_off\"") != std::string::npos, "manifest lists every scenario and both comparisons");
    tests.check(haveManifest && wholeBalanced(manifest) && manifest.find("\"folder\":\"rush_hour\"") != std::string::npos, "manifest is balanced and folders are relative to it");

    // ---- the comparisons tell the story the landing page will claim
    ExportSummary offSummary, onSummary, fixedSummary, smartSummary;
    exportScenario(*off, "build/test-export", &offSummary);
    exportScenario(*on, "build/test-export", &onSummary);
    exportScenario(*fixedSignals, "build/test-export", &fixedSummary);
    exportScenario(*smartSignals, "build/test-export", &smartSummary);
    tests.check(offSummary.spawned == onSummary.spawned && fixedSummary.spawned == smartSummary.spawned, "each pair sees identical demand");
    tests.check(onSummary.emergencyCompleted == 3 && offSummary.emergencyCompleted == 3, "all three emergency calls finish in both runs");
    tests.check(onSummary.avgEmergencyTravel < offSummary.avgEmergencyTravel * 0.8, "priority cuts emergency on-road time by more than 20 percent");
    tests.check(onSummary.avgEmergencyResponse < offSummary.avgEmergencyResponse, "priority shortens the response time");
    tests.check(smartSummary.avgWaitPerVehicle < fixedSummary.avgWaitPerVehicle && smartSummary.avgTripSeconds < fixedSummary.avgTripSeconds, "smart signals beat fixed signals on this grid");
    std::string priorityFrames;
    readAll("build/test-export/priority_on/frames.jsonl", priorityFrames);
    std::string offFrames;
    readAll("build/test-export/priority_off/frames.jsonl", offFrames);
    tests.check(priorityFrames.find("\"preempted\":true") != std::string::npos && offFrames.find("\"preempted\":true") == std::string::npos, "the green corridor appears only when priority is on");
    return tests.finish();
}
#ifndef TRAFFICMIND_ALL_TESTS
int main() { return testExport(); }
#endif
