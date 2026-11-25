#include "Simulation.h"
#include "../dsa/MinHeap.h"
#include <cstdio>
#include <iostream>

static const int GRIDLOCK_BREAK_TICKS = 40; // a queued vehicle ignores a full road after this long

SimConfig::SimConfig()
    : seed(12345u), startHour(8), baseSpawnPerMille(500), releaseInterval(2),
      smartSignals(true), adaptiveRouting(true), emergencyPriority(true), maxActiveEmergency(2) {}

Simulation::Simulation(RoadGraph* roadGraph, const SimConfig& cfg)
    : graph(roadGraph), config(cfg), emergencyQueue(8), rngState(cfg.seed),
      nextVehicleId(1), nextRequestId(1), nextSequence(0), nextIncidentId(1),
      activeEmergency(0), activeVehicles(0), freeHint(0), dispatchLogCount(0) {
    vehicles = new Vehicle[MAX_VEHICLES];
    for (int i = 0; i < MAX_VEHICLES; ++i) { vehicles[i].active = false; }
    int roadCount = graph->getRoadCount();
    int nodeCount = graph->getVertexCount();
    laneQueue = new LinkedQueue[roadCount > 0 ? roadCount : 1];
    lastGreenTick = new int[roadCount > 0 ? roadCount : 1];
    for (int i = 0; i < roadCount; ++i) { lastGreenTick[i] = 0; }
    signals = new Signal[nodeCount];
    for (int n = 0; n < nodeCount; ++n) {
        signals[n].greenRoad = -1; signals[n].ticksLeft = 0; signals[n].greenSince = 0;
        signals[n].preemptRoad = -1; signals[n].preemptSlot = -1;
    }
    for (int i = 0; i < MAX_INCIDENTS; ++i) { incidents[i].active = false; }
    stats = SimStats();
    stats.tick = 0; stats.spawned = stats.completed = stats.dropped = stats.unroutable = stats.reroutes = 0;
    stats.totalTravelTicks = 0;
    stats.emergencyRequested = stats.emergencyDispatched = stats.emergencyCompleted = stats.emergencyUnserved = 0;
    stats.totalEmergencyResponseTicks = 0; stats.totalEmergencyTravelTicks = 0; stats.maxEmergencyResponseTicks = 0;
    stats.totalWaitTicks = 0; stats.incidents = 0; stats.peakVehicles = 0;
}
Simulation::~Simulation() {
    delete[] vehicles; delete[] laneQueue; delete[] lastGreenTick; delete[] signals;
}

unsigned int Simulation::nextRandom() {
    rngState = rngState * 1664525u + 1013904223u; // linear congruential generator
    return rngState >> 8;
}
// Demand profile by hour of day (percent of the base rate): the rush-hour model.
int Simulation::demandPercent(int hour) const {
    if (hour >= 7 && hour <= 9) { return 250; }
    if (hour >= 16 && hour <= 18) { return 250; }
    if (hour == 6 || (hour >= 10 && hour <= 15)) { return 120; }
    if (hour >= 19 && hour <= 22) { return 70; }
    return 20;
}
int Simulation::findFreeSlot() {
    for (int i = 0; i < MAX_VEHICLES; ++i) {
        int slot = (freeHint + i) % MAX_VEHICLES;
        if (!vehicles[slot].active) { freeHint = (slot + 1) % MAX_VEHICLES; return slot; }
    }
    return -1;
}
bool Simulation::isPriorityUnit(const Vehicle& v) const { return v.type != NORMAL && config.emergencyPriority; }

