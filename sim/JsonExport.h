#ifndef TRAFFICMIND_JSON_EXPORT_H
#define TRAFFICMIND_JSON_EXPORT_H
#include "Simulation.h"
#include <cstdio>
// JSON for the frontend. writeMapJson is the static map (send once); writeFrameJson
// is one snapshot of the live state written on a single line, so a file of frames
// (one per line, "JSON Lines") can be replayed or streamed.
void writeMapJson(const RoadGraph& graph, FILE* out);
void writeFrameJson(const Simulation& sim, FILE* out);
// Convenience: writes map.json and frames.jsonl into 'directory' while running the simulation.
bool exportRun(Simulation& sim, const char* directory, int ticks, int everyNTicks);
#endif
