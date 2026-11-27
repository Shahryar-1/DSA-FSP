#include "MapLoader.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

static const char* SAMPLE_CITY = R"MAP(# TrafficMind city map. Coordinates in metres, lengths in metres.
# N id x y type(J/H/F/P) name   |   R from to length speed_kmh capacity oneway(0/1)
V 20
N 0 100 100 J Gate Chowk
N 1 600 130 J Bus Terminal
N 2 1100 90 J Clock Tower
N 3 1600 120 J Main Market
N 4 2100 100 J Canal Gate
N 5 80 560 J Railway Station
N 6 580 540 H Civil Hospital
N 7 1120 570 J Court Chowk
N 8 1580 540 F Fire Station
N 9 2120 560 J University
N 10 110 1010 J Model Town
N 11 610 990 P Police HQ
N 12 1090 1030 J Central Park
N 13 1620 1000 J Sports Complex
N 14 2100 1020 J Ring Road East
N 15 100 1460 J Industrial Area
N 16 600 1440 H General Hospital
N 17 1130 1470 J Cargo Terminal
N 18 1600 1450 F Fire Substation
N 19 2110 1440 J Ring Road South
R 0 1 616 50 10 0
R 1 2 592 50 10 0
R 2 3 566 50 10 0
R 3 4 666 50 10 0
R 5 6 615 60 12 0
R 6 7 638 60 12 0
R 7 8 521 60 12 0
R 8 9 719 60 12 0
R 10 11 615 40 8 0
R 11 12 568 40 8 0
R 12 13 600 40 8 0
R 13 14 639 40 8 0
R 15 16 615 50 10 0
R 16 17 626 50 10 0
R 17 18 532 50 10 0
R 18 19 678 50 10 0
R 0 5 576 50 10 0
R 5 10 564 50 10 0
R 1 6 493 40 8 0
R 6 11 541 40 8 0
R 11 16 540 40 8 0
R 2 7 552 60 12 0
R 12 17 508 60 12 0
R 3 8 463 40 8 0
R 8 13 508 40 8 0
R 13 18 495 40 8 0
R 4 9 599 50 10 0
R 9 14 599 50 10 0
R 12 7 507 60 12 1
)MAP";

static const char* GRID_CITY = R"MAP(# TrafficMind 3x3 grid. Coordinates in metres, lengths in metres.
# N id x y type(J/H/F/P) name   |   R from to length speed_kmh capacity oneway(0/1)
# Row by row: 0 1 2 / 3 4 5 / 6 7 8. Node 4 (centre) is the intersection with four approaches.
V 9
N 0 0 0 J Gate Chowk
N 1 400 0 J Bus Terminal
N 2 800 0 F Central Fire Station
N 3 0 400 H Civil Hospital
N 4 400 400 J Clock Tower
N 5 800 400 J Court Chowk
N 6 0 800 J Model Town
N 7 400 800 J Main Market
N 8 800 800 P Police Headquarters
R 0 1 420 50 10 0
R 1 2 420 50 10 0
R 3 4 420 60 12 0
R 4 5 420 60 12 0
R 6 7 420 50 10 0
R 7 8 420 50 10 0
R 0 3 420 50 10 0
R 3 6 420 50 10 0
R 1 4 420 60 12 0
R 4 7 420 60 12 0
R 2 5 420 50 10 0
R 5 8 420 50 10 0
)MAP";

const char* sampleCityText() { return SAMPLE_CITY; }
const char* gridCityText() { return GRID_CITY; }

static NodeType typeFromLetter(char c, bool& ok) {
    ok = true;
    switch (c) {
        case 'J': return JUNCTION;
        case 'H': return HOSPITAL;
        case 'F': return FIRE_STATION;
        case 'P': return POLICE_STATION;
        default: ok = false; return JUNCTION;
    }
}

RoadGraph* loadCityFromText(const char* text) {
    if (text == nullptr) { return nullptr; }
    RoadGraph* graph = nullptr;
    const char* cursor = text;
    char line[256];
    while (*cursor != '\0') {
        int length = 0;
        while (cursor[length] != '\0' && cursor[length] != '\n' && length < 255) { ++length; }
        std::memcpy(line, cursor, length);
        line[length] = '\0';
        cursor += length;
        while (*cursor != '\0' && *cursor != '\n') { ++cursor; } // skip overlong remainder
        if (*cursor == '\n') { ++cursor; }
        if (line[0] == '#' || line[0] == '\0' || line[0] == '\r') { continue; }
        if (line[0] == 'V') {
            int count;
            if (graph != nullptr || std::sscanf(line, "V %d", &count) != 1 || count < 1 || count > MAX_NODES) { delete graph; return nullptr; }
            graph = new RoadGraph(count);
        } else if (line[0] == 'N') {
            int id, x, y; char letter; char name[32];
            if (graph == nullptr || std::sscanf(line, "N %d %d %d %c %31[^\r\n]", &id, &x, &y, &letter, name) != 5) { delete graph; return nullptr; }
            bool ok;
            NodeType type = typeFromLetter(letter, ok);
            if (!ok || !graph->setNode(id, name, x, y, type)) { delete graph; return nullptr; }
        } else if (line[0] == 'R') {
            int from, to, len, speed, cap, oneway;
            if (graph == nullptr || std::sscanf(line, "R %d %d %d %d %d %d", &from, &to, &len, &speed, &cap, &oneway) != 6) { delete graph; return nullptr; }
            bool ok = (oneway != 0) ? (graph->addRoad(from, to, len, speed, cap) != -1)
                                    : graph->addTwoWayRoad(from, to, len, speed, cap);
            if (!ok) { delete graph; return nullptr; }
        } else {
            delete graph; return nullptr;
        }
    }
    return graph;
}

RoadGraph* loadCityFromFile(const char* path) {
    if (path == nullptr) { return nullptr; }
    FILE* file = std::fopen(path, "rb");
    if (file == nullptr) { return nullptr; }
    std::fseek(file, 0, SEEK_END);
    long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);
    if (size <= 0 || size > 1000000) { std::fclose(file); return nullptr; }
    char* buffer = new char[size + 1];
    size_t read = std::fread(buffer, 1, (size_t)size, file);
    buffer[read] = '\0';
    std::fclose(file);
    RoadGraph* graph = loadCityFromText(buffer);
    delete[] buffer;
    return graph;
}

RoadGraph* buildSampleCity() { return loadCityFromText(SAMPLE_CITY); }
RoadGraph* buildGridCity() { return loadCityFromText(GRID_CITY); }
