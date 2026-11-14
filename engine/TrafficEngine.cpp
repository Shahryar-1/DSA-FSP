#include "TrafficEngine.h"
#include "Road.h"
#include <climits>

TrafficEngine::TrafficEngine(int configuredLaneCapacity) : graph(NETWORK_SIZE), records(131),
    laneCapacity(configuredLaneCapacity >= 1 && configuredLaneCapacity <= MAX_SIMULATION_VEHICLES
                 ? configuredLaneCapacity : 10), tick(0), generated(0), completed(0),
    nextActionId(1), lastError("") { reset(); }
void TrafficEngine::initializeIntersections() {
    for (int id = 0; id < NETWORK_SIZE; ++id) { intersections[id].initialize(id, graph, laneCapacity); }
}
void TrafficEngine::reset() {
    records.clear();
    emergencies.clear();
    history.clear();
    tick = 0;
    generated = 0;
    completed = 0;
    nextActionId = 1;
    lastError = "";
    for (int i = 0; i < MAX_SIMULATION_VEHICLES; ++i) { vehicles[i] = Vehicle(); }
    for (int from = 0; from < NETWORK_SIZE; ++from) {
        for (int to = 0; to < NETWORK_SIZE; ++to) { graph.removeRoad(from, to); }
    }
    // One network definition supplies both routing and intersection lane setup.
    const Road roads[] = {{0, 1, 3}, {0, 2, 5}, {1, 2, 2}, {1, 3, 4}, {2, 3, 3}};
    for (int i = 0; i < 5; ++i) {
        graph.addBidirectionalRoad(roads[i].from, roads[i].to, roads[i].travelTicks);
    }
    initializeIntersections();
}
void TrafficEngine::recordAction(ActionType type, int vehicleId, int intersection) {
    history.push({nextActionId++, type, vehicleId, intersection, tick});
}
bool TrafficEngine::setRoad(int from, int to, int travelTicks, bool bidirectional) {
    if (generated != 0) { lastError = "Network edits require an empty, reset engine."; return false; }
    bool success = bidirectional ? graph.addBidirectionalRoad(from, to, travelTicks) : graph.addRoad(from, to, travelTicks);
    if (!success) { lastError = "Invalid road endpoints or travel time."; return false; }
    initializeIntersections();
    lastError = "";
    return true;
}
bool TrafficEngine::removeRoad(int from, int to, bool bidirectional) {
    if (generated != 0) { lastError = "Network edits require an empty, reset engine."; return false; }
    if (!graph.hasRoad(from, to) || (bidirectional && !graph.hasRoad(to, from))) {
        lastError = "Requested road does not exist.";
        return false;
    }
    graph.removeRoad(from, to);
    if (bidirectional) { graph.removeRoad(to, from); }
    initializeIntersections();
    lastError = "";
    return true;
}
bool TrafficEngine::generateVehicle(VehicleType type, int start, int destination, int& vehicleId) {
    if ((type != NORMAL && type != AMBULANCE && type != FIRE_TRUCK)
        || start < 0 || start >= NETWORK_SIZE || destination < 0 || destination >= NETWORK_SIZE) {
        lastError = "Invalid vehicle type, start or destination.";
        return false;
    }
    if (generated >= MAX_SIMULATION_VEHICLES) { lastError = "Vehicle limit reached; reset before generating more."; return false; }
    int path[NETWORK_SIZE];
    int length;
    long long cost;
    if (!graph.dijkstra(start, destination, path, NETWORK_SIZE, length, cost)) {
        lastError = "No route exists for this trip.";
        return false;
    }
    Lane* initialLane = length > 1 ? intersections[start].getLaneTo(path[1]) : nullptr;
    if (length > 1 && (initialLane == nullptr || initialLane->isFull())) {
        lastError = "Origin lane is full; vehicle creation rejected without consuming an ID.";
        return false;
    }
    int id = generated + 1;
    Vehicle candidate;
    if (!candidate.initialize(id, start, destination, path, length, tick)) {
        lastError = "Route metadata could not be initialized.";
        return false;
    }
    if (!records.insert({id, type, start, destination, tick, 0})) {
        lastError = "Vehicle ID registration failed.";
        return false;
    }
    if (initialLane != nullptr && !initialLane->addVehicle(id)) {
        records.remove(id);
        lastError = "Could not place vehicle in origin lane.";
        return false;
    }
    vehicles[generated] = candidate;
    ++generated;
    if (length == 1) { ++completed; }
    vehicleId = id;
    recordAction(VEHICLE_GENERATED, id, start);
    registerWaitingEmergencies();
    refreshWaitingStatistics(false);
    lastError = "";
    return true;
}
void TrafficEngine::advanceRoadsAndArrivals() {
    // Update all road timers first, then merge arrivals by road-end time.
    for (int i = 0; i < generated; ++i) {
        if (vehicles[i].getStatus() == TRAVELLING) { vehicles[i].advanceTravel(tick); }
    }
    bool attempted[MAX_SIMULATION_VEHICLES] = {};
    for (int pass = 0; pass < generated; ++pass) {
        int selected = -1;
        for (int i = 0; i < generated; ++i) {
            if (attempted[i] || vehicles[i].getStatus() != BLOCKED) { continue; }
            // Ascending ID breaks simultaneous-arrival ties deterministically.
            if (selected == -1 || vehicles[i].getRoadArrivalTick() < vehicles[selected].getRoadArrivalTick()) {
                selected = i;
            }
        }
        if (selected == -1) { break; }
        attempted[selected] = true;
        Vehicle& vehicle = vehicles[selected];
        bool earlierOnRoad = false;
        for (int i = 0; i < generated; ++i) {
            const Vehicle& other = vehicles[i];
            if (i == selected || other.getStatus() != BLOCKED
                || other.getCurrentIntersection() != vehicle.getCurrentIntersection()
                || other.getNextIntersection() != vehicle.getNextIntersection()) { continue; }
            if (other.getRoadArrivalTick() < vehicle.getRoadArrivalTick()
                || (other.getRoadArrivalTick() == vehicle.getRoadArrivalTick() && other.getId() < vehicle.getId())) {
                earlierOnRoad = true; break;
            }
        }
        // Preserve same-road order even if the later vehicle wants another lane.
        if (earlierOnRoad) { continue; }
        VehicleData data;
        if (!records.search(vehicle.getId(), data)) { continue; }
        int arrivedAt = vehicle.getNextIntersection();
        if (arrivedAt != data.destinationIntersectionId) {
            int next;
            if (!vehicle.getRouteVertex(vehicle.getRoutePosition() + 2, next)) { continue; }
            Lane* receivingLane = intersections[arrivedAt].getLaneTo(next);
            // Keep route position and current-intersection record unchanged
            // until the receiving queue has actually accepted this vehicle.
            if (receivingLane == nullptr || !receivingLane->addVehicle(vehicle.getId())) { continue; }
        }
        vehicle.acceptArrival(tick);
        data.currentIntersectionId = arrivedAt;
        records.update(data);
        if (vehicle.getStatus() == COMPLETED) { ++completed; }
    }
}
void TrafficEngine::registerWaitingEmergencies() {
    for (int i = 0; i < generated; ++i) {
        const Vehicle& vehicle = vehicles[i];
        if (vehicle.getStatus() != WAITING) { continue; }
        VehicleData data;
        if (!records.search(vehicle.getId(), data) || data.vehicleType == NORMAL) { continue; }
        int movement = intersections[data.currentIntersectionId].getMovementForDestination(vehicle.getNextIntersection());
        if (emergencies.registerRequest(vehicle.getId(), data.vehicleType, data.currentIntersectionId, movement, tick)) {
            recordAction(EMERGENCY_REGISTERED, vehicle.getId(), data.currentIntersectionId);
        }
    }
}
void TrafficEngine::updateSignals() {
    EmergencyTicket active;
    bool hasEmergency = emergencies.activateNext(active);
    for (int id = 0; id < NETWORK_SIZE; ++id) {
        Intersection& intersection = intersections[id];
        int demands[NETWORK_SIZE] = {0, 0, 0, 0};
        for (int movement = 0; movement < intersection.getLaneCount(); ++movement) {
            demands[movement] = intersection.getLane(movement)->getLength();
        }
        SignalController& signal = intersection.getSignals();
        SignalState oldState = signal.getState();
        int oldLane = signal.getActiveLane();
        int requested = hasEmergency && active.intersectionId == id ? active.movement : -1;
        signal.update(demands, intersection.getLaneCount(), requested);
        if (oldState != signal.getState() || oldLane != signal.getActiveLane()) {
            recordAction(SIGNAL_EVENT, hasEmergency && active.intersectionId == id ? active.vehicleId : 0, id);
        }
    }
}
void TrafficEngine::processDepartures() {
    for (int id = 0; id < NETWORK_SIZE; ++id) {
        Intersection& intersection = intersections[id];
        int green = intersection.getSignals().getGreenLane();
        Lane* lane = intersection.getLane(green);
        int vehicleId;
        if (lane == nullptr || !lane->peek(vehicleId)) { continue; }
        Vehicle& vehicle = vehicles[vehicleId - 1];
        if (!vehicle.canDepart(tick)) { continue; }
        int travelTicks;
        if (!graph.getRoadWeight(id, lane->getNextIntersectionId(), travelTicks)) { continue; }
        if (vehicle.beginRoad(travelTicks, tick)) {
            int removed;
            lane->removeVehicle(removed);
            intersection.recordDeparture();
            emergencies.completeMovement(vehicleId, id);
        }
    }
}
void TrafficEngine::refreshWaitingStatistics(bool increaseWaiting) {
    for (int id = 0; id < NETWORK_SIZE; ++id) {
        for (int movement = 0; movement < intersections[id].getLaneCount(); ++movement) {
            intersections[id].getLane(movement)->resetWaitingStatistics();
        }
    }
    for (int i = 0; i < generated; ++i) {
        const Vehicle& vehicle = vehicles[i];
        if (vehicle.getStatus() != WAITING) { continue; }
        VehicleData data;
        if (!records.search(vehicle.getId(), data)) { continue; }
        if (increaseWaiting) {
            ++data.waitingTime;
            records.update(data);
        }
        Lane* lane = intersections[data.currentIntersectionId].getLaneTo(vehicle.getNextIntersection());
        if (lane != nullptr) { lane->addWaitingTime(data.waitingTime); }
    }
}
bool TrafficEngine::stepSimulation() {
    if (tick == INT_MAX) { lastError = "Simulation tick limit reached."; return false; }
    ++tick;
    advanceRoadsAndArrivals();
    registerWaitingEmergencies();
    updateSignals();
    processDepartures();
    refreshWaitingStatistics(true);
    lastError = "";
    return true;
}
bool TrafficEngine::runTicks(int count) {
    if (count < 0 || count > INT_MAX - tick) { lastError = "Invalid tick count."; return false; }
    lastError = "";
    for (int i = 0; i < count; ++i) {
        if (!stepSimulation()) { return false; }
    }
    return true;
}
int TrafficEngine::getTick() const { return tick; }
int TrafficEngine::getTotalGenerated() const { return generated; }
int TrafficEngine::getCompletedCount() const { return completed; }
int TrafficEngine::getCount(VehicleStatus status) const {
    int count = 0;
    for (int i = 0; i < generated; ++i) {
        if (vehicles[i].getStatus() == status) { ++count; }
    }
    return count;
}
const Vehicle* TrafficEngine::getVehicle(int vehicleId) const {
    if (vehicleId <= 0 || vehicleId > generated || !records.contains(vehicleId)) { return nullptr; }
    return &vehicles[vehicleId - 1];
}
bool TrafficEngine::getVehicleData(int vehicleId, VehicleData& data) const { return records.search(vehicleId, data); }
const Intersection* TrafficEngine::getIntersection(int id) const {
    return id >= 0 && id < NETWORK_SIZE ? &intersections[id] : nullptr;
}
const RoadGraph& TrafficEngine::getGraph() const { return graph; }
const EmergencyManager& TrafficEngine::getEmergencyManager() const { return emergencies; }
bool TrafficEngine::getLatestAction(TrafficAction& action) const { return history.peek(action); }
int TrafficEngine::getActionCount() const { return history.getSize(); }
const char* TrafficEngine::getLastError() const { return lastError; }
bool TrafficEngine::validateState() const {
    if (records.getSize() != generated || getCount(COMPLETED) != completed
        || generated != getCount(WAITING) + getCount(TRAVELLING) + getCount(BLOCKED) + completed) { return false; }
    int queued = 0;
    for (int id = 0; id < NETWORK_SIZE; ++id) {
        const Intersection& intersection = intersections[id];
        queued += intersection.getTotalQueued();
        int greens = 0;
        for (int movement = 0; movement < intersection.getLaneCount(); ++movement) {
            const Lane* lane = intersection.getLane(movement);
            if (lane->getLength() > lane->getCapacity() || !graph.hasRoad(id, lane->getNextIntersectionId())) { return false; }
            if (intersection.getSignals().getLaneState(movement) == GREEN) { ++greens; }
        }
        if (greens > 1) { return false; }
    }
    if (queued != getCount(WAITING)) { return false; }
    for (int i = 0; i < generated; ++i) {
        const Vehicle& vehicle = vehicles[i];
        VehicleData data;
        if (vehicle.getId() != i + 1 || !records.search(i + 1, data)
            || data.currentIntersectionId != vehicle.getCurrentIntersection() || data.waitingTime < 0) { return false; }
        EmergencyTicket ticket;
        if (emergencies.getTicket(vehicle.getId(), ticket)
            && (ticket.state == EMERGENCY_PENDING || ticket.state == EMERGENCY_ACTIVE)) {
            if (vehicle.getStatus() != WAITING || ticket.intersectionId != data.currentIntersectionId
                || ticket.movement != intersections[data.currentIntersectionId].getMovementForDestination(vehicle.getNextIntersection())) { return false; }
        }
        int memberships = 0;
        for (int id = 0; id < NETWORK_SIZE; ++id) {
            for (int movement = 0; movement < intersections[id].getLaneCount(); ++movement) {
                const Lane* lane = intersections[id].getLane(movement);
                if (lane->contains(vehicle.getId())) {
                    ++memberships;
                    if (id != data.currentIntersectionId || lane->getNextIntersectionId() != vehicle.getNextIntersection()) { return false; }
                }
            }
        }
        if (vehicle.getStatus() == WAITING) {
            if (memberships != 1 || vehicle.getRemainingTravel() != 0 || vehicle.getNextIntersection() == -1) { return false; }
        } else {
            if (memberships != 0) { return false; }
            if (vehicle.getStatus() == TRAVELLING && vehicle.getRemainingTravel() <= 0) { return false; }
            if (vehicle.getStatus() == BLOCKED && (vehicle.getRemainingTravel() != 0
                || vehicle.getRoadArrivalTick() < 0 || vehicle.getRoadArrivalTick() > tick)) { return false; }
            if (vehicle.getStatus() == COMPLETED && (data.currentIntersectionId != data.destinationIntersectionId
                || vehicle.getRoutePosition() != vehicle.getRouteLength() - 1)) { return false; }
        }
    }
    return true;
}

