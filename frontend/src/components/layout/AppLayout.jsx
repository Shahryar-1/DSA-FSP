import {
  Activity,
  LayoutDashboard,
  Waypoints,
  TrafficCone,
  Siren,
  ChartNoAxesCombined,
  Wifi,
  WifiOff,
  Radio,
} from "lucide-react";
export const navigation = [
  ["overview", "Overview", LayoutDashboard],
  ["live", "Live Traffic", Waypoints],
  ["intersections", "Intersections", TrafficCone],
  ["emergencies", "Emergency Management", Siren],
  ["analytics", "Analytics", ChartNoAxesCombined],
];
export default function AppLayout({ page, navigate, model, children }) {
  const online = model.connection === "online";
  return (
    <div className="app-shell">
      <a
        className="skip-link"
        href="#workspace"
        onClick={(e) => {
          e.preventDefault();
          document.getElementById("workspace").focus();
        }}
      >
        Skip to workspace
      </a>
      <aside className="sidebar">
        <a href="#overview" aria-label="TrafficMind overview" className="brand">
          <span className="brand-icon">
            <Activity size={25} />
          </span>
          <span>
            Traffic<span className="cyan">Mind</span>
            <small>TRAFFIC COMMAND CENTER</small>
          </span>
        </a>
        <div className="nav-caption">WORKSPACE</div>
        <nav aria-label="Main navigation">
          {navigation.map(([id, label, Icon]) => (
            <a
              key={id}
              aria-label={label}
              title={label}
              href={`#${id}`}
              onClick={() => navigate(id)}
              className={page === id ? "active" : ""}
              aria-current={page === id ? "page" : undefined}
            >
              <Icon size={19} />
              <span>{label}</span>
              {page === id && <i />}
            </a>
          ))}
        </nav>
        <div className="sidebar-bottom">
          <div className="engine-card">
            <span className="engine-icon">
              <Radio size={18} />
            </span>
            <div>
              <b>C++ simulation engine</b>
              <small>Adaptive signal control</small>
            </div>
          </div>
          <p>
            LOCAL SIMULATION <span>MODULE 04</span>
          </p>
        </div>
      </aside>
      <div className="main-shell">
        <header className="topbar">
          <div className="breadcrumb">
            Workspace <span>/</span>{" "}
            <strong>{navigation.find((n) => n[0] === page)?.[1]}</strong>
          </div>
          <div className="top-status">
            <span
              className={online ? "connection online" : "connection offline"}
            >
              {online ? <Wifi size={14} /> : <WifiOff size={14} />}{" "}
              {online
                ? "Backend connected"
                : model.connection === "connecting"
                  ? "Connecting…"
                  : "Backend offline"}
            </span>
            <span className="top-divider" />
            <span className="tick">
              TICK{" "}
              <b data-testid="tick">
                {model.snapshot?.simulation.currentTick ?? "—"}
              </b>
            </span>
          </div>
        </header>
        <main id="workspace" tabIndex={-1}>
          {children}
        </main>
        <footer>
          <span>
            TrafficMind{" "}
            <span className="muted">/ Smart traffic simulation</span>
          </span>
          <span>Authoritative C++ state · Schema 1</span>
        </footer>
      </div>
    </div>
  );
}
