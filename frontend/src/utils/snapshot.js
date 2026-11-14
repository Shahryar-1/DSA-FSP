const number = (value) =>
  typeof value === "number" && Number.isFinite(value) && value >= 0;
const integer = (value) => number(value) && Number.isSafeInteger(value);
const oneOf = (value, values) => values.includes(value);
function requireField(condition) {
  if (!condition)
    throw new Error(
      "Incompatible backend snapshot. Expected TrafficMind schema 1 with FIFO lane data.",
    );
}
export function validateSnapshot(s) {
  requireField(
    s?.schemaVersion === 1 && s.simulation && s.statistics && s.emergency,
  );
  requireField(
    oneOf(s.simulation.status, ["STOPPED", "RUNNING", "PAUSED"]) &&
      integer(s.simulation.currentTick) &&
      number(s.simulation.tickDurationMs) &&
      s.simulation.tickDurationMs > 0 &&
      s.simulation.advancement === "CLIENT_DRIVEN",
  );
  for (const key of [
    "totalGenerated",
    "waitingVehicles",
    "travellingVehicles",
    "blockedVehicles",
    "completedVehicles",
    "totalWaitingTime",
    "averageWaitingTime",
    "maximumWaitingTime",
    "totalIntersections",
    "activeIntersections",
    "totalQueuedVehicles",
    "totalLaneCapacity",
    "emergencyVehiclesGenerated",
    "emergencyVehiclesHandled",
    "congestionPercent",
    "simulationTick",
  ])
    requireField(number(s.statistics[key]));
  requireField(
    s.statistics.simulationTick === s.simulation.currentTick &&
      s.statistics.congestionPercent <= 100,
  );
  for (const key of ["roads", "intersections", "vehicles"])
    requireField(Array.isArray(s[key]));
  const ids = s.intersections.map((i) => i.id);
  requireField(
    ids.length === 4 &&
      new Set(ids).size === 4 &&
      ids.every((id) => integer(id) && id < 4),
  );
  const edges = new Set();
  for (const r of s.roads) {
    requireField(
      ids.includes(r.from) &&
        ids.includes(r.to) &&
        r.from !== r.to &&
        integer(r.travelCost) &&
        r.travelCost > 0 &&
        r.direction === "DIRECTED",
    );
    requireField(!edges.has(`${r.from}:${r.to}`));
    edges.add(`${r.from}:${r.to}`);
  }
  const vehicleIds = new Set();
  for (const v of s.vehicles) {
    requireField(integer(v.id) && v.id > 0 && !vehicleIds.has(v.id));
    vehicleIds.add(v.id);
    requireField(
      oneOf(v.type, ["NORMAL", "AMBULANCE", "FIRE_TRUCK"]) &&
        oneOf(v.status, ["WAITING", "TRAVELLING", "BLOCKED", "COMPLETED"]),
    );
    requireField(
      ids.includes(v.source) &&
        ids.includes(v.currentIntersection) &&
        ids.includes(v.destination) &&
        (v.nextIntersection === null || ids.includes(v.nextIntersection)),
    );
    requireField(
      Array.isArray(v.route) &&
        v.route.length > 0 &&
        v.route.every((id) => ids.includes(id)) &&
        integer(v.routePosition) &&
        v.routePosition < v.route.length,
    );
    requireField(
      v.route[0] === v.source &&
        v.route.at(-1) === v.destination &&
        v.route[v.routePosition] === v.currentIntersection,
    );
    for (let n = 1; n < v.route.length; n++)
      requireField(edges.has(`${v.route[n - 1]}:${v.route[n]}`));
    requireField(
      integer(v.waitingTime) &&
        integer(v.creationTick) &&
        integer(v.remainingTravelTicks),
    );
    if (["TRAVELLING", "BLOCKED"].includes(v.status))
      requireField(
        v.currentRoad &&
          edges.has(`${v.currentRoad.from}:${v.currentRoad.to}`) &&
          v.currentRoad.from === v.currentIntersection &&
          v.currentRoad.to === v.nextIntersection &&
          number(v.roadProgress) &&
          v.roadProgress <= 1,
      );
    else requireField(v.currentRoad === null && v.roadProgress === null);
  }
  const queued = new Set();
  for (const i of s.intersections) {
    requireField(
      number(i.congestionPercent) &&
        i.congestionPercent <= 100 &&
        integer(i.processedVehicles) &&
        integer(i.queuedVehicles) &&
        Array.isArray(i.lanes),
    );
    requireField(
      oneOf(i.congestion, ["LOW", "MODERATE", "HIGH"]) &&
        oneOf(i.signal?.state, ["RED", "YELLOW", "GREEN"]) &&
        integer(i.signal.remainingTicks) &&
        typeof i.signal.emergencyGreen === "boolean",
    );
    requireField(
      i.signal.activeMovement === null ||
        i.lanes.some((l) => l.movement === i.signal.activeMovement),
    );
    for (const l of i.lanes) {
      requireField(
        integer(l.laneId) &&
          integer(l.movement) &&
          edges.has(`${i.id}:${l.nextIntersection}`) &&
          integer(l.capacity) &&
          integer(l.queueLength) &&
          l.queueLength <= l.capacity,
      );
      requireField(
        Array.isArray(l.orderedVehicleIds) &&
          l.orderedVehicleIds.length === l.queueLength &&
          (l.orderedVehicleIds[0] ?? null) === l.frontVehicleId,
      );
      for (const id of l.orderedVehicleIds) {
        const v = s.vehicles.find((v) => v.id === id);
        requireField(
          !queued.has(id) &&
            v?.status === "WAITING" &&
            v.currentIntersection === i.id &&
            v.nextIntersection === l.nextIntersection,
        );
        queued.add(id);
      }
    }
    requireField(
      i.lanes.reduce((sum, l) => sum + l.queueLength, 0) === i.queuedVehicles,
    );
  }
  const stats = s.statistics;
  requireField(
    stats.totalGenerated === s.vehicles.length &&
      stats.totalQueuedVehicles === queued.size,
  );
  for (const [status, key] of [
    ["WAITING", "waitingVehicles"],
    ["TRAVELLING", "travellingVehicles"],
    ["BLOCKED", "blockedVehicles"],
    ["COMPLETED", "completedVehicles"],
  ])
    requireField(
      s.vehicles.filter((v) => v.status === status).length === stats[key],
    );
  requireField(
    queued.size === stats.waitingVehicles &&
      Array.isArray(s.emergency.tickets) &&
      integer(s.emergency.pendingCount) &&
      typeof s.emergency.active === "boolean" &&
      oneOf(s.emergency.status, ["NONE", "PENDING", "ACTIVE"]),
  );
  for (const t of s.emergency.tickets)
    requireField(
      vehicleIds.has(t.vehicleId) &&
        ids.includes(t.intersectionId) &&
        integer(t.movement) &&
        integer(t.sequenceNumber) &&
        oneOf(t.status, ["PENDING", "ACTIVE", "SERVED"]),
    );
  return s;
}

export function resetDetected(previous, next) {
  return (
    !!previous &&
    (next.simulation.currentTick < previous.simulation.currentTick ||
      next.statistics.totalGenerated < previous.statistics.totalGenerated)
  );
}
export function recordHistory(history, s, clear = false) {
  const point = {
    tick: s.simulation.currentTick,
    processed: s.intersections.reduce((sum, i) => sum + i.processedVehicles, 0),
    waiting: s.statistics.averageWaitingTime,
    congestion: s.statistics.congestionPercent,
    completed: s.statistics.completedVehicles,
  };
  const result = clear ? [] : history.filter((p) => p.tick !== point.tick);
  return [...result, point].slice(-120);
}
