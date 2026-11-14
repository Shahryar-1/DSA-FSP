#include "../backend/TrafficManager.h"
#include "TestHelper.h"
int testTrafficManager() {
    TestResults t;
    TrafficManager m(1);
    t.check(m.getCurrentTick() == 0 && m.getTrafficEngine().validateState()
        && m.getIntersectionInformation(0)->getLaneCount() == 2, "manager initializes actual network");
    int id = 99;
    t.check(!m.addVehicle(NORMAL, -1, 3, id) && id == 99, "invalid creation preserves ID");
    t.check(m.addVehicle(NORMAL, 0, 1, id) && id == 1, "engine assigns ID");
    t.check(!m.addVehicle(NORMAL, 0, 1, id) && m.getTrafficEngine().getTotalGenerated() == 1, "full lane rejection not counted");
    t.check(!m.addEmergencyVehicle(NORMAL, 1, 3, id), "normal type rejected as emergency");
    t.check(m.addEmergencyVehicle(AMBULANCE, 1, 3, id) && id == 2, "emergency uses same record store");
    t.check(m.step() && m.getCurrentTick() == 1 && m.getTrafficEngine().validateState(), "step delegates to engine");
    t.check(!m.getVehicleInformation(0) && !m.getIntersectionInformation(4), "invalid query is safe");
    m.reset();
    t.check(m.getCurrentTick() == 0 && m.getTrafficEngine().getTotalGenerated() == 0
        && m.getTrafficEngine().getEmergencyManager().getPendingCount() == 0
        && m.getIntersectionInformation(0)->getLane(0)->getCapacity() == 1
        && m.getTrafficEngine().validateState(), "reset clears state and retains configured capacity");
    t.check(m.addVehicle(NORMAL, 2, 2, id) && id == 1
        && m.getVehicleInformation(id)->getStatus() == COMPLETED, "IDs restart and zero-road trip completes");
    m.initializeNetwork();
    t.check(m.getTrafficEngine().getTotalGenerated() == 0, "explicit initialization resets");
    return t.finish();
}
#ifndef TRAFFICMIND_BACKEND_TESTS
int main() { return testTrafficManager(); }
#endif
