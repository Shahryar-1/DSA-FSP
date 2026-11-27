#ifndef TRAFFICMIND_MAP_LOADER_H
#define TRAFFICMIND_MAP_LOADER_H
#include "../dsa/RoadGraph.h"
// Text map format:
//   V <vertexCount>
//   N <id> <x> <y> <J|H|F|P> <name...>
//   R <from> <to> <length_m> <speed_kmh> <capacity> <oneway 0|1>
// Lines starting with '#' are comments. All loaders return a new graph owned by the
// caller, or nullptr when the text is malformed.
RoadGraph* loadCityFromText(const char* text);
RoadGraph* loadCityFromFile(const char* path);
RoadGraph* buildSampleCity(); // the built-in copy of data/city.map
const char* sampleCityText();
RoadGraph* buildGridCity();   // the 3x3 grid, the built-in copy of data/grid3.map
const char* gridCityText();
#endif
