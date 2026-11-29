#include "../sim/Simulation.h"
#include "../sim/MapLoader.h"
#include "../sim/Scenario.h"
#include "../sim/JsonExport.h"
#include "TestHelper.h"
#include <cstdio>
#include <string>
static int totalLoad(const RoadGraph& g) {
    int sum = 0;
    for (int r = 0; r < g.getRoadCount(); ++r) { sum += g.roadAt(r)->vehicles; }
    return sum;
}
int testSimulation() {
    TestResults tests;
    SimConfig base;

    // ---- determinism and bookkeeping
    {
        RoadGraph* g1 = buildSampleCity(); RoadGraph* g2 = buildSampleCity(); RoadGraph* g3 = buildSampleCity();
        Simulation a(g1, base), b(g2, base);
        SimConfig other = base; other.seed = 777u;
        Simulation c(g3, other);
        a.run(600); b.run(600); c.run(600);
        tests.check(a.getStats().spawned == b.getStats().spawned && a.getStats().completed == b.getStats().completed
            && a.getStats().totalTravelTicks == b.getStats().totalTravelTicks, "same seed gives identical results");
        tests.check(a.getStats().totalTravelTicks != c.getStats().totalTravelTicks, "different seed gives different traffic");
        tests.check(a.getStats().spawned > 300 && a.getStats().completed > 100 && a.getStats().dropped == 0, "traffic flows and nothing is lost");
        bool consistent = true;
        for (int i = 0; i < 6; ++i) {
            a.run(50);
            if (totalLoad(*g1) != a.activeVehicleCount()) { consistent = false; }
            for (int r = 0; r < g1->getRoadCount(); ++r) { if (g1->roadAt(r)->vehicles < 0) { consistent = false; } }
        }
        tests.check(consistent, "sum of road loads always equals active vehicles");
        tests.check(a.getStats().spawned == a.getStats().completed + a.getStats().dropped + a.activeVehicleCount(), "every spawned vehicle is active, completed or dropped");
        tests.check(a.queuedVehicleCount() <= a.activeVehicleCount() && a.getTick() == 900, "queued vehicles are a subset of active ones; tick count");
        int ids[5], ratios[5];
        int count = a.topCongested(5, ids, ratios);
        bool sorted = count == 5, dominates = true;
        for (int i = 1; i < count; ++i) { if (ratios[i] > ratios[i - 1]) { sorted = false; } }
        for (int r = 0; r < g1->getRoadCount(); ++r) { if ((int)(g1->loadRatio(r) * 1000.0) > ratios[0]) { dominates = false; } }
        tests.check(sorted && dominates, "top-K congested roads come out in descending order and include the worst road");
        tests.check(a.topCongested(0, ids, ratios) == 0 && a.topCongested(3, nullptr, ratios) == 0, "top-K rejects bad arguments");
        tests.check(a.averageTravelSeconds() > 20.0 && a.averageWaitSecondsPerVehicle() >= 0.0, "averages are computed");
        delete g1; delete g2; delete g3;
    }

    // ---- manual vehicles
    {
        RoadGraph* g = buildSampleCity();
        SimConfig quiet = base; quiet.baseSpawnPerMille = 0;
        Simulation sim(g, quiet);
        tests.check(sim.spawnVehicle(0, 0) == -1 && sim.spawnVehicle(-1, 3) == -1 && sim.spawnVehicle(0, 99) == -1, "invalid spawn requests are rejected");
        int slot = sim.spawnVehicle(0, 4);
        tests.check(slot >= 0 && sim.activeVehicleCount() == 1 && totalLoad(*g) == 1, "a manual vehicle enters its first road");
        sim.run(400);
        tests.check(sim.activeVehicleCount() == 0 && sim.getStats().completed == 1 && totalLoad(*g) == 0, "a lone vehicle reaches its destination and frees the road");
        for (int r = g->firstOutRoad(0); r != -1; r = g->roadAt(r)->nextOut) { g->setClosed(r, true); }
        tests.check(sim.spawnVehicle(0, 5) == -1 && sim.getStats().unroutable == 1, "unreachable destination counts as unroutable");
        delete g;
    }

    // ---- incidents
    {
        RoadGraph* g = buildSampleCity();
        Simulation sim(g, base);
        sim.run(200);
        int road = g->findRoad(6, 7), reverse = g->findRoad(7, 6);
        int id = sim.createIncident(road, 0);
        tests.check(id > 0 && g->roadAt(road)->closed && g->roadAt(reverse)->closed && sim.getStats().incidents == 1, "an incident closes the road in both directions");
        sim.run(250);
        tests.check(g->roadAt(road)->vehicles == 0 && g->roadAt(reverse)->vehicles == 0, "traffic drains from a closed road and nobody enters it");
        tests.check(sim.clearIncident(id) && !g->roadAt(road)->closed && !g->roadAt(reverse)->closed && !sim.clearIncident(id), "clearing reopens both directions, once");
        int timed = sim.createIncident(g->findRoad(1, 2), 50);
        sim.run(49);
        bool stillClosed = g->roadAt(g->findRoad(1, 2))->closed;
        sim.run(2);
        tests.check(timed > 0 && stillClosed && !g->roadAt(g->findRoad(1, 2))->closed, "a timed incident clears itself");
        tests.check(sim.createIncident(9999, 10) == -1 && sim.reportAccident(-3, 10, 3) == -1, "invalid roads are rejected");
        delete g;
        // rerouting caused by a closure (non-adaptive vehicles only reroute when forced)
        SimConfig forced = base; forced.adaptiveRouting = false;
        RoadGraph* g1 = buildSampleCity(); RoadGraph* g2 = buildSampleCity();
        Simulation calm(g1, forced), hit(g2, forced);
        calm.run(200); hit.run(200);
        hit.createIncident(g2->findRoad(6, 7), 400);
        calm.run(300); hit.run(300);
        tests.check(calm.getStats().reroutes == 0 && hit.getStats().reroutes > 0, "vehicles reroute around a closure");
        delete g1; delete g2;
    }

    // ---- emergency dispatch
    {
        RoadGraph* g = buildSampleCity();
        SimConfig quiet = base; quiet.baseSpawnPerMille = 0;
        Simulation sim(g, quiet);
        tests.check(sim.requestEmergency(NORMAL, 3, 3) == -1 && sim.requestEmergency(AMBULANCE, 99, 3) == -1 && sim.requestEmergency(AMBULANCE, -1, 3) == -1, "invalid emergency requests are rejected");
        sim.requestEmergency(POLICE_CAR, 14, 2);
        sim.requestEmergency(AMBULANCE, 19, 5);
        sim.requestEmergency(FIRE_TRUCK, 9, 3);
        sim.requestEmergency(AMBULANCE, 15, 9); // severity above 5 is clamped
        tests.check(sim.pendingEmergencyCount() == 4 && sim.getStats().emergencyRequested == 4, "calls wait in the heap");
        sim.run(500);
        int log[16], logged = sim.getDispatchLog(log, 16);
        tests.check(logged == 4 && log[0] == 2 && log[1] == 4 && log[2] == 3 && log[3] == 1, "dispatch order follows severity, with at most two units out at once");
        tests.check(sim.getStats().emergencyCompleted == 4 && sim.getStats().emergencyUnserved == 0 && sim.pendingEmergencyCount() == 0, "all calls are answered");
        tests.check(sim.averageEmergencyResponseSeconds() >= sim.averageEmergencyTravelSeconds() && sim.averageEmergencyTravelSeconds() > 0, "response time includes the wait for a free unit");
        tests.check(sim.activeVehicleCount() == 0 && totalLoad(*g) == 0, "units leave no ghost load behind");
        int blank = 0;
        for (int n = 0; n < g->getVertexCount(); ++n) { if (sim.getSignal(n).preemptRoad == -1) { ++blank; } }
        tests.check(blank == g->getVertexCount(), "green corridors are released after the unit passes");
        delete g;
        // free-flow speed: on fully loaded roads a priority unit still drives at the speed limit
        {
            RoadGraph* fresh = buildSampleCity();
            RouteResult freeRoute;
            fresh->shortestPath(16, 19, COST_TIME, freeRoute);
            int freeTicks = 0;
            for (int i = 0; i + 1 < freeRoute.nodeCount; ++i) { freeTicks += (fresh->freeFlowDeci(freeRoute.roads[i]) + 9) / 10; }
            delete fresh;
            RoadGraph* loaded = buildSampleCity();
            for (int r = 0; r < loaded->getRoadCount(); ++r) { loaded->changeLoad(r, loaded->roadAt(r)->capacity); }
            Simulation unit(loaded, quiet);
            unit.requestEmergency(AMBULANCE, 19, 5);
            unit.run(400);
            double travel = unit.averageEmergencyTravelSeconds();
            tests.check(unit.getStats().emergencyCompleted == 1 && travel <= freeTicks && travel >= freeTicks - 4, "priority units travel at free-flow speed even on full roads");
            SimConfig noPriority = quiet; noPriority.emergencyPriority = false;
            RoadGraph* loaded2 = buildSampleCity();
            for (int r = 0; r < loaded2->getRoadCount(); ++r) { loaded2->changeLoad(r, loaded2->roadAt(r)->capacity); }
            Simulation plain(loaded2, noPriority);
            plain.requestEmergency(AMBULANCE, 19, 5);
            plain.run(600);
            tests.check(plain.getStats().emergencyCompleted == 1 && plain.averageEmergencyTravelSeconds() > travel + 5, "without priority the same unit is slower");
            delete loaded; delete loaded2;
        }
        // green corridor: signals ahead of the unit are forced green only while it is on the road
        {
            bool corridorSeen = false, greenMatches = true;
            RoadGraph* gc = buildSampleCity();
            Simulation unit(gc, quiet);
            unit.requestEmergency(AMBULANCE, 19, 5);
            for (int t = 0; t < 400; ++t) {
                unit.step();
                for (int n = 0; n < gc->getVertexCount(); ++n) {
                    const Signal& sig = unit.getSignal(n);
                    if (sig.preemptRoad >= 0) { corridorSeen = true; if (sig.greenRoad != sig.preemptRoad) { greenMatches = false; } }
                }
            }
            tests.check(corridorSeen && greenMatches, "the green corridor forces green on the unit's approach");
            SimConfig noPriority = quiet; noPriority.emergencyPriority = false;
            RoadGraph* gn = buildSampleCity();
            Simulation plain(gn, noPriority);
            plain.requestEmergency(AMBULANCE, 19, 5);
            bool anyCorridor = false;
            for (int t = 0; t < 400; ++t) {
                plain.step();
                for (int n = 0; n < gn->getVertexCount(); ++n) { if (plain.getSignal(n).preemptRoad >= 0) { anyCorridor = true; } }
            }
            tests.check(!anyCorridor, "no corridor is created when priority is off");
            delete gc; delete gn;
        }
        // already on site
        RoadGraph* g2 = buildSampleCity();
        Simulation onsite(g2, quiet);
        onsite.requestEmergency(AMBULANCE, 6, 3); // the ambulance station itself
        onsite.run(2);
        tests.check(onsite.getStats().emergencyCompleted == 1 && onsite.averageEmergencyTravelSeconds() == 0.0, "a unit already at the incident node completes immediately");
        delete g2;
        // no station of the required type
        RoadGraph* g3 = loadCityFromText("V 2\nN 0 0 0 J A\nN 1 100 0 J B\nR 0 1 100 40 5 0\n");
        Simulation nostation(g3, quiet);
        nostation.requestEmergency(AMBULANCE, 1, 3);
        nostation.run(5);
        tests.check(nostation.getStats().emergencyUnserved == 1 && nostation.getStats().emergencyCompleted == 0, "a call with no matching station is reported as unserved");
        delete g3;
    }

    // ---- scenario comparisons on identical traffic
    {
        ScenarioSpec spec;
        spec.emergencies = true; spec.warmupTicks = 400; spec.totalTicks = 1000; spec.config.baseSpawnPerMille = 1100;
        spec.config.emergencyPriority = false;
        ScenarioResult off = runScenario(spec);
        spec.config.emergencyPriority = true;
        ScenarioResult on = runScenario(spec);
        tests.check(off.spawned == on.spawned, "both runs see identical demand");
        tests.check(on.emergencyCompleted == 4 && off.emergencyCompleted == 4, "all four emergencies finish in both runs");
        tests.check(on.avgEmergencyTravel < off.avgEmergencyTravel, "priority shortens the emergency on-road time in heavy traffic");
        tests.check(on.avgEmergencyResponse < off.avgEmergencyResponse, "priority shortens the response time");
        tests.check(on.avgTripSeconds < off.avgTripSeconds * 1.10, "the cost to ordinary drivers stays under 10 percent");
        ScenarioSpec signals;
        signals.warmupTicks = 0; signals.totalTicks = 1200;
        signals.config.smartSignals = false;
        ScenarioResult fixedResult = runScenario(signals);
        signals.config.smartSignals = true;
        ScenarioResult smartResult = runScenario(signals);
        tests.check(smartResult.avgTripSeconds < fixedResult.avgTripSeconds && smartResult.avgWaitPerVehicle < fixedResult.avgWaitPerVehicle, "smart signals beat fixed timers");
        ScenarioSpec crash;
        crash.accident = true; crash.emergencies = false;
        ScenarioResult accident = runScenario(crash);
        tests.check(accident.emergencyRequested == 2 && accident.emergencyCompleted == 2 && accident.dropped == 0, "an accident dispatches an ambulance and police and loses no vehicle");
    }

    // ---- priority units never wait in lane queues, ordinary vehicles do
    {
        SimConfig heavy = base; heavy.baseSpawnPerMille = 1100;
        RoadGraph* g = buildSampleCity();
        Simulation sim(g, heavy);
        sim.run(300);
        sim.requestEmergency(AMBULANCE, 19, 5);
        sim.requestEmergency(FIRE_TRUCK, 9, 4);
        bool emergencyQueued = false, normalQueued = false;
        for (int t = 0; t < 500; ++t) {
            sim.step();
            for (int slot = 0; slot < MAX_VEHICLES; ++slot) {
                const Vehicle& v = sim.getVehicle(slot);
                if (!v.active || v.state != QUEUED) { continue; }
                if (v.type == NORMAL) { normalQueued = true; } else { emergencyQueued = true; }
            }
        }
        tests.check(normalQueued && !emergencyQueued, "ordinary vehicles queue at signals; priority units never do");
        delete g;
    }

    // ---- smart signals serve the longer queue first
    {
        // A and B both feed C, and C leads to D. 30 vehicles come from one side and 3 from the other.
        // A decision is detected through Signal::greenSince; queue sizes are read before the tick,
        // because the signal decides at the start of a tick, before that tick's arrivals.
        const char* map = "V 4\nN 0 0 0 J A\nN 1 0 400 J B\nN 2 400 200 J C\nN 3 800 200 J D\n"
                          "R 0 2 450 40 40 0\nR 1 2 450 40 40 0\nR 2 3 400 40 40 0\n";
        bool allCorrect = true;
        int decisionsChecked = 0;
        for (int variant = 0; variant < 2; ++variant) {
            RoadGraph* g = loadCityFromText(map);
            SimConfig quiet = base; quiet.baseSpawnPerMille = 0; quiet.adaptiveRouting = false;
            Simulation sim(g, quiet);
            int big = variant, small = 1 - variant;
            for (int i = 0; i < 30; ++i) { sim.spawnVehicle(big, 3); }
            for (int i = 0; i < 3; ++i) { sim.spawnVehicle(small, 3); }
            int bigRoad = g->findRoad(big, 2), smallRoad = g->findRoad(small, 2);
            for (int t = 0; t < 100; ++t) {
                int bigBefore = sim.laneQueueSize(bigRoad), smallBefore = sim.laneQueueSize(smallRoad);
                sim.step();
                const Signal& sig = sim.getSignal(2);
                bool decidedNow = sig.greenSince == sim.getTick() && sim.getTick() > 1;
                if (decidedNow && smallBefore > 0 && bigBefore >= smallBefore + 5) {
                    ++decisionsChecked;
                    if (sig.greenRoad != bigRoad) { allCorrect = false; }
                    break; // first such decision: waiting-time effects are still small
                }
            }
            delete g;
        }
        tests.check(decisionsChecked >= 1 && allCorrect, "when two approaches are queued, the longer queue gets the next green");
    }

    // ---- JSON export
    {
        RoadGraph* g = buildSampleCity();
        Simulation sim(g, base);
        sim.run(150);
        sim.reportAccident(g->findRoad(6, 7), 100, 4);
        sim.run(20);
        const char* scratch = "trafficmind-json-test.tmp"; // tmpfile() is unreliable on Windows
        FILE* file = std::fopen(scratch, "w+b");
        bool opened = file != nullptr;
        if (opened) {
            writeMapJson(*g, file);
            writeFrameJson(sim, file);
            long size = std::ftell(file);
            std::rewind(file);
            char* text = new char[size + 1];
            size_t read = std::fread(text, 1, (size_t)size, file);
            text[read] = '\0';
            int curly = 0, square = 0;
            for (size_t i = 0; i < read; ++i) {
                if (text[i] == '{') { ++curly; } else if (text[i] == '}') { --curly; }
                else if (text[i] == '[') { ++square; } else if (text[i] == ']') { --square; }
            }
            std::string all(text);
            tests.check(curly == 0 && square == 0, "exported JSON has balanced braces and brackets");
            tests.check(all.find("\"nodes\":[") != std::string::npos && all.find("\"vehicles\":[") != std::string::npos
                && all.find("\"incidents\":[{") != std::string::npos && all.find("\"ambulance\"") != std::string::npos, "export contains map, vehicles, incident and the ambulance");
            delete[] text;
            std::fclose(file);
            std::remove(scratch);
        }
        tests.check(opened, "scratch file opened");
        tests.check(!exportRun(sim, "no/such/dir", 10, 5) && !exportRun(sim, nullptr, 10, 5) && !exportRun(sim, "output", 10, 0), "exportRun rejects bad arguments");
        delete g;
    }
    return tests.finish();
}
#ifndef TRAFFICMIND_ALL_TESTS
int main() { return testSimulation(); }
#endif