// ------------------------------------------------------------ vehicle movement
void Simulation::enterRoad(int slot, int roadId) {
    Vehicle& v = vehicles[slot];
    graph->changeLoad(roadId, 1);
    v.currentRoad = roadId;
    v.state = ON_ROAD;
    v.routeIndex++;
    int deci = isPriorityUnit(v) ? graph->freeFlowDeci(roadId) : graph->travelTimeDeci(roadId);
    v.totalOnRoad = (deci + 9) / 10;
    if (v.totalOnRoad < 1) { v.totalOnRoad = 1; }
    v.remaining = v.totalOnRoad;
    if (isPriorityUnit(v)) { preemptAhead(slot); }
}
void Simulation::clearPreempts(int slot) {
    for (int n = 0; n < graph->getVertexCount(); ++n) {
        if (signals[n].preemptSlot == slot) {
            signals[n].preemptRoad = -1; signals[n].preemptSlot = -1; signals[n].ticksLeft = 0;
        }
    }
}
// Green corridor: force green for the unit on the next two intersections of its route.
void Simulation::preemptAhead(int slot) {
    Vehicle& v = vehicles[slot];
    clearPreempts(slot);
    for (int j = 0; j < 2; ++j) {
        int idx = v.routeIndex + j;
        if (idx >= v.routeLength - 1) { break; } // the destination needs no signal
        int node = v.routeNodes[idx];
        int incoming = (j == 0) ? v.currentRoad : v.routeRoads[idx - 1];
        signals[node].preemptRoad = incoming;
        signals[node].preemptSlot = slot;
        signals[node].greenRoad = incoming;
    }
}
int Simulation::tryAdvance(int slot) {
    Vehicle& v = vehicles[slot];
    int node = v.routeNodes[v.routeIndex];
    int plannedRoad = v.routeRoads[v.routeIndex];
    bool blockedAhead = graph->roadAt(plannedRoad)->closed;
    if (config.adaptiveRouting || v.type != NORMAL || blockedAhead) {
        RouteResult fresh;
        if (!graph->shortestPath(node, v.destination, COST_TIME, fresh) || fresh.nodeCount < 2) {
            dropVehicle(slot);
            return 2;
        }
        if (fresh.roads[0] != plannedRoad) { ++stats.reroutes; }
        for (int i = 0; i < fresh.nodeCount; ++i) { v.routeNodes[i] = fresh.nodes[i]; }
        for (int i = 0; i + 1 < fresh.nodeCount; ++i) { v.routeRoads[i] = fresh.roads[i]; }
        v.routeLength = fresh.nodeCount;
        v.routeIndex = 0;
    }
    int nextRoad = v.routeRoads[v.routeIndex];
    if (!isPriorityUnit(v)) {
        const Road* next = graph->roadAt(nextRoad);
        if (next->vehicles >= next->capacity * 2 && (stats.tick - v.queuedSince) < GRIDLOCK_BREAK_TICKS) {
            return 1; // spillback: the next road is full
        }
    }
    graph->changeLoad(v.currentRoad, -1);
    enterRoad(slot, nextRoad);
    return 0;
}
void Simulation::completeVehicle(int slot) {
    Vehicle& v = vehicles[slot];
    graph->changeLoad(v.currentRoad, -1);
    clearPreempts(slot);
    if (v.type == NORMAL) {
        ++stats.completed;
        stats.totalTravelTicks += stats.tick - v.spawnTick;
    } else {
        ++stats.emergencyCompleted;
        int response = stats.tick - v.requestTick;
        stats.totalEmergencyResponseTicks += response;
        stats.totalEmergencyTravelTicks += stats.tick - v.spawnTick;
        if (response > stats.maxEmergencyResponseTicks) { stats.maxEmergencyResponseTicks = response; }
        --activeEmergency;
    }
    v.active = false;
    --activeVehicles;
}
void Simulation::dropVehicle(int slot) {
    Vehicle& v = vehicles[slot];
    if (v.currentRoad >= 0) { graph->changeLoad(v.currentRoad, -1); }
    clearPreempts(slot);
    ++stats.dropped;
    if (v.type != NORMAL) { ++stats.emergencyUnserved; --activeEmergency; }
    v.active = false;
    --activeVehicles;
}
int Simulation::spawnVehicle(int origin, int destination) {
    if (origin == destination || origin < 0 || destination < 0
        || origin >= graph->getVertexCount() || destination >= graph->getVertexCount()) { return -1; }
    int slot = findFreeSlot();
    if (slot < 0) { return -1; }
    RouteResult route;
    if (!graph->shortestPath(origin, destination, COST_TIME, route) || route.nodeCount < 2) {
        ++stats.unroutable;
        return -1;
    }
    Vehicle& v = vehicles[slot];
    v.active = true; v.id = nextVehicleId++; v.type = NORMAL;
    v.origin = origin; v.destination = destination;
    for (int i = 0; i < route.nodeCount; ++i) { v.routeNodes[i] = route.nodes[i]; }
    for (int i = 0; i + 1 < route.nodeCount; ++i) { v.routeRoads[i] = route.roads[i]; }
    v.routeLength = route.nodeCount; v.routeIndex = 0; v.currentRoad = -1;
    v.spawnTick = stats.tick; v.requestTick = 0; v.queuedSince = stats.tick; v.waitTicks = 0;
    ++activeVehicles;
    ++stats.spawned;
    enterRoad(slot, route.roads[0]);
    if (activeVehicles > stats.peakVehicles) { stats.peakVehicles = activeVehicles; }
    return slot;
}
void Simulation::spawnTraffic() {
    int hour = ((config.startHour * 3600 + stats.tick) / 3600) % 24;
    int perMille = config.baseSpawnPerMille * demandPercent(hour) / 100;
    int spawnCount = perMille / 1000 + ((int)(nextRandom() % 1000) < perMille % 1000 ? 1 : 0);
    int nodes = graph->getVertexCount();
    for (int i = 0; i < spawnCount; ++i) {
        int origin = (int)(nextRandom() % nodes);
        int destination = (int)(nextRandom() % nodes);
        if (origin == destination) { destination = (destination + 1) % nodes; }
        spawnVehicle(origin, destination);
    }
}

