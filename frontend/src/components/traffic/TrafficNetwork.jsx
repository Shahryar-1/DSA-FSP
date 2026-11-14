import { useEffect, useId, useRef } from "react";
import {
  coordinates,
  roadGeometry,
  vehiclePosition,
  canInterpolate,
} from "../../utils/networkLayout.js";
import { Panel } from "../Common.jsx";
const colors = {
  NORMAL: "#57dce5",
  AMBULANCE: "#f8879a",
  FIRE_TRUCK: "#ffb85d",
};
function Marker({ vehicle, snapshot, running, select }) {
  const position = vehiclePosition(vehicle, snapshot),
    previous = useRef(null);
  const tick = snapshot.simulation.currentTick;
  const animate = canInterpolate(
    previous.current?.position,
    position,
    previous.current?.tick,
    tick,
    running,
  );
  useEffect(() => {
    previous.current = { position, tick };
  }, [position?.x, position?.y, position?.edge, tick]);
  if (!position) return null;
  return (
    <g
      className="vehicle-marker"
      data-vehicle-id={vehicle.id}
      role="button"
      tabIndex="0"
      aria-label={`Vehicle ${vehicle.id}, ${vehicle.type}, ${vehicle.status}`}
      onClick={() => select({ type: "vehicle", id: vehicle.id })}
      onKeyDown={(e) => {
        if (e.key === "Enter" || e.key === " ") {
          e.preventDefault();
          select({ type: "vehicle", id: vehicle.id });
        }
      }}
      style={{
        transform: `translate(${position.x}px,${position.y}px)`,
        transition: animate ? "transform 650ms linear" : "none",
      }}
    >
      <title>
        #{vehicle.id} · {vehicle.type} · {vehicle.status}
      </title>
      <g transform={`rotate(${position.angle})`}>
        <rect x="-10" y="-8" width="20" height="16" fill="transparent" />
        <rect
          x="-7"
          y="-4"
          width="14"
          height="8"
          rx="2"
          fill={colors[vehicle.type]}
          stroke="#09101b"
        />
        <path d="M 1 -3 L 3 -3 L 3 3 L 1 3" fill="#183349" />
        {vehicle.type !== "NORMAL" && (
          <path d="M -4 0 H 0 M -2 -2 V 2" stroke="#172137" strokeWidth="1.5" />
        )}
      </g>
    </g>
  );
}
export default function TrafficNetwork({
  snapshot,
  selection,
  select,
  online = true,
  title = "Live network",
}) {
  const uid = useId().replaceAll(":", "");
  const selectedVehicle =
    selection?.type === "vehicle"
      ? snapshot.vehicles.find((v) => v.id === selection.id)
      : null;
  const highlighted = new Set(
    selectedVehicle?.route
      .slice(1)
      .map((id, index) => `${selectedVehicle.route[index]}:${id}`),
  );
  return (
    <Panel
      title={title}
      eyebrow="NETWORK TOPOLOGY"
      className="network-panel"
      action={
        <span className="map-status">
          <i className={online ? "online-dot" : ""} />
          {online ? "Live snapshot" : "Last known state"}
        </span>
      }
    >
      <div className="network-canvas">
        <svg
          viewBox="60 0 680 400"
          aria-label="Interactive directed traffic network"
        >
          <defs>
            <pattern
              id={`${uid}-grid`}
              width="25"
              height="25"
              patternUnits="userSpaceOnUse"
            >
              <path
                d="M 25 0 L 0 0 0 25"
                fill="none"
                stroke="#1a2638"
                strokeWidth=".6"
              />
            </pattern>
            <marker
              id={`${uid}-arrow`}
              viewBox="0 0 10 10"
              refX="5"
              refY="5"
              markerWidth="4"
              markerHeight="4"
              orient="auto-start-reverse"
            >
              <path d="M 0 1 L 8 5 L 0 9" fill="#75869f" />
            </marker>
          </defs>
          <rect width="800" height="520" fill={`url(#${uid}-grid)`} />
          <text x="84" y="22" className="map-caption">
            {snapshot.intersections.length} intersections
          </text>
          <text x="84" y="398" className="map-caption">
            Road numbers show travel time in ticks
          </text>
          {snapshot.roads.map((r) => {
            const g = roadGeometry(r.from, r.to),
              key = `${r.from}:${r.to}`;
            if (!g) return null;
            return (
              <g
                key={key}
                role="button"
                tabIndex="0"
                aria-label={`Road ${r.from} to ${r.to}, cost ${r.travelCost} ticks`}
                onClick={() => select({ type: "road", id: key })}
                onKeyDown={(e) => {
                  if (e.key === "Enter" || e.key === " ") {
                    e.preventDefault();
                    select({ type: "road", id: key });
                  }
                }}
                className="road"
                data-road={key}
              >
                <title>
                  {r.from} → {r.to} · {r.travelCost} ticks
                </title>
                <line
                  x1={g.x1}
                  y1={g.y1}
                  x2={g.x2}
                  y2={g.y2}
                  stroke={
                    highlighted.has(key) || selection?.id === key
                      ? "#285668"
                      : "#1f2c3f"
                  }
                  strokeWidth="14"
                />
                <line
                  x1={g.x1}
                  y1={g.y1}
                  x2={g.x2}
                  y2={g.y2}
                  stroke={highlighted.has(key) ? "#57dce5" : "#58677d"}
                  strokeWidth="1"
                  strokeDasharray="5 8"
                  markerEnd={`url(#${uid}-arrow)`}
                />
                <circle
                  cx={g.x1 * 0.62 + g.x2 * 0.38}
                  cy={g.y1 * 0.62 + g.y2 * 0.38}
                  r="11"
                  fill="#101a29"
                />
                <text
                  x={g.x1 * 0.62 + g.x2 * 0.38}
                  y={g.y1 * 0.62 + g.y2 * 0.38 + 4}
                  textAnchor="middle"
                  className="road-cost"
                >
                  {r.travelCost}
                </text>
              </g>
            );
          })}
          {snapshot.intersections.map((i) => {
            const p = coordinates[i.id];
            return (
              <g
                key={i.id}
                className="map-node"
                role="button"
                tabIndex="0"
                aria-label={`Intersection ${i.id}, ${i.signal.state}, ${i.queuedVehicles} queued`}
                onClick={() => select({ type: "intersection", id: i.id })}
                onKeyDown={(e) => {
                  if (e.key === "Enter" || e.key === " ") {
                    e.preventDefault();
                    select({ type: "intersection", id: i.id });
                  }
                }}
              >
                <circle
                  cx={p.x}
                  cy={p.y}
                  r="35"
                  fill="#142335"
                  stroke={
                    selection?.type === "intersection" && selection.id === i.id
                      ? "#57dce5"
                      : "#35526a"
                  }
                  strokeWidth="2"
                />
                <circle cx={p.x} cy={p.y} r="27" fill="#0d1826" />
                <text
                  x={p.x}
                  y={p.y + 6}
                  textAnchor="middle"
                  className="node-label"
                >
                  {i.id.toString().padStart(2, "0")}
                </text>
                <text
                  x={p.x}
                  y={p.y - 48}
                  textAnchor="middle"
                  className="intersection-label"
                >
                  Intersection {i.id}
                </text>
                <circle
                  cx={p.x + 28}
                  cy={p.y - 23}
                  r="6"
                  fill={
                    i.signal.state === "GREEN"
                      ? "#4cdaa1"
                      : i.signal.state === "YELLOW"
                        ? "#ffc56a"
                        : "#fa7c8a"
                  }
                />
                <text x={p.x + 46} y={p.y + 5} className="signal-time">
                  {i.signal.remainingTicks}t
                </text>
                {i.lanes
                  .filter((l) => l.queueLength > 0)
                  .map((l) => (
                    <text
                      key={l.laneId}
                      x={p.x + 29}
                      y={p.y + 54 + l.movement * 26}
                      className="queue-label"
                    >
                      → {l.nextIntersection} · {l.queueLength}
                    </text>
                  ))}
              </g>
            );
          })}
          {snapshot.vehicles.map((v) => (
            <Marker
              key={v.id}
              vehicle={v}
              snapshot={snapshot}
              running={online && snapshot.simulation.status === "RUNNING"}
              select={select}
            />
          ))}
        </svg>
        {snapshot.statistics.totalGenerated === 0 && (
          <div className="map-empty">
            Network ready <span>Add a vehicle to see traffic flow</span>
          </div>
        )}
      </div>
      <div className="map-legend">
        <span>
          <i style={{ background: colors.NORMAL }} />
          Car
        </span>
        <span>
          <i style={{ background: colors.AMBULANCE }} />
          Ambulance
        </span>
        <span>
          <i style={{ background: colors.FIRE_TRUCK }} />
          Fire truck
        </span>
        <span className="muted">Select a node, road or vehicle</span>
      </div>
    </Panel>
  );
}
