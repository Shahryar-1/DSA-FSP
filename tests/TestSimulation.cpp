#include "../backend/Simulation.h"
#include "TestHelper.h"
int testSimulation() {
    TestResults t;
    TrafficManager m;
    Simulation s(m);
    t.check(s.getStatus() == STOPPED && !s.pause() && !s.resume() && !s.stop() && !s.advance(), "stopped rejects invalid transitions and ordinary tick");
    t.check(s.step() && s.getCurrentTick() == 1 && s.getStatus() == STOPPED, "manual stopped step");
    t.check(s.start() && !s.start() && !s.resume() && s.getCurrentTick() == 1, "start does not advance clock");
    t.check(s.advance() && s.getCurrentTick() == 2, "ordinary running tick");
    t.check(s.pause() && !s.pause() && !s.start() && !s.advance() && !s.runTicks(1), "paused blocks ordinary progression");
    t.check(s.step() && s.getStatus() == PAUSED && s.getCurrentTick() == 3, "paused manual step is exactly one tick");
    t.check(s.resume() && s.runTicks(3) && s.getCurrentTick() == 6, "resume and batch");
    t.check(!s.runTicks(-1) && !s.runTicks(1001) && s.runTicks(0) && s.getCurrentTick() == 6, "batch bounds and zero count");
    t.check(s.stop() && s.getCurrentTick() == 6 && !s.advance(), "stop preserves state");
    s.start(); s.pause();
    t.check(s.stop(), "paused can stop");
    s.start(); s.reset();
    t.check(s.getStatus() == STOPPED && s.getCurrentTick() == 0 && m.getCurrentTick() == 0, "reset shares engine clock");
    s.start(); s.pause(); s.reset(); s.reset();
    t.check(s.getStatus() == STOPPED && m.getTrafficEngine().validateState(), "reset from paused and stopped");
    return t.finish();
}
#ifndef TRAFFICMIND_BACKEND_TESTS
int main() { return testSimulation(); }
#endif
