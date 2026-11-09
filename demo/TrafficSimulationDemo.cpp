#include "TrafficSimulationDemo.h"
#include "../engine/TrafficEngine.h"
#include <iostream>

static const char* statusName(VehicleStatus status) {
    switch (status) {
        case WAITING: return "WAITING";
        case TRAVELLING: return "TRAVELLING";
        case BLOCKED: return "BLOCKED";
        case COMPLETED: return "COMPLETED";
    }
    return "INVALID";
}
static void generate(TrafficEngine& engine, VehicleType type, int start, int destination) {
    int id;
    if (engine.generateVehicle(type, start, destination, id)) {
        std::cout << "Generated ID=" << id << " type=" << type << " trip=" << start << "->" << destination << " route:";
        const Vehicle* vehicle = engine.getVehicle(id);
        for (int i = 0; i < vehicle->getRouteLength(); ++i) {
            int vertex;
            vehicle->getRouteVertex(i, vertex);
            std::cout << ' ' << vertex;
        }
        std::cout << '\n';
    } else { std::cout << "Generation rejected: " << engine.getLastError() << '\n'; }
}
static void snapshot(const TrafficEngine& engine, bool showVehicles) {
    std::cout << "\nSimulation Tick: " << engine.getTick()
              << " | generated=" << engine.getTotalGenerated()
              << " waiting=" << engine.getCount(WAITING)
              << " travelling=" << engine.getCount(TRAVELLING)
              << " blocked=" << engine.getCount(BLOCKED)
              << " completed=" << engine.getCompletedCount() << '\n';
    EmergencyTicket active;
    std::cout << "Emergency status: ";
    if (engine.getEmergencyManager().getActive(active)) {
        std::cout << "ACTIVE vehicle=" << active.vehicleId << " intersection=" << active.intersectionId;
    } else { std::cout << "NONE ACTIVE"; }
    std::cout << " pending=" << engine.getEmergencyManager().getPendingCount() << '\n';
    for (int id = 0; id < NETWORK_SIZE; ++id) { engine.getIntersection(id)->display(); }
    if (showVehicles) {
        for (int id = 1; id <= engine.getTotalGenerated(); ++id) {
            VehicleData data;
            engine.getVehicleData(id, data);
            const Vehicle* vehicle = engine.getVehicle(id);
            std::cout << "Vehicle " << id << ' ' << statusName(vehicle->getStatus())
                      << " current=" << data.currentIntersectionId << " destination=" << data.destinationIntersectionId
                      << " remaining travel=" << vehicle->getRemainingTravel() << " waiting=" << data.waitingTime << '\n';
        }
    }
    std::cout << "State conservation: " << (engine.validateState() ? "CONSISTENT" : "FAILED") << '\n';
}
static void normalScenario() {
    std::cout << "\n========================================\nSCENARIO 1 - NORMAL TRAFFIC\n";
    TrafficEngine engine;
    generate(engine, NORMAL, 0, 3);
    generate(engine, NORMAL, 2, 0);
    generate(engine, NORMAL, 1, 3);
    generate(engine, NORMAL, 3, 0);
    snapshot(engine, true);
    const int checkpoints[] = {1, 4, 8, 12, 30};
    for (int i = 0; i < 5; ++i) {
        engine.runTicks(checkpoints[i] - engine.getTick());
        snapshot(engine, true);
    }
}
static void congestionScenario() {
    std::cout << "\n========================================\nSCENARIO 2 - HEAVY CONGESTION\n";
    TrafficEngine engine;
    for (int i = 0; i < 9; ++i) { generate(engine, NORMAL, 0, 1); }
    for (int i = 0; i < 9; ++i) { generate(engine, NORMAL, 0, 2); }
    snapshot(engine, false); // 18 of 20 movement-lane slots occupied: HIGH.
    engine.stepSimulation();
    std::cout << "Adaptive green duration granted: " << engine.getIntersection(0)->getSignals().getRemainingTicks() << " ticks\n";
    snapshot(engine, false);
    engine.runTicks(7);
    snapshot(engine, false);
    engine.runTicks(22);
    snapshot(engine, false);
    engine.runTicks(70);
    snapshot(engine, false);
}
static void emergencyScenario() {
    std::cout << "\n========================================\nSCENARIO 3 - EMERGENCY PREEMPTION WITH FIFO\n";
    TrafficEngine engine;
    generate(engine, NORMAL, 0, 1);
    generate(engine, NORMAL, 0, 2);
    generate(engine, NORMAL, 0, 2);
    engine.stepSimulation(); // Start an ordinary conflicting green first.
    generate(engine, AMBULANCE, 0, 2);
    snapshot(engine, true);
    for (int i = 0; i < 12; ++i) {
        engine.stepSimulation();
        snapshot(engine, true);
    }
    std::cout << "Emergency request released after departure; ordinary scheduling resumed.\n";
}
void demonstrateTrafficSimulation() {
    std::cout << "\n========================================\nTRAFFICMIND MODULE 2 SIMULATION\n";
    normalScenario();
    congestionScenario();
    emergencyScenario();
}
