import { useState } from "react";
import { Plus, Car, Ambulance, Truck, Check } from "lucide-react";
const types = [
  ["NORMAL", "Car", Car],
  ["AMBULANCE", "Ambulance", Ambulance],
  ["FIRE_TRUCK", "Fire truck", Truck],
];
export default function VehicleForm({ model }) {
  const ids = model.snapshot.intersections.map((i) => i.id);
  const [type, setType] = useState("NORMAL");
  const [source, setSource] = useState(ids[0]);
  const [destination, setDestination] = useState(ids.at(-1));
  const [message, setMessage] = useState("");
  async function submit(event) {
    event.preventDefault();
    setMessage("");
    const result = await model.act(
      type === "NORMAL" ? "vehicle" : "emergency",
      { type, source, destination },
    );
    if (result?.vehicleId != null)
      setMessage(
        `Vehicle #${result.vehicleId} added${source === destination ? " · trip complete" : ""}.`,
      );
  }
  return (
    <form onSubmit={submit} className="vehicle-form">
      <div className="form-heading">
        <h2>Add a vehicle</h2>
        <p>Choose a type and a destination.</p>
      </div>
      <fieldset>
        <legend>Vehicle type</legend>
        <div className="vehicle-types">
          {types.map(([value, label, Icon]) => (
            <label key={value} className={type === value ? "chosen" : ""}>
              <input
                type="radio"
                name="vehicle-type"
                value={value}
                checked={type === value}
                onChange={() => {
                  setType(value);
                  setMessage("");
                }}
              />
              <Icon size={22} />
              <span>{label}</span>
            </label>
          ))}
        </div>
      </fieldset>
      <div className="form-row">
        <label>
          From
          <select
            value={source}
            onChange={(e) => {
              setSource(Number(e.target.value));
              setMessage("");
            }}
          >
            {ids.map((id) => (
              <option key={id} value={id}>
                Intersection {id}
              </option>
            ))}
          </select>
        </label>
        <label>
          To
          <select
            value={destination}
            onChange={(e) => {
              setDestination(Number(e.target.value));
              setMessage("");
            }}
          >
            {ids.map((id) => (
              <option key={id} value={id}>
                Intersection {id}
              </option>
            ))}
          </select>
        </label>
      </div>
      <p className="hint">
        {source === destination
          ? "This trip will complete immediately because both ends are the same."
          : type === "NORMAL"
            ? "The shortest route is selected automatically."
            : "Emergency signals give this vehicle priority."}
      </p>
      <button
        className="primary add-vehicle"
        disabled={model.busy || model.connection !== "online"}
      >
        <Plus size={18} />
        Add vehicle
      </button>
      <div className="form-feedback" role="status">
        {message && (
          <>
            <Check size={15} />
            {message}
          </>
        )}
      </div>
    </form>
  );
}
