import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import {
  validateSnapshot,
  recordHistory,
  resetDetected,
} from "../src/utils/snapshot.js";
import { vehiclePosition, canInterpolate } from "../src/utils/networkLayout.js";
import { createTrafficApi } from "../src/services/trafficApi.js";
import { SimulationSession } from "../src/services/SimulationSession.js";

// Produced by the existing C++ TestSerializer suite, never used by the UI.
const fixtures = JSON.parse(
  readFileSync(
    new URL("./fixtures/serializer_snapshots.json", import.meta.url),
  ),
);
const clone = (s) => structuredClone(s);
test("accepts all four real C++ serializer snapshots", () =>
  fixtures.forEach((s) => assert.equal(validateSnapshot(s), s)));
test("rejects incompatible schema, NaN metrics and missing FIFO metadata", () => {
  for (const mutate of [
    (s) => (s.schemaVersion = 2),
    (s) => (s.statistics.averageWaitingTime = NaN),
    (s) => delete s.intersections[0].lanes[0].orderedVehicleIds,
  ]) {
    const s = clone(fixtures[0]);
    mutate(s);
    assert.throws(() => validateSnapshot(s));
  }
});
test("rejects nonexistent roads, broken counts and duplicate queue IDs", () => {
  const s = clone(fixtures[2]);
  s.vehicles[0].currentRoad = { from: 0, to: 3 };
  assert.throws(() => validateSnapshot(s));
  const count = clone(fixtures[1]);
  count.statistics.totalGenerated++;
  assert.throws(() => validateSnapshot(count));
  const duplicate = clone(fixtures[1]);
  duplicate.intersections[0].lanes[0].orderedVehicleIds.push(1);
  assert.throws(() => validateSnapshot(duplicate));
});
test("history replaces same-tick observations and never fills unobserved gaps", () => {
  let history = recordHistory([], fixtures[0]);
  history = recordHistory(history, fixtures[1]);
  assert.equal(history.length, 1);
  history = recordHistory(history, fixtures[2]);
  assert.deepEqual(
    history.map((p) => p.tick),
    [0, 2],
  );
  assert.equal(recordHistory(history, fixtures[0], true).length, 1);
});
test("history is bounded to 120 and resets on count or tick rollback", () => {
  let history = [];
  const s = clone(fixtures[0]);
  for (let tick = 0; tick < 200; tick++) {
    s.simulation.currentTick = tick;
    history = recordHistory(history, s);
  }
  assert.equal(history.length, 120);
  assert.equal(history[0].tick, 80);
  assert.ok(resetDetected(fixtures[2], fixtures[1]));
  assert.ok(resetDetected(fixtures[1], fixtures[0]));
});
test("map positions use real road progress and completed vehicles disappear", () => {
  const moving = fixtures[2];
  const p = vehiclePosition(moving.vehicles[0], moving);
  assert.equal(p.edge, "0:1");
  assert.ok(p.x > 179 && p.x < 621);
  assert.equal(vehiclePosition(fixtures[3].vehicles[0], fixtures[3]), null);
  const blocked = clone(moving);
  blocked.vehicles[0].status = "BLOCKED";
  blocked.vehicles[0].roadProgress = 1;
  assert.equal(vehiclePosition(blocked.vehicles[0], blocked).x, 621);
});
test("queue tray uses FIFO array order instead of vehicle IDs", () => {
  const s = clone(fixtures[1]);
  const v = s.vehicles[0];
  const lane = s.intersections[0].lanes.find((l) =>
    l.orderedVehicleIds.includes(v.id),
  );
  lane.orderedVehicleIds = [3, 4, 1];
  const p = vehiclePosition(v, s);
  assert.equal(p.x, 120); // 145 - 53 + third slot * 14
});
test("animation only interpolates adjacent validated ticks on the same edge while running", () => {
  assert.ok(canInterpolate({ edge: "0:1" }, { edge: "0:1" }, 2, 3, true));
  for (const args of [
    [{ edge: "0:1" }, { edge: "1:3" }, 2, 3, true],
    [{ edge: "0:1" }, { edge: "0:1" }, 2, 8, true],
    [{ edge: "0:1" }, { edge: "0:1" }, 2, 3, false],
  ])
    assert.ok(!canInterpolate(...args));
});
test("API surfaces backend error messages and invalid JSON", async () => {
  const api = createTrafficApi(
    "/api",
    async () =>
      new Response(
        JSON.stringify({ error: { message: "Origin lane is full." } }),
        { status: 409 },
      ),
  );
  await assert.rejects(api.command("start"), /Origin lane is full/);
  const broken = createTrafficApi("/api", async () => new Response("not JSON"));
  await assert.rejects(broken.getState(), /unreadable/);
});
test("form validation rejects invalid types/endpoints without a network mutation", async () => {
  let calls = 0;
  const api = createTrafficApi("/api", async () => {
    calls++;
    return new Response("{}");
  });
  for (const input of [
    { type: "NORMAL", source: 0, destination: 3 },
    { type: "AMBULANCE", source: "0", destination: 3 },
    { type: "FIRE_TRUCK", source: 0, destination: 7 },
  ])
    await assert.rejects(api.createVehicle(input, true, [0, 1, 2, 3]));
  assert.equal(calls, 0);
});
test("scheduler serializes slow requests and pause waits for the in-flight tick", async () => {
  let active = 0,
    max = 0;
  const commands = [];
  let gate;
  const s = clone(fixtures[0]);
  const api = {
    getState: async () => clone(s),
    command: async (name) => {
      active++;
      max = Math.max(max, active);
      commands.push(name);
      if (name === "start") s.simulation.status = "RUNNING";
      if (name === "tick") {
        await new Promise((resolve) => (gate = resolve));
        s.simulation.currentTick++;
      }
      if (name === "pause") s.simulation.status = "PAUSED";
      active--;
      return clone(s);
    },
  };
  const session = new SimulationSession(api, () => {}, 10);
  try {
    await session.start();
    await session.act("start");
    await new Promise((resolve) => setTimeout(resolve, 25));
    assert.ok(gate);
    const pausing = session.act("pause");
    gate();
    await pausing;
    await new Promise((resolve) => setTimeout(resolve, 35));
    assert.equal(max, 1);
    assert.deepEqual(commands, ["start", "tick", "pause"]);
    assert.equal(session.view.snapshot.simulation.status, "PAUSED");
  } finally {
    session.close();
  }
});
test("reset cancels scheduled ticks and clears session history; duplicate submission is rejected", async () => {
  let commands = [];
  const s = clone(fixtures[0]);
  const api = {
    getState: async () => clone(s),
    command: async (name) => {
      commands.push(name);
      s.simulation.status = name === "start" ? "RUNNING" : "STOPPED";
      return clone(s);
    },
  };
  const session = new SimulationSession(api, () => {}, 30);
  try {
    await session.start();
    const starting = session.act("start");
    assert.equal(await session.act("start"), null);
    await starting;
    await session.act("reset");
    await new Promise((r) => setTimeout(r, 65));
    assert.deepEqual(commands, ["start", "reset"]);
    assert.equal(session.view.history.length, 1);
    assert.equal(session.view.driving, false);
  } finally {
    session.close();
  }
});
test("offline failure stops ticking; reconnect clears history without retrying a mutation", async () => {
  let fail = false;
  let ticks = 0;
  const s = clone(fixtures[2]);
  s.simulation.status = "RUNNING";
  const api = {
    getState: async () => {
      if (fail) throw new Error("offline");
      return clone(s);
    },
    command: async () => {
      ticks++;
      throw new Error("unknown outcome");
    },
  };
  const session = new SimulationSession(api, () => {}, 10);
  try {
    await session.start();
    await session.act("drive");
    await new Promise((r) => setTimeout(r, 30));
    assert.equal(ticks, 1);
    assert.equal(session.view.driving, false);
    fail = true;
    await session.refresh();
    assert.equal(session.view.connection, "offline");
    fail = false;
    await session.refresh();
    assert.equal(session.view.connection, "online");
    assert.equal(session.view.history.length, 1);
    assert.equal(ticks, 1);
  } finally {
    session.close();
  }
});
