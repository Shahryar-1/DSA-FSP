#include "../engine/EmergencyManager.h"
#include "TestHelper.h"
int testEmergencyManager() {
    TestResults tests;
    EmergencyManager manager;
    EmergencyTicket ticket;
    tests.check(!manager.activateNext(ticket) && manager.getPendingCount() == 0, "empty emergency manager");
    tests.check(!manager.registerRequest(0, AMBULANCE, 0, 0, 0)
                && !manager.registerRequest(1, NORMAL, 0, 0, 0)
                && !manager.registerRequest(1, AMBULANCE, 4, 0, 0), "invalid and normal requests rejected");
    tests.check(manager.registerRequest(1, FIRE_TRUCK, 0, 0, 0), "register fire truck");
    tests.check(manager.registerRequest(2, AMBULANCE, 1, 1, 5)
                && manager.registerRequest(3, AMBULANCE, 2, 0, 5)
                && manager.registerRequest(4, AMBULANCE, 3, 0, 1), "register multiple priorities and times");
    tests.check(!manager.registerRequest(2, AMBULANCE, 1, 1, 5) && manager.getPendingCount() == 4, "no duplicate pending request");
    tests.check(manager.activateNext(ticket) && ticket.vehicleId == 4 && ticket.state == EMERGENCY_ACTIVE, "earlier ambulance first");
    tests.check(manager.activateNext(ticket) && ticket.vehicleId == 4
                && !manager.registerRequest(4, AMBULANCE, 3, 0, 2), "extracted request remains tracked as active");
    tests.check(!manager.completeMovement(4, 0) && manager.completeMovement(4, 3), "complete only matching intersection");
    tests.check(manager.activateNext(ticket) && ticket.vehicleId == 2, "equal-priority sequence order first");
    manager.completeMovement(2, 1);
    tests.check(manager.activateNext(ticket) && ticket.vehicleId == 3, "equal-priority sequence order second");
    manager.completeMovement(3, 2);
    tests.check(manager.activateNext(ticket) && ticket.vehicleId == 1, "fire truck after ambulances");
    manager.completeMovement(1, 0);
    tests.check(!manager.getActive(ticket) && manager.getPendingCount() == 0, "priority released after passage");
    manager.registerRequest(5, AMBULANCE, 0, 0, 10);
    manager.completeMovement(5, 0);
    manager.registerRequest(5, AMBULANCE, 1, 1, 11);
    tests.check(manager.activateNext(ticket) && ticket.vehicleId == 5 && ticket.intersectionId == 1, "stale previous-hop request ignored");
    manager.completeMovement(5, 1);
    tests.check(!manager.activateNext(ticket), "no old requests remain valid after departure");
    manager.registerRequest(6, FIRE_TRUCK, 0, 0, 12);
    manager.clear();
    tests.check(manager.getPendingCount() == 0 && !manager.getTicket(6, ticket)
                && manager.registerRequest(6, FIRE_TRUCK, 0, 0, 0), "clear and reuse");
    return tests.finish();
}
#ifndef TRAFFICMIND_ENGINE_TESTS
int main() { return testEmergencyManager(); }
#endif
