import { Car, Activity, CircleCheck, Clock3, Gauge, Siren } from "lucide-react";
export const pretty = (value) =>
  value?.replaceAll("_", " ").toLowerCase() || "—";
export const fixed = (value) =>
  Number.isFinite(value) ? value.toFixed(1) : "—";
export function Badge({ value, children }) {
  return (
    <span className={`badge ${value?.toLowerCase()}`}>
      {children || pretty(value)}
    </span>
  );
}
export function Panel({ title, eyebrow, action, children, className = "" }) {
  return (
    <section className={`panel ${className}`}>
      <div className="panel-head">
        <div>
          {eyebrow && <span className="eyebrow">{eyebrow}</span>}
          <h2>{title}</h2>
        </div>
        {action}
      </div>
      {children}
    </section>
  );
}
export function Empty({ title = "No traffic yet", children }) {
  return (
    <div className="empty">
      <Activity size={26} />
      <h3>{title}</h3>
      <p>{children || "Generate a vehicle to begin observing your network."}</p>
    </div>
  );
}
export function Metrics({ statistics: s }) {
  const values = [
    ["Generated vehicles", s.totalGenerated, "since reset", Car, "cyan"],
    [
      "Active vehicles",
      s.waitingVehicles + s.travellingVehicles + s.blockedVehicles,
      "queued + on road",
      Activity,
      "blue",
    ],
    [
      "Completed trips",
      s.completedVehicles,
      "at destination",
      CircleCheck,
      "green",
    ],
    [
      "Average wait",
      fixed(s.averageWaitingTime),
      "queued ticks / vehicle",
      Clock3,
      "amber",
    ],
    [
      "Network congestion",
      `${fixed(s.congestionPercent)}%`,
      "movement lane occupancy",
      Gauge,
      "cyan",
    ],
    [
      "Emergencies handled",
      s.emergencyVehiclesHandled,
      `of ${s.emergencyVehiclesGenerated} generated`,
      Siren,
      "purple",
    ],
  ];
  return (
    <div className="metrics">
      {values.map(([name, value, note, Icon, color]) => (
        <article className="metric" key={name}>
          <div className="metric-label">
            {name}
            <Icon size={17} className={color} />
          </div>
          <strong>{value}</strong>
          <small>{note}</small>
        </article>
      ))}
    </div>
  );
}
export function Signal({ intersection: i }) {
  const lane = i.lanes.find((l) => l.movement === i.signal.activeMovement);
  return (
    <div className="signal-info">
      <span className="lights" aria-label={`${i.signal.state} signal`}>
        {["RED", "YELLOW", "GREEN"].map((color) => (
          <i
            key={color}
            className={i.signal.state === color ? color.toLowerCase() : ""}
          />
        ))}
      </span>
      <div>
        <b>
          {lane ? `${i.id} → ${lane.nextIntersection}` : "All movements red"}
        </b>
        <small>
          {pretty(i.signal.state)} · {i.signal.remainingTicks} ticks
          {i.signal.emergencyGreen ? " · emergency green" : ""}
        </small>
      </div>
    </div>
  );
}
export function Congestion({ intersections, onSelect }) {
  return (
    <div className="congestion-list">
      {intersections.map((i) => (
        <button
          className="congestion-row"
          key={i.id}
          onClick={() => onSelect(i.id)}
        >
          <span className="node-number">
            {i.id.toString().padStart(2, "0")}
          </span>
          <div>
            <div className="between">
              <b>Intersection {i.id}</b>
              <span>{fixed(i.congestionPercent)}%</span>
            </div>
            <div className="progress">
              <i
                style={{ width: `${i.congestionPercent}%` }}
                className={i.congestion.toLowerCase()}
              />
            </div>
            <small>
              {i.queuedVehicles} queued · {pretty(i.congestion)} congestion
            </small>
          </div>
        </button>
      ))}
    </div>
  );
}
