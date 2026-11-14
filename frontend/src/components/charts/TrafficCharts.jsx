import {
  ResponsiveContainer,
  AreaChart,
  Area,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  BarChart,
  Bar,
  PieChart,
  Pie,
  Cell,
  Legend,
} from "recharts";
import { Panel, Empty } from "../Common.jsx";
const palette = ["#54d6de", "#729dfb", "#f5b964", "#a78bfa"];
const tip = {
  contentStyle: {
    background: "#152132",
    border: "1px solid #334359",
    borderRadius: 8,
  },
  labelStyle: { color: "#dce5f4" },
};
export function HistoryChart({
  history,
  field = "processed",
  title = "Network throughput",
}) {
  return (
    <Panel
      title={title}
      eyebrow="OBSERVED SESSION HISTORY"
      action={
        <span className="subtle-label">{history.length} / 120 samples</span>
      }
    >
      <div className="chart">
        {history.length < 2 ? (
          <Empty title="Waiting for observations">
            Advance the simulation to capture another tick. History starts with
            this session.
          </Empty>
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <AreaChart
              data={history}
              margin={{ top: 15, right: 16, left: 0, bottom: 5 }}
            >
              <CartesianGrid
                stroke="#243044"
                strokeDasharray="3 5"
                vertical={false}
              />
              <XAxis
                dataKey="tick"
                type="number"
                domain={["dataMin", "dataMax"]}
                tickLine={false}
                axisLine={false}
                tick={{ fill: "#94a3b8", fontSize: 11 }}
              />
              <YAxis
                width={42}
                tickLine={false}
                axisLine={false}
                allowDecimals={field !== "processed"}
                tick={{ fill: "#94a3b8", fontSize: 11 }}
              />
              <Tooltip
                {...tip}
                labelFormatter={(tick) => `Observed tick ${tick}`}
              />
              <Area
                name={
                  field === "processed"
                    ? "Cumulative departures"
                    : "Mean queued ticks"
                }
                type="linear"
                dataKey={field}
                stroke="#54d6de"
                fill="#54d6de"
                fillOpacity={0.09}
                strokeWidth={2}
                dot={{ r: 3 }}
                isAnimationActive={false}
              />
            </AreaChart>
          </ResponsiveContainer>
        )}
      </div>
      <p className="chart-note">
        {field === "processed"
          ? "Cumulative intersection departures; a trip may depart more than once."
          : "Cumulative queue wait / all generated vehicles, including completed trips."}{" "}
        X-axis: observed simulation tick.
      </p>
    </Panel>
  );
}
export function CongestionChart({ snapshot }) {
  return (
    <Panel title="Congestion by intersection" eyebrow="CURRENT LANE OCCUPANCY">
      <div className="chart">
        <ResponsiveContainer width="100%" height="100%">
          <BarChart
            data={snapshot.intersections.map((i) => ({
              name: `Intersection ${i.id}`,
              occupancy: i.congestionPercent,
            }))}
            margin={{ top: 15, right: 20, bottom: 0, left: 0 }}
          >
            <CartesianGrid stroke="#243044" vertical={false} />
            <XAxis
              dataKey="name"
              tick={{ fill: "#94a3b8", fontSize: 11 }}
              axisLine={false}
              tickLine={false}
            />
            <YAxis
              domain={[0, 100]}
              unit="%"
              width={45}
              tick={{ fill: "#94a3b8", fontSize: 11 }}
              axisLine={false}
              tickLine={false}
            />
            <Tooltip {...tip} />
            <Bar
              name="Queue occupancy (%)"
              dataKey="occupancy"
              fill="#729dfb"
              radius={[5, 5, 0, 0]}
              maxBarSize={45}
              isAnimationActive={false}
            />
          </BarChart>
        </ResponsiveContainer>
      </div>
    </Panel>
  );
}
export function DistributionChart({ statistics: s }) {
  const data = [
    { name: "Waiting", value: s.waitingVehicles },
    { name: "Travelling", value: s.travellingVehicles },
    { name: "Blocked", value: s.blockedVehicles },
    { name: "Completed", value: s.completedVehicles },
  ];
  return (
    <Panel title="Vehicle distribution" eyebrow="CURRENT TRIP STATUS">
      <div className="chart">
        {s.totalGenerated === 0 ? (
          <Empty title="No vehicle records" />
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <PieChart>
              <Pie
                data={data}
                dataKey="value"
                innerRadius={62}
                outerRadius={89}
                paddingAngle={2}
                stroke="none"
                isAnimationActive={false}
              >
                {data.map((d, n) => (
                  <Cell key={d.name} fill={palette[n]} />
                ))}
              </Pie>
              <Tooltip {...tip} />
              <Legend iconType="circle" iconSize={7} />
            </PieChart>
          </ResponsiveContainer>
        )}
      </div>
    </Panel>
  );
}
export function EmergencyChart({ statistics: s }) {
  const data = [
    { name: "Completed trips", count: s.emergencyVehiclesHandled },
    {
      name: "Uncompleted trips",
      count: s.emergencyVehiclesGenerated - s.emergencyVehiclesHandled,
    },
  ];
  return (
    <Panel
      title="Emergency trip outcomes"
      eyebrow="GENERATED EMERGENCY VEHICLES"
    >
      <div className="chart">
        {s.emergencyVehiclesGenerated === 0 ? (
          <Empty title="No emergency trips yet" />
        ) : (
          <ResponsiveContainer width="100%" height="100%">
            <BarChart
              data={data}
              margin={{ top: 20, right: 20, left: 0, bottom: 5 }}
            >
              <CartesianGrid stroke="#243044" vertical={false} />
              <XAxis dataKey="name" tick={{ fill: "#94a3b8", fontSize: 11 }} />
              <YAxis
                allowDecimals={false}
                width={35}
                tick={{ fill: "#94a3b8", fontSize: 11 }}
              />
              <Tooltip {...tip} />
              <Bar
                dataKey="count"
                name="Emergency vehicles"
                fill="#ad96ef"
                maxBarSize={60}
                radius={[5, 5, 0, 0]}
                isAnimationActive={false}
              />
            </BarChart>
          </ResponsiveContainer>
        )}
      </div>
      <p className="chart-note">
        Completion means arrival at the final destination. Served movement
        tickets are not counted as completed trips.
      </p>
    </Panel>
  );
}
