import { useState } from "react";
import { Panel, Empty, Badge, pretty } from "../Common.jsx";
export default function VehicleTable({ snapshot, select, emergency = false }) {
  const [filter, setFilter] = useState("ALL");
  const records = snapshot.vehicles.filter(
    (v) =>
      (!emergency || v.type !== "NORMAL") &&
      (filter === "ALL" || v.status === filter),
  );
  return (
    <Panel
      title={emergency ? "Emergency fleet" : "Vehicle registry"}
      eyebrow={
        emergency ? "TRIPS & LATEST MOVEMENT TICKETS" : "LIVE ENGINE RECORDS"
      }
      action={
        <label className="inline-label">
          Status
          <select
            aria-label="Filter vehicle status"
            value={filter}
            onChange={(e) => setFilter(e.target.value)}
          >
            {["ALL", "WAITING", "TRAVELLING", "BLOCKED", "COMPLETED"].map(
              (s) => (
                <option key={s} value={s}>
                  {pretty(s)}
                </option>
              ),
            )}
          </select>
        </label>
      }
    >
      {records.length === 0 ? (
        <Empty
          title={emergency ? "No emergency vehicles" : "No matching vehicles"}
        />
      ) : (
        <div className="table-scroll">
          <table>
            <thead>
              <tr>
                <th>Vehicle</th>
                <th>Type</th>
                <th>Trip status</th>
                <th>Location</th>
                <th>Route</th>
                <th>{emergency ? "Latest ticket" : "Queue wait"}</th>
                {emergency && <th>Priority¹</th>}
              </tr>
            </thead>
            <tbody>
              {records.map((v) => {
                const ticket = snapshot.emergency.tickets.find(
                  (t) => t.vehicleId === v.id,
                );
                return (
                  <tr key={v.id}>
                    <td>
                      <button
                        className="text-button"
                        onClick={() => select({ type: "vehicle", id: v.id })}
                      >
                        #{v.id.toString().padStart(3, "0")}
                      </button>
                    </td>
                    <td>{pretty(v.type)}</td>
                    <td>
                      <Badge value={v.status} />
                    </td>
                    <td>
                      {v.currentRoad
                        ? `${v.currentRoad.from} → ${v.currentRoad.to}`
                        : `Intersection ${v.currentIntersection}`}
                    </td>
                    <td className="route-cell">{v.route.join(" → ")}</td>
                    <td>
                      {emergency ? (
                        <Badge value={ticket?.status || "NONE"} />
                      ) : (
                        `${v.waitingTime} ticks`
                      )}
                    </td>
                    {emergency && (
                      <td>
                        {v.type === "AMBULANCE"
                          ? "3 · Ambulance"
                          : "2 · Fire truck"}
                      </td>
                    )}
                  </tr>
                );
              })}
            </tbody>
          </table>
        </div>
      )}
      {emergency && (
        <p className="chart-note">
          ¹ Engine type policy: ambulance 3, fire truck 2. SERVED means one
          movement was served; COMPLETED means the trip reached its destination.
        </p>
      )}
    </Panel>
  );
}