// --------------------------------------------------------------------- signals
void Simulation::chooseGreen(int node) {
    Signal& s = signals[node];
    int incoming[16], count = 0;
    for (int r = graph->firstInRoad(node); r != -1 && count < 16; r = graph->roadAt(r)->nextIn) { incoming[count++] = r; }
    if (count == 0) { return; }
    int best = incoming[0];
    int duration = 10;
    if (config.smartSignals) {
        // Max-heap by score (negated for the min-heap): queue length plus how long the road has waited.
        MinHeap candidates(8);
        for (int i = 0; i < count; ++i) {
            long long score = (long long)laneQueue[incoming[i]].getSize() * 10 + (stats.tick - lastGreenTick[incoming[i]]) / 3;
            candidates.push(-score, incoming[i]);
        }
        HeapItem top;
        candidates.pop(top);
        best = top.id;
        int queued = laneQueue[best].getSize();
        duration = 4 + (queued * 2 > 14 ? 14 : queued * 2);
    } else {
        int position = -1;
        for (int i = 0; i < count; ++i) { if (incoming[i] == s.greenRoad) { position = i; } }
        best = incoming[(position + 1) % count];
    }
    s.greenRoad = best;
    s.ticksLeft = duration;
    s.greenSince = stats.tick;
    lastGreenTick[best] = stats.tick;
}
void Simulation::updateSignals() {
    for (int n = 0; n < graph->getVertexCount(); ++n) {
        Signal& s = signals[n];
        if (s.preemptRoad >= 0) { s.greenRoad = s.preemptRoad; continue; }
        int count = 0, only = -1;
        for (int r = graph->firstInRoad(n); r != -1; r = graph->roadAt(r)->nextIn) { ++count; only = r; }
        if (count == 0) { s.greenRoad = -1; continue; }
        if (count == 1) { s.greenRoad = only; continue; }
        bool expired = (s.greenRoad < 0) || (--s.ticksLeft <= 0);
        if (!expired && config.smartSignals && stats.tick - s.greenSince >= 3 && laneQueue[s.greenRoad].isEmpty()) {
            for (int r = graph->firstInRoad(n); r != -1; r = graph->roadAt(r)->nextIn) { // gap-out
                if (r != s.greenRoad && !laneQueue[r].isEmpty()) { expired = true; break; }
            }
        }
        if (expired) { chooseGreen(n); }
    }
}
void Simulation::moveVehicles() {
    for (int slot = 0; slot < MAX_VEHICLES; ++slot) {
        Vehicle& v = vehicles[slot];
        if (!v.active || v.state != ON_ROAD) { continue; }
        if (--v.remaining > 0) { continue; }
        if (v.routeIndex == v.routeLength - 1) { completeVehicle(slot); continue; }
        v.queuedSince = stats.tick;
        if (isPriorityUnit(v)) { tryAdvance(slot); } // traffic yields: no waiting in the lane queue
        else { laneQueue[v.currentRoad].enqueue(slot); v.state = QUEUED; }
    }
}
void Simulation::releaseQueues() {
    if (config.releaseInterval > 1 && stats.tick % config.releaseInterval != 0) { return; }
    for (int n = 0; n < graph->getVertexCount(); ++n) {
        int green = signals[n].greenRoad;
        if (green < 0) { continue; }
        int slot;
        if (!laneQueue[green].peek(slot)) { continue; }
        if (tryAdvance(slot) != 1) { laneQueue[green].dequeue(slot); }
    }
}
void Simulation::accumulateStats() {
    for (int slot = 0; slot < MAX_VEHICLES; ++slot) {
        if (vehicles[slot].active && vehicles[slot].state == QUEUED) {
            ++vehicles[slot].waitTicks;
            ++stats.totalWaitTicks;
        }
    }
}

