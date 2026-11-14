#include "../backend/ApiServer.h"
#include "TestHelper.h"
int testApiIntegration() {
    TestResults t; ApiServer api(1);
    t.check(api.handleRequest("GET", "/api/health").status == 200, "health endpoint");
    const char* reads[] = {"/api/state", "/api/analytics", "/api/intersections", "/api/vehicles"};
    for (int i = 0; i < 4; ++i) { t.check(api.handleRequest("GET", reads[i]).status == 200, "read endpoint"); }
    std::string before = api.handleRequest("GET", "/api/state").body;
    t.check(api.handleRequest("POST", "/api/vehicles", "{\"type\":\"NORMAL\",\"source\":0,\"destination\":1}").status == 201, "create vehicle");
    t.check(api.handleRequest("POST", "/api/vehicles", "{\"type\":\"NORMAL\",\"source\":0,\"destination\":1}").status == 409, "capacity conflict");
    std::string valid = api.handleRequest("GET", "/api/state").body;
    const char* invalid[] = {
        "", "{", "[]", "null", "{}",
        "{\"type\":\"NORMAL\",\"source\":0,\"source\":1}",
        "{\"type\":\"NORMAL\",\"source\":0,\"destination\":1,\"extra\":0}",
        "{\"type\":\"NORMAL\",\"source\":0,\"destination\":1}junk",
        "{\"type\":\"NORMAL\",\"source\":01,\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":1.0,\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":1e0,\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":true,\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":\"0\",\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":2147483648,\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":-2147483649,\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":-1,\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":0,\"destination\":4}",
        "{\"type\":\"BUS\",\"source\":0,\"destination\":1}",
        "{\"type\":\"NOR\\qMAL\",\"source\":0,\"destination\":1}",
        "{\"type\":\"NORMAL\",\"source\":0,\"destination\":1,}"
    };
    bool rejected = true;
    for (unsigned i = 0; i < sizeof(invalid)/sizeof(invalid[0]); ++i) {
        if (api.handleRequest("POST", "/api/vehicles", invalid[i]).status != 400) { rejected = false; }
    }
    t.check(rejected && api.handleRequest("GET", "/api/state").body == valid, "malformed and invalid JSON commands leave state unchanged");
    t.check(api.handleRequest("POST", "/api/vehicles", std::string(4097, ' ')).status == 413, "oversized body rejected");
    t.check(api.handleRequest("POST", "/api/emergency", "{\"type\":\"NORMAL\",\"source\":1,\"destination\":3}").status == 400, "normal emergency rejected");
    t.check(api.handleRequest("POST", "/api/emergency", "{\"destination\":3,\"type\":\"\\u0041MBULANCE\",\"source\":1}").status == 201, "emergency accepts reordered fields and ASCII escape");
    t.check(api.handleRequest("POST", "/api/simulation/pause").status == 409
        && api.handleRequest("POST", "/api/simulation/tick").status == 409, "invalid lifecycle command");
    t.check(api.handleRequest("POST", "/api/simulation/start", "{}").status == 200
        && api.handleRequest("POST", "/api/simulation/start").status == 409, "start and duplicate start");
    std::string running = api.handleRequest("GET", "/api/state").body;
    t.check(api.handleRequest("GET", "/api/state").body == running, "GET does not tick running simulation");
    t.check(api.handleRequest("POST", "/api/simulation/tick").body.find("\"currentTick\":1") != std::string::npos, "client tick advances once");
    t.check(api.handleRequest("POST", "/api/simulation/pause").status == 200
        && api.handleRequest("POST", "/api/simulation/tick").status == 409, "pause prevents ordinary ticks");
    t.check(api.handleRequest("POST", "/api/simulation/step").body.find("\"currentTick\":2") != std::string::npos, "paused manual step");
    t.check(api.handleRequest("POST", "/api/simulation/resume").status == 200
        && api.handleRequest("POST", "/api/simulation/stop").status == 200, "resume and stop");
    t.check(api.handleRequest("POST", "/api/simulation/reset", "{\"ignored\":1}").status == 400, "unknown lifecycle parameters rejected");
    t.check(api.handleRequest("POST", "/api/simulation/reset").body == before, "reset restores identical initial snapshot");
    t.check(api.handleRequest("GET", "/missing").status == 404
        && api.handleRequest("DELETE", "/api/vehicles").status == 405
        && api.handleRequest("GET", "/api/simulation/start").status == 405, "route and method errors");
    t.check(api.handleRequest("OPTIONS", "/api/vehicles").status == 200, "preflight route supported");
    return t.finish();
}
#ifndef TRAFFICMIND_BACKEND_TESTS
int main() { return testApiIntegration(); }
#endif
