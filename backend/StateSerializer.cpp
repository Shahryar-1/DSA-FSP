#include "StateSerializer.h"
#include <sstream>
#include <locale>
#include <iomanip>
namespace {
void configure(std::ostringstream& out) {
    out.imbue(std::locale::classic());
    out << std::setprecision(15);
}
const char* congestionName(CongestionLevel level) {
    return level == HIGH ? "HIGH" : level == MODERATE ? "MODERATE" : "LOW";
}
const char* signalName(SignalState state) {
    return state == GREEN ? "GREEN" : state == YELLOW ? "YELLOW" : "RED";
}
const char* vehicleStatusName(VehicleStatus status) {
    return status == WAITING ? "WAITING" : status == TRAVELLING ? "TRAVELLING"
        : status == BLOCKED ? "BLOCKED" : "COMPLETED";
}
const char* ticketName(EmergencyState state) {
    return state == EMERGENCY_PENDING ? "PENDING" : state == EMERGENCY_ACTIVE ? "ACTIVE"
        : state == EMERGENCY_SERVED ? "SERVED" : "NONE";
}
void nullableId(std::ostringstream& out, int id) {
    if (id < 0) { out << "null"; } else { out << id; }
}
void writeLane(std::ostringstream& out, const Lane& lane, int movement, const TrafficEngine& e) {
    out << "{\"laneId\":" << lane.getId() << ",\"movement\":" << movement
        << ",\"nextIntersection\":" << lane.getNextIntersectionId()
        << ",\"capacity\":" << lane.getCapacity() << ",\"queueLength\":" << lane.getLength()
        << ",\"frontVehicleId\":";
    int front;
    if (lane.peek(front)) { out << front; } else { out << "null"; }
    out << ",\"vehicleIds\":[";
    bool first = true;
    // Membership in ascending ID order, explicitly not FIFO queue order.
    for (int id = 1; id <= e.getTotalGenerated(); ++id) {
        if (!lane.contains(id)) { continue; }
        if (!first) { out << ','; }
        first = false;
        out << id;
    }
    out << "],\"orderedVehicleIds\":[";
    int ordered[MAX_SIMULATION_VEHICLES], length;
    lane.copyVehicleIds(ordered, MAX_SIMULATION_VEHICLES, length);
    for (int i = 0; i < length; ++i) {
        if (i) { out << ','; }
        out << ordered[i];
    }
    out << "]}";
}
}
std::string StateSerializer::quote(const std::string& value) {
    std::string out = "\"";
    const char hex[] = "0123456789abcdef";
    for (std::size_t i = 0; i < value.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(value[i]);
        if (c == '"' || c == '\\') { out += '\\'; out += static_cast<char>(c); }
        else if (c < 32) {
            out += "\\u00"; out += hex[c >> 4]; out += hex[c & 15];
        } else { out += static_cast<char>(c); }
    }
    return out + '"';
}
std::string StateSerializer::simulation(const Simulation& s) {
    std::ostringstream out; configure(out);
    out << "{\"status\":\"" << (s.getStatus() == RUNNING ? "RUNNING" : s.getStatus() == PAUSED ? "PAUSED" : "STOPPED")
        << "\",\"currentTick\":" << s.getCurrentTick() << ",\"tickDurationMs\":" << TrafficConfig::TickDurationMs
        << ",\"advancement\":\"CLIENT_DRIVEN\"}";
    return out.str();
}
std::string StateSerializer::analytics(const TrafficEngine& e) {
    TrafficStatistics s = AnalyticsManager().calculate(e);
    std::ostringstream out; configure(out);
    out << "{\"totalGenerated\":" << s.totalGenerated << ",\"waitingVehicles\":" << s.waitingVehicles
        << ",\"travellingVehicles\":" << s.travellingVehicles << ",\"blockedVehicles\":" << s.blockedVehicles
        << ",\"completedVehicles\":" << s.completedVehicles << ",\"totalWaitingTime\":" << s.totalWaitingTime
        << ",\"averageWaitingTime\":" << s.averageWaitingTime << ",\"maximumWaitingTime\":" << s.maximumWaitingTime
        << ",\"totalIntersections\":" << s.totalIntersections << ",\"activeIntersections\":" << s.activeIntersections
        << ",\"totalQueuedVehicles\":" << s.totalQueuedVehicles << ",\"totalLaneCapacity\":" << s.totalLaneCapacity
        << ",\"emergencyVehiclesGenerated\":" << s.emergencyVehiclesGenerated
        << ",\"emergencyVehiclesHandled\":" << s.emergencyVehiclesHandled
        << ",\"congestionPercent\":" << s.congestionPercent << ",\"congestion\":\"" << congestionName(s.congestion)
        << "\",\"simulationTick\":" << s.simulationTick << ",\"processedPerIntersection\":[";
    for (int id = 0; id < s.totalIntersections; ++id) {
        if (id) { out << ','; }
        out << "{\"id\":" << id << ",\"processedVehicles\":" << s.processedPerIntersection[id] << '}';
    }
    out << "]}";
    return out.str();
}
std::string StateSerializer::roads(const TrafficEngine& e) {
    std::ostringstream out; configure(out); out << '[';
    bool first = true;
    const RoadGraph& graph = e.getGraph();
    for (int from = 0; from < graph.getVertexCount(); ++from) {
        for (int to = 0; to < graph.getVertexCount(); ++to) {
            int cost;
            if (!graph.getRoadWeight(from, to, cost)) { continue; }
            if (!first) { out << ','; } first = false;
            out << "{\"from\":" << from << ",\"to\":" << to << ",\"travelCost\":" << cost
                << ",\"direction\":\"DIRECTED\",\"capacity\":null}";
        }
    }
    out << ']'; return out.str();
}
std::string StateSerializer::intersections(const TrafficEngine& e) {
    std::ostringstream out; configure(out); out << '[';
    for (int id = 0; id < e.getGraph().getVertexCount(); ++id) {
        if (id) { out << ','; }
        const Intersection& intersection = *e.getIntersection(id);
        const SignalController& signal = intersection.getSignals();
        out << "{\"id\":" << id << ",\"congestion\":\"" << congestionName(intersection.getCongestionLevel())
            << "\",\"congestionPercent\":" << intersection.getOccupancyPercent()
            << ",\"queuedVehicles\":" << intersection.getTotalQueued()
            << ",\"processedVehicles\":" << intersection.getProcessedCount() << ",\"lanes\":[";
        for (int movement = 0; movement < intersection.getLaneCount(); ++movement) {
            if (movement) { out << ','; }
            writeLane(out, *intersection.getLane(movement), movement, e);
        }
        out << "],\"signal\":{\"state\":\"" << signalName(signal.getState()) << "\",\"activeMovement\":";
        nullableId(out, signal.getActiveLane());
        out << ",\"remainingTicks\":" << signal.getRemainingTicks()
            << ",\"emergencyGreen\":" << (signal.isEmergencyGreen() ? "true" : "false") << "}}";
    }
    out << ']'; return out.str();
}
std::string StateSerializer::vehicles(const TrafficEngine& e) {
    std::ostringstream out; configure(out); out << '[';
    for (int id = 1; id <= e.getTotalGenerated(); ++id) {
        if (id > 1) { out << ','; }
        VehicleData data; e.getVehicleData(id, data);
        const Vehicle& vehicle = *e.getVehicle(id);
        out << "{\"id\":" << id << ",\"type\":\"" << (data.vehicleType == NORMAL ? "NORMAL"
            : data.vehicleType == AMBULANCE ? "AMBULANCE" : "FIRE_TRUCK")
            << "\",\"status\":\"" << vehicleStatusName(vehicle.getStatus())
            << "\",\"source\":" << vehicle.getOriginalStart() << ",\"currentIntersection\":" << data.currentIntersectionId
            << ",\"destination\":" << data.destinationIntersectionId << ",\"nextIntersection\":";
        nullableId(out, vehicle.getNextIntersection());
        out << ",\"route\":[";
        for (int i = 0; i < vehicle.getRouteLength(); ++i) {
            if (i) { out << ','; }
            int vertex; vehicle.getRouteVertex(i, vertex); out << vertex;
        }
        out << "],\"routePosition\":" << vehicle.getRoutePosition() << ",\"currentRoad\":";
        bool onRoad = vehicle.getStatus() == TRAVELLING || vehicle.getStatus() == BLOCKED;
        int cost = 0;
        if (onRoad) {
            e.getGraph().getRoadWeight(vehicle.getCurrentIntersection(), vehicle.getNextIntersection(), cost);
            out << "{\"from\":" << vehicle.getCurrentIntersection() << ",\"to\":" << vehicle.getNextIntersection() << '}';
        } else { out << "null"; }
        out << ",\"remainingTravelTicks\":" << vehicle.getRemainingTravel() << ",\"roadProgress\":";
        if (onRoad && cost > 0) { out << 1.0 - static_cast<double>(vehicle.getRemainingTravel()) / cost; }
        else { out << "null"; }
        out << ",\"waitingTime\":" << data.waitingTime << ",\"creationTick\":" << data.arrivalTime << '}';
    }
    out << ']'; return out.str();
}
std::string StateSerializer::emergency(const TrafficEngine& e) {
    const EmergencyManager& manager = e.getEmergencyManager();
    EmergencyTicket active;
    bool hasActive = manager.getActive(active);
    std::ostringstream out; configure(out);
    out << "{\"active\":" << (hasActive ? "true" : "false") << ",\"vehicleId\":";
    if (hasActive) { out << active.vehicleId; } else { out << "null"; }
    out << ",\"status\":\"" << (hasActive ? "ACTIVE" : manager.getPendingCount() ? "PENDING" : "NONE")
        << "\",\"pendingCount\":" << manager.getPendingCount() << ",\"tickets\":[";
    bool first = true;
    for (int id = 1; id <= e.getTotalGenerated(); ++id) {
        EmergencyTicket ticket;
        if (!manager.getTicket(id, ticket)) { continue; }
        if (!first) { out << ','; } first = false;
        out << "{\"vehicleId\":" << ticket.vehicleId << ",\"intersectionId\":" << ticket.intersectionId
            << ",\"movement\":" << ticket.movement << ",\"sequenceNumber\":" << ticket.sequenceNumber
            << ",\"status\":\"" << ticketName(ticket.state) << "\"}";
    }
    out << "]}"; return out.str();
}
std::string StateSerializer::state(const Simulation& s) {
    // Caller serializes commands; no tick can occur during this read.
    const TrafficEngine& e = s.getTrafficManager().getTrafficEngine();
    return "{\"schemaVersion\":1,\"simulation\":" + simulation(s) + ",\"statistics\":" + analytics(e)
        + ",\"roads\":" + roads(e) + ",\"intersections\":" + intersections(e)
        + ",\"vehicles\":" + vehicles(e) + ",\"emergency\":" + emergency(e) + '}';
}
