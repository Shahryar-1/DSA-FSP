import assert from "node:assert/strict";
import { mkdir, writeFile } from "node:fs/promises";
import { startServers } from "./localServers.js";
import { createTrafficApi } from "../src/services/trafficApi.js";
import { SimulationSession } from "../src/services/SimulationSession.js";
let checks = 0;
const check = (condition, label) => {
  assert.ok(condition, label);
  checks++;
  console.log(`PASS: ${label}`);
};
const servers = await startServers();
const requests = [];
let active = 0,
  maxActive = 0;
const api = createTrafficApi(
  "http://127.0.0.1:5500/api",
  async (url, options) => {
    active++;
    maxActive = Math.max(maxActive, active);
    requests.push(url);
    try {
      return await fetch(url, {
        ...options,
        headers: { ...options.headers, Origin: "http://127.0.0.1:5500" },
      });
    } finally {
      active--;
    }
  },
);
const session = new SimulationSession(api, () => {}, 40);
try {
  const html = await (await fetch("http://127.0.0.1:5500")).text();
  check(html.includes("TrafficMind"), "Vite serves dashboard HTML");
  await session.start();
  check(
    session.view.connection === "online",
    "real C++ snapshot validated through Vite proxy",
  );
  check(
    session.view.snapshot.roads.length === 10 &&
      session.view.snapshot.intersections.length === 4,
    "ten directed edges and four real nodes",
  );
  await session.act("vehicle", { type: "NORMAL", source: 0, destination: 3 });
  await session.act("emergency", {
    type: "AMBULANCE",
    source: 1,
    destination: 3,
  });
  await session.act("emergency", {
    type: "FIRE_TRUCK",
    source: 2,
    destination: 3,
  });
  check(
    session.view.snapshot.statistics.totalGenerated === 3,
    "normal, ambulance and fire truck generation",
  );
  check(
    session.view.snapshot.emergency.tickets.length === 2,
    "real emergency tickets returned",
  );
  await session.act("step");
  check(
    session.view.snapshot.simulation.currentTick === 1 &&
      session.view.snapshot.simulation.status === "STOPPED",
    "manual stopped step advances exactly once",
  );
  await session.act("start");
  check(
    session.view.snapshot.simulation.currentTick === 1,
    "start itself does not tick",
  );
  await new Promise((r) => setTimeout(r, 280));
  await session.act("pause");
  const paused = session.view.snapshot.simulation.currentTick;
  check(paused > 1, "automatic client ticks progress");
  await new Promise((r) => setTimeout(r, 130));
  check(
    session.view.snapshot.simulation.currentTick === paused,
    "pause freezes actual C++ tick",
  );
  await session.act("step");
  check(
    session.view.snapshot.simulation.currentTick === paused + 1 &&
      session.view.snapshot.simulation.status === "PAUSED",
    "paused step advances one tick",
  );
  await session.act("resume");
  await new Promise((r) => setTimeout(r, 130));
  await session.act("pause");
  check(
    session.view.snapshot.simulation.currentTick > paused + 1,
    "resume restarts sequential ticking",
  );
  for (let n = 0; n < 35; n++) await session.act("step");
  check(
    session.view.snapshot.statistics.completedVehicles === 3,
    "all real trips reach completion",
  );
  check(
    session.view.snapshot.statistics.emergencyVehiclesHandled === 2,
    "handled emergencies count completed trips",
  );
  check(maxActive === 1, "no concurrent API requests");
  check(
    new Set(session.view.history.map((p) => p.tick)).size ===
      session.view.history.length,
    "no duplicate historical ticks",
  );
  await session.act("reset");
  check(
    session.view.snapshot.statistics.totalGenerated === 0 &&
      session.view.history.length === 1 &&
      !session.view.driving,
    "reset clears vehicles, history and ticking",
  );
  await session.act("vehicle", { type: "NORMAL", source: 0, destination: 0 });
  check(
    session.view.snapshot.vehicles[0].status === "COMPLETED",
    "identical endpoints complete immediately",
  );
  await session.act("reset");
  for (let n = 0; n < 10; n++)
    await session.act("vehicle", { type: "NORMAL", source: 0, destination: 1 });
  const rejected = await session.act("vehicle", {
    type: "NORMAL",
    source: 0,
    destination: 1,
  });
  check(
    rejected === null && /full/i.test(session.view.error),
    "full lane error exposed without optimistic creation",
  );
  check(
    session.view.snapshot.statistics.totalGenerated === 10,
    "rejected creation leaves count unchanged",
  );
  const invalid = await fetch("http://127.0.0.1:5500/api/emergency", {
    method: "POST",
    headers: {
      "Content-Type": "application/json",
      Origin: "http://127.0.0.1:5500",
    },
    body: '{"type":"NORMAL","source":0,"destination":3}',
  });
  check(invalid.status === 400, "invalid emergency rejected through proxy");
  await mkdir(new URL("./artifacts/", import.meta.url), { recursive: true });
  await writeFile(
    new URL("./artifacts/real-snapshot.json", import.meta.url),
    JSON.stringify(session.view.snapshot, null, 2),
  );
  servers.backend.kill();
  await new Promise((r) => setTimeout(r, 100));
  await session.refresh();
  check(
    session.view.connection === "offline" && !session.view.driving,
    "backend shutdown produces offline state and stops progression",
  );
  console.log(`${checks} real integration checks passed.`);
} finally {
  session.close();
  servers.stop();
}