// -------------------------------------------------------------------- emergency
static NodeType stationFor(VehicleType type) {
    if (type == AMBULANCE) { return HOSPITAL; }
    if (type == FIRE_TRUCK) { return FIRE_STATION; }
    return POLICE_STATION;
}
int Simulation::requestEmergency(VehicleType type, int node, int severity) {
    if (type == NORMAL || node < 0 || node >= graph->getVertexCount()) { return -1; }
    if (severity < 1) { severity = 1; }
    if (severity > 5) { severity = 5; }
    int typeWeight = (type == AMBULANCE) ? 3 : (type == FIRE_TRUCK ? 2 : 1);
    EmergencyRequest request;
    request.requestId = nextRequestId++;
    request.priority = severity * 10 + typeWeight; // severity dominates, unit type breaks near-ties
    request.requestTime = stats.tick;
    request.sequenceNumber = nextSequence++;
    request.incidentNode = node;
    request.type = type;
    if (!emergencyQueue.insert(request)) { return -1; }
    ++stats.emergencyRequested;
    return request.requestId;
}
bool Simulation::launchEmergency(const EmergencyRequest& request) {
    NodeType wanted = stationFor(request.type);
    long long best = GRAPH_INFINITY;
    int bestStation = -1;
    for (int s = 0; s < graph->getVertexCount(); ++s) {
        if (graph->getNode(s)->type != wanted) { continue; }
        long long dist[MAX_NODES]; int parent[MAX_NODES];
        graph->dijkstraAll(s, COST_TIME, 0, dist, parent); // nearest station by current travel time
        if (dist[request.incidentNode] < best) { best = dist[request.incidentNode]; bestStation = s; }
    }
    if (bestStation < 0) { return false; }
    ++stats.emergencyDispatched;
    if (dispatchLogCount < MAX_DISPATCH_LOG) { dispatchLog[dispatchLogCount++] = request.requestId; }
    if (bestStation == request.incidentNode) { // already on site
        ++stats.emergencyCompleted;
        int response = stats.tick - request.requestTime;
        stats.totalEmergencyResponseTicks += response;
        if (response > stats.maxEmergencyResponseTicks) { stats.maxEmergencyResponseTicks = response; }
        return true;
    }
    RouteResult route;
    int slot = findFreeSlot();
    if (slot < 0 || !graph->shortestPath(bestStation, request.incidentNode, COST_TIME, route) || route.nodeCount < 2) {
        return false;
    }
    Vehicle& v = vehicles[slot];
    v.active = true; v.id = nextVehicleId++; v.type = request.type;
    v.origin = bestStation; v.destination = request.incidentNode;
    for (int i = 0; i < route.nodeCount; ++i) { v.routeNodes[i] = route.nodes[i]; }
    for (int i = 0; i + 1 < route.nodeCount; ++i) { v.routeRoads[i] = route.roads[i]; }
    v.routeLength = route.nodeCount; v.routeIndex = 0; v.currentRoad = -1;
    v.spawnTick = stats.tick; v.requestTick = request.requestTime; v.queuedSince = stats.tick; v.waitTicks = 0;
    ++activeVehicles; ++activeEmergency;
    enterRoad(slot, route.roads[0]);
    return true;
}
void Simulation::dispatchEmergencies() {
    EmergencyRequest request;
    while (activeEmergency < config.maxActiveEmergency && emergencyQueue.extractMax(request)) {
        if (!launchEmergency(request)) { ++stats.emergencyUnserved; }
    }
}

