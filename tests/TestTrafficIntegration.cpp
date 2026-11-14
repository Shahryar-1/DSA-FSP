#include "../engine/TrafficEngine.h"
#include "TestHelper.h"
int testTrafficIntegration() {
    TestResults tests;
    TrafficEngine ordered(1);
    int orderId;
    for (int a = 0; a < 4; ++a) {
        for (int b = 0; b < 4; ++b) { ordered.removeRoad(a, b); }
    }
    ordered.setRoad(0, 1, 1); ordered.setRoad(1, 2, 1);
    ordered.setRoad(2, 3, 1); ordered.setRoad(2, 0, 100);
    ordered.generateVehicle(NORMAL, 0, 3, orderId);
    ordered.generateVehicle(NORMAL, 1, 3, orderId);
    ordered.generateVehicle(NORMAL, 2, 0, orderId);
    ordered.stepSimulation(); ordered.generateVehicle(NORMAL, 2, 3, orderId);
    ordered.runTicks(3);
    tests.check(ordered.getVehicle(2)->getRoadArrivalTick() == 2
        && ordered.getVehicle(1)->getRoadArrivalTick() == 4, "road arrival timestamps distinguish earlier higher-ID vehicle");
    ordered.generateVehicle(NORMAL, 3, 3, orderId); // Unrelated ID must not change admission order.
    bool orderedValid = true;
    for (int i = 0; i < 6; ++i) { ordered.stepSimulation(); orderedValid = ordered.validateState() && orderedValid; }
    int front;
    tests.check(ordered.getVehicle(2)->getStatus() == WAITING
        && ordered.getVehicle(1)->getStatus() == BLOCKED
        && ordered.getIntersection(2)->getLaneTo(3)->peek(front) && front == 2 && orderedValid,
        "earlier road arrival admitted first despite lower later ID");
    ordered.runTicks(200);
    tests.check(ordered.getCompletedCount() == 5 && ordered.validateState(), "arrival-ordered custom network drains without loss");
    TrafficEngine fifo;
    int first, second, ambulance, other;
    fifo.generateVehicle(NORMAL, 0, 2, first);
    fifo.generateVehicle(NORMAL, 0, 2, second);
    fifo.generateVehicle(AMBULANCE, 0, 2, ambulance);
    fifo.generateVehicle(NORMAL, 0, 1, other);
    tests.check(fifo.getEmergencyManager().getPendingCount() == 1, "one request registered despite repeated generation scans");
    fifo.stepSimulation();
    tests.check(fifo.getVehicle(first)->getStatus() == TRAVELLING
                && fifo.getVehicle(ambulance)->getStatus() == WAITING, "normal vehicle ahead of ambulance departs first");
    EmergencyTicket active;
    tests.check(fifo.getEmergencyManager().getActive(active) && active.vehicleId == ambulance, "ambulance tracked active while FIFO traffic clears");
    fifo.stepSimulation();
    tests.check(fifo.getVehicle(second)->getStatus() == TRAVELLING
                && fifo.getVehicle(ambulance)->getStatus() == WAITING, "second FIFO vehicle also stays ahead of ambulance");
    fifo.stepSimulation();
    tests.check(fifo.getVehicle(ambulance)->getStatus() == TRAVELLING
                && !fifo.getEmergencyManager().getActive(active), "ambulance departs and releases priority");
    fifo.stepSimulation();
    tests.check(fifo.getIntersection(0)->getSignals().getState() == YELLOW, "normal scheduling restored through yellow");
    bool consistent = true;
    for (int tick = 0; tick < 100; ++tick) { fifo.stepSimulation(); consistent = fifo.validateState() && consistent; }
    tests.check(consistent && fifo.getCompletedCount() == 4 && fifo.getEmergencyManager().getPendingCount() == 0, "all trips including ambulance reach destinations");
    TrafficEngine preempt;
    preempt.generateVehicle(NORMAL, 0, 1, first);
    preempt.stepSimulation();
    preempt.generateVehicle(AMBULANCE, 0, 2, ambulance);
    preempt.stepSimulation();
    tests.check(preempt.getIntersection(0)->getSignals().getState() == YELLOW
                && preempt.getVehicle(ambulance)->getStatus() == WAITING, "new emergency cannot switch directly between green movements");
    preempt.stepSimulation();
    tests.check(preempt.getIntersection(0)->getSignals().getState() == YELLOW, "preemption second yellow tick");
    preempt.stepSimulation();
    tests.check(preempt.getIntersection(0)->getSignals().getState() == RED, "preemption all-red tick");
    preempt.stepSimulation();
    tests.check(preempt.getVehicle(ambulance)->getStatus() == TRAVELLING, "preemption grants passage after clearance");
    TrafficEngine priority;
    int fire;
    priority.generateVehicle(FIRE_TRUCK, 0, 1, fire);
    priority.generateVehicle(AMBULANCE, 0, 2, ambulance);
    priority.stepSimulation();
    tests.check(priority.getVehicle(ambulance)->getStatus() == TRAVELLING
                && priority.getVehicle(fire)->getStatus() == WAITING, "ambulance before fire truck pending priority");
    priority.runTicks(100);
    tests.check(priority.getCompletedCount() == 2 && priority.validateState(), "fire truck eventually served after ambulance");
    TrafficEngine multiHop;
    multiHop.generateVehicle(AMBULANCE, 0, 3, ambulance);
    multiHop.runTicks(100);
    EmergencyTicket ticket;
    tests.check(multiHop.getCompletedCount() == 1 && multiHop.getEmergencyManager().getPendingCount() == 0
                && !multiHop.getEmergencyManager().getActive(active)
                && multiHop.getEmergencyManager().getTicket(ambulance, ticket)
                && ticket.state == EMERGENCY_SERVED && ticket.intersectionId == 1, "emergency re-registers at intermediate intersection without stale tickets");
    TrafficEngine demand;
    int id;
    for (int i = 0; i < 6; ++i) { demand.generateVehicle(NORMAL, 0, 1, id); }
    demand.stepSimulation();
    tests.check(demand.getIntersection(0)->getSignals().getRemainingTicks() == 12, "heavy queue receives capped adaptive green");
    VehicleData queued;
    demand.getVehicleData(2, queued);
    tests.check(queued.waitingTime == 1 && demand.getIntersection(0)->getTotalWaitingTime() == 5
                && demand.getIntersection(0)->getAverageWaitingTime() == 1.0, "remaining queued vehicles update authoritative waiting records");
    TrafficEngine scripted;
    bool accepted = true;
    for (int start = 0; start < 4; ++start) {
        for (int i = 0; i < 6; ++i) {
            VehicleType type = i == 4 ? AMBULANCE : i == 5 ? FIRE_TRUCK : NORMAL;
            if (!scripted.generateVehicle(type, start, (start + 2) % 4, id)) { accepted = false; }
        }
    }
    bool invariants = scripted.validateState();
    for (int tick = 0; tick < 300; ++tick) {
        scripted.stepSimulation();
        invariants = scripted.validateState() && invariants;
    }
    tests.check(accepted && invariants && scripted.getTotalGenerated() == 24 && scripted.getCompletedCount() == 24, "24 mixed vehicles conserve state at every tick across four intersections");
    TrafficEngine repeat;
    for (int start = 0; start < 4; ++start) {
        for (int i = 0; i < 6; ++i) {
            VehicleType type = i == 4 ? AMBULANCE : i == 5 ? FIRE_TRUCK : NORMAL;
            repeat.generateVehicle(type, start, (start + 2) % 4, id);
        }
    }
    repeat.runTicks(300);
    bool deterministic = repeat.getActionCount() == scripted.getActionCount();
    for (int vehicleId = 1; vehicleId <= 24; ++vehicleId) {
        VehicleData left, right;
        repeat.getVehicleData(vehicleId, left);
        scripted.getVehicleData(vehicleId, right);
        if (left.currentIntersectionId != right.currentIntersectionId || left.waitingTime != right.waitingTime
            || repeat.getVehicle(vehicleId)->getStatus() != scripted.getVehicle(vehicleId)->getStatus()) { deterministic = false; }
    }
    tests.check(deterministic, "identical scripts reproduce final records and action counts");
    return tests.finish();
}
#ifndef TRAFFICMIND_ENGINE_TESTS
int main() { return testTrafficIntegration(); }
#endif
