// Presentation coordinates only. Connectivity and all progress come from C++.
export const coordinates = {
  0: { x: 145, y: 90 },
  1: { x: 655, y: 90 },
  2: { x: 145, y: 270 },
  3: { x: 655, y: 270 },
};
export function roadGeometry(from, to) {
  const a = coordinates[from],
    b = coordinates[to];
  if (!a || !b) return null;
  const length = Math.hypot(b.x - a.x, b.y - a.y),
    ux = (b.x - a.x) / length,
    uy = (b.y - a.y) / length;
  return {
    x1: a.x + ux * 34 - uy * 9,
    y1: a.y + uy * 34 + ux * 9,
    x2: b.x - ux * 34 - uy * 9,
    y2: b.y - uy * 34 + ux * 9,
    ux,
    uy,
    angle: (Math.atan2(uy, ux) * 180) / Math.PI,
  };
}
export function vehiclePosition(vehicle, snapshot) {
  if (vehicle.status === "COMPLETED") return null;
  if (vehicle.currentRoad) {
    const { from, to } = vehicle.currentRoad;
    if (!snapshot.roads.some((r) => r.from === from && r.to === to))
      return null;
    const r = roadGeometry(from, to),
      p = vehicle.roadProgress;
    if (!r || p === null) return null;
    return {
      x: r.x1 + (r.x2 - r.x1) * p,
      y: r.y1 + (r.y2 - r.y1) * p,
      angle: r.angle,
      edge: `${from}:${to}`,
    };
  }
  const i = snapshot.intersections.find(
    (i) => i.id === vehicle.currentIntersection,
  );
  const lane = i?.lanes.find((l) => l.orderedVehicleIds.includes(vehicle.id));
  if (!lane) return null;
  const index = lane.orderedVehicleIds.indexOf(vehicle.id),
    node = coordinates[i.id];
  // Queue tray below the node: compact schematic slots, front to rear.
  return {
    x: node.x - 53 + (index % 5) * 14,
    y: node.y + 50 + lane.movement * 26 + Math.floor(index / 5) * 10,
    angle: 0,
    edge: null,
  };
}
export function canInterpolate(previous, current, previousTick, tick, running) {
  return (
    running &&
    previous?.edge &&
    previous.edge === current?.edge &&
    tick === previousTick + 1
  );
}