// -------------------------------------------------------------------- incidents
int Simulation::createIncident(int roadId, int durationTicks) {
    const Road* road = graph->roadAt(roadId);
    if (road == nullptr) { return -1; }
    for (int i = 0; i < MAX_INCIDENTS; ++i) {
        if (incidents[i].active) { continue; }
        incidents[i].active = true;
        incidents[i].id = nextIncidentId++;
        incidents[i].roadId = roadId;
        incidents[i].reverseRoadId = graph->findRoad(road->to, road->from);
        incidents[i].startTick = stats.tick;
        incidents[i].endTick = durationTicks > 0 ? stats.tick + durationTicks : -1;
        graph->setClosed(roadId, true);
        if (incidents[i].reverseRoadId != -1) { graph->setClosed(incidents[i].reverseRoadId, true); }
        ++stats.incidents;
        return incidents[i].id;
    }
    return -1;
}
bool Simulation::clearIncident(int incidentId) {
    for (int i = 0; i < MAX_INCIDENTS; ++i) {
        if (incidents[i].active && incidents[i].id == incidentId) {
            graph->setClosed(incidents[i].roadId, false);
            if (incidents[i].reverseRoadId != -1) { graph->setClosed(incidents[i].reverseRoadId, false); }
            incidents[i].active = false;
            return true;
        }
    }
    return false;
}
void Simulation::expireIncidents() {
    for (int i = 0; i < MAX_INCIDENTS; ++i) {
        if (incidents[i].active && incidents[i].endTick >= 0 && stats.tick >= incidents[i].endTick) {
            clearIncident(incidents[i].id);
        }
    }
}
int Simulation::reportAccident(int roadId, int durationTicks, int severity) {
    const Road* road = graph->roadAt(roadId);
    if (road == nullptr) { return -1; }
    int node = road->to;
    int id = createIncident(roadId, durationTicks);
    if (id < 0) { return -1; }
    requestEmergency(AMBULANCE, node, severity);
    requestEmergency(POLICE_CAR, node, severity > 1 ? severity - 1 : 1);
    return id;
}

// -------------------------------------------------------------------- main loop
void Simulation::step() {
    ++stats.tick;
    expireIncidents();
    spawnTraffic();
    dispatchEmergencies();
    updateSignals();
    moveVehicles();
    releaseQueues();
    accumulateStats();
}
void Simulation::run(int ticks) { for (int i = 0; i < ticks; ++i) { step(); } }

