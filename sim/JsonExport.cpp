#include "JsonExport.h"
#include <cstring>

static void writeEscaped(FILE* out, const char* text) {
    std::fputc('"', out);
    for (const char* c = text; *c != '\0'; ++c) {
        if (*c == '"' || *c == '\\') { std::fputc('\\', out); }
        std::fputc(*c, out);
    }
    std::fputc('"', out);
}
static const char* nodeTypeName(NodeType t) {
    return t == HOSPITAL ? "hospital" : (t == FIRE_STATION ? "fire_station" : (t == POLICE_STATION ? "police_station" : "junction"));
}
static const char* vehicleTypeName(VehicleType t) {
    return t == AMBULANCE ? "ambulance" : (t == FIRE_TRUCK ? "fire_truck" : (t == POLICE_CAR ? "police_car" : "normal"));
}
static const char* levelName(CongestionLevel l) {
    return l == FREE_FLOW ? "free" : (l == MODERATE ? "moderate" : (l == HEAVY ? "heavy" : "jammed"));
}

void writeMapJson(const RoadGraph& graph, FILE* out) {
    std::fprintf(out, "{\"nodes\":[");
    for (int v = 0; v < graph.getVertexCount(); ++v) {
        const NodeInfo* n = graph.getNode(v);
        std::fprintf(out, "%s{\"id\":%d,\"name\":", v ? "," : "", v);
        writeEscaped(out, n->name);
        std::fprintf(out, ",\"x\":%d,\"y\":%d,\"type\":\"%s\"}", n->x, n->y, nodeTypeName(n->type));
    }
    std::fprintf(out, "],\"roads\":[");
    for (int r = 0; r < graph.getRoadCount(); ++r) {
        const Road* road = graph.roadAt(r);
        std::fprintf(out, "%s{\"id\":%d,\"from\":%d,\"to\":%d,\"length\":%d,\"speed\":%d,\"capacity\":%d}",
                     r ? "," : "", road->id, road->from, road->to, road->length, road->speedLimit, road->capacity);
    }
    std::fprintf(out, "]}\n");
}

void writeFrameJson(const Simulation& sim, FILE* out) {
    const RoadGraph& graph = sim.getGraph();
    const SimStats& st = sim.getStats();
    std::fprintf(out, "{\"tick\":%d,\"clock\":%d,", sim.getTick(), sim.getClockSeconds());
    std::fprintf(out, "\"stats\":{\"active\":%d,\"queued\":%d,\"spawned\":%d,\"completed\":%d,\"dropped\":%d,\"reroutes\":%d,"
                 "\"avgTripSeconds\":%.1f,\"avgWaitPerVehicle\":%.1f,\"emergencyRequested\":%d,\"emergencyCompleted\":%d,"
                 "\"emergencyPending\":%d,\"avgEmergencyResponse\":%.1f,\"avgEmergencyTravel\":%.1f},",
                 sim.activeVehicleCount(), sim.queuedVehicleCount(), st.spawned, st.completed, st.dropped, st.reroutes,
                 sim.averageTravelSeconds(), sim.averageWaitSecondsPerVehicle(), st.emergencyRequested, st.emergencyCompleted,
                 sim.pendingEmergencyCount(), sim.averageEmergencyResponseSeconds(), sim.averageEmergencyTravelSeconds());
    std::fprintf(out, "\"roads\":[");
    for (int r = 0; r < graph.getRoadCount(); ++r) {
        const Road* road = graph.roadAt(r);
        std::fprintf(out, "%s{\"id\":%d,\"vehicles\":%d,\"queue\":%d,\"closed\":%s,\"level\":\"%s\",\"travelSeconds\":%.1f}",
                     r ? "," : "", r, road->vehicles, sim.laneQueueSize(r), road->closed ? "true" : "false",
                     levelName(graph.congestionLevel(r)), graph.travelTimeDeci(r) / 10.0);
    }
    std::fprintf(out, "],\"signals\":[");
    bool first = true;
    for (int n = 0; n < graph.getVertexCount(); ++n) {
        const Signal& s = sim.getSignal(n);
        std::fprintf(out, "%s{\"node\":%d,\"green\":%d,\"preempted\":%s}", first ? "" : ",", n, s.greenRoad, s.preemptRoad >= 0 ? "true" : "false");
        first = false;
    }
    std::fprintf(out, "],\"vehicles\":[");
    first = true;
    for (int slot = 0; slot < MAX_VEHICLES; ++slot) {
        const Vehicle& v = sim.getVehicle(slot);
        if (!v.active || v.currentRoad < 0) { continue; }
        const Road* road = graph.roadAt(v.currentRoad);
        const NodeInfo* a = graph.getNode(road->from);
        const NodeInfo* b = graph.getNode(road->to);
        double progress = (v.state == QUEUED) ? 1.0 : 1.0 - (double)v.remaining / (double)v.totalOnRoad;
        std::fprintf(out, "%s{\"id\":%d,\"type\":\"%s\",\"road\":%d,\"x\":%d,\"y\":%d,\"queued\":%s,\"destination\":%d}",
                     first ? "" : ",", v.id, vehicleTypeName(v.type), v.currentRoad,
                     (int)(a->x + (b->x - a->x) * progress), (int)(a->y + (b->y - a->y) * progress),
                     v.state == QUEUED ? "true" : "false", v.destination);
        first = false;
    }
    std::fprintf(out, "],\"incidents\":[");
    first = true;
    for (int i = 0; i < MAX_INCIDENTS; ++i) {
        const Incident& inc = sim.getIncident(i);
        if (!inc.active) { continue; }
        std::fprintf(out, "%s{\"id\":%d,\"road\":%d,\"endTick\":%d}", first ? "" : ",", inc.id, inc.roadId, inc.endTick);
        first = false;
    }
    std::fprintf(out, "]}\n");
}

bool exportRun(Simulation& sim, const char* directory, int ticks, int everyNTicks) {
    if (directory == nullptr || ticks < 0 || everyNTicks < 1) { return false; }
    char path[512];
    std::snprintf(path, sizeof(path), "%s/map.json", directory);
    FILE* mapFile = std::fopen(path, "wb");
    if (mapFile == nullptr) { return false; }
    writeMapJson(sim.getGraph(), mapFile);
    std::fclose(mapFile);
    std::snprintf(path, sizeof(path), "%s/frames.jsonl", directory);
    FILE* frames = std::fopen(path, "wb");
    if (frames == nullptr) { return false; }
    writeFrameJson(sim, frames);
    for (int t = 1; t <= ticks; ++t) {
        sim.step();
        if (t % everyNTicks == 0) { writeFrameJson(sim, frames); }
    }
    std::fclose(frames);
    return true;
}
