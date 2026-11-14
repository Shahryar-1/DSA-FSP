import TrafficNetwork from "../components/traffic/TrafficNetwork.jsx";
import Inspector from "../components/traffic/Inspector.jsx";
import VehicleTable from "../components/traffic/VehicleTable.jsx";
import VehicleForm from "../components/simulation/VehicleForm.jsx";
export default function LiveTraffic({ model, selection, select }) {
  return (
    <>
      <div className="dashboard-grid">
        <TrafficNetwork
          snapshot={model.snapshot}
          selection={selection}
          select={select}
          online={model.connection === "online"}
        />
        <div className="stack">
          <VehicleForm model={model} />
          <Inspector
            snapshot={model.snapshot}
            selection={selection}
            select={select}
          />
        </div>
      </div>
      <VehicleTable snapshot={model.snapshot} select={select} />
    </>
  );
}