// -------------------------------------------------------------------- read access
int Simulation::getTick() const { return stats.tick; }
int Simulation::getClockSeconds() const { return config.startHour * 3600 + stats.tick; }
const SimConfig& Simulation::getConfig() const { return config; }
const RoadGraph& Simulation::getGraph() const { return *graph; }
const SimStats& Simulation::getStats() const { return stats; }
const Vehicle& Simulation::getVehicle(int slot) const { return vehicles[slot]; }
const Signal& Simulation::getSignal(int node) const { return signals[node]; }
const Incident& Simulation::getIncident(int index) const { return incidents[index]; }
int Simulation::activeVehicleCount() const { return activeVehicles; }
int Simulation::queuedVehicleCount() const {
    int total = 0;
    for (int r = 0; r < graph->getRoadCount(); ++r) { total += laneQueue[r].getSize(); }
    return total;
}
int Simulation::pendingEmergencyCount() const { return emergencyQueue.getSize(); }
int Simulation::laneQueueSize(int roadId) const {
    return (roadId >= 0 && roadId < graph->getRoadCount()) ? laneQueue[roadId].getSize() : 0;
}
int Simulation::getDispatchLog(int* out, int capacity) const {
    int count = dispatchLogCount < capacity ? dispatchLogCount : capacity;
    for (int i = 0; i < count; ++i) { out[i] = dispatchLog[i]; }
    return count;
}
double Simulation::averageTravelSeconds() const {
    return stats.completed > 0 ? (double)stats.totalTravelTicks / stats.completed : 0.0;
}
double Simulation::averageEmergencyResponseSeconds() const {
    return stats.emergencyCompleted > 0 ? (double)stats.totalEmergencyResponseTicks / stats.emergencyCompleted : 0.0;
}
double Simulation::averageEmergencyTravelSeconds() const {
    return stats.emergencyCompleted > 0 ? (double)stats.totalEmergencyTravelTicks / stats.emergencyCompleted : 0.0;
}
double Simulation::averageWaitSecondsPerVehicle() const {
    return stats.spawned > 0 ? (double)stats.totalWaitTicks / stats.spawned : 0.0;
}
// Top-K congested roads: keep a min-heap of size K, evict the smallest, then read out in order.
int Simulation::topCongested(int k, int* roadIds, int* permille) const {
    if (k <= 0 || roadIds == nullptr || permille == nullptr) { return 0; }
    MinHeap best(k + 1);
    for (int r = 0; r < graph->getRoadCount(); ++r) {
        best.push((long long)(graph->loadRatio(r) * 1000.0), r);
        if (best.getSize() > k) { HeapItem evicted; best.pop(evicted); }
    }
    int count = best.getSize();
    HeapItem item;
    for (int i = count - 1; i >= 0; --i) {
        best.pop(item);
        roadIds[i] = item.id;
        permille[i] = (int)item.key;
    }
    return count;
}
void Simulation::printDashboard() const {
    int seconds = getClockSeconds();
    std::printf("---- TrafficMind dashboard | tick %d | clock %02d:%02d:%02d ----\n",
                stats.tick, (seconds / 3600) % 24, (seconds / 60) % 60, seconds % 60);
    std::printf("Vehicles: active=%d (queued at signals=%d) spawned=%d completed=%d dropped=%d unroutable=%d reroutes=%d\n",
                activeVehicles, queuedVehicleCount(), stats.spawned, stats.completed, stats.dropped, stats.unroutable, stats.reroutes);
    std::printf("Average trip time: %.1f s | total time spent waiting at signals: %lld vehicle-seconds\n",
                averageTravelSeconds(), stats.totalWaitTicks);
    std::printf("Emergency: requested=%d dispatched=%d completed=%d unserved=%d pending=%d avg response=%.1f s (worst %d s)\n",
                stats.emergencyRequested, stats.emergencyDispatched, stats.emergencyCompleted, stats.emergencyUnserved,
                pendingEmergencyCount(), averageEmergencyResponseSeconds(), stats.maxEmergencyResponseTicks);
    int levels[4] = {0, 0, 0, 0}, closed = 0;
    for (int r = 0; r < graph->getRoadCount(); ++r) {
        if (graph->roadAt(r)->closed) { ++closed; }
        ++levels[graph->congestionLevel(r)];
    }
    std::printf("Roads: free=%d moderate=%d heavy=%d jammed=%d closed=%d\n", levels[0], levels[1], levels[2], levels[3], closed);
    int ids[5], ratios[5];
    int count = topCongested(5, ids, ratios);
    std::printf("Most congested roads:\n");
    for (int i = 0; i < count; ++i) {
        const Road* road = graph->roadAt(ids[i]);
        std::printf("  %-18s -> %-18s load %d/%d (%d%%) queue=%d\n", graph->getNode(road->from)->name, graph->getNode(road->to)->name,
                    road->vehicles, road->capacity, ratios[i] / 10, laneQueueSize(ids[i]));
    }
}
